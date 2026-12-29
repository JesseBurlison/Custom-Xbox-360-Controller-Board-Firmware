// The RGB ring around the guide button.
#pragma once

#include <stdint.h>

#include "pad_ring.h"

typedef enum {
    RING_SEARCHING,    // green dot going around: looking for the dongle
    RING_PAIRING,      // two blue dots, fast
    RING_PLAYER,       // connected: shows the player number briefly, then the chosen effect
    RING_CAL_CENTER,   // solid white: hands off the sticks
    RING_CAL_RANGE,    // purple dot: move everything to its limits, then press A
    RING_OK,           // solid green
    RING_ERROR,        // solid red
} ring_mode_t;

void ring_start(void);
// Safe from any task. led_pattern is the XInput LED command.
void ring_set(ring_mode_t mode, uint8_t led_pattern, uint8_t battery_pct);
// What to show while connected. level is 0 (dark) to RING_LEVELS - 1.
#define RING_LEVELS 5
void ring_look(pad_ring_effect_t effect, int level);
void ring_stick(int16_t lx, int16_t ly);   // for the effect that follows the stick
void ring_off(void);   // stops drawing and cuts power, before sleep
