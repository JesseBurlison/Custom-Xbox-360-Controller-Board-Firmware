#include "xinput_usb.h"

#include <string.h>

#include "device/usbd_pvt.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "tinyusb.h"
#include "tinyusb_default_config.h"

// These IDs belong to Microsoft. They are what makes Windows load its XInput
// driver. Fine for your own device; not for anything you sell or give away.
#define XBOX360_VID 0x045E
#define XBOX360_PID 0x028E

// Different numbers on purpose: Espressif's XInput example reports that the S3
// corrupts input reports when both directions share one.
#define EP_IN   0x81
#define EP_OUT  0x02
#define EP_SIZE 32

static const tusb_desc_device_t device_desc = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = 0x0200,
    .bDeviceClass = 0xFF,
    .bDeviceSubClass = 0xFF,
    .bDeviceProtocol = 0xFF,
    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,
    .idVendor = XBOX360_VID,
    .idProduct = XBOX360_PID,
    .bcdDevice = 0x0114,
    .iManufacturer = 1,
    .iProduct = 2,
    .iSerialNumber = 3,
    .bNumConfigurations = 1,
};

#define CONFIG_LEN (9 + 9 + 17 + 7 + 7)
static const uint8_t config_desc[] = {
    // Configuration: one interface, remote wakeup, 500 mA
    9, TUSB_DESC_CONFIGURATION, CONFIG_LEN, 0, 1, 1, 0, 0xA0, 250,
    // Interface: vendor class FF/5D/01 is the XInput gamepad
    9, TUSB_DESC_INTERFACE, 0, 0, 2, 0xFF, 0x5D, 0x01, 0,
    // Undocumented descriptor, copied from the layout of a real wired pad
    17, 0x21, 0x00, 0x01, 0x01, 0x25, EP_IN, 0x14, 0, 0, 0, 0, 0x13, EP_OUT, 0x08, 0, 0,
    // Input reports, polled every 1 ms (a real pad asks for 4 ms)
    7, TUSB_DESC_ENDPOINT, EP_IN, TUSB_XFER_INTERRUPT, EP_SIZE, 0, 1,
    // Rumble and LED reports
    7, TUSB_DESC_ENDPOINT, EP_OUT, TUSB_XFER_INTERRUPT, EP_SIZE, 0, 8,
};
_Static_assert(sizeof(config_desc) == CONFIG_LEN, "descriptor length");

static const char *string_desc[] = {
    (const char[]){0x09, 0x04},   // US English
    "DIY",
    "Custom 360 Controller",
    NULL,                         // esp_tinyusb fills in the chip's MAC
};

static xinput_usb_feedback_cb_t feedback_cb;
static pad_feedback_t           feedback;      // USB task only

static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static uint8_t      next_report[XINPUT_REPORT_LEN];   // guarded by lock
static bool         next_valid;                       // guarded by lock

static volatile bool opened;
CFG_TUSB_MEM_SECTION CFG_TUSB_MEM_ALIGN static uint8_t in_buf[EP_SIZE];
CFG_TUSB_MEM_SECTION CFG_TUSB_MEM_ALIGN static uint8_t out_buf[EP_SIZE];

// Hands the newest report to the endpoint if it is free. Called by the sender
// and again when a transfer completes. The loop catches a report stored between
// our check and our release.
static void kick(uint8_t rhport)
{
    for (;;) {
        portENTER_CRITICAL(&lock);
        bool pending = next_valid;
        portEXIT_CRITICAL(&lock);
        if (!pending || !opened || !tud_ready() || !usbd_edpt_claim(rhport, EP_IN)) return;

        portENTER_CRITICAL(&lock);
        pending = next_valid;
        if (pending) memcpy(in_buf, next_report, XINPUT_REPORT_LEN);
        next_valid = false;
        portEXIT_CRITICAL(&lock);

        if (pending) {
            usbd_edpt_xfer(rhport, EP_IN, in_buf, XINPUT_REPORT_LEN, false);
            return;
        }
        usbd_edpt_release(rhport, EP_IN);
    }
}

