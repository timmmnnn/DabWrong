# DabWrong StickC stand (v0.1, untested print)

A desk stand for the M5StickC Plus build. It holds the GY-906-DCI sensor at the same height and angle under the banger every session, so a calibration stays valid. Any change in distance or aim changes how much of the sensor's view the banger fills, and that shifts the reading. The StickC sits in a leaned-back cradle at the front, where its screen is easy to read and it stays away from the heat.

The model is parametric OpenSCAD (`dabwrong_stickc_stand.scad`). Three printed parts:

| Part | File | Print orientation | Size |
|---|---|---|---|
| Stand: base, StickC cradle, sensor tower, cable channel | `stl/dabwrong_stickc_stand.stl` | base down, as exported | 82 × 48 × 70 mm |
| Cap: clamps the sensor board and carries the drip hood | `stl/dabwrong_stickc_cap.stl` | hood rim down, as exported | 14.4 × 17.1 × 30 mm |
| Aim gauge: slips over the hood for setting up the rig | `stl/dabwrong_stickc_gauge.stl` | open end down, as exported | 18 × 18 × 58 mm |

No supports, no screws, no glue. Pictures are in `renders/`: front and back views, the aim gauge in use, a cross-section and the print plate.

![Stand with the StickC and sensor fitted](renders/stand-front-left.png)

## How it holds the aim

- **Fixed height and angle:** the sensor tower is part of the stand, so the lens is always at the same height (71 mm with the defaults) and its beam always leans 12° away from the StickC. Nothing can slip or be bumped out of line.
- **Fixed distance:** the aim gauge sits on the hood, and its tip is exactly `beam_len` (60 mm) along the beam from the lens. With the rig cold, move the rig or the stand until the bottom of the banger just touches the tip, then lift the gauge off. Mark where the stand and the rig sit with a strip of tape on the desk, so you can put both back in the same place next time without the gauge.
- **Spot size:** the 5° sensor sees a spot about 5 mm across at 60 mm, well inside the bottom of the bowl.

![Aim gauge on the hood, its tip at the bottom of the banger](renders/stand-gauge.png)

## How it fits together

- **StickC Plus:** stands in the cradle, screen out, bottom end down, leaning back 20°. It rests on a narrow lip under the back of its bottom end, so the USB-C and Grove sockets in the middle of that end stay clear, with 18 mm of room below for the Grove plug and cable. The side rails only cover the back 4 mm of each side, so button B and the power button stay free, and the front is fully open for the screen and button A. Lift it out to charge, or use a right-angle USB-C cable to power it in place.
- **Sensor:** the board drops into the top of the tower, can up, and rests on two small ledges under its long edges. The ledges stop 4 mm short of each end, so they clear the pin header on a short edge. The header points down, and the female jumpers and their wires go down the tower.
- **Cap:** pushes into the tower mouth until two pads on its underside press on the board's long edges, which clamps the board on its ledges. The tube goes up through the cap's bore and the lens sits at the bottom of the hood, which rises 10 mm above it. The cap fits either way round. A weep slot on the low side of the hood lets anything that gets in run out, away from the StickC.
- **Cable:** the Grove cable runs from the StickC's Grove port down under the cradle, along the channel in the base and up into the tower from below. Thread the four female ends up through the tower and out of the top, push them onto the board's pins (red VIN, black GND, yellow SDA, white SCL), fold the plugs flat under the board toward its middle, then lower the board in and push the cap on. Folded flat, the plugs sit between the two ledges with about 0.3 mm to spare on each side, so keep them square to the board.
- **Heat:** the StickC sits about 5 cm in front of and 5 cm below the banger, with the tower between them, and the beam leans away from it. Hot air rises off the banger and away from the cradle.

![Cross-section through the tower and the cradle](renders/stand-section.png)

## Measure before printing

These come from listings and the M5Stack product page, not from your parts. The console prints the lens height, the spot size and a warning if the tower has too little room for the sensor and its plugs.

| Measure | Setting | Default | Why it matters |
|---|---|---|---|
| Height of the bottom of the banger above the desk, with the rig where you use it | `banger_h` | 130 mm | Sets the lens height: `banger_h` minus about 59 mm. Set from Tim's rig; measure yours. |
| Sensor tube height, from the top of the board to the end of the black tube | `can_h` | 20 mm | Sets where the board sits, so the lens ends up at the bottom of the hood. |
| Board bottom to the underside of the jumper plugs | `under_h` | 6 mm | Room below the board, with the plugs folded flat under it (22 mm if they point straight down). Only used for the warning; the tower is hollow to the base. |
| Tube base diameter (the flange), plus 0.5 mm | `bore_d` | 9.4 mm | The bore in the cap. |
| Sensor board length and width | `pcb_l`, `pcb_w` | 17 × 12 mm | The tower's well and the ledges. Listings give 17 × 11 to 17 × 12 mm. |
| Which edge of the board has the 4-pin header | | a short edge | The ledges and pads leave the short ends clear. If yours is on a long edge, tell us in an issue. |
| StickC Plus thickness and width | `stick_t`, `stick_w` | 13.5 × 24 mm | M5Stack lists 48.0 × 24.0 × 13.5 mm. Raise `stick_fit` if it's tight. |

If your banger is low and the console warns, shorten `beam_len` (50 is fine) before anything else.

Make new STLs with your values, from the repo root:

```bash
tools/housing/export_stickc_stand.sh -D banger_h=120 -D can_h=21.5  # your values
```

It needs OpenSCAD and `pip install trimesh numpy scipy`, writes the three STLs into `stl/`, and checks them and the fit between the parts. Without a terminal, open the .scad in OpenSCAD, change the values at the top, set `part` to `stand`, `cap` or `gauge`, render (F6) and export each one.

Other knobs: `beam_len` (lens to banger, 50 to 70), `tilt` (beam lean, 10 to 15), `lean` (screen lean), `seat_h` (room under the StickC), `side_depth` (how much of each side the rails cover).

## Material and print settings

Same as the [print guide](../../../docs/print-guide.md): PETG or ASA, not PLA, 0.2 mm layers, 4 walls, 20% infill, no supports. The cap is closest to the heat, so print it in ASA if you have it.

Print the cap first (it's small) and check that the board and its tube fit it, then the stand.

## After it's set up

Run the guided calibration again with the sensor in the stand, since the new distance and the hood change what the sensor sees. From then on, keep the stand and the rig on their tape marks and the calibration holds.

## Not yet done

- Nothing has been printed. Fit, tolerances and the defaults above are untested.
- The StickC's port and button positions are from memory of the product, not a drawing, so check that the USB-C and Grove sockets are on the bottom end and that no button sits in the back 4 mm of a side.
- No clamp to the rig. The stand and the rig stay lined up by the tape marks and the gauge.
