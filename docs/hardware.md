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

## 2. The custom board (draft A)

KiCad files are in [hardware/](../hardware/README.md). **Draft: don't order it yet.** The list of what has to be settled first is there.

| Function | Part | Notes |
|---|---|---|
| Module | ESP32-S3-WROOM-1-N8 | [3.0-3.6 V, 355 mA TX peak](https://documentation.espressif.com/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf). Not an R8 part: those lose IO35-37 |
| Power | 2 × AA, or USB-C | No charger and no lithium cell |
| Source switch | TPS2116 | USB wins when present, and nothing flows back into the cells |
| Cell protection | 1.5 A resettable fuse + DMG2305UX | The transistor blocks a pack fitted backwards |
| 3.3 V supply | TPS63001 buck-boost | Runs from both AA voltage and 5 V. [Needs 1.9 V to start](https://www.ti.com/lit/ds/symlink/tps63001.pdf), so firmware switches off at about 2.0 V |
| LED ring supply | TPS61023, 5 V boost | Off cuts the ring completely |
| ADC | MCP3208 | Section 5 |
| Buttons | 2 × 74HC165 | GUIDE has its own pin, because it wakes the chip |
| Screen | 0.96" 80 × 160 ST7735 LCD, 8-pin ribbon | Pin order varies by seller: compare it with the schematic |
| Headset | SGTL5000 codec + PJ-320D 3.5 mm TRRS | CTIA wiring. No firmware yet |
| Rumble | 2 × AO3400A | Runs from cells or USB; firmware caps power at 60% on USB, and eases off as the cells run down |
| USB-C | GCT USB4800, raised | Footprint drawn from the drawing, not GCT's own file |

The motors run from the unregulated rail, so they don't load the 3.3 V supply.

### Voltage lost in the copper

Calculated from the routed copper with `hardware/scripts/drop.py`:

| Path | Resistance | Loss |
|---|---|---|
| Cells to source switch | 26 mΩ | 31 mV at 1.2 A |
| Source switch to 3.3 V supply | 60 mΩ | 60 mV at 1.0 A |
| Source switch to big motor | 251 mΩ | 75 mV at 0.3 A (assumed current) |
| Source switch to small motor | 108 mΩ | 32 mV at 0.3 A (assumed current) |

This leaves out fuses, transistors, battery contacts and the cells themselves, which will lose more than the copper does.

## 3. The shell

Sizes come from 3D scans: see [measurements.md](measurements.md). The scans don't include the original board, triggers, motors, rubber pads or battery contacts, so check these on a real controller:

| Check | What goes wrong otherwise |
|---|---|
| Trigger sensor: type, pinout, resistance, end voltages | Wrong plug or supply voltage |
| Motor resistance and stall current | Undersized transistor, or the supply dips |
| Rubber pad contact size and position | Buttons miss their pads |
| AA contact position and polarity | Cells don't connect |
| Bumper plunger height | Bumpers dead or always pressed |
| Stick height and shaft shape | Stick rubs the shell, or the cap doesn't fit |

### Two stick patterns

| Stick | Post holes | Source |
|---|---|---|
| Alps RKJXP, original | 13.3 × 15.6 mm apart | [Magommo's adapter](https://github.com/Magommo/Xbox-360-Controller-Thumbstick-Adapter) |
| Alps RKJXV, newer | 10.0 × 12.65 mm apart | Same file |

The board uses the RKJXV pattern. Check that your TMR stick matches it.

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

- **Supply is 3.7-5.3 V.** The 3.3 V rail is out of range, and so are two AA cells.
- **Logic high is 2.7 V minimum**, specified at a 5 V supply, so 3.3 V data is acceptable for this part. Many WS2812B parts need 0.7 × VDD, 3.5 V at 5 V (unverified), hence the Phase 1 buffer.
- **Idle current is up to 0.5 mA per LED**, about 6 mA for the ring even when dark. That drains 1,000 mAh in about a week, so ring power has to switch off.
- **Full white is about 180 mA** at 5 mA per colour. 5050 rings can draw several times more (unverified); cap brightness in Phase 1.
- **Timing:** a zero is high for 220-380 ns, a one for 580-1,000 ns, and reset is low for more than 280 µs.

The custom board feeds the ring from its own 5 V boost converter, so colours hold until the cells are empty.

**The boost converter's enable has a 100 k pull-down.** GPIO 47 floats while the chip sleeps, so without it the ring can stay powered.

Drive the data pin low before switching ring power off, or current can leak in through the data input (unverified). The board has 100 nF for every second LED.
