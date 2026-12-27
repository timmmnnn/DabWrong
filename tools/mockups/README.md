# Product renders

Every image on the main README is made from the files in this folder and the real housing files in [`hardware/housing/dabwrong_shell.scad`](../../hardware/housing/dabwrong_shell.scad). Change the shell, run the script, and the renders follow.

| Script | Makes |
| --- | --- |
| `family/family.py`, `family/trace.cpp` | Hero, board line-up and social preview with all three boards. Its own small renderer, so it needs only a C++ compiler, Pillow and numpy |
| `export.scad` | Shell, lid, hood and a stand-in sensor in their assembled pose |
| `scene.py` | Shared Blender scene: materials, the Atom Matrix and its 5 × 5 LED grid, lights, camera |
| `hero.py` | LED state, colourway and exploded renders |
| `rig.py` | The device under a rig and quartz banger |
| `stickc.py` | The M5StickC Plus in its printed stand under a banger, from the stand's committed print files |
| `bloom.py` | LED glow, from a separate LED-only render pass |
| `finalize.py` | Crops, cards and labels |
| `compose.py` | Phone mockup: lock screen alert and Home Assistant dashboard |
| `diagram.py` | How it works diagram |
| `atoms3_screens.py` | AtomS3 screen states and layouts, drawn like the display code in `firmware/dabwrong-atoms3.yaml` |
| `stickc_screens.py` | M5StickC Plus screen states, drawn like the display code in `firmware/dabwrong-stickc-plus.yaml` |
| `build.sh` | Runs all of the above and copies the results into `docs/images/` |

## Run it

You need OpenSCAD, a C++ compiler, Python 3.11 and these packages:

```bash
pip install bpy pillow numpy
```

Then, from the repo root:

```bash
tools/mockups/build.sh
```

A full run takes about 40 minutes on a 4-core CPU. `QUICK=1 tools/mockups/build.sh` uses a quarter of the samples, which is enough to check framing.

The script downloads the brand fonts (Unbounded, Figtree and JetBrains Mono, all SIL Open Font Licence) into `fonts/`. Generated STLs, raw renders and fonts are ignored by git.

## Notes

- Renders use Cycles with the Standard view transform at −1 EV, so the LED colours stay saturated.
- Colours come from [`brand/README.md`](../../brand/README.md). Green only ever means ready.
- LED patterns in `scene.py` follow the firmware: pixel 0 is top left, heating fills from the bottom.
