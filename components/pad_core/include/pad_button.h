// Debounce and long-press helpers. Times are in milliseconds.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#define PAD_DEBOUNCE_MS 5

// Reports an edge the moment it is seen, then ignores that button for
// PAD_DEBOUNCE_MS. This adds no delay, unlike waiting for a stable level.
typedef struct {
    uint32_t state;
    uint32_t changed_at[32];
} pad_debounce_t;

uint32_t pad_debounce(pad_debounce_t *d, uint32_t raw, uint32_t now_ms);

// True once per press, when `down` has lasted hold_ms.
typedef struct {
    bool     down, fired;
    uint32_t since;
} pad_hold_t;

bool pad_hold(pad_hold_t *h, bool down, uint32_t hold_ms, uint32_t now_ms);
