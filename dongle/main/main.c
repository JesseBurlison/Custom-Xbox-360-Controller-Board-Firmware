// Dongle: receives the controller's packets and passes them to the PC as a
// wired Xbox 360 controller.
#include <stdatomic.h>
#include <string.h>

#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "pad_button.h"
#include "pad_linkmon.h"
#include "pad_radio.h"
#include "ws2812.h"
#include "xinput_usb.h"

// ---- Board ----
#define PIN_PAIR 0        // the BOOT button
#define PIN_LED  48       // onboard RGB LED: 48 on DevKitC-1 v1.0, 38 on v1.1, -1 for none

#define HOLD_PAIR_MS       1000
#define PAIR_TIMEOUT_MS    30000
#define FEEDBACK_PERIOD_MS 20
#define LOG_PERIOD_MS      5000

static const char *TAG = "dongle";

static atomic_uint usb_feedback;   // big | small << 8 | pattern << 16

static uint32_t now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

static void on_usb_feedback(const pad_feedback_t *f)
{
    atomic_store(&usb_feedback, f->rumble_big | (unsigned)f->rumble_small << 8 | (unsigned)f->led_pattern << 16);
}

// What the PC wants right now. Zero while it is asleep or gone, because it can't
// tell us to stop the motors then.
static unsigned pc_feedback(void) { return xinput_usb_ready() ? atomic_load(&usb_feedback) : 0; }

static struct {
    pad_linkmon_t mon;
    bool          paired;       // a peer is saved
    bool          pairing;
    bool          candidate;    // answered a pairing request, waiting for its first packet
    uint8_t       candidate_mac[6];
    uint32_t      pair_since;
    bool          attached;     // the PC can see the pad
    bool          neutral;      // inputs are released
    uint16_t      buttons;      // to notice a new guide press
    uint16_t      fb_seq;
    unsigned      fb_sent;
    uint32_t      fb_sent_ms;
    int8_t        rssi;
    uint8_t       battery;
} d;

static void attach(bool on)
{
    if (on == d.attached) return;
    d.attached = on;
    atomic_store(&usb_feedback, 0);   // don't replay old rumble on the next connection
    ESP_LOGI(TAG, "%s", on ? "controller connected" : "controller gone");
    xinput_usb_attach(on);
}

static void release_all(void)
{
    if (d.neutral) return;
    d.neutral = true;
    d.buttons = 0;
    const pad_state_t neutral = {0};
    xinput_usb_send(&neutral);
}

static void start_pairing(uint32_t now)
{
    ESP_LOGI(TAG, "pairing: hold SYNC on the controller");
    d.pairing = true;
    d.candidate = false;
    d.pair_since = now;
}

static void restore_peer(void)
{
    uint8_t mac[6];
    d.paired = pad_radio_load_peer(mac);
    pad_radio_set_peer(d.paired ? mac : NULL);
}

static void send_feedback(uint32_t now)
{
    unsigned f = pc_feedback();
    pad_feedback_t fb = {(uint8_t)f, (uint8_t)(f >> 8), (uint8_t)(f >> 16)};
    pad_pkt_feedback_t p = pad_make_feedback(&fb, d.fb_seq, pad_radio_channel());
    if (!pad_radio_send(&p, sizeof p)) return;   // still sending; the next pass retries
    d.fb_seq++;
    d.fb_sent = f;
    d.fb_sent_ms = now;
}

static void on_state(const pad_rx_t *rx, uint32_t now)
{
    if (d.pairing && d.candidate && memcmp(rx->src, d.candidate_mac, 6) == 0) {
        pad_radio_save_peer(rx->src);
        d.paired = true;
        d.pairing = d.candidate = false;
        ESP_LOGI(TAG, "paired");
    }
    if (!pad_radio_is_peer(rx->src)) return;
    if (!pad_linkmon_rx(&d.mon, rx->state.hdr.seq, now)) return;

    d.rssi = rx->rssi;
    if (rx->state.hdr.flags & PAD_FLAG_BYE) {
        release_all();
        pad_linkmon_bye(&d.mon);
        return;
    }
    d.battery = rx->state.battery_pct;

    pad_state_t s;
    pad_read_state(&rx->state, &s);
    bool guide = (s.buttons & ~d.buttons) & PAD_BTN_GUIDE;
    d.buttons = s.buttons;
    d.neutral = false;
    if (d.attached && guide && xinput_usb_suspended()) xinput_usb_wake_pc();
    xinput_usb_send(&s);

    if (rx->state.hdr.flags & PAD_FLAG_PROBE) send_feedback(now);
}

