#include "pad_linkmon.h"

bool pad_linkmon_rx(pad_linkmon_t *m, uint16_t seq, uint32_t now_ms)
{
    // While the link is up, only newer packets count. After a gap, take any
    // sequence number, because the controller may have restarted.
    if (pad_linkmon_poll(m, now_ms) == PAD_LINK_UP) {
        int16_t ahead = (int16_t)(seq - m->last_seq);
        if (ahead <= 0) return false;
        m->lost += (uint32_t)(ahead - 1);
        uint32_t gap = now_ms - m->last_ms;
        if (gap > m->max_gap_ms) m->max_gap_ms = gap;
    }
    m->state = PAD_LINK_UP;
    m->last_seq = seq;
    m->last_ms = now_ms;
    m->received++;
    return true;
}

pad_link_t pad_linkmon_poll(pad_linkmon_t *m, uint32_t now_ms)
{
    uint32_t quiet = now_ms - m->last_ms;
    if (m->state == PAD_LINK_UP && quiet >= PAD_NEUTRAL_MS) m->state = PAD_LINK_STALE;
    if (m->state == PAD_LINK_STALE && quiet >= PAD_DETACH_MS) m->state = PAD_LINK_DOWN;
    return m->state;
}

void pad_linkmon_bye(pad_linkmon_t *m)
{
    m->state = PAD_LINK_DOWN;
}
