#include "inputs.h"

#include <string.h>

#include "board.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "pad_button.h"

#define SYNC_BIT (1u << 16)   // above the 16 pad buttons
#define STICK_SAMPLES 2       // averaged; 4 also fits in 1 ms, 8 does not

static const struct { uint8_t pin; uint32_t bit; } buttons[] = {
    {PIN_A, PAD_BTN_A},       {PIN_B, PAD_BTN_B},         {PIN_X, PAD_BTN_X},
    {PIN_Y, PAD_BTN_Y},       {PIN_UP, PAD_BTN_UP},       {PIN_DOWN, PAD_BTN_DOWN},
    {PIN_LEFT, PAD_BTN_LEFT}, {PIN_RIGHT, PAD_BTN_RIGHT}, {PIN_LB, PAD_BTN_LB},
    {PIN_RB, PAD_BTN_RB},     {PIN_L3, PAD_BTN_L3},       {PIN_R3, PAD_BTN_R3},
    {PIN_START, PAD_BTN_START}, {PIN_BACK, PAD_BTN_BACK}, {PIN_GUIDE, PAD_BTN_GUIDE},
    {PIN_SYNC, SYNC_BIT},
};
#define BUTTON_COUNT (sizeof buttons / sizeof buttons[0])

static const uint8_t axis_channel[PAD_AXIS_COUNT] = {
    [PAD_AXIS_LX] = ADC_CH_LX, [PAD_AXIS_LY] = ADC_CH_LY, [PAD_AXIS_RX] = ADC_CH_RX,
    [PAD_AXIS_RY] = ADC_CH_RY, [PAD_AXIS_LT] = ADC_CH_LT, [PAD_AXIS_RT] = ADC_CH_RT,
};

static spi_device_handle_t adc;
static pad_debounce_t      debounce;

void inputs_start(void)
{
    uint64_t mask = 0;
    for (size_t i = 0; i < BUTTON_COUNT; i++) mask |= 1ull << buttons[i].pin;
    gpio_config_t io = {.pin_bit_mask = mask, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE};
    ESP_ERROR_CHECK(gpio_config(&io));

    spi_bus_config_t bus = {
        .mosi_io_num = PIN_ADC_MOSI, .miso_io_num = PIN_ADC_MISO, .sclk_io_num = PIN_ADC_SCK,
        .quadwp_io_num = -1, .quadhd_io_num = -1,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_DISABLED));
    spi_device_interface_config_t dev = {
        .clock_speed_hz = ADC_CLOCK_HZ, .mode = 0, .spics_io_num = PIN_ADC_CS, .queue_size = 1,
    };
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &dev, &adc));
}

static uint16_t adc_read(uint8_t ch)
{
    spi_transaction_t t = {
        .flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA,
        .length = 24,
        .tx_data = {(uint8_t)(0x06 | ch >> 2), (uint8_t)(ch << 6), 0},   // start, single-ended, channel
    };
    ESP_ERROR_CHECK(spi_device_polling_transmit(adc, &t));
    return (uint16_t)((t.rx_data[1] & 0x0F) << 8 | t.rx_data[2]);
}

static uint16_t adc_average(uint8_t ch, int n)
{
    uint32_t sum = 0;
    for (int i = 0; i < n; i++) sum += adc_read(ch);
    return (uint16_t)(sum / (uint32_t)n);
}

void inputs_read(const pad_cal_t *cal, uint32_t now_ms, inputs_t *out)
{
    memset(out, 0, sizeof *out);

    uint32_t raw = 0;
    for (size_t i = 0; i < BUTTON_COUNT; i++) {
        if (gpio_get_level(buttons[i].pin) == 0) raw |= buttons[i].bit;
    }
    uint32_t down = pad_debounce(&debounce, raw, now_ms);
    out->pad.buttons = (uint16_t)down;
    out->sync = down & SYNC_BIT;

    for (int i = 0; i < PAD_AXIS_COUNT; i++) {
        if (BOARD_AXES & (1u << i)) out->raw[i] = adc_average(axis_channel[i], i < PAD_AXIS_LT ? STICK_SAMPLES : 1);
    }
    if (BOARD_AXES & AXES_LEFT_STICK) {
        pad_stick(out->raw[PAD_AXIS_LX], out->raw[PAD_AXIS_LY], &cal->axis[PAD_AXIS_LX], &cal->axis[PAD_AXIS_LY],
                  INVERT_LX, INVERT_LY, STICK_DEADZONE_PM, &out->pad.lx, &out->pad.ly);
    }
    if (BOARD_AXES & AXES_RIGHT_STICK) {
        pad_stick(out->raw[PAD_AXIS_RX], out->raw[PAD_AXIS_RY], &cal->axis[PAD_AXIS_RX], &cal->axis[PAD_AXIS_RY],
                  INVERT_RX, INVERT_RY, STICK_DEADZONE_PM, &out->pad.rx, &out->pad.ry);
    }
    if (BOARD_AXES & AXES_TRIGGERS) {
        out->pad.lt = pad_trigger(out->raw[PAD_AXIS_LT], &cal->axis[PAD_AXIS_LT]);
        out->pad.rt = pad_trigger(out->raw[PAD_AXIS_RT], &cal->axis[PAD_AXIS_RT]);
    }
}

uint8_t inputs_battery_pct(void)
{
#if BOARD_HAS_BATTERY
    // Rough LiPo curve. Good enough for a low-battery warning.
    static const struct { int mv, pct; } curve[] = {{4150, 100}, {3900, 75}, {3750, 45}, {3650, 20}, {3500, 5}, {3300, 0}};
    int mv = adc_average(ADC_CH_BATTERY, 4) * 2 * 3300 / 4096;
    if (mv >= curve[0].mv) return 100;
    for (size_t i = 1; i < sizeof curve / sizeof curve[0]; i++) {
        if (mv >= curve[i].mv) {
            return (uint8_t)(curve[i].pct + (mv - curve[i].mv) * (curve[i - 1].pct - curve[i].pct) /
                                                (curve[i - 1].mv - curve[i].mv));
        }
    }
    return 0;
#else
    return PAD_BATTERY_UNKNOWN;
#endif
}
