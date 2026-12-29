// Everything that depends on how the hardware is wired. See docs/wiring.md.
#pragma once

#include "pad_axis.h"

// ---- What is fitted. Unconnected ADC inputs float, so list only real ones. ----
#define AXES_LEFT_STICK  (1u << PAD_AXIS_LX | 1u << PAD_AXIS_LY)
#define AXES_RIGHT_STICK (1u << PAD_AXIS_RX | 1u << PAD_AXIS_RY)
#define AXES_TRIGGERS    (1u << PAD_AXIS_LT | 1u << PAD_AXIS_RT)
#define BOARD_AXES        AXES_LEFT_STICK     // add "| AXES_RIGHT_STICK | AXES_TRIGGERS"
#define BOARD_HAS_BATTERY 0                   // 1 once the divider is on ADC channel 6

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
#define ADC_CH_BATTERY 6             // LiPo through a 2:1 divider

// Flip any axis that moves the wrong way.
#define INVERT_LX 0
#define INVERT_LY 0
#define INVERT_RX 0
#define INVERT_RY 0
#define STICK_DEADZONE_PM 20         // thousandths, so 2%

// ---- Buttons: each connects its pin to ground when pressed ----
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
#define PIN_GUIDE 14                 // must be GPIO 0-21, because it wakes the chip
#define PIN_SYNC 21

// ---- Outputs ----
#define PIN_RUMBLE_BIG 41            // to a MOSFET gate, never straight to a motor
#define PIN_RUMBLE_SMALL 42
#define PIN_LED_POWER 47             // high = LED load switch on
#define PIN_LED_DATA 48
#define LED_COUNT 12
#define LED_BRIGHTNESS 40            // 0-255, applied to every color
#define RUMBLE_MAX_PCT 75            // caps motor voltage; tune when the motors are known

// ---- Timing (ms) ----
#define TX_PERIOD_MS 2               // 500 packets a second
#define SLEEP_IDLE_MS (10 * 60 * 1000)
#define SLEEP_NO_LINK_MS (2 * 60 * 1000)

// Prints readings to the log once a second. Handy while wiring; 0 to silence.
#define LOG_INPUTS 1
