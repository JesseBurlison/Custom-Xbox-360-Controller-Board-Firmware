#include "pad_ring.h"

#include <math.h>
#include <stdbool.h>
#include <string.h>

#define PI 3.14159265f

#define RAINBOW_TURN_MS 2000
#define COMET_TURN_MS 1200
#define BREATH_MS 4000
#define TWINKLE_MS 1600
#define STICK_DEAD 0.15f
#define FLICKER_MS 90

pad_rgb_t pad_ring_hue(uint8_t hue)
{
    int part = hue / 85, up = (hue - part * 85) * 3;
    if (part == 0) return (pad_rgb_t){(uint8_t)(255 - up), (uint8_t)up, 0};
    if (part == 1) return (pad_rgb_t){0, (uint8_t)(255 - up), (uint8_t)up};
    if (part == 2) return (pad_rgb_t){(uint8_t)up, 0, (uint8_t)(255 - up)};
    return (pad_rgb_t){255, 0, 0};
}

static pad_rgb_t scale(pad_rgb_t c, float k)
{
    return (pad_rgb_t){(uint8_t)(c.r * k + 0.5f), (uint8_t)(c.g * k + 0.5f), (uint8_t)(c.b * k + 0.5f)};
}

// 0 to 1 and back over one period. Squared, because eyes notice dim changes most.
static float pulse(uint32_t ms, uint32_t period)
{
    float x = (float)(ms % period) / period;
    x = x < 0.5f ? 2 * x : 2 - 2 * x;
    return x * x;
}

static uint32_t scramble(uint32_t x)
{
    x = (x ^ (x >> 16)) * 0x45d9f3bu;
    x = (x ^ (x >> 16)) * 0x45d9f3bu;
    return x ^ (x >> 16);
}

static uint8_t rainbow_at(uint32_t ms, uint32_t turn_ms, int i, int count)
{
    return (uint8_t)(i * 256 / count - (int)(ms % turn_ms * 256 / turn_ms));
}

// Smooth random from 0 to 1, different for each LED.
static float flicker(uint32_t ms, int i)
{
    uint32_t t = ms + (uint32_t)i * 37, step = t / FLICKER_MS;
    float a = (scramble(step * 64 + (uint32_t)i) & 255) / 255.0f, b = (scramble((step + 1) * 64 + (uint32_t)i) & 255) / 255.0f;
    return a + (b - a) * (float)(t % FLICKER_MS) / FLICKER_MS;
}

void pad_ring_flash(uint8_t amount, pad_rgb_t *out, int count)
{
    for (int i = 0; i < count; i++) {
        out[i].r = (uint8_t)((out[i].r * (255 - amount) + 85 * amount) / 255);
        out[i].g = (uint8_t)((out[i].g * (255 - amount) + 85 * amount) / 255);
        out[i].b = (uint8_t)((out[i].b * (255 - amount) + 85 * amount) / 255);
    }
}

void pad_ring_draw(pad_ring_effect_t effect, uint32_t ms, const pad_ring_live_t *live, pad_rgb_t *out, int count)
{
    memset(out, 0, sizeof *out * (unsigned)count);
    switch (effect) {
    case PAD_RING_RAINBOW:
        for (int i = 0; i < count; i++) out[i] = pad_ring_hue(rainbow_at(ms, RAINBOW_TURN_MS, i, count));
        break;
    case PAD_RING_COMET: {
        float head = (float)(ms % COMET_TURN_MS) * count / COMET_TURN_MS;
        for (int i = 0; i < count; i++) {
            float behind = head - i;
            if (behind < 0) behind += count;
            // The LED just ahead fades in, so the head glides instead of jumping.
            float k = behind > count - 1 ? behind - (count - 1) : 1 - behind / (count - 1);
            out[i] = scale(pad_ring_hue((uint8_t)(ms / 24 - (uint32_t)(behind * 6))), k * k * k);
        }
        break;
    }
    case PAD_RING_BREATHE: {
        pad_rgb_t c = scale(pad_ring_hue((uint8_t)(ms / BREATH_MS * 43)), pulse(ms, BREATH_MS));
        for (int i = 0; i < count; i++) out[i] = c;
        break;
    }
    case PAD_RING_TWINKLE:
        for (int i = 0; i < count; i++) {
            uint32_t t = ms + scramble((uint32_t)i + 1) % TWINKLE_MS;   // each LED on its own beat
            uint32_t dice = scramble(t / TWINKLE_MS * 64 + (uint32_t)i);
            if (dice % 3) out[i] = scale(pad_ring_hue((uint8_t)(dice >> 8)), pulse(t, TWINKLE_MS));
        }
        break;
    case PAD_RING_STICK: {
        float x = live->lx / 32767.0f, y = live->ly / 32767.0f, push = sqrtf(x * x + y * y);
        if (push > 1) push = 1;
        float on = push < STICK_DEAD ? 0 : (push - STICK_DEAD) / (1 - STICK_DEAD);
        float aim = atan2f(x, y);                                       // clockwise from up
        pad_rgb_t glow = pad_ring_hue((uint8_t)(int)(aim / (2 * PI) * 256 + 256));
        for (int i = 0; i < count; i++) {
            float near = cosf((i + 0.5f) * 2 * PI / count - aim);
            float k = near > 0 ? on * near * near * near : 0;
            pad_rgb_t a = scale(pad_ring_hue(rainbow_at(ms, 6000, i, count)), 0.15f * (1 - on)), b = scale(glow, k);
            // The two weights never add up to more than 1, so this can't overflow.
            out[i] = (pad_rgb_t){(uint8_t)(a.r + b.r), (uint8_t)(a.g + b.g), (uint8_t)(a.b + b.b)};
        }
        break;
    }
    case PAD_RING_TRIGGERS:
        for (int i = 0; i < count; i++) {
            bool right = i < count / 2;
            int height = right ? count / 2 - 1 - i : i - count / 2;         // 0 at the bottom
            float fill = (right ? live->rt : live->lt) / 255.0f * (count / 2) - height;
            fill = fill < 0 ? 0 : fill > 1 ? 1 : fill;
            pad_rgb_t c = scale(pad_ring_hue((uint8_t)(85 - 85 * height / (count / 2 - 1))), fill);   // green to red
            c.b = (uint8_t)(c.b + 20 * (1 - fill));                         // faint blue where empty
            out[i] = c;
        }
        break;
    case PAD_RING_FIRE:
        for (int i = 0; i < count; i++) {
            float low = 0.5f - 0.5f * cosf((i + 0.5f) * 2 * PI / count);    // 0 at the top, 1 at the bottom
            float heat = 0.35f * low + 0.65f * flicker(ms, i);
            out[i] = scale(pad_ring_hue((uint8_t)(32 * heat)), 0.15f + 0.85f * heat * heat);
        }
        break;
    default:
        break;
    }
}