static void on_pair_request(const pad_rx_t *rx)
{
    if (!d.pairing) return;
    if (d.candidate && memcmp(rx->src, d.candidate_mac, 6) != 0) return;   // first one wins
    d.candidate = true;
    memcpy(d.candidate_mac, rx->src, 6);
    pad_radio_set_peer(rx->src);
    pad_pkt_pair_t p = pad_make_pair(PAD_PKT_PAIR_ACK, pad_radio_channel());
    pad_radio_send(&p, sizeof p);   // if this is lost, the controller asks again
}

static void show_status(uint32_t now)
{
    if (PIN_LED < 0) return;
    static uint32_t last;
    if (now - last < 50) return;
    last = now;
    bool blink = now / 150 % 2;
    if (d.pairing) ws2812_fill(0, 0, blink ? 30 : 0);
    else if (d.mon.state == PAD_LINK_UP) ws2812_fill(0, 12, 0);
    else ws2812_fill(12, 4, 0);
    ws2812_show();
}

static void log_stats(uint32_t now)
{
    static uint32_t last, last_received, last_lost;
    if (now - last < LOG_PERIOD_MS) return;
    if (d.mon.state == PAD_LINK_UP) {
        ESP_LOGI(TAG, "%lu packets/s, %lu lost, longest gap %lu ms, signal %d dBm, battery %d%%",
                 (unsigned long)((d.mon.received - last_received) * 1000 / (now - last)),
                 (unsigned long)(d.mon.lost - last_lost), (unsigned long)d.mon.max_gap_ms, d.rssi,
                 d.battery == PAD_BATTERY_UNKNOWN ? -1 : d.battery);
    }
    last = now;
    last_received = d.mon.received;
    last_lost = d.mon.lost;
    d.mon.max_gap_ms = 0;
}

static void dongle_task(void *arg)
{
    pad_hold_t hold = {0};
    uint32_t started = now_ms();
    if (!d.paired) start_pairing(started);

    for (;;) {
        pad_rx_t rx;
        bool got = pad_radio_recv(&rx, pdMS_TO_TICKS(1));
        uint32_t now = now_ms();
        if (got && rx.type == PAD_PKT_STATE) on_state(&rx, now);
        if (got && rx.type == PAD_PKT_PAIR_REQ) on_pair_request(&rx);

        pad_link_t link = pad_linkmon_poll(&d.mon, now);
        if (link != PAD_LINK_UP) release_all();
        // While the PC sleeps the pad must stay plugged in, or it couldn't wake it.
        if (link == PAD_LINK_UP) attach(true);
        else if (link == PAD_LINK_DOWN && d.attached && !xinput_usb_suspended()) attach(false);

        if (link == PAD_LINK_UP &&
            (pc_feedback() != d.fb_sent || now - d.fb_sent_ms >= FEEDBACK_PERIOD_MS)) {
            send_feedback(now);
        }

        if (pad_hold(&hold, gpio_get_level(PIN_PAIR) == 0, HOLD_PAIR_MS, now)) start_pairing(now);
        // A dongle that has never been paired keeps listening.
        if (d.pairing && now - d.pair_since >= PAIR_TIMEOUT_MS) {
            restore_peer();
            if (d.paired) d.pairing = d.candidate = false;
            else start_pairing(now);
        }

        show_status(now);
        log_stats(now);
    }
}

void app_main(void)
{
    d.battery = PAD_BATTERY_UNKNOWN;
    d.neutral = true;
    gpio_config_t io = {.pin_bit_mask = 1ull << PIN_PAIR, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE};
    ESP_ERROR_CHECK(gpio_config(&io));
    if (PIN_LED >= 0) ws2812_start(PIN_LED, 1);

    // Stay invisible to the PC until a controller shows up.
    xinput_usb_start(on_usb_feedback);
    xinput_usb_attach(false);

    pad_radio_start();
    pad_radio_set_channel(pad_radio_quietest_channel());
    ESP_LOGI(TAG, "using Wi-Fi channel %d", pad_radio_channel());
    restore_peer();

    xTaskCreatePinnedToCore(dongle_task, "dongle", 4096, NULL, 15, NULL, 1);
}
