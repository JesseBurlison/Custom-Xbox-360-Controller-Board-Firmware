#include "rumble.h"

#include "board.h"
#include "driver/ledc.h"
#include "esp_check.h"

void rumble_start(void)
{
    ledc_timer_config_t t = {
        .speed_mode = LEDC_LOW_SPEED_MODE, .duty_resolution = LEDC_TIMER_10_BIT,
        .timer_num = LEDC_TIMER_0, .freq_hz = 20000, .clk_cfg = LEDC_AUTO_CLK,   // above hearing
    };
    ESP_ERROR_CHECK(ledc_timer_config(&t));
    const int pins[] = {PIN_RUMBLE_BIG, PIN_RUMBLE_SMALL};
    for (int i = 0; i < 2; i++) {
        ledc_channel_config_t c = {
            .gpio_num = pins[i], .speed_mode = LEDC_LOW_SPEED_MODE, .channel = (ledc_channel_t)i,
            .timer_sel = LEDC_TIMER_0, .duty = 0,
        };
        ESP_ERROR_CHECK(ledc_channel_config(&c));
    }
}

void rumble_set(uint8_t big, uint8_t small, int max_pct)
{
    static uint32_t last[2];
    const uint32_t now[] = {big * 1023u * (uint32_t)max_pct / (255u * 100u), small * 1023u * (uint32_t)max_pct / (255u * 100u)};
    for (int i = 0; i < 2; i++) {
        if (now[i] == last[i]) continue;
        last[i] = now[i];
        ledc_set_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)i, now[i]);
        ledc_update_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)i);
    }
}
