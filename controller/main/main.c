// Controller: reads sticks and buttons every millisecond, then sends them over
// USB when a PC is on the cable, or over the radio to the dongle when not.
#include <stdatomic.h>
#include <stdlib.h>

#include "board.h"
#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "inputs.h"
#include "link.h"
#include "pad_button.h"
#include "ring.h"
#include "rumble.h"
#include "settings.h"
#include "xinput_usb.h"

static const char *TAG = "pad";

#define HOLD_PAIR_MS  2000
#define HOLD_CAL_MS   3000
#define HOLD_OFF_MS   5000
#define CAL_SETTLE_MS 1500    // time to let go of the sticks
#define CAL_CENTER_MS 1000
#define CAL_GIVE_UP_MS 60000
#define USB_LOST_MS   1000    // wait this long before using the radio instead of USB
#define RESULT_MS     1500    // how long the ring shows green or red

static atomic_uint usb_feedback;   // big | small << 8 | pattern << 16

static uint32_t now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

static void on_usb_feedback(const pad_feedback_t *f)
{
    atomic_store(&usb_feedback, f->rumble_big | (unsigned)f->rumble_small << 8 | (unsigned)f->led_pattern << 16);
}

static void on_tick(void *task) { xTaskNotifyGive((TaskHandle_t)task); }

// ---- Calibration ----

static struct {
    enum { CAL_IDLE, CAL_SETTLE, CAL_CENTER, CAL_RANGE } step;
    uint32_t         since;
    bool             armed;   // A and B released since the start
    pad_calibrator_t work;
} cal_run;

typedef enum { CAL_NOTHING, CAL_SAVED, CAL_FAILED } cal_result_t;

static void cal_go(int step, uint32_t now)
{
    cal_run.step = step;
    cal_run.since = now;
}

static cal_result_t cal_tick(const inputs_t *in, pad_cal_t *cal, uint32_t now)
{
    uint32_t t = now - cal_run.since;
    switch (cal_run.step) {
    case CAL_IDLE:
        return CAL_NOTHING;
    case CAL_SETTLE:
        if (t >= CAL_SETTLE_MS) {
            pad_cal_begin(&cal_run.work);
            cal_go(CAL_CENTER, now);
        }
        return CAL_NOTHING;
    case CAL_CENTER:
        pad_cal_center(&cal_run.work, in->raw);
        if (t >= CAL_CENTER_MS) {
            cal_run.armed = false;
            cal_go(CAL_RANGE, now);
        }
        return CAL_NOTHING;
    case CAL_RANGE:
        pad_cal_range(&cal_run.work, in->raw);
        if (!(in->pad.buttons & (PAD_BTN_A | PAD_BTN_B))) cal_run.armed = true;
        else if (cal_run.armed) {
            cal_go(CAL_IDLE, now);
            if (!(in->pad.buttons & PAD_BTN_A)) return CAL_FAILED;   // B cancels
            if (!pad_cal_finish(&cal_run.work, BOARD_AXES, cal)) return CAL_FAILED;
            settings_save_cal(cal);
            return CAL_SAVED;
        }
        if (t >= CAL_GIVE_UP_MS) {
            cal_go(CAL_IDLE, now);
            return CAL_FAILED;
        }
        return CAL_NOTHING;
    }
    return CAL_NOTHING;
}

// ---- Power ----

// True if the player has done something since the last call. Compares against
// the last active position, so slow drift doesn't keep the pad awake.
static bool active(const inputs_t *in)
{
    static pad_state_t last;
    const pad_state_t *s = &in->pad;
    const int stick = 3000, trigger = 12;
    bool moved = in->sync || s->buttons != last.buttons || abs(s->lx - last.lx) > stick ||
                 abs(s->ly - last.ly) > stick || abs(s->rx - last.rx) > stick || abs(s->ry - last.ry) > stick ||
                 abs(s->lt - last.lt) > trigger || abs(s->rt - last.rt) > trigger;
    if (moved) last = *s;
    return moved;
}

