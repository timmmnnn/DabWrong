#!/usr/bin/env bash
# Render the DabWrong StickC stand print files from the OpenSCAD source and check them.
#
#   tools/housing/export_stickc_stand.sh                    # writes hardware/housing/stickc-stand/stl/
#   tools/housing/export_stickc_stand.sh -D banger_h=120    # after measuring your rig
#   COMPARE=hardware/housing/stickc-stand/stl OUT=/tmp/stl tools/housing/export_stickc_stand.sh
#                                                           # fail if the committed STLs are stale (CI)
#
# Any arguments go straight to OpenSCAD, so -D overrides apply to every part
# and to the fit check. Needs OpenSCAD 2021.01 or newer, Python 3 and
# pip install trimesh numpy scipy.
set -euo pipefail

root="$(cd "$(dirname "$0")/../.." && pwd)"
src="$root/hardware/housing/stickc-stand"
out="${OUT:-$src/stl}"
openscad="${OPENSCAD:-openscad}"
mkdir -p "$out"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

for part in stand cap gauge; do
  echo "Rendering $part"
  "$openscad" -o "$out/dabwrong_stickc_$part.stl" -D "part=\"$part\"" "$@" "$src/dabwrong_stickc_stand.scad" \
    > "$work/$part.log" 2>&1 || { cat "$work/$part.log"; exit 1; }
  [ "$part" = stand ] && grep -h '^ECHO' "$work/$part.log" | sed 's/^ECHO: "\(.*\)"$/  \1/'
done

clash=()
for which in cap sensor sensor_cap stickc gauge; do
  echo "Fit check: stand/cap/gauge/sensor/StickC ($which)"
  f="$work/clash_$which.stl"
  if "$openscad" -o "$f" -D "which=\"$which\"" "$@" "$src/check_fit.scad" > "$work/clash_$which.log" 2>&1; then
    :
  elif grep -q "top level object is empty" "$work/clash_$which.log"; then
    rm -f "$f"
  else
    cat "$work/clash_$which.log"; exit 1
  fi
  clash+=(--clash "$f")
done

args=("$out"/dabwrong_stickc_stand.stl "$out"/dabwrong_stickc_cap.stl "$out"/dabwrong_stickc_gauge.stl "${clash[@]}")
[ -n "${COMPARE:-}" ] && args+=(--compare "$COMPARE")
[ -n "${GITHUB_STEP_SUMMARY:-}" ] && args+=(--summary "$GITHUB_STEP_SUMMARY")
python3 "$root/tools/housing/check_stl.py" "${args[@]}"
