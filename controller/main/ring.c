#include "ring.h"

#include <stdatomic.h>
#include <stdbool.h>

#include "board.h"
#include "driver/gpio.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "pad_proto.h"
#include "ws2812.h"

#define FRAME_MS 20
#define LOW_BATTERY_PCT 10

#define REVEAL_MS 2500            // how long the player number shows before the effect
#define SAVE_POWER_PCT 30         // below this, the ring is held to LED_BRIGHTNESS

static const uint8_t levels[RING_LEVELS] = {0, 15, LED_BRIGHTNESS, 90, 180};

static atomic_uint current;       // mode | pattern << 8 | battery << 16
static atomic_uint look;          // effect | level << 8
static atomic_uint stick;         // lx | ly << 16
static atomic_bool stop, stopped;

// LED 0 is at 12 o'clock and they run clockwise. Player 1 is top left, 2 top
// right, 3 bottom left, 4 bottom right.
static const uint8_t quarter_start[4] = {LED_COUNT * 3 / 4, 0, LED_COUNT / 2, LED_COUNT / 4};

static void dim(int i, int r, int g, int b)
{
    ws2812_set((i % LED_COUNT + LED_COUNT) % LED_COUNT, (uint8_t)(r * LED_BRIGHTNESS / 255),
               (uint8_t)(g * LED_BRIGHTNESS / 255), (uint8_t)(b * LED_BRIGHTNESS / 255));
}

static void all(int r, int g, int b)
{
    for (int i = 0; i < LED_COUNT; i++) dim(i, r, g, b);
}

static void comet(int head, int r, int g, int b)
{
    for (int t = 0; t < 4; t++) dim(head - t, r >> (t * 2), g >> (t * 2), b >> (t * 2));
}

static bool has_player(uint8_t pattern) { return pattern >= 0x02 && pattern <= 0x09; }

static void draw_effect(pad_ring_effect_t effect, int level, uint8_t battery, uint32_t frame)
{
    int k = levels[level];
    if (battery < SAVE_POWER_PCT && k > LED_BRIGHTNESS) k = LED_BRIGHTNESS;
    pad_rgb_t c[LED_COUNT];
    unsigned s = atomic_load(&stick);
    pad_ring_draw(effect, frame * FRAME_MS, (int16_t)s, (int16_t)(s >> 16), c, LED_COUNT);
    for (int i = 0; i < LED_COUNT; i++) {
        ws2812_set(i, (uint8_t)(c[i].r * k / 255), (uint8_t)(c[i].g * k / 255), (uint8_t)(c[i].b * k / 255));
    }
}

static void draw(ring_mode_t mode, uint8_t pattern, uint8_t battery, uint32_t frame)
{
    static uint32_t reveal_from;
    static int revealed = -1;     // the pattern last shown, or -1 when not connected
    unsigned l = atomic_load(&look);
    if (mode == RING_SEARCHING || mode == RING_PAIRING) revealed = -1;
    else if (mode == RING_PLAYER && revealed != pattern) {
        revealed = pattern;
        reveal_from = frame;
    }
    ws2812_fill(0, 0, 0);
    switch (mode) {
    case RING_SEARCHING: comet((int)(frame / 4), 0, 255, 0); break;
    case RING_PAIRING:
        comet((int)(frame / 2), 0, 0, 255);
        comet((int)(frame / 2) + LED_COUNT / 2, 0, 0, 255);
        break;
    case RING_CAL_CENTER: all(255, 255, 255); break;
    case RING_CAL_RANGE:  comet((int)(frame / 3), 200, 0, 255); break;
    case RING_OK:         all(0, 255, 0); break;
    case RING_ERROR:      all(255, 0, 0); break;
    case RING_PLAYER:
        if (battery != PAD_BATTERY_UNKNOWN && battery <= LOW_BATTERY_PCT && frame / 25 % 4 == 0) {
            all(255, 60, 0);                                      // brief amber blink
        } else if ((l & 0xFF) != PAD_RING_PLAYER &&
                   !(has_player(pattern) && frame - reveal_from < REVEAL_MS / FRAME_MS)) {
            draw_effect((pad_ring_effect_t)(l & 0xFF), (int)(l >> 8), battery, frame);
        } else if (has_player(pattern)) {
            int start = quarter_start[(pattern - 2) % 4];
            for (int i = 0; i < LED_COUNT / 4; i++) dim(start + i, 0, 255, 0);
        } else {
            all(0, 60, 0);                                        // connected, no player number
        }
        break;
    }
}

static void ring_task(void *arg)
{
    TickType_t wake = xTaskGetTickCount();
    for (uint32_t frame = 0; !atomic_load(&stop); frame++) {
        unsigned c = atomic_load(&current);
        draw((ring_mode_t)(c & 0xFF), (uint8_t)(c >> 8), (uint8_t)(c >> 16), frame);
        ws2812_show();
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(FRAME_MS));
    }
    ws2812_fill(0, 0, 0);
    ws2812_show();
    vTaskDelay(pdMS_TO_TICKS(2));
    gpio_set_level(PIN_LED_POWER, 0);
    atomic_store(&stopped, true);
    vTaskDelete(NULL);
}

void ring_start(void)
{
    gpio_config_t io = {.pin_bit_mask = 1ull << PIN_LED_POWER, .mode = GPIO_MODE_OUTPUT};
    ESP_ERROR_CHECK(gpio_config(&io));
    gpio_set_level(PIN_LED_POWER, 1);
    ws2812_start(PIN_LED_DATA, LED_COUNT);
    ring_set(RING_SEARCHING, 0, PAD_BATTERY_UNKNOWN);
    xTaskCreatePinnedToCore(ring_task, "ring", 3072, NULL, 3, NULL, 0);
}

void ring_set(ring_mode_t mode, uint8_t led_pattern, uint8_t battery_pct)
{
    atomic_store(&current, (unsigned)mode | (unsigned)led_pattern << 8 | (unsigned)battery_pct << 16);
}

void ring_look(pad_ring_effect_t effect, int level)
{
    atomic_store(&look, (unsigned)effect | (unsigned)level << 8);
}

void ring_stick(int16_t lx, int16_t ly)
{
    atomic_store(&stick, (unsigned)(uint16_t)lx | (unsigned)(uint16_t)ly << 16);
}

void ring_off(void)
{
    atomic_store(&stop, true);
    for (int i = 0; i < 20 && !atomic_load(&stopped); i++) vTaskDelay(pdMS_TO_TICKS(10));
}
