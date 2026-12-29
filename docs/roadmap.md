# Roadmap

| # | Milestone | Done when |
|---|---|---|
| 1 | Breadboard, wired | A stick and buttons work in `joy.cpl` over USB |
| 2 | Breadboard, wireless | An hour of play through the dongle; loss and packet rate written down |
| 3 | Rumble, triggers, second stick | Everything a stock pad has works |
| 4 | Measure the donor controller | Every size marked "guess" in the CAD model has a real number |
| 5 | Fit-check board | A printed or bare board drops into the shell and it closes |
| 6 | First real PCB | Milestones 1-3 work on it, running from a battery |
| 7 | Screen | Mode, battery and calibration screens |
| 8 | Extras | Bluetooth mode, button remapping, audio |

## Board layout

| Place | What goes there |
|---|---|
| Top edge, between the bumpers | USB-C and the screen |
| Guide button | 12-LED ring |
| Bottom accessory port | 3.5 mm headset jack |

## Decisions to make before milestone 6

**Pins.** The current plan uses 24 GPIOs. The screen needs about 4 more, an audio codec about 7, and USB power detection 1. That does not fit, so the PCB should read its buttons through two 74HC165 shift registers. That frees about 12 pins. GUIDE must stay on its own pin, because it wakes the chip.

**USB power detection.** Bring USB-C's 5 V to a GPIO through a divider. Without it, firmware can't tell an unplugged cable from a sleeping PC, and has to guess from a timeout.

**Audio.** The jack and codec go on the first PCB, because space and pins are hard to add later. The software comes last. It needs a USB sound device on the dongle alongside XInput, and compressed audio on the radio that never delays an input packet. The ESP32-S3 has no classic Bluetooth, so Bluetooth audio isn't a shortcut.

**Screen.** The current pick is a 0.42 inch, 72 x 40 monochrome OLED, the only panel found that is narrow enough to sit beside USB-C. For color, the 0.96 inch ST7735S LCD (13.5 x 28 mm) would need the top opening to itself.
