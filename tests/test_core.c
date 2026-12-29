#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pad_axis.h"
#include "pad_button.h"
#include "pad_linkmon.h"
#include "pad_proto.h"
#include "pad_ring.h"

#define CHECK(x) do { if (!(x)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); exit(1); } } while (0)

static void test_packets(void)
{
    pad_state_t s = {PAD_BTN_A | PAD_BTN_GUIDE, 10, 255, -32768, 32767, 1, -2}, back;
    pad_pkt_state_t p = pad_make_state(&s, 0xBEEF, PAD_FLAG_PROBE, 80);
    CHECK(pad_pkt_check(&p, sizeof p) == PAD_PKT_STATE);
    pad_read_state(&p, &back);
    CHECK(memcmp(&s, &back, sizeof s) == 0);
    CHECK(p.hdr.seq == 0xBEEF && p.battery_pct == 80);

    CHECK(pad_pkt_check(&p, sizeof p - 1) == 0);
    CHECK(pad_pkt_check(&p, 0) == 0);
    p.hdr.version++;
    CHECK(pad_pkt_check(&p, sizeof p) == 0);
    p.hdr.version--;
    p.hdr.type = 99;
    CHECK(pad_pkt_check(&p, sizeof p) == 0);

    pad_feedback_t f = {1, 2, 6}, f2;
    pad_pkt_feedback_t q = pad_make_feedback(&f, 3, 11);
    CHECK(pad_pkt_check(&q, sizeof q) == PAD_PKT_FEEDBACK && q.channel == 11);
    pad_read_feedback(&q, &f2);
    CHECK(memcmp(&f, &f2, sizeof f) == 0);
}

static void test_xinput(void)
{
    pad_state_t s = {PAD_BTN_Y | PAD_BTN_UP, 1, 2, 0x1234, -2, 0, -32768};
    uint8_t r[20];
    const uint8_t want[20] = {0, 20, 0x01, 0x80, 1, 2, 0x34, 0x12, 0xFE, 0xFF, 0, 0, 0x00, 0x80};
    pad_to_xinput(&s, r);
    CHECK(memcmp(r, want, 20) == 0);

    pad_feedback_t f = {0};
    const uint8_t rumble[8] = {0, 8, 0, 200, 100}, led[3] = {1, 3, 6};
    CHECK(pad_from_xinput_out(rumble, 8, &f) && f.rumble_big == 200 && f.rumble_small == 100);
    CHECK(pad_from_xinput_out(led, 3, &f) && f.led_pattern == 6 && f.rumble_big == 200);
    CHECK(!pad_from_xinput_out(led, 1, &f));
}

static void test_sticks(void)
{
    const pad_axis_cal_t c = {1000, 2000, 3200};   // uneven travel on purpose
    int16_t x, y;
    pad_stick(2000, 2000, &c, &c, false, false, 20, &x, &y);
    CHECK(x == 0 && y == 0);
    pad_stick(2010, 1995, &c, &c, false, false, 20, &x, &y);
    CHECK(x == 0 && y == 0);
    pad_stick(3200, 2000, &c, &c, false, false, 20, &x, &y);
    CHECK(x == 32767 && y == 0);
    pad_stick(1000, 2000, &c, &c, false, false, 20, &x, &y);
    CHECK(x == -32768 && y == 0);
    pad_stick(1000, 2000, &c, &c, true, false, 20, &x, &y);
    CHECK(x == 32767);
    pad_stick(4095, 0, &c, &c, false, false, 20, &x, &y);
    CHECK(x == 32767 && y == -32768);

    // Output must rise smoothly, with no jump at the deadzone or the circle's edge.
    int last = 0;
    for (int raw = 2000; raw <= 3200; raw++) {
        pad_stick((uint16_t)raw, 2000, &c, &c, false, false, 20, &x, &y);
        CHECK(x >= last && x - last < 120);
        last = x;
    }
    last = 0;
    for (int raw = 2000; raw <= 3200; raw++) {
        pad_stick((uint16_t)raw, (uint16_t)raw, &c, &c, false, false, 20, &x, &y);
        CHECK(x >= last && x - last < 120);
        last = x;
    }
}

