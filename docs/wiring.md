# Phase 1 wiring

For an ESP32-S3-DevKitC-1. Pins are set in `controller/main/board.h`. The custom board uses different pins: set `BOARD_REV_A` to 1 there.

## ADC and sticks

| MCP3208 pin | Connect to |
|---|---|
| VDD, VREF | 3.3 V, with 100 nF to ground close to the chip |
| AGND, DGND | Ground |
| CLK | GPIO 12 |
| DOUT | GPIO 13 |
| DIN | GPIO 11 |
| CS | GPIO 10 |
| CH0, CH1 | Left stick X, Y |
| CH2, CH3 | Right stick X, Y |
| CH4, CH5 | Left, right trigger |
| CH6 | Battery through a 100k/100k divider (Phase 2) |

Power the sticks from the same 3.3 V as VREF. Check the stick's supply rating first.

## Buttons

Each button connects its pin to ground. No resistors needed.

| Button | GPIO | Button | GPIO |
|---|---|---|---|
| A | 4 | LB | 8 |
| B | 5 | RB | 9 |
| X | 6 | L3 (stick click) | 1 |
| Y | 7 | R3 (stick click) | 2 |
| D-pad up | 15 | START | 39 |
| D-pad down | 16 | BACK | 40 |
| D-pad left | 17 | GUIDE | 14 |
| D-pad right | 18 | SYNC | 21 |

You need SYNC to pair and BACK, START and A to calibrate. The rest can wait.

## Outputs

| Function | GPIO | Notes |
|---|---|---|
| LED data | 48 | Through a 5 V buffer if the ring runs from 5 V |
| LED power switch | 47 | High = on. Leave unconnected on a breadboard |
| Big rumble motor | 41 | To a MOSFET gate, with a flyback diode and a gate pull-down |
| Small rumble motor | 42 | Same |

**Never connect a motor straight to a pin.** Leave the motors off until the rest works.

GPIO 48 also drives the RGB LED on some DevKitC-1 boards. It will mirror the ring's first LED, which is harmless.

## Dongle

Nothing to wire. It uses the BOOT button and the onboard LED: orange is waiting, blinking blue is pairing, green is connected. If the LED stays dark, change `PIN_LED` in `dongle/main/main.c` to 38.
