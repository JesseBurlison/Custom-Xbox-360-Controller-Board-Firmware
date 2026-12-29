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

static atomic_uint current;       // mode | pattern << 8 | battery << 16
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

static void draw(ring_mode_t mode, uint8_t pattern, uint8_t battery, uint32_t frame)
{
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
        } else if (pattern >= 0x02 && pattern <= 0x09) {          // player 1-4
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

void ring_off(void)
{
    atomic_store(&stop, true);
    for (int i = 0; i < 20 && !atomic_load(&stopped); i++) vTaskDelay(pdMS_TO_TICKS(10));
}
