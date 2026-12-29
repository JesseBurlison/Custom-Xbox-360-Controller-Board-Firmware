#include "pad_button.h"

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
