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

// GUIDE held + a D-pad press is a command for the controller itself. The PC
// never sees that D-pad press. GUIDE alone still works: a tap reaches the PC
// when it is let go, and a longer press after PAD_GUIDE_WAIT_MS.
#define PAD_GUIDE_WAIT_MS 600
#define PAD_GUIDE_TAP_MS  60

typedef struct {
    bool     down, used, sent, tap;
    uint16_t dpad, hidden;
    uint32_t since, tap_at;
} pad_guide_t;

// Returns the buttons to send. *command gets the D-pad button just pressed
// with GUIDE, or 0. g->used stays true until the next GUIDE press.
uint16_t pad_guide(pad_guide_t *g, uint16_t buttons, uint32_t now_ms, uint16_t *command);
