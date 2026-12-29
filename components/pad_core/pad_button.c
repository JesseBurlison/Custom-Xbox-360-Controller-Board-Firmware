#include "pad_button.h"

#include "pad_proto.h"

uint32_t pad_debounce(pad_debounce_t *d, uint32_t raw, uint32_t now_ms)
{
    uint32_t diff = raw ^ d->state;
    for (int i = 0; diff; i++, diff >>= 1) {
        if ((diff & 1) && now_ms - d->changed_at[i] >= PAD_DEBOUNCE_MS) {
            d->state ^= 1u << i;
            d->changed_at[i] = now_ms;
        }
    }
    return d->state;
}

bool pad_hold(pad_hold_t *h, bool down, uint32_t hold_ms, uint32_t now_ms)
{
    if (!down) {
        h->down = h->fired = false;
        return false;
    }
    if (!h->down) {
        h->down = true;
        h->since = now_ms;
    }
    if (h->fired || now_ms - h->since < hold_ms) return false;
    h->fired = true;
    return true;
}

uint16_t pad_guide(pad_guide_t *g, uint16_t buttons, uint32_t now_ms, uint16_t *command)
{
    const uint16_t all = PAD_BTN_UP | PAD_BTN_DOWN | PAD_BTN_LEFT | PAD_BTN_RIGHT;
    const bool guide = buttons & PAD_BTN_GUIDE;
    const uint16_t dpad = buttons & all, pressed = dpad & (uint16_t)~g->dpad;
    *command = 0;
    g->dpad = dpad;
    g->hidden &= dpad;   // stays hidden until released, even if GUIDE is let go first

    if (guide && !g->down) {
        g->down = true;
        g->used = g->sent = g->tap = false;
        g->since = now_ms;
    } else if (guide && pressed) {
        g->used = true;
        g->hidden |= pressed;
        *command = pressed & (uint16_t)-pressed;   // one at a time
    } else if (!guide && g->down) {
        g->down = false;
        g->tap = !g->used && !g->sent;
        g->tap_at = now_ms;
    }
    if (g->down && !g->used && now_ms - g->since >= PAD_GUIDE_WAIT_MS) g->sent = true;
    if (g->tap && now_ms - g->tap_at >= PAD_GUIDE_TAP_MS) g->tap = false;

    uint16_t out = buttons & (uint16_t)~(PAD_BTN_GUIDE | g->hidden);
    if ((g->down && g->sent) || g->tap) out |= PAD_BTN_GUIDE;
    return out;
}