static void test_triggers(void)
{
    const pad_axis_cal_t rises = {500, 500, 3000}, falls = {500, 3000, 3010};
    CHECK(pad_trigger(500, &rises) == 0 && pad_trigger(520, &rises) == 0);
    CHECK(pad_trigger(3000, &rises) == 255 && pad_trigger(4095, &rises) == 255);
    CHECK(pad_trigger(3000, &falls) == 0 && pad_trigger(500, &falls) == 255);
    int mid = pad_trigger(1750, &rises);
    CHECK(mid > 115 && mid < 140);
}

static void test_calibration(void)
{
    pad_calibrator_t c;
    pad_cal_t out = pad_cal_default;
    const uint32_t left = 1u << PAD_AXIS_LX | 1u << PAD_AXIS_LY, everything = (1u << PAD_AXIS_COUNT) - 1;
    uint16_t raw[PAD_AXIS_COUNT] = {2000, 2100, 2000, 2000, 400, 400};
    pad_cal_begin(&c);
    CHECK(!pad_cal_finish(&c, left, &out));
    for (int i = 0; i < 1000; i++) pad_cal_center(&c, raw);
    CHECK(!pad_cal_finish(&c, left, &out));                        // nothing moved
    CHECK(memcmp(&out, &pad_cal_default, sizeof out) == 0);

    raw[0] = 900;  raw[1] = 1000; pad_cal_range(&c, raw);
    raw[0] = 3100; raw[1] = 3200; pad_cal_range(&c, raw);
    CHECK(!pad_cal_finish(&c, everything, &out));                  // right stick never moved
    CHECK(pad_cal_finish(&c, left, &out));
    CHECK(out.axis[0].min == 900 && out.axis[0].center == 2000 && out.axis[0].max == 3100);
    CHECK(out.axis[PAD_AXIS_RX].min == pad_cal_default.axis[PAD_AXIS_RX].min);
}

static void test_buttons(void)
{
    pad_debounce_t d = {0};
    CHECK(pad_debounce(&d, 1, 100) == 1);     // instant
    CHECK(pad_debounce(&d, 0, 102) == 1);     // bounce ignored
    CHECK(pad_debounce(&d, 1, 103) == 1);
    CHECK(pad_debounce(&d, 0, 105) == 0);
    CHECK(pad_debounce(&d, 2, 106) == 2);     // other buttons unaffected

    pad_hold_t h = {0};
    CHECK(!pad_hold(&h, true, 1000, 50) && !pad_hold(&h, true, 1000, 1049));
    CHECK(pad_hold(&h, true, 1000, 1050) && !pad_hold(&h, true, 1000, 1051));
    CHECK(!pad_hold(&h, false, 1000, 1100) && !pad_hold(&h, true, 1000, 1200));
    CHECK(pad_hold(&h, true, 1000, 2200));
}

static void test_link(void)
{
    pad_linkmon_t m = {0};
    CHECK(pad_linkmon_poll(&m, 5000) == PAD_LINK_DOWN);
    CHECK(pad_linkmon_rx(&m, 65534, 5000) && m.state == PAD_LINK_UP);
    CHECK(!pad_linkmon_rx(&m, 65534, 5001));                       // duplicate
    CHECK(pad_linkmon_rx(&m, 1, 5002) && m.lost == 2);             // wraps past zero
    CHECK(!pad_linkmon_rx(&m, 0, 5003));                           // late
    CHECK(pad_linkmon_poll(&m, 5101) == PAD_LINK_UP);
    CHECK(pad_linkmon_poll(&m, 5102) == PAD_LINK_STALE);
    CHECK(pad_linkmon_rx(&m, 0, 5200) && m.state == PAD_LINK_UP);  // controller restarted
    CHECK(pad_linkmon_poll(&m, 5200 + PAD_DETACH_MS) == PAD_LINK_DOWN);
    CHECK(pad_linkmon_rx(&m, 7, 0xFFFFFFFF) && pad_linkmon_poll(&m, 50) == PAD_LINK_UP);   // clock wraps
    pad_linkmon_bye(&m);
    CHECK(m.state == PAD_LINK_DOWN);
}

