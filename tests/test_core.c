#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pad_axis.h"
#include "pad_button.h"
#include "pad_linkmon.h"
#include "pad_proto.h"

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

int main(void)
{
    test_packets();
    test_xinput();
    test_sticks();
    test_triggers();
    test_calibration();
    test_buttons();
    test_link();
    puts("all tests passed");
}
