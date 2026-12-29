// Everything that depends on how the hardware is wired. See docs/wiring.md for
// the breadboard and hardware/ for the custom board.
#pragma once

#include "pad_axis.h"

// 0 = breadboard, 1 = custom board, revision A
#define BOARD_REV_A 0

// ---- What is fitted. Unconnected ADC inputs float, so list only real ones. ----
#define AXES_LEFT_STICK  (1u << PAD_AXIS_LX | 1u << PAD_AXIS_LY)
#define AXES_RIGHT_STICK (1u << PAD_AXIS_RX | 1u << PAD_AXIS_RY)
#define AXES_TRIGGERS    (1u << PAD_AXIS_LT | 1u << PAD_AXIS_RT)
#if BOARD_REV_A
#define BOARD_AXES        (AXES_LEFT_STICK | AXES_RIGHT_STICK | AXES_TRIGGERS)
#define BOARD_HAS_BATTERY 1
#else
#define BOARD_AXES        AXES_LEFT_STICK     // add "| AXES_RIGHT_STICK | AXES_TRIGGERS"
#define BOARD_HAS_BATTERY 0
#endif

// ---- ADC (MCP3208) ----
#define PIN_ADC_CS   10
#define PIN_ADC_MOSI 11
#define PIN_ADC_SCK  12
#define PIN_ADC_MISO 13
#define ADC_CLOCK_HZ (1000 * 1000)   // the MCP3208's limit at 2.7 V; none is given for 3.3 V
#define ADC_CH_LX 0
#define ADC_CH_LY 1
#define ADC_CH_RX 2
#define ADC_CH_RY 3
#define ADC_CH_LT 4
#define ADC_CH_RT 5
#define ADC_CH_BATTERY 6             // the two AA cells, through a 2:1 divider

// Flip any axis that moves the wrong way.
#define INVERT_LX 0
#define INVERT_LY 0
#define INVERT_RX 0
#define INVERT_RY 0
#define STICK_DEADZONE_PM 20         // thousandths, so 2%

// ---- Buttons: every one connects to ground when pressed ----
#define PIN_GUIDE 14                 // must be GPIO 0-21, because it wakes the chip
#if BOARD_REV_A
// All buttons but GUIDE go through two chained 74HC165 shift registers.
#define PIN_BTN_LATCH 4
#define PIN_BTN_CLK 5
#define PIN_BTN_DATA 6
#define PIN_USB_PRESENT 35           // high while USB-C is powering the board
#else
#define PIN_A 4
#define PIN_B 5
#define PIN_X 6
#define PIN_Y 7
#define PIN_UP 15
#define PIN_DOWN 16
#define PIN_LEFT 17
#define PIN_RIGHT 18
#define PIN_LB 8
#define PIN_RB 9
#define PIN_L3 1
#define PIN_R3 2
#define PIN_START 39
#define PIN_BACK 40
#define PIN_SYNC 21
#endif

// ---- Outputs ----
#define PIN_RUMBLE_BIG 41            // to a MOSFET gate, never straight to a motor
#define PIN_RUMBLE_SMALL 42
#define PIN_LED_POWER 47             // high = LED ring powered
#define PIN_LED_DATA 48
#define LED_COUNT 12
#define LED_BRIGHTNESS 40            // 0-255, for status lights and the middle effect level
// Motors run from whatever powers the board, so cap them near the 3 V they were
// presumably made for. Tune once the real motors have been measured.
#define RUMBLE_MAX_PCT_AA 100
#define RUMBLE_MAX_PCT_USB 60
// Tired cells sag when the motors start, which could reset the controller.
#define RUMBLE_HALF_BELOW_PCT 30     // battery percent, about 2.35 V
#define RUMBLE_OFF_BELOW_PCT 10      // about 2.15 V
#define EMPTY_READINGS 3             // seconds at 0% (2.0 V) before switching off
#if BOARD_REV_A
// Fitted on the board but not used by the firmware yet.
#define PIN_LCD_SCK 7
#define PIN_LCD_MOSI 15
#define PIN_LCD_CS 16
#define PIN_LCD_DC 17
#define PIN_LCD_RST 18
#define PIN_LCD_BACKLIGHT_N 8        // low = on
#define PIN_I2S_MCLK 38
#define PIN_I2S_BCLK 39
#define PIN_I2S_LRCK 40
#define PIN_I2S_DOUT 21              // to the headphones
#define PIN_I2S_DIN 9                // from the microphone
#define PIN_I2C_SDA 1
#define PIN_I2C_SCL 2
#endif

// ---- Timing (ms) ----
#define TX_PERIOD_MS 2               // 500 packets a second
#define SLEEP_IDLE_MS (10 * 60 * 1000)
#define SLEEP_NO_LINK_MS (2 * 60 * 1000)

// Prints readings to the log once a second. Handy while wiring; 0 to silence.
#define LOG_INPUTS 1
