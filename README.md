# Custom Xbox 360 controller board: firmware

Firmware for a replacement board that goes inside a wireless Xbox 360 controller shell, plus the USB dongle it talks to. For PC only: it does not work with a real Xbox 360.

- **Controller:** ESP32-S3, TMR sticks, 12-LED RGB ring, rumble. Uses USB-C when plugged into a PC and the radio otherwise.
- **Dongle:** a second ESP32-S3 that receives the radio link and shows up in Windows as a wired Xbox 360 controller, so games get normal XInput with no driver to install.

- **Board:** a routed KiCad design in [hardware/](hardware/README.md), sized from 3D scans of the shell. Runs from two AA cells or USB-C.

**Status:** both images compile and the logic tests pass. None of it has run on real hardware yet, and the board is a draft: don't order it yet.

## Try it on a breadboard

You need two ESP32-S3-DevKitC-1 boards, an MCP3208 ADC, one TMR stick, a few buttons and a 12-LED ring. See [docs/hardware.md](docs/hardware.md) for parts and [docs/wiring.md](docs/wiring.md) for connections.

1. Install [ESP-IDF v5.5](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32s3/get-started/index.html) and open its terminal.
2. Plug the controller board in by its **UART** port, then build and flash it:
   ```
   cd controller
   idf.py -p COM5 flash monitor
   ```
   Replace `COM5` with your port. The first build downloads TinyUSB. Once a second, the log prints the raw stick readings and the buttons.
3. Do the same for the other board from `dongle`.
4. Connect the dongle's **USB** port to the PC. No game controller appears yet: the dongle stays hidden until a controller connects.
5. Check that the controller's **USB** port isn't connected to a PC, then hold SYNC for 2 seconds. Pairing only works without a cable to a PC. A new dongle is already listening. The ring turns green when they link.
6. Open `joy.cpl` in Windows, or any gamepad tester, and move the stick.
7. Calibrate: hold BACK + START for 3 seconds.

`controller/main/board.h` holds every pin and option. It starts with only the left stick enabled, because unconnected ADC inputs read as noise. Turn on the right stick and triggers there once they're wired.

## Controls

| Hold | For | Does |
|---|---|---|
| SYNC | 2 s | Pairs with a dongle |
| BACK + START | 3 s | Starts calibration |
| GUIDE | 5 s | Turns the controller off; press GUIDE to wake it |
| GUIDE + D-pad left or right | tap | Changes the light effect |
| GUIDE + D-pad up or down | tap | Changes the ring's brightness; the lowest step is dark |
| BOOT, on the dongle | 1 s | Pairs with a different controller |

**Calibration:** the ring goes white, so let go of the sticks and triggers. When it turns purple, roll the sticks around their edges, pull the triggers fully, then press A. Green means saved. Red means something didn't move far enough, and the old calibration is kept. B cancels.

| Ring | Meaning |
|---|---|
| Green dot circling | Looking for the dongle |
| Two blue dots | Pairing |
| Green quarter | Just connected, showing the player number Windows gave it. The light effect follows |
| Amber blink | Battery low |

**Light effects:** rainbow (the default), comet, breathe, twinkle, stick (glows where the left stick points), triggers (each side fills as you pull), fire and the original green player light. Rumble flashes the ring white in all of them but the player light. Your choice is saved. The math is in `components/pad_core/pad_ring.c`.

A quick GUIDE tap reaches the PC when you let go, because the controller first waits to see whether you want a light command.

The controller sleeps after 10 minutes without input, or 2 minutes if it can't find the dongle.

## Layout

```
controller/             firmware for the controller
dongle/                 firmware for the dongle
components/pad_core/    packets, stick math, link timing (no ESP32 code)
components/pad_radio/   ESP-NOW link
components/xinput_usb/  Xbox 360 USB device
components/ws2812/      RGB LEDs
tests/                  PC tests for pad_core: run tests/run.sh
hardware/               KiCad board, schematic, parts list and 3D files
docs/                   design, wiring, hardware, measurements and roadmap
```

## Good to know

- **Flashing by the native USB port:** once this firmware runs, that port is a game controller, not a serial port. To flash through it, hold BOOT, tap RESET, then release BOOT.
- **USB IDs:** the firmware uses Microsoft's vendor and product ID, because that is what makes Windows load its XInput driver. That's for your own device only. Anything you sell or hand out needs its own IDs.
- **The radio link isn't encrypted.** Someone nearby with the right tools could read or fake button presses.
