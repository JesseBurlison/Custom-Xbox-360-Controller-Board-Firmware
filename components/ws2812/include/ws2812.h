// Minimal driver for one chain of WS2812-style RGB LEDs.
#pragma once

#include <stdint.h>

#define WS2812_MAX_LEDS 16

void ws2812_start(int gpio, int count);
void ws2812_set(int index, uint8_t r, uint8_t g, uint8_t b);
void ws2812_fill(uint8_t r, uint8_t g, uint8_t b);
// Waits for the last frame, then sends this one. Leave 1 ms or more between
// frames; the gap is what makes the LEDs show the new colors.
void ws2812_show(void);
