# Roadmap

| # | Milestone | Done when |
|---|---|---|
| 1 | Breadboard, wired | A stick and buttons work in `joy.cpl` over USB |
| 2 | Breadboard, wireless | An hour of play through the dongle; loss and packet rate written down |
| 3 | Rumble, triggers, second stick | Everything a stock pad has works |
| 4 | Check a real controller | Triggers, motors, rubber pads and AA contacts measured; the shell itself is [done from scans](measurements.md) |
| 5 | Fit-check board | A printed or bare board drops into the shell and it closes |
| 6 | First real PCB | Milestones 1-3 work on it, running from two AA cells |
| 7 | Screen | Mode, battery and calibration screens |
| 8 | Extras | Bluetooth mode, button remapping, audio |

## Board layout

| Place | What goes there |
|---|---|
| Top edge, between the bumpers | USB-C and the screen |
| Guide button | 12-LED ring |
| Bottom accessory port | 3.5 mm headset jack |

## Decided for the first board

- **Power:** two AA cells in the original pack, or USB-C. The board doesn't charge anything.
- **Buttons:** two 74HC165 shift registers. GUIDE keeps its own pin, because it wakes the chip.
- **USB detection:** the source switch tells the chip when USB power is present.
- **Screen:** 0.96 inch colour LCD, 80 x 160, standing behind a printed top panel beside USB-C. No firmware yet.
- **Audio:** the jack and codec are on the board. The software comes last. It needs a USB sound device on the dongle alongside XInput, and compressed audio on the radio that never delays an input packet. The ESP32-S3 has no classic Bluetooth, so Bluetooth audio isn't a shortcut.
