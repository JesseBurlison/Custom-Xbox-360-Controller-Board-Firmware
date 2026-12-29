// Light effects for the RGB ring. Pure math: colors out, no hardware.
#pragma once

#include <stdint.h>

typedef struct { uint8_t r, g, b; } pad_rgb_t;

// Saved in flash by number, so add new ones just before PAD_RING_COUNT.
typedef enum {
    PAD_RING_RAINBOW,    // all the colors at once, spinning clockwise
    PAD_RING_COMET,      // one bright head with a fading tail that changes color
    PAD_RING_BREATHE,    // the whole ring fades in and out, a new color each time
    PAD_RING_TWINKLE,    // random LEDs glow in random colors
    PAD_RING_STICK,      // glows toward wherever the left stick points
    PAD_RING_TRIGGERS,   // each side fills from the bottom as its trigger is pulled
    PAD_RING_FIRE,       // flickering red to yellow, hottest at the bottom
    PAD_RING_PLAYER,     // green quarter, like the original (drawn by the caller)
    PAD_RING_COUNT
} pad_ring_effect_t;

// A color wheel, 0-255. The three channels always add up to 255, so every
// color draws the same current.
pad_rgb_t pad_ring_hue(uint8_t hue);

// What the player is doing right now, for the effects that react to it.
typedef struct {
    int16_t lx, ly;     // left stick, right and up positive
    uint8_t lt, rt;     // triggers
} pad_ring_live_t;

// Fills out[count] for time `ms`. LED 0 is just right of 12 o'clock and they
// run clockwise.
void pad_ring_draw(pad_ring_effect_t effect, uint32_t ms, const pad_ring_live_t *live, pad_rgb_t *out, int count);

// Blends the ring toward white, without drawing more current. 0 changes nothing.
void pad_ring_flash(uint8_t amount, pad_rgb_t *out, int count);
