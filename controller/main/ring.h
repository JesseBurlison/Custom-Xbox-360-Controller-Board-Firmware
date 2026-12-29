// The RGB ring around the guide button.
#pragma once

#include <stdint.h>

typedef enum {
    RING_SEARCHING,    // green dot going around: looking for the dongle
    RING_PAIRING,      // two blue dots, fast
    RING_PLAYER,       // green quarter picked by the PC, like the original
    RING_CAL_CENTER,   // solid white: hands off the sticks
    RING_CAL_RANGE,    // purple dot: move everything to its limits, then press A
    RING_OK,           // solid green
    RING_ERROR,        // solid red
} ring_mode_t;

void ring_start(void);
// Safe from any task. led_pattern is the XInput LED command.
void ring_set(ring_mode_t mode, uint8_t led_pattern, uint8_t battery_pct);
void ring_off(void);   // stops drawing and cuts power, before sleep
