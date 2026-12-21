# DabWrong housing: compact shell (v0.2, untested print)

One small box, 52 x 28.4 x 31.6 mm with its lid. The Atom Matrix presses into the top, and the GY-906-DCI sensor is enclosed beside it, looking up through the top at a slight tilt. The model is parametric OpenSCAD (`dabwrong_shell.scad`). There are three printed parts:

Print settings, what to measure first and assembly steps are in the [print guide](../../docs/print-guide.md).

| Part | File | Print orientation |
|---|---|---|
| Shell: Atom pocket, sensor bay, tube boss | `stl/dabwrong_shell.stl` | top face down, as exported, no supports |
| Lid: pushes into the bottom, its tube holds the sensor board up | `stl/dabwrong_lid.stl` | flat, as exported |
| Hood: plugs into the socket on top and shades the lens | `stl/dabwrong_hood.stl` | rim down, as exported |

Pictures are in `renders/`: two assembled views, an exploded view, a cross-section through the middle, and all three parts laid out for printing.

The first draft (desk base with a separate sensor pod) is kept in `old-desk-base/` for reference.

Building with an M5StickC Plus? Its desk stand, which holds the sensor at a fixed height and angle under the banger, is in [`stickc-stand/`](stickc-stand/).

## How it fits together

- **Atom Matrix:** presses into a 24.4 mm pocket in the top and rests on a 2.5 mm ledge. It stands 3.8 mm proud, so the LED grid is visible and the button (under the grid) is easy to press. Four small crush ribs on the long walls hold it. Shave them with a knife if it's too tight. The middle of the ledge is open, so you can push the Atom out from below with the lid off.
- **Ports:** there is a slot in the end wall for the USB-C plug and a slot in the inner wall toward the sensor for the Grove cable. Turn the Atom so its USB-C port faces the end wall. If your Atom's ports are on other faces, the slot positions are parameters (`usb_notch_w`, `grove_notch`).
- **Sensor:** the board sits in the sensor bay with its tube in a bore through a boss that hangs from the top. The tube top sits 0.8 mm below the top surface. The tube leans 12° away from the Atom (`sensor_tilt`, 10 to 15).
- **Lid:** a lip pushes into the open bottom of the shell. A small tube on the lid presses on the back of the sensor board and holds it up against the boss. The tube is hollow (7.5 mm inside), so it clears the sensor's pins.
- **Hood:** plugs into a socket around the bore and rises 10 mm above the top. Its collar follows the top surface, so it sits flush. A small weep slot on the low side lets anything that gets in run out. Pull it off to clean it.
- **Wiring:** to keep the box this small, solder the Grove wires straight to the sensor board's pads instead of fitting a header and female jumpers (those add about 12 mm of height). Cut the Grove cable to about 8 cm. The wires run under the board, through a pass at the bottom of the inner wall and up to the Atom's Grove port.

## Check with calipers before printing

These values come from listings and the TO-39 package standard, not from your board:

| Value in the .scad | Default | Source |
|---|---|---|
| `pcb_l` x `pcb_w` | 17 x 12 mm | Tinytronics lists 17 x 12 mm; Solectroshop lists 16.5 x 11.5 mm |
| `bore_d` | 9.4 mm | TO-39 base is 8.9 mm across, can 8.1 mm (Wikipedia, TO-5/TO-39) |
| `can_h` | 20 mm | Not published for the DCI tube. Tinytronics gives 24 mm overall height including the board |
| `atom_w`, `atom_h` | 24 x 13.8 mm | M5Stack Atom Matrix docs |

The box height follows `can_h`, so set it to your measured tube height and re-export. The console prints the box size and the lens height.

Other knobs: `pocket_depth` (how far the Atom sits in), `atom_fit`, `under_clear` (room under the board for wires), `riser_h` (a solid plinth under the lid that lifts the whole box, if the lens ends up more than 7 cm below the banger).

Make all three STLs and check them with `tools/housing/export.sh` from the repo root, adding your measurements as overrides, for example `tools/housing/export.sh -D can_h=22.5`. It also checks that the parts are closed, sit flat and don't collide when assembled (`check_fit.scad`). The same check runs on GitHub for every change to the model and fails if the committed STLs are out of date.

Export one part by hand: `openscad -o dabwrong_shell.stl -D 'part="shell"' dabwrong_shell.scad` (parts: shell, lid, hood, assembly, section, plate).

## Placement, material and heat

- **Placement:** the lens is about 31 mm above the desk. Aim for 5 to 7 cm between the lens and the bottom of the banger, with the lens just off to the side of the banger's lowest point, so drips fall past the hood rather than into it. Find the aim point by watching for the peak reading.
- **Material:** print in ASA (softens around 100 °C) or PETG (around 80 °C). Avoid PLA, which softens around 60 °C. Use 4 walls and 20% infill. The [print guide](../../docs/print-guide.md) has the full settings.
- **Heat:** the Atom now sits right next to the sensor, under the heat. The Atom is rated 0 to 60 °C and the sensor's own body 85 °C. The inner wall keeps them apart, but watch the firmware's head-too-hot warning in the first sessions. If it trips, move the box further from the banger.
- **Accuracy:** small field-of-view sensors are sensitive to their own body heating unevenly (Melexis datasheet), so let the box warm up with the rig for a minute before trusting the reading, and calibrate against an IR gun as the main docs describe.

## Not yet done

- Nothing has been printed. Fit, tolerances and the tube height are untested.
- No mount or arm. The box stands on the desk.
- No room for the optional buzzer or a battery.
