# Xbox 360 wireless controller shell: measured from 3D scans (2026-12-29)

Source: Wesk's scans on BitBuilt (separate shell pieces, one shared frame), attached by the user.

Scale check: front shell scans 153.2 x 104.6 mm; Microsoft data sheet says 154 x 105 (within 0.5 %).
Scan was tilted 6.0 deg against the screw posts; corrected here.

BOARD FRAME: mm, viewed from the FRONT (player side). Origin = centre screw post. +x right, +y toward bumpers, +z toward the player; z=0 is the centre post tip.
(Existing CAD assembly axes are turned: x_cad = -x, y_cad = -y, z_cad = z - 1.6.)

Confidence: x,y features repeat left/right within about 0.1 mm. Heights (z) carry about +-0.3 mm because the front and back scans were aligned by hand.

## Screw posts on the front shell (outer dia 4.35, pilot hole about 2.1)
top (-21.54, 41.12) (21.58, 41.12) | centre (0,0) | mid (-58.42, 8.61) (58.48, 8.60) | grips (-65.64,-35.42) (65.63,-35.38)
Back shell bosses line up within 0.17 mm: top and centre bosses are 8.0 dia at board height (top z 1.93, centre z 1.64).
Ribs run off the posts: centre post has ribs +-4.5 in x (toward +x it joins the right stick ring) and +-5 in y. Mid posts have ribs +-4 in x and y.
EXTRA front-shell post at (-29,-14), about 4 dia, reaches below the board: the board outline needs a notch or hole there.

## Openings in the front shell (centre, dia)
left stick (-41.94, 29.96) 19.75 | right stick (20.01, 4.92) 19.2 | d-pad (-21.95, 4.91) 16.75
Y (42.08, 41.27) | A (42.11, 18.76) | X (30.84, 29.99) | B (53.30, 30.02), all 10.25
guide (0.04, 29.02) 17.2, inner wall to 9.75 radius | back (-15.26, 29.01), start (15.29, 29.06), 7.5 x 6.4 ovals

## Board height
Back supports, 7 of them, all at z 1.54-1.66 => board BACK face at z = 1.6.
 positions: (0,0) boss, (20,5) boss 6.5 dia, d-pad T-ribs (-27.3,17.3) (-7.3,17.3) (-33,5) (-11,5) (-22,-6). Keep solder and parts off these spots on the back face.
Front rings: stick rings (radius 15.2-16) come down to z 2.7-3.4, average 3.0. A/B/X/Y rings (radius 5.75-6.25), back/start rings (4.0-4.75) and the d-pad ring (16.2-17.2) stop at z 4.0-4.3. Guide ring at 8.3.
=> gap for the bare board at the stick rings is about 1.1-1.8 mm. The board is drawn 1.2 mm thick; 1.6 mm would not fit under the stick rings. The original board's own thickness is not in the scans.

## Room around the board
Behind (from z 1.6 to the back shell): centre strip x -17..18 only 4.2 mm; shoulders and sides 12 mm; grips 20+ mm.
In front: small away from the buttons, up to 7 mm around guide.
Back shell openings: battery contacts window x -6.5..6.5, y 5.5..14.5; battery latch slot x -18..18, y -14..-4. The stock battery pack clips on OUTSIDE.
NOT in the scans, so unknown: original board, triggers, trigger sensors, rumble motors, rubber membranes, battery pack.

## Board outline that fits
Stock-like outline (picture x 1.009, lies inside the measured free space): (-55.8,33.3) (-50.9,46.1) (-25,44.7) (-25.1,41.4) (-21.5,37.3) (-18.2,41.4) (-18.1,43.6) (-9,43.6) (-9,39.9) (9.4,39.9) (9.4,43.6) (18.6,43.6) (18.6,41.4) (22.1,37.3) (25.4,41.4) (25.4,45.4) (50.9,46.3) (57.5,32.9) (55.1,0) (36,-5.9) (35.4,-13.8) (-35.2,-13.8) (-35.3,-5.7) (-54.5,.6)
Use real U-notches of 9 mm wide around the top posts (8 mm bosses), centre hole 5.0 with clearance for the ribs on the FRONT side, and a notch at (-29,-14).

## Top panel (separate removable part, "shoulder bracket")
x -29.5..30, z 3.5..17 visible (13.5 tall), outer face y 48.3 at centre curving to 52.9 at x +-28; wall about 2.2-2.5 thick. Two ring tabs clip on the top posts at (+-21.5, 41.1).
Stock openings: charge port x -10.5..10.7, z 3.5..9 (21.2 x 5.5); sync hole at (-15, z 7.2), 4 dia.
=> print a replacement panel; no shell cutting should be needed here.
 0.96 in LCD 27.95 x 13.5 x 1.5, active 21.7 x 10.8, landscape, beside a USB-C 8.94 wide. The 13.5 height is exactly the visible gap, so it's tight: check against the scans.

## Bottom trim (separate removable part)
Stock headset opening x -10..9.7, about 4.3 tall, z -3..1.5, outer face y about -18.7. Trim runs z -3..9.6 at centre. Has a screw tab at (0,-10). => print a replacement or an insert with a 3.5 mm jack hole.
