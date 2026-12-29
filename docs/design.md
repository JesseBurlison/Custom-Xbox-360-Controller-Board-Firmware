# How it works

## Data path

```
sticks, buttons -> controller (1 kHz) -> ESP-NOW, 500 packets/s -> dongle -> USB, 1 kHz -> Windows XInput
rumble, player LEDs <- controller <- ESP-NOW, 50/s and on change <- dongle <- Windows
```

With a PC on the USB-C cable, the controller skips the radio and is the USB device itself. It first tells the dongle goodbye, so Windows should not see two pads. It returns to the radio one second after USB goes quiet.

## Radio

- **Whole state every time.** Each 19-byte packet carries every button and axis, so a lost one is replaced 2 ms later. The firmware never queues old packets: if the last one is still in the air, it waits and sends newer data.
- **12 Mbps instead of 1.** At ESP-NOW's default rate a packet takes most of a millisecond on air.
- **Three channels only: 1, 6 and 11.** The dongle scans at startup and picks the quietest. The controller tries each in turn for 15 ms, sending a "probe" the dongle answers at once.
- **Pairing.** The controller broadcasts a request. A dongle in pairing mode replies, and each side saves the pairing only after hearing a normal packet from the other. A half-finished pairing therefore leaves the old one in place.

| Silence for | What happens |
|---|---|
| 100 ms | Dongle releases every input |
| 500 ms | Controller stops rumble and starts searching |
| 5 s | Dongle disappears from Windows |

**Waking the PC with GUIDE is untested and may not work.** It needs the controller to still be connected when the PC goes to sleep, and Windows to allow it.

## USB

`xinput_usb` is a small TinyUSB class driver. Its descriptors follow a real wired pad, with two changes: it asks to be polled every 1 ms instead of 4, and the two endpoints use different numbers, because the S3 is reported to corrupt input when they share one. Windows also requests a capabilities report. The device refuses it, and Windows then assumes a standard pad with every control.

## Tasks

| Task | Core | Priority | Job |
|---|---|---|---|
| `pad` (controller) | 1 | 15 | Runs every 1 ms: read, calibrate, send |
| `dongle` | 1 | 15 | Wakes on each packet, forwards it to USB |
| TinyUSB | 1 | 12 | USB events |
| `ring` | 0 | 3 | LED animation, 50 frames a second |
| Wi-Fi | 0 | ESP-IDF | Radio |

## Measure these first

They are design targets, not results:

1. Packets per second and losses. The dongle logs both every 5 seconds.
2. `late` in the controller's log. It counts missed 1 ms ticks and should stay near zero.
3. Battery current with the ring on, and in sleep.
4. Button-to-PC delay.
