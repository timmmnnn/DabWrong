# Housing and sensor mount (first draft, not yet printed)

Four printed parts in a parametric OpenSCAD model (`dabwrong_housing.scad`):

| Part | File | Print orientation |
|---|---|---|
| Base: Atom Matrix cradle, tilted sensor cup, wire groove | `stl/dabwrong_base.stl` | flat, as exported |
| Sensor pod: holds the GY-906 board, tube points up | `stl/dabwrong_pod.stl` | upright, neck up |
| Pod cap: pushes into the pod from below, wires out the middle | `stl/dabwrong_cap.stl` | flange down |
| Drip hood: slips over the pod neck | `stl/dabwrong_hood.stl` | upright |

![Assembly](renders/assembly-front-left.png)

More renders are in [renders/](renders/): the assembly from three sides, a cross-section of the sensor pod, and all parts laid out.

## How it fits together

- The Atom Matrix sits in a cradle 55 mm from the sensor, tilted 30° toward you. Its LED grid stands 5.8 mm proud so it stays visible and is easy to pull out.
- The cradle holds the Atom by its four corners only. All four sides are open between the corners, and the middle of the back is open too, so the USB-C and Grove ports are reachable whichever way you turn it.
- The sensor pod sits in a cup on the base that leans it 12° away from the Atom. Aimed at the banger 60 mm above, the lens sits about 13 mm to the side of the banger's lowest point. A drip falling straight down from there misses the hood opening by about 4 mm and runs down the outside of the pod. That holds when the banger is centred over the aim point (find it by the peak reading).
- The hood reaches 12 mm past the lens. It has an inner lip that sits on the pod neck and a small weep slot on its low side, so anything that does get in runs out instead of pooling on the lens. It is a separate part so you can clean or replace it.
- Wiring: solder the 4-pin header pointing down (away from the tube). The Grove-to-female cable's jumper ends go through the slot in the cap, onto the pins, then the cap pushes in and holds the plugs and board up against the roof. The cable runs out of the cup, along the groove in the base and up to the Atom.

## Check with calipers before printing

These are from listings and the TO-39 package standard, not from your board:

| Value in the .scad | Default | Source |
|---|---|---|
| `pcb_l` x `pcb_w` | 17 x 12 mm | Tinytronics lists 17 x 12 mm; Solectroshop lists 16.5 x 11.5 mm |
| `bore_d` | 9.4 mm | TO-39 base is 8.9 mm across, can 8.1 mm (Wikipedia, TO-5/TO-39) |
| `can_h` | 20 mm | Not published for the DCI tube. Tinytronics gives 24 mm overall height including the board |
| `atom_w`, `atom_h` | 24 x 13.8 mm | M5Stack Atom Matrix docs |

The pod pocket is round and oversized, so the board fits even if the tube is off-centre on it by up to 2.5 mm (`can_max_offset`). A shorter tube just sits a bit lower in the bore, which still stays clear of the 5° view.

Other knobs: `sensor_tilt` (10 to 15), `boss_h` (lifts the lens; the console prints the lens height, about 55 mm by default), `cradle_tilt`, `sep`, `atom_fit`. If you solder the Grove wires straight to the board instead of using the header, set `plug_cavity = 6` and the pod gets 11 mm shorter.

Export one part: `openscad -o dabwrong_pod.stl -D 'part="pod"' dabwrong_housing.scad` (parts: base, pod, cap, hood, assembly, plate).

## Material and heat

- Print the pod and hood in **ASA** (softens around 100 °C) if you can. **PETG** (around 80 °C) is fine for the base and cradle and probably fine for the pod at 5 to 7 cm. Avoid PLA (around 60 °C).
- The hood tip is the closest part to the banger. If it ever goes soft or glossy, swap it for a short metal sleeve that slides over the 14.2 mm neck.
- Keep the torch flame pointed away from the device. The Atom is rated 0 to 60 °C and the sensor -40 to 85 °C.
- Melexis warns that heat gradients across the sensor can cause reading errors, especially on narrow-view versions like the DCI. The pod and hood keep rising hot air and radiated heat off the can, so let it settle for a minute after you move it.

## Print settings (suggested)

0.2 mm layers, 4 walls, 25 to 30% infill, no supports. Inside the pod roof there is one flat bridge about 27 mm across; most printers manage it, otherwise add support for that surface only. Stick four 10 mm rubber bumpers in the recesses under the base. Raise `atom_fit` to 0.45 if the Atom is too tight, and print the hood with `hood_fit` 0.4 for ASA, which shrinks a little.

## Compared with the original brief

- The drip hood is printed, not an aluminium tube. A metal sleeve over the neck is the fallback if it softens.
- The sensor sits on the desk base directly under the banger, so there is no gooseneck arm yet. Moving the base moves the aim; mark its spot on the desk to keep one calibration valid.
- Not modelled yet: a silicone cap for between sessions, room for the optional buzzer, cable strain relief and a power bank.
- The Matrix's button is under the LED grid, which stays exposed, so pressing the face still works.
