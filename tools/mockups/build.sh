#!/usr/bin/env bash
# Regenerate every image on the README from the housing source.
# Usage: tools/mockups/build.sh            (full quality, slow on a CPU)
#        QUICK=1 tools/mockups/build.sh    (low samples, for checking layout)
set -euo pipefail
cd "$(dirname "$0")"
PY=${PYTHON:-python3}
REPO=$(cd ../.. && pwd)
OUT="$REPO/docs/images"
mkdir -p stl build fonts media

# 1. Housing parts in their assembled pose, straight from the OpenSCAD source
for p in shell lid hood pcb can; do
  openscad -q -D "which=\"$p\"" -o "stl/$p.stl" export.scad
done

# 2. Brand fonts (Google Fonts, SIL Open Font Licence)
G=https://github.com/google/fonts/raw/main/ofl
[ -f "fonts/Unbounded[wght].ttf" ]    || curl -sL -o "fonts/Unbounded[wght].ttf"    "$G/unbounded/Unbounded%5Bwght%5D.ttf"
[ -f "fonts/Figtree[wght].ttf" ]      || curl -sL -o "fonts/Figtree[wght].ttf"      "$G/figtree/Figtree%5Bwght%5D.ttf"
[ -f "fonts/JetBrainsMono[wght].ttf" ] || curl -sL -o "fonts/JetBrainsMono[wght].ttf" "$G/jetbrainsmono/JetBrainsMono%5Bwght%5D.ttf"

# 3. Cycles renders (Blender as a Python module: pip install bpy)
S=1; [ "${QUICK:-0}" = 1 ] && S=4
r() { $PY "$@"; }
r hero.py --out build/hero-light.png --mask build/hero-light_m.png --res 2000x1150 --samples $((200/S)) --state ready --theme light
r hero.py --out build/hero-dark.png  --mask build/hero-dark_m.png  --res 2000x1150 --samples $((200/S)) --state ready --theme dark
r rig.py  --out build/rig.png --mask build/rig_m.png --res 2000x1250 --samples $((220/S))
r stickc.py --out build/stickc.png --res 2000x1250 --samples $((160/S)) --fonts fonts
for s in idle heat nearly hot ready dunk; do
  r hero.py --out build/state-$s.png --mask build/state-${s}_m.png --res 720x600 --samples $((96/S)) --state $s --theme dark --cam top --nocable
done
r hero.py --out build/exploded.png --res 1000x1150 --samples $((128/S)) --state tick --cam explode --explode 20 --lift 0.075 --nocable --transparent --anchors build/exploded.json
r hero.py --out build/colour-black.png --mask build/colour-black_m.png --res 900x760 --samples $((128/S)) --state ready  --cam colour --nocable --shell '#121317' --hood '#0A5AFF'
r hero.py --out build/colour-white.png --mask build/colour-white_m.png --res 900x760 --samples $((128/S)) --state heat   --cam colour --nocable --shell '#E9ECEF' --hood '#121317'
r hero.py --out build/colour-blue.png  --mask build/colour-blue_m.png  --res 900x760 --samples $((128/S)) --state nearly --cam colour --nocable --shell '#0A5AFF' --hood '#F4F6F8'

# 4. Bloom, cards, labels, phone and diagram
$PY finalize.py media heroes rig stickc states colourways exploded social
$PY compose.py media/app.png
$PY diagram.py media/how-it-works.png
$PY atoms3_screens.py media/atoms3-screens.png --layouts media/atoms3-layouts.png --fonts fonts
$PY stickc_screens.py media/stickc-screens.png --layouts media/stickc-layouts.png --fonts fonts

cp media/*.png "$OUT/"
echo "Images written to docs/images/"