static void power_off(void)
{
    ESP_LOGI(TAG, "sleeping; press GUIDE to wake");
    rumble_set(0, 0, 0);
    link_goodbye();
    ring_off();
    esp_wifi_stop();   // before the wait below, so a stuck button can't drain the cells through the radio
    while (gpio_get_level(PIN_GUIDE) == 0) vTaskDelay(pdMS_TO_TICKS(20));   // or it would wake at once
    vTaskDelay(pdMS_TO_TICKS(50));

    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);        // keeps the pull-up alive
    rtc_gpio_pulldown_dis(PIN_GUIDE);
    rtc_gpio_pullup_en(PIN_GUIDE);
    ESP_ERROR_CHECK(esp_sleep_enable_ext0_wakeup(PIN_GUIDE, 0));
    esp_deep_sleep_start();
}

// ---- Main loop ----

static int rumble_limit(uint8_t battery)
{
    if (inputs_on_usb_power()) return RUMBLE_MAX_PCT_USB;
    if (battery < RUMBLE_OFF_BELOW_PCT) return 0;
    return battery < RUMBLE_HALF_BELOW_PCT ? RUMBLE_MAX_PCT_AA / 2 : RUMBLE_MAX_PCT_AA;
}

static void pad_task(void *arg)
{
    esp_timer_handle_t timer;
    esp_timer_create_args_t args = {.callback = on_tick, .arg = xTaskGetCurrentTaskHandle(), .name = "tick"};
    ESP_ERROR_CHECK(esp_timer_create(&args, &timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(timer, 1000));

    pad_cal_t cal;
    settings_load_cal(&cal);

    settings_look_t look;
    settings_load_look(&look);
    ring_look((pad_ring_effect_t)look.effect, look.level);
    pad_guide_t guide = {0};
    bool look_changed = false;

    pad_hold_t hold_pair = {0}, hold_cal = {0}, hold_off = {0};
    ring_mode_t result = RING_OK;
    uint32_t result_until = 0, last_active = now_ms(), last_log = last_active;
    uint32_t late_ticks = 0, link_seen = last_active;
    uint8_t battery = PAD_BATTERY_UNKNOWN;
    int empty_readings = 0;
    // Start as if a cable is in, so USB has time to come up before the radio does.
    uint32_t usb_seen = last_active;
    bool was_wired = true;

    for (;;) {
        uint32_t ticks = ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        if (ticks > 1) late_ticks += ticks - 1;
        uint32_t now = now_ms();

        inputs_t in;
        inputs_read(&cal, now, &in);
        const uint16_t b = in.pad.buttons;

        // GUIDE + D-pad: left and right pick the light effect, up and down the brightness.
        uint16_t command;
        pad_state_t play = in.pad;
        play.buttons = pad_guide(&guide, b, now, &command);
        if (command && cal_run.step == CAL_IDLE) {
            if (command == PAD_BTN_RIGHT) look.effect = (look.effect + 1) % PAD_RING_COUNT;
            if (command == PAD_BTN_LEFT) look.effect = (look.effect + PAD_RING_COUNT - 1) % PAD_RING_COUNT;
            if (command == PAD_BTN_UP && look.level < RING_LEVELS - 1) look.level++;
            if (command == PAD_BTN_DOWN && look.level > 0) look.level--;
            ring_look((pad_ring_effect_t)look.effect, look.level);
            look_changed = true;
        }
        if (look_changed && !(b & PAD_BTN_GUIDE)) {   // once, when GUIDE is let go
            settings_save_look(&look);
            look_changed = false;
        }

        if (pad_hold(&hold_off, (b & PAD_BTN_GUIDE) && !guide.used, HOLD_OFF_MS, now)) power_off();
        const uint16_t combo = PAD_BTN_BACK | PAD_BTN_START;
        if (pad_hold(&hold_cal, (b & combo) == combo, HOLD_CAL_MS, now) && cal_run.step == CAL_IDLE) {
            cal_go(CAL_SETTLE, now);
        }

        bool calibrating = cal_run.step != CAL_IDLE;
        cal_result_t r = cal_tick(&in, &cal, now);
        if (r != CAL_NOTHING) {
            result = r == CAL_SAVED ? RING_OK : RING_ERROR;
            result_until = now + RESULT_MS;
        }

        // Games shouldn't see the sticks being swept around.
        const pad_state_t neutral = {0};
        const pad_state_t *out = calibrating ? &neutral : &play;

        // The cable wins. The radio goes quiet so the PC sees only one pad.
        bool usb = xinput_usb_ready();
        if (usb) usb_seen = now;
        bool wired = usb || (was_wired && now - usb_seen < USB_LOST_MS);
        if (wired && !was_wired) link_goodbye();
        if (!wired && was_wired) link_resume();
        was_wired = wired;
        // Pairing needs the radio, so it does nothing on the cable.
        if (pad_hold(&hold_pair, in.sync && !wired, HOLD_PAIR_MS, now)) link_start_pairing(now);

        ring_mode_t mode = RING_PLAYER;
        pad_feedback_t fb;
        if (wired) {
            xinput_usb_send(out);
            unsigned f = usb ? atomic_load(&usb_feedback) : 0;
            fb = (pad_feedback_t){(uint8_t)f, (uint8_t)(f >> 8), (uint8_t)(f >> 16)};
            link_seen = now;
        } else {
            link_status_t link = link_tick(out, battery, now);
            fb = link_feedback();
            if (link == LINK_UP) link_seen = now;
            else mode = link == LINK_PAIRING ? RING_PAIRING : RING_SEARCHING;
        }
        rumble_set(fb.rumble_big, fb.rumble_small, rumble_limit(battery));
        const pad_ring_live_t live = {in.pad.lx, in.pad.ly, in.pad.lt, in.pad.rt};
        ring_live(&live, fb.rumble_big > fb.rumble_small ? fb.rumble_big : fb.rumble_small);

        if (cal_run.step == CAL_SETTLE || cal_run.step == CAL_CENTER) mode = RING_CAL_CENTER;
        else if (cal_run.step == CAL_RANGE) mode = RING_CAL_RANGE;
        else if ((int32_t)(result_until - now) > 0) mode = result;
        ring_set(mode, fb.led_pattern, battery);

        if (active(&in) || calibrating || wired) last_active = now;
        if (now - last_active >= SLEEP_IDLE_MS ||
            (now - link_seen >= SLEEP_NO_LINK_MS && now - last_active >= SLEEP_NO_LINK_MS)) {
            power_off();
        }

        if (now - last_log >= 1000) {
            last_log = now;
            battery = inputs_battery_pct();
            empty_readings = battery == 0 && !inputs_on_usb_power() ? empty_readings + 1 : 0;
            if (empty_readings >= EMPTY_READINGS) power_off();
#if LOG_INPUTS
            ESP_LOGI(TAG, "raw %4u %4u %4u %4u %4u %4u | stick %6d %6d %6d %6d | trig %3u %3u | btn %04x | late %lu",
                     in.raw[0], in.raw[1], in.raw[2], in.raw[3], in.raw[4], in.raw[5], in.pad.lx, in.pad.ly,
                     in.pad.rx, in.pad.ry, in.pad.lt, in.pad.rt, b, (unsigned long)late_ticks);
#endif
        }
    }
}

void app_main(void)
{
    rumble_start();   // first, so the motor pins are never left floating
    ring_start();
    inputs_start();
    link_start();
    xinput_usb_start(on_usb_feedback);
    xTaskCreatePinnedToCore(pad_task, "pad", 6144, NULL, 15, NULL, 1);
}
