#include "pad_proto.h"

#include <string.h>

const uint8_t pad_channels[PAD_CHANNEL_COUNT] = {1, 6, 11};

static pad_hdr_t make_hdr(uint8_t type, uint8_t flags, uint16_t seq)
{
    return (pad_hdr_t){PAD_MAGIC, PAD_PROTO_VERSION, type, flags, seq};
}

pad_pkt_state_t pad_make_state(const pad_state_t *s, uint16_t seq, uint8_t flags, uint8_t battery_pct)
{
    return (pad_pkt_state_t){
        .hdr = make_hdr(PAD_PKT_STATE, flags, seq),
        .buttons = s->buttons,
        .lt = s->lt, .rt = s->rt,
        .lx = s->lx, .ly = s->ly, .rx = s->rx, .ry = s->ry,
        .battery_pct = battery_pct,
    };
}

pad_pkt_feedback_t pad_make_feedback(const pad_feedback_t *f, uint16_t seq, uint8_t channel)
{
    return (pad_pkt_feedback_t){
        .hdr = make_hdr(PAD_PKT_FEEDBACK, 0, seq),
        .rumble_big = f->rumble_big,
        .rumble_small = f->rumble_small,
        .led_pattern = f->led_pattern,
        .channel = channel,
    };
}

pad_pkt_pair_t pad_make_pair(pad_pkt_type_t type, uint8_t channel)
{
    return (pad_pkt_pair_t){.hdr = make_hdr(type, 0, 0), .channel = channel};
}

int pad_pkt_check(const void *data, size_t len)
{
    pad_hdr_t h;
    if (len < sizeof h) return 0;
    memcpy(&h, data, sizeof h);
    if (h.magic != PAD_MAGIC || h.version != PAD_PROTO_VERSION) return 0;

    size_t want;
    switch (h.type) {
    case PAD_PKT_STATE:    want = sizeof(pad_pkt_state_t);    break;
    case PAD_PKT_FEEDBACK: want = sizeof(pad_pkt_feedback_t); break;
    case PAD_PKT_PAIR_REQ:
    case PAD_PKT_PAIR_ACK: want = sizeof(pad_pkt_pair_t);     break;
    default: return 0;
    }
    return len == want ? h.type : 0;
}

void pad_read_state(const pad_pkt_state_t *p, pad_state_t *out)
{
    *out = (pad_state_t){
        .buttons = p->buttons, .lt = p->lt, .rt = p->rt,
        .lx = p->lx, .ly = p->ly, .rx = p->rx, .ry = p->ry,
    };
}

void pad_read_feedback(const pad_pkt_feedback_t *p, pad_feedback_t *out)
{
    *out = (pad_feedback_t){p->rumble_big, p->rumble_small, p->led_pattern};
}

static void put16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

void pad_to_xinput(const pad_state_t *s, uint8_t out[XINPUT_REPORT_LEN])
{
    memset(out, 0, XINPUT_REPORT_LEN);
    out[1] = XINPUT_REPORT_LEN;
    put16(&out[2], s->buttons);
    out[4] = s->lt;
    out[5] = s->rt;
    put16(&out[6],  (uint16_t)s->lx);
    put16(&out[8],  (uint16_t)s->ly);
    put16(&out[10], (uint16_t)s->rx);
    put16(&out[12], (uint16_t)s->ry);
}

bool pad_from_xinput_out(const uint8_t *data, size_t len, pad_feedback_t *f)
{
    if (len >= 5 && data[0] == 0x00 && data[1] == 0x08) {   // 00 08 00 big small ...
        f->rumble_big = data[3];
        f->rumble_small = data[4];
        return true;
    }
    if (len >= 3 && data[0] == 0x01 && data[1] == 0x03) {   // 01 03 pattern
        f->led_pattern = data[2];
        return true;
    }
    return false;
}
