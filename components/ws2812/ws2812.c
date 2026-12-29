#include "ws2812.h"

#include "driver/rmt_encoder.h"
#include "driver/rmt_tx.h"
#include "esp_check.h"

#define TICKS_PER_US 10

static rmt_channel_handle_t channel;
static rmt_encoder_handle_t encoder;
static uint8_t              pixels[WS2812_MAX_LEDS * 3], tx[WS2812_MAX_LEDS * 3];
static int                  led_count;

void ws2812_start(int gpio, int count)
{
    led_count = count < WS2812_MAX_LEDS ? count : WS2812_MAX_LEDS;
    rmt_tx_channel_config_t ch = {
        .gpio_num = gpio,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = TICKS_PER_US * 1000 * 1000,
        .mem_block_symbols = SOC_RMT_MEM_WORDS_PER_CHANNEL,
        .trans_queue_depth = 1,
    };
    ESP_ERROR_CHECK(rmt_new_tx_channel(&ch, &channel));
    rmt_bytes_encoder_config_t enc = {
        .bit0 = {.level0 = 1, .duration0 = 3, .level1 = 0, .duration1 = 9},   // 0.3 / 0.9 us
        .bit1 = {.level0 = 1, .duration0 = 9, .level1 = 0, .duration1 = 3},   // 0.9 / 0.3 us
        .flags.msb_first = 1,
    };
    ESP_ERROR_CHECK(rmt_new_bytes_encoder(&enc, &encoder));
    ESP_ERROR_CHECK(rmt_enable(channel));
}

void ws2812_set(int i, uint8_t r, uint8_t g, uint8_t b)
{
    if (i < 0 || i >= led_count) return;
    pixels[i * 3 + 0] = g;
    pixels[i * 3 + 1] = r;
    pixels[i * 3 + 2] = b;
}

void ws2812_fill(uint8_t r, uint8_t g, uint8_t b)
{
    for (int i = 0; i < led_count; i++) ws2812_set(i, r, g, b);
}

void ws2812_show(void)
{
    if (rmt_tx_wait_all_done(channel, 20) != ESP_OK) return;
    for (int i = 0; i < led_count * 3; i++) tx[i] = pixels[i];
    rmt_transmit_config_t cfg = {.loop_count = 0};
    ESP_ERROR_CHECK_WITHOUT_ABORT(rmt_transmit(channel, encoder, tx, (size_t)led_count * 3, &cfg));
}