static void test_guide(void)
{
    pad_guide_t g = {0};
    uint16_t cmd;
    const uint16_t G = PAD_BTN_GUIDE, U = PAD_BTN_UP, R = PAD_BTN_RIGHT, A = PAD_BTN_A;
    // A tap reaches the PC once let go.
    CHECK(pad_guide(&g, G, 1000, &cmd) == 0 && !cmd);
    CHECK(pad_guide(&g, 0, 1100, &cmd) == G && pad_guide(&g, 0, 1159, &cmd) == G && pad_guide(&g, 0, 1160, &cmd) == 0);
    // So does a long press.
    CHECK(pad_guide(&g, G, 2000, &cmd) == 0 && pad_guide(&g, G, 2600, &cmd) == G && pad_guide(&g, 0, 3000, &cmd) == 0);
    // GUIDE + D-pad is a command, once per press, and the PC sees neither.
    CHECK(pad_guide(&g, G | A, 4000, &cmd) == A && !cmd);
    CHECK(pad_guide(&g, G | A | R, 4100, &cmd) == A && cmd == R);
    CHECK(pad_guide(&g, G | A | R, 4101, &cmd) == A && !cmd && g.used);
    CHECK(pad_guide(&g, G, 4200, &cmd) == 0 && pad_guide(&g, G | R, 4300, &cmd) == 0 && cmd == R);
    CHECK(pad_guide(&g, G, 9000, &cmd) == 0);
    CHECK(pad_guide(&g, G | R, 9001, &cmd) == 0 && pad_guide(&g, R, 9100, &cmd) == 0 && !cmd);   // GUIDE let go first
    CHECK(pad_guide(&g, 0, 9200, &cmd) == 0 && pad_guide(&g, R, 9300, &cmd) == R && !cmd);
    // A direction already held when GUIDE goes down keeps working.
    CHECK(pad_guide(&g, U, 9400, &cmd) == U && pad_guide(&g, U | G, 9500, &cmd) == U && !cmd);
}

static int bright(pad_rgb_t c) { return c.r + c.g + c.b; }

static void test_ring(void)
{
    pad_rgb_t p[12], q[12];
    const pad_ring_live_t rest = {0}, right = {.lx = 32767}, down = {.ly = -32768}, pull = {.lt = 128, .rt = 255};
    for (int h = 0; h < 256; h++) CHECK(bright(pad_ring_hue((uint8_t)h)) == 255);

    pad_ring_draw(PAD_RING_RAINBOW, 0, &rest, p, 12);
    pad_ring_draw(PAD_RING_RAINBOW, 500, &rest, q, 12);              // a quarter turn later
    for (int i = 0; i < 12; i++) CHECK(abs(p[i].r - q[(i + 3) % 12].r) <= 6 && abs(p[i].b - q[(i + 3) % 12].b) <= 6);

    // No effect may draw more current than the rainbow.
    for (int e = 0; e < PAD_RING_COUNT; e++) {
        for (uint32_t ms = 0; ms < 30000; ms += 20) {
            const pad_ring_live_t live = {(int16_t)(ms * 2), -20000, (uint8_t)(ms / 20), (uint8_t)(ms / 60)};
            pad_ring_draw((pad_ring_effect_t)e, ms, &live, p, 12);
            pad_ring_flash((uint8_t)(ms / 100), p, 12);
            for (int i = 0; i < 12; i++) CHECK(bright(p[i]) <= 258);
        }
    }
    pad_ring_draw(PAD_RING_STICK, 0, &right, p, 12);              // right = 3 o'clock, LEDs 2 and 3
    for (int i = 0; i < 12; i++) CHECK((i == 2 || i == 3) == (bright(p[i]) > 200));
    pad_ring_draw(PAD_RING_STICK, 0, &down, p, 12);             // down
    CHECK(bright(p[5]) > 200 && bright(p[6]) > 200 && bright(p[0]) == 0);

    pad_ring_draw(PAD_RING_TRIGGERS, 0, &pull, p, 12);              // right full, left half
    for (int i = 0; i < 9; i++) CHECK(bright(p[i]) >= 250);
    CHECK(bright(p[10]) == 20 && bright(p[11]) == 20 && p[0].r == 255 && p[5].g == 255);
    memcpy(q, p, sizeof q);
    pad_ring_flash(0, q, 12);
    CHECK(memcmp(p, q, sizeof q) == 0);
    pad_ring_flash(255, q, 12);
    CHECK(q[11].r == 85 && q[11].g == 85 && q[11].b == 85);
}

int main(void)
{
    test_packets();
    test_xinput();
    test_sticks();
    test_triggers();
    test_calibration();
    test_buttons();
    test_link();
    test_guide();
    test_ring();
    puts("all tests passed");
}
