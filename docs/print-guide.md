# Print guide

Three parts, no supports, under 20 g of filament. The housing hasn't been printed yet, so treat these settings as a starting point and report what worked in an [issue](https://github.com/timmmnnn/DabWrong/issues).

| Part | File | Lies on the bed | Size |
| --- | --- | --- | --- |
| Shell | [`dabwrong_shell.stl`](../hardware/housing/stl/dabwrong_shell.stl) | top face down, open side up | 52 × 28.4 × 30 mm |
| Lid | [`dabwrong_lid.stl`](../hardware/housing/stl/dabwrong_lid.stl) | flat plate down, lip and tube up | 52 × 28.4 × 10.8 mm |
| Hood | [`dabwrong_hood.stl`](../hardware/housing/stl/dabwrong_hood.stl) | rim down, plug end up | 17 × 17 × 12.5 mm |

The STLs are already in print orientation. Load them and don't rotate them.

This guide covers the Atom Matrix shell. For the M5StickC Plus build, print the [StickC stand](../hardware/housing/stickc-stand/) instead: a stand, a cap and an aim gauge, with the same materials and settings as below. Its README lists what to measure first, starting with the height of your banger above the desk.

## 1. Measure before you print

The model uses numbers from listings, not from your parts. Measure these with calipers first:

| Measure | Setting in the .scad | Default | Why it matters |
| --- | --- | --- | --- |
| Sensor tube height, from the top of the board to the end of the black tube | `can_h` | 20 mm | Sets the height of the whole box. Too short and the board won't seat; too tall and the lens sits deep in the bore. |
| Sensor tube diameter at its widest (the base flange) | `bore_d` | 9.4 mm | Keep the bore about 0.5 mm wider than the tube. |
| Sensor board length and width | `pcb_l`, `pcb_w` | 17 × 12 mm | The lid's tube must press on the board, not on the pins. |
| Atom Matrix width | `atom_w` | 24.0 mm | If yours is over 24.2 mm, raise `atom_fit`. |

Then make new STLs with your values, from the repo root:

```bash
tools/housing/export.sh -D can_h=22.5 -D bore_d=9.6
```

It needs OpenSCAD and `pip install trimesh numpy scipy`. It writes the three STLs into `hardware/housing/stl/`, prints the new box size and checks the result (see [what the check covers](#what-the-check-covers)). Without a terminal, open [`dabwrong_shell.scad`](../hardware/housing/dabwrong_shell.scad) in OpenSCAD, change the values at the top, set `part` to `shell`, `lid` or `hood`, render (F6) and export each STL.

## 2. Material

- **PETG:** the easy choice. It softens around 80 °C and prints on most machines without an enclosure.
- **ASA:** better if the box sits close to the heat. It softens around 100 °C but warps without an enclosure.
- **Not PLA.** It softens around 60 °C, which is too close to a hot banger.

The hood is closest to the heat, so if you have both, print the hood in ASA. Use the nozzle and bed temperatures on your filament's label.

## 3. Slicer settings

| Setting | Value |
| --- | --- |
| Nozzle | 0.4 mm |
| Layer height | 0.2 mm (0.16 mm for cleaner fits) |
| Walls | 4 |
| Top and bottom layers | 5 |
| Infill | 20%, gyroid or grid |
| Supports | off |
| Brim | none for PETG; 4 mm on the shell and lid for ASA |
| Elephant foot compensation | 0.15 to 0.2 mm on the shell |
| Bridging and cooling | on (see below) |

The shell's top face is on the bed, so the bed's texture becomes the top of the box. A smooth sheet gives a smooth top; with PETG on smooth PEI, use glue stick as a release layer.

Elephant foot compensation matters because the Atom pocket mouth and the hood socket both start on the first layer. If the first layer squashes out, the Atom and the hood won't go in. Trim that edge with a knife if it does.

### Spots to watch

The fit check lists every overhang steeper than 45°. All of them are short and print without supports:

- **Atom seat (shell, 10 mm up):** a 2.5 mm ledge around the pocket that the Atom rests on. It prints as a short overhang. If it droops, sand it flat so the Atom sits level.
- **Hood socket floor (shell, 1 to 4 mm up):** a 2.4 mm ring around the sensor bore, tilted with it. A little sag here only makes the hood sit slightly higher.
- **USB-C and Grove slots (shell, 12 and 14 mm up):** each top edge is a 13 mm bridge.
- **Weep slot (hood):** a 3 mm bridge.

## 4. Fit

| Joint | Gap | If it's tight | If it's loose |
| --- | --- | --- | --- |
| Atom in its pocket | 0.2 mm per side, plus 4 crush ribs that squeeze it by 0.15 mm | shave the ribs with a knife | a strip of tape on one wall |
| Lid lip in the shell | 0.2 mm per side | sand the lip, or raise `lip_fit` | lower `lip_fit` |
| Hood plug in its socket | 0.15 mm per side | sand the plug, or raise `cbore_d` | lower `cbore_d` |
| Sensor tube in its bore | 0.25 mm per side on the base flange | raise `bore_d` | fine as is; the lid holds the board |

Print the shell first and test the Atom and the sensor in it before you print the lid and hood.

## 5. Assemble

1. **Wire the sensor.** Cut the Grove cable to about 8 cm and solder its wires straight to the board's pads: red to VIN, black to GND, yellow to SDA, white to SCL. Skip the pin header, which adds about 12 mm of height. See [wiring](../hardware/wiring.md).
2. **Fit the sensor.** From below, push the tube up into the bore until the board sits flat on the boss. Run the cable under the board and through the gap at the bottom of the inner wall.
3. **Close the bottom.** Push the lid in. Its small tube presses on the back of the board and holds it up.
4. **Fit the Atom.** Plug the Grove cable into the Atom, then press the Atom into the top with its USB-C port facing the end wall. It stands 3.8 mm proud.
5. **Add the hood.** Push it into the socket around the lens and turn it until its collar sits flush on the top. The weep slot then faces away from the Atom, on the low side.

To take it apart, pull the hood off, pull the lid out and push the Atom out from below.

Then follow [placement and calibration](placement-and-calibration.md): 5 to 7 cm below the banger, and calibrate against an IR gun once the box has warmed up.

## What the check covers

`tools/housing/export.sh` and the [Housing print files](../.github/workflows/housing.yml) workflow on GitHub run the same checks:

- each part is one closed, manifold body that sits flat on the bed;
- no two parts overlap when assembled (shell and lid, shell and hood, and a stand-in sensor against the shell and the lid);
- the overhangs above are listed, so a change that adds one shows up in review;
- on GitHub, the committed STLs still match the .scad. If you change the model, run the script and commit the new STLs, or the check fails.

Each run on GitHub also keeps the freshly rendered STLs as a downloadable artifact.
