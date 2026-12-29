# Controller board, draft A

**Don't order this yet.** It has never been built, and some parts are still placed from guesses. Work through the list below first, and have someone who designs battery-powered boards look over the power section and the antenna.

![Front and back of the board](board-preview.png)

| File | What it is |
|---|---|
| `controller.kicad_pcb`, `.kicad_sch`, `.kicad_pro` | The board, for KiCad 7 or newer |
| `controller-schematic.pdf` | The circuit |
| `board-layers.pdf` | All four copper layers |
| `parts.csv` | Parts list |
| `lib.pretty/` | Footprints drawn for this board |
| `3d/` | Assembly and board as STEP, printed parts as STL and 3MF, outline as DXF |
| `scripts/` | The Python that generated the board, kept for reference |

Four layers, **1.2 mm thick**. The usual 1.6 mm won't fit under the stick rings.

## Checks so far

| Check | Result |
|---|---|
| Unrouted connections | 0 |
| Copper too close together | 0 |
| Schematic against the board | All 483 pins match |
| Battery path loss | 31 mV at 1.2 A, copper only |
| Main chip pins | Compared with data sheets, except the MCP3208 and AP2112K |
| Fit in the shell | Checked in CAD against the 3D scans, not in a real shell |

KiCad still lists a few warnings: overlapping part outlines at SW3/J4, D12/J10 and D1/J1, and the B button and right trigger plug close to the antenna.

## Before ordering

1. **Print `3d/board-fit-check.stl` and `3d/top-panel.stl`** and close the real shell around them.
2. **USB-C (J1):** the legs and pads are placed from a guess. Swap in GCT's own USB4800 footprint, then check the routing around it.
3. **Triggers (J6, J7):** measure the original sensors. The plug order is 3.3 V, signal, ground.
4. **Motors (J8, J9):** measure resistance and stall current.
5. **AA contacts (J2):** check position and which side is positive.
6. **Rubber pads:** check they land on the button contacts.
7. **TMR sticks (J4, J5):** check the pins match the Alps RKJXV pattern.
8. **Screen (J10):** compare the seller's pin order with the schematic.
9. **Headset jack (J11) and inductors (L1, L2):** check the jack's pinout and the inductors' current ratings against their data sheets.
10. **Part outlines:** check that SW3/J4, D12/J10 and D1/J1 don't touch.
11. **Light pipe:** measure the clear ring around the guide button: how far it sticks down inside the shell, its inner and outer diameters, whether it is split into four sections, and whether it is tinted. It must not press on the LEDs (D1 to D12, 0.84 mm tall).

**On hold: `3d/led-diffuser.stl`.** Don't print it yet, and delete it from the PETG plate before you print that. The scans don't show the original light pipe, and the two probably won't both fit. Try the ring with only the original pipe first. `3d/assembly-draft-A.step` also shows an older, shorter stick shape.

## When assembling

- **Leave C40 empty.** The audio chip must not have that capacitor when it runs at 3.3 V.
- Take the cells out and unplug USB before soldering.

## Measure on the first board

- **USB voltage (VUSB) as the cable goes in.** The source switch is only rated to 6 V.
- **Current in sleep.** The sticks, triggers and audio chip stay powered.
- **Radio range,** with hands on the controller.
- **Headphone loudness.** Start low: nothing limits it yet.
