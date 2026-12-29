// Dongle-side view of the radio link: which packets to accept, when to release
// every input, and when to unplug from the PC. Times are in milliseconds.
#pragma once

#include <stdbool.h>
#include <stdint.h>

#define PAD_NEUTRAL_MS 100    // silence before all inputs are released
#define PAD_DETACH_MS  5000   // silence before the pad disappears from the PC

typedef enum { PAD_LINK_DOWN, PAD_LINK_STALE, PAD_LINK_UP } pad_link_t;

typedef struct {
    pad_link_t state;
    uint16_t   last_seq;
    uint32_t   last_ms;
    // running totals, for the log
    uint32_t   received, lost, max_gap_ms;
} pad_linkmon_t;

// Call for each STATE packet from the paired controller. Returns false for a
// duplicate or late packet, which must be ignored.
bool pad_linkmon_rx(pad_linkmon_t *m, uint16_t seq, uint32_t now_ms);

// Call often. Returns the current state.
pad_link_t pad_linkmon_poll(pad_linkmon_t *m, uint32_t now_ms);

// The controller said goodbye.
void pad_linkmon_bye(pad_linkmon_t *m);
