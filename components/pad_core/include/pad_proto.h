// Over-the-air packets shared by the controller and the dongle.
// Plain C with no ESP-IDF dependencies, so tests/ can build it on a PC.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PAD_MAGIC         0xB3
#define PAD_PROTO_VERSION 1    // bump whenever a packet layout changes

// Button bits use the XInput layout, so they go to USB without remapping.
enum {
    PAD_BTN_UP    = 0x0001,
    PAD_BTN_DOWN  = 0x0002,
    PAD_BTN_LEFT  = 0x0004,
    PAD_BTN_RIGHT = 0x0008,
    PAD_BTN_START = 0x0010,
    PAD_BTN_BACK  = 0x0020,
    PAD_BTN_L3    = 0x0040,
    PAD_BTN_R3    = 0x0080,
    PAD_BTN_LB    = 0x0100,
    PAD_BTN_RB    = 0x0200,
    PAD_BTN_GUIDE = 0x0400,
    PAD_BTN_A     = 0x1000,
    PAD_BTN_B     = 0x2000,
    PAD_BTN_X     = 0x4000,
    PAD_BTN_Y     = 0x8000,
};

typedef struct {
    uint16_t buttons;
    uint8_t  lt, rt;           // 0..255
    int16_t  lx, ly, rx, ry;   // -32768..32767, up and right are positive
} pad_state_t;

typedef struct {
    uint8_t rumble_big;        // left motor, low frequency
    uint8_t rumble_small;      // right motor, high frequency
    uint8_t led_pattern;       // XInput LED command, 0x00..0x0D
} pad_feedback_t;

typedef enum {
    PAD_PKT_STATE    = 1,      // controller -> dongle
    PAD_PKT_FEEDBACK = 2,      // dongle -> controller
    PAD_PKT_PAIR_REQ = 3,      // controller -> broadcast
    PAD_PKT_PAIR_ACK = 4,      // dongle -> controller
} pad_pkt_type_t;

enum {
    PAD_FLAG_PROBE = 0x01,     // controller is searching: answer right away
    PAD_FLAG_BYE   = 0x02,     // controller is going to sleep or to USB
};

typedef struct __attribute__((packed)) {
    uint8_t  magic;
    uint8_t  version;
    uint8_t  type;
    uint8_t  flags;
    uint16_t seq;
} pad_hdr_t;

typedef struct __attribute__((packed)) {
    pad_hdr_t hdr;
    uint16_t  buttons;
    uint8_t   lt, rt;
    int16_t   lx, ly, rx, ry;
    uint8_t   battery_pct;     // 0..100, or PAD_BATTERY_UNKNOWN
} pad_pkt_state_t;

typedef struct __attribute__((packed)) {
    pad_hdr_t hdr;
    uint8_t   rumble_big, rumble_small, led_pattern;
    uint8_t   channel;         // the channel the dongle is really on
} pad_pkt_feedback_t;

typedef struct __attribute__((packed)) {
    pad_hdr_t hdr;
    uint8_t   channel;
} pad_pkt_pair_t;

_Static_assert(sizeof(pad_hdr_t) == 6, "layout");
_Static_assert(sizeof(pad_pkt_state_t) == 19, "layout");
_Static_assert(sizeof(pad_pkt_feedback_t) == 10, "layout");
_Static_assert(sizeof(pad_pkt_pair_t) == 7, "layout");

#define PAD_PKT_MAX         sizeof(pad_pkt_state_t)
#define PAD_BATTERY_UNKNOWN 0xFF

// The only Wi-Fi channels used. They don't overlap, and three keeps search fast.
#define PAD_CHANNEL_COUNT 3
extern const uint8_t pad_channels[PAD_CHANNEL_COUNT];

pad_pkt_state_t    pad_make_state(const pad_state_t *s, uint16_t seq, uint8_t flags, uint8_t battery_pct);
pad_pkt_feedback_t pad_make_feedback(const pad_feedback_t *f, uint16_t seq, uint8_t channel);
pad_pkt_pair_t     pad_make_pair(pad_pkt_type_t type, uint8_t channel);

// Returns the packet type, or 0 if the bytes aren't a valid packet of ours.
int pad_pkt_check(const void *data, size_t len);

void pad_read_state(const pad_pkt_state_t *p, pad_state_t *out);
void pad_read_feedback(const pad_pkt_feedback_t *p, pad_feedback_t *out);

// The 20-byte report an Xbox 360 pad sends over USB.
#define XINPUT_REPORT_LEN 20
void pad_to_xinput(const pad_state_t *s, uint8_t out[XINPUT_REPORT_LEN]);

// Applies a rumble or LED report from the PC. Returns true if it was one.
bool pad_from_xinput_out(const uint8_t *data, size_t len, pad_feedback_t *f);