// ---- TinyUSB class driver, all called from the USB task ----

static void drv_init(void) {}
static bool drv_deinit(void) { return true; }

static void drv_reset(uint8_t rhport)
{
    opened = false;
    portENTER_CRITICAL(&lock);
    next_valid = false;
    portEXIT_CRITICAL(&lock);
    // The PC is gone or starting over, so stop the motors.
    memset(&feedback, 0, sizeof feedback);
    if (feedback_cb) feedback_cb(&feedback);
}

static uint16_t drv_open(uint8_t rhport, const tusb_desc_interface_t *itf, uint16_t max_len)
{
    if (itf->bInterfaceClass != 0xFF || itf->bInterfaceSubClass != 0x5D || itf->bInterfaceProtocol != 0x01) return 0;

    const uint8_t *start = (const uint8_t *)itf, *end = start + max_len;
    const uint8_t *p = tu_desc_next(itf);
    for (; tu_desc_in_bounds(p, end) && tu_desc_type(p) != TUSB_DESC_INTERFACE; p = tu_desc_next(p)) {
        if (tu_desc_type(p) == TUSB_DESC_ENDPOINT) {
            TU_ASSERT(usbd_edpt_open(rhport, (const tusb_desc_endpoint_t *)p), 0);
        }
    }
    TU_ASSERT(usbd_edpt_xfer(rhport, EP_OUT, out_buf, EP_SIZE, false), 0);
    opened = true;
    return (uint16_t)(p - start);
}

// We support no requests aimed at the interface. (Windows also asks the device
// for a capabilities report. TinyUSB refuses that for us, and Windows then
// assumes a standard pad with every control.)
static bool drv_control(uint8_t rhport, uint8_t stage, const tusb_control_request_t *req)
{
    return stage != CONTROL_STAGE_SETUP;
}

static bool drv_xfer(uint8_t rhport, uint8_t ep, xfer_result_t result, uint32_t len)
{
    if (ep == EP_OUT) {
        if (result == XFER_RESULT_SUCCESS && pad_from_xinput_out(out_buf, len, &feedback) && feedback_cb) {
            feedback_cb(&feedback);
        }
        return usbd_edpt_xfer(rhport, EP_OUT, out_buf, EP_SIZE, false);
    }
    kick(rhport);
    return true;
}

static const usbd_class_driver_t driver = {
    .name = "xinput",
    .init = drv_init,
    .deinit = drv_deinit,
    .reset = drv_reset,
    .open = drv_open,
    .control_xfer_cb = drv_control,
    .xfer_cb = drv_xfer,
};

const usbd_class_driver_t *usbd_app_driver_get_cb(uint8_t *count)
{
    *count = 1;
    return &driver;
}

// ---- Public API ----

void xinput_usb_start(xinput_usb_feedback_cb_t on_feedback)
{
    feedback_cb = on_feedback;
    tinyusb_config_t cfg = TINYUSB_DEFAULT_CONFIG();
    cfg.descriptor.device = &device_desc;
    cfg.descriptor.string = string_desc;
    cfg.descriptor.string_count = sizeof string_desc / sizeof string_desc[0];
    cfg.descriptor.full_speed_config = config_desc;
    cfg.task.priority = 12;
    ESP_ERROR_CHECK(tinyusb_driver_install(&cfg));
}

bool xinput_usb_ready(void) { return opened && tud_ready(); }

void xinput_usb_send(const pad_state_t *s)
{
    if (!xinput_usb_ready()) return;
    uint8_t report[XINPUT_REPORT_LEN];
    pad_to_xinput(s, report);
    portENTER_CRITICAL(&lock);
    memcpy(next_report, report, sizeof report);
    next_valid = true;
    portEXIT_CRITICAL(&lock);
    kick(0);
}

void xinput_usb_attach(bool attached)
{
    if (attached) tud_connect();
    else tud_disconnect();
}

bool xinput_usb_suspended(void) { return tud_suspended(); }
void xinput_usb_wake_pc(void) { tud_remote_wakeup(); }
