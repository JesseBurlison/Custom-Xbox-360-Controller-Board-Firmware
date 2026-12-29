# Hardware notes

Linked figures come from the linked document. **Unverified** means general knowledge: check it before ordering or layout. No prices were sourced.

## 1. Phase 1 breadboard: shopping list

| Part | Qty | Why |
|---|---|---|
| ESP32-S3-DevKitC-1, N8 or N16, no "R" suffix | 2 | Controller and dongle. Octal-PSRAM (R8/R16V) modules [lose IO35-37](https://documentation.espressif.com/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf). |
| MCP3208-CI/P (DIP) | 1 | Fits a breadboard; see section 5. |
| TMR stick module + breakout | 1-2 | Must accept 3.3 V. Buy a spare. |
| 10 k potentiometer | 2 | Stand-in for the triggers. |
| Tactile buttons | 6+ | Wire to ground, use internal pull-ups. |
| 12-LED WS2812-type ring | 1 | Any size works for firmware. |
| 74AHCT125 (or 74HCT) buffer | 1 | 3.3 V to 5 V LED data (unverified; see section 6). |
| 330 Ω resistor, 470-1000 µF capacitor | 1 each | LED data series resistor and supply bulk (unverified). |
| 100 nF and 10 µF capacitors | several | ADC and stick supply decoupling. |

Power the sticks and the ADC's VDD and VREF from the same 3.3 V node, so supply drift cancels out.

## 2. Phase 2 candidate parts

| Function | Recommended | Deciding spec | Status |
|---|---|---|---|
| Module | ESP32-S3-WROOM-1-N8 (or N16) | [3.0-3.6 V, needs a 0.5 A supply, 355 mA TX peak, 18 × 25.5 × 3.1 mm](https://documentation.espressif.com/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf) | Verified |
| ADC | TI TLA2518 | [8 channels, 12-bit, 1 MSPS, 60 MHz SPI, runs from 2.35 V, averages 2-128 samples on chip](https://www.ti.com/lit/ds/symlink/tla2518.pdf) | Verified |
| Charger + power path | TI BQ24074 | [Up to 1.5 A charge, selectable 100/500 mA input limit, battery supplements the load](https://www.ti.com/lit/ds/symlink/bq24074.pdf) | Verified |
| 3.3 V buck-boost | TI TPS63802 | [1.3-5.5 V in, 2 A at 3.3 V out for inputs of 2.3 V and up, 11 µA quiescent](https://www.ti.com/lit/ds/symlink/tps63802.pdf) | Verified |
| Battery level | 100 k/100 k divider + 100 nF into a spare ADC channel | No extra IC; 21 µA at 4.2 V | Calculated |
| LED load switch | TI TPS22918 | Rated for the rail and well over 0.2 A | Unverified |
| Rumble drivers | 2 × AO3400A, each with a flyback Schottky and gate pull-down | Fully on at 3.3 V gate drive | Unverified |
| USB-C receptacle | GCT USB4105 (USB 2.0) | Must fit the measured opening | Unverified |
| USB ESD | USBLC6-2SC6 | Low capacitance on D+/D- | Unverified |
| CC resistors | 2 × 5.1 k, one per CC pin to ground | Marks the board as a USB-C sink | Unverified |
| Screen | 0.42" 72 × 40 mono OLED, SSD1306B | [12.0 × 11.0 mm outline](https://www.buydisplay.com/white-0-42-inch-oled-display-panel-72x40-iic-i2c-serial-spi-ssd1306), narrow enough to sit beside USB-C | Size from seller; page gives both 2.8 V and 3.3 V supply |
| Headset jack | 3.5 mm TRRS, PJ-320D | [11.8 × 5.8 mm body](https://github.com/KiCad/kicad-footprints/blob/master/Connector_Audio.pretty/Jack_3.5mm_PJ320D_Horizontal.kicad_mod) | From KiCad footprint; height unverified |

Notes:

- **Do not swap in the BQ24075.** It adds a battery-disconnect pin (SYSOFF), but its system output is [5.4-5.6 V on USB power](https://www.ti.com/lit/ds/symlink/bq24074.pdf), which can exceed the TPS63802's 5.5 V input limit. The BQ24074 regulates to about 4.4 V.
- The BQ24074 has no SYSOFF, so "off" means deep sleep or a latch on the buck-boost enable.
- Run the motors from the system rail, not 3.3 V, so they cannot brown out the radio.
- Reserve [IO19/IO20 for USB D-/D+](https://documentation.espressif.com/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf). Keep buttons off the strapping pins (IO0, 3, 45, 46).

## 3. Measure from the donor controller

No donor teardown was consulted, so everything here is open. Photograph both sides beside a ruler first.

| Measure | What goes wrong otherwise |
|---|---|
| Board part number and revision | Pads or trigger wiring may differ; design for the one in hand. |
| Outline, thickness, screw holes, locating posts | Board rocks, or shell will not close. |
| Button contact pads (face, D-pad, Start, Back, Guide) | Rubber domes miss the pads. |
| Bumper and sync switch positions and heights | Dead or permanently pressed buttons. |
| Stick centres, body height, shaft height and profile | Stick rubs the shell, or the cap does not fit. |
| Trigger sensor: pot or Hall, pinout, resistance, end voltages | Wrong connector or supply voltage. |
| Top port opening, depth and height | USB-C plug does not seat, or the screen does not fit. |
| Bottom accessory opening and depth | 3.5 mm jack does not fit. |
| Guide-button light path | Ring hot spots; 12 LEDs may not fit the diameter. |
| Motor resistance and stall current, each motor | Undersized MOSFET or supply dips. |
| Free volume for the cell and module | Antenna sits beside the battery or a motor. |

Measure stall current at 3.0 V and 4.2 V. The motors were presumably chosen for two AA cells (unverified), so firmware should cap PWM duty on a full LiPo. Check fit with a 1:1 paper print, then a bare board, before paying for assembly.

### What is known so far

| Item | Value | Source |
|---|---|---|
| Overall size | 154 × 105 × 61.3 mm | [Microsoft data sheet](https://download.microsoft.com/download/e/e/c/eec79cab-a9ea-432a-9c8b-f31aa3d5d144/TDS_XBOX360WirelessControllerForWindows_0704A.pdf) |
| Post holes, original stick (Alps RKJXP) | 13.3 × 15.6 mm apart | [Magommo's adapter](https://github.com/Magommo/Xbox-360-Controller-Thumbstick-Adapter), made for the old 360 board |
| Post holes, newer stick (Alps RKJXV) | 10.0 × 12.65 mm apart | Same file |
| Everything else on the board | **Guess, ±4% or worse** | Scaled from a picture of an unproven replacement board |

The two stick types are not interchangeable without an adapter. Later 360 boards also use surface-mount sticks. Check which pattern your TMR stick follows before layout.

## 4. TMR sticks

No datasheet for the K-Silver JS13 Pro or a GuliKit module was found. The best electrical data is a [specification for a TMR "13 series" stick, YTMR-YG13-010](https://atta.szlcsc.com/upload/public/pdf/source/20251106/2A7D1C7BDACB10003D5CC77B0130C2FA.pdf), which names no manufacturer. Representative only.

| Property | YTMR-YG13 | JS13 Pro / GuliKit |
|---|---|---|
| Supply | 1.6-5 V, 3.3 V typical | Unverified |
| Current | About 200 µA | GuliKit claims [0.1-0.3 mA per iFixit](https://www.ifixit.com/News/115707/tmi-about-tmr); JS13 Pro unverified |
| Output at 23° tilt | At most 26% and at least 74% of supply | Unverified |
| Centre | 1.57-1.73 V, stated for a 3 V supply but centred as if for 3.3 V | [±5-6% reported](https://docs.google.com/document/d/1LOFGC3sMcv-RdBXnzc6C1j1_MPJdlzi-Axs57pQiMLw/mobilebasic) |
| Output impedance | 5 Ω typical, 15 Ω max | Unverified |

At 3.3 V, such a stick is only guaranteed to swing from about 0.86 V to 2.44 V, roughly 1,970 of 4,096 counts. Firmware must store minimum, centre and maximum per axis.

Total heights, from a [community guide to PS5 controller sticks](https://docs.google.com/document/d/1LOFGC3sMcv-RdBXnzc6C1j1_MPJdlzi-Axs57pQiMLw/mobilebasic): 19.4 mm (K-Silver RJS13-006), 19.8 mm (RJT13-008 Pro+) and 19.1 mm (GuliKit NS51). It calls the JS13 prone to EMI, so keep sticks away from the antenna and motors.

Not confirmed: fit in a 360 shell, footprint, shaft profile and axis direction. Measure a sample, and make axis inversion a firmware setting.

## 5. MCP3208 at 3.3 V

The [datasheet](https://www.microchip.com/content/dam/mchp/documents/APID/ProductDocuments/DataSheets/21298e.pdf) specifies two operating points:

| VDD | Max clock | Max sample rate |
|---|---|---|
| 5 V | 2.0 MHz | 100 ksps |
| 2.7 V | 1.0 MHz | 50 ksps |

It gives no figure for 3.3 V, so **use 1 MHz.** Anything faster is not guaranteed.

A byte-aligned read takes 24 clocks, or 24 µs, plus at least 0.5 µs with chip select high. For six channels every 1 ms:

| Samples per channel | Bus time per 1 ms |
|---|---|
| 1 | 147 µs |
| 2 | 294 µs |
| 4 | 588 µs |
| 8 | 1,176 µs, does not fit |

These are wire times only; SPI driver overhead is extra for every read and must be measured. The firmware takes 2 samples on each stick axis and 1 on each trigger: 10 reads, 245 µs. Four per axis should also fit (18 reads, 441 µs).

Do not run the ADC at 5 V to get 2 MHz; its output would then drive the ESP32-S3 above 3.3 V.

High-impedance sources need buffering. TMR outputs are fine, but trigger pots may not be: fit 100 nF at each trigger input and check for crosstalk.

The TLA2518 removes the limit: six channels at 8× averaging use 48 of its 1,000 ksps. Its protocol differs and averaged results are 16-bit, so keep the ADC behind a small driver interface.

## 6. LED ring

Figures are for the [WS2812C-2020](https://akizukidenshi.com/goodsaffix/ws2812c-2020.pdf); other WS2812 types differ.

- **Supply is 3.7-5.3 V.** The 3.3 V rail is out of range, and a LiPo drops below 3.7 V before it is empty.
- **Logic high is 2.7 V minimum**, specified at a 5 V supply, so 3.3 V data is acceptable for this part. Many WS2812B parts need 0.7 × VDD, 3.5 V at 5 V (unverified), hence the Phase 1 buffer.
- **Idle current is up to 0.5 mA per LED**, about 6 mA for the ring even when dark. That drains 1,000 mAh in about a week, so the load switch is required.
- **Full white is about 180 mA** at 5 mA per colour. 5050 rings can draw several times more (unverified); cap brightness in Phase 1.
- **Timing:** a zero is high for 220-380 ns, a one for 580-1,000 ns, and reset is low for more than 280 µs.

For Phase 2, feed the ring from the BQ24074 system rail through the load switch. It carries about 4.4 V on USB, battery voltage otherwise. Disable the ring as it nears 3.7 V. For full colour down to an empty battery, add a 5 V boost converter.

**Put a 100 k pull-down on the load switch enable.** GPIO 47 floats while the chip sleeps, so without it the ring can stay powered.

Drive the data pin low before switching ring power off, or current can leak in through the data input (unverified). Fit 100 nF per LED.
