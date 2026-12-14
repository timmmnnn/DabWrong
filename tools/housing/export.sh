#!/usr/bin/env bash
# Render the DabWrong print files from the OpenSCAD source and check them.
#
#   tools/housing/export.sh                     # writes hardware/housing/stl/
#   tools/housing/export.sh -D can_h=22         # after measuring your sensor
#   OUT=/tmp/stl tools/housing/export.sh        # somewhere else
#   COMPARE=hardware/housing/stl OUT=/tmp/stl tools/housing/export.sh
#                                               # fail if the committed STLs are stale (CI)
#
# Any arguments go straight to OpenSCAD, so -D overrides apply to every part
# and to the fit check. Needs OpenSCAD 2021.01 or newer, Python 3 and
# pip install trimesh numpy scipy.
set -euo pipefail

root="$(cd "$(dirname "$0")/../.." && pwd)"
src="$root/hardware/housing"
out="${OUT:-$src/stl}"
openscad="${OPENSCAD:-openscad}"
mkdir -p "$out"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

for part in shell lid hood; do
  echo "Rendering $part"
  "$openscad" -o "$out/dabwrong_$part.stl" -D "part=\"$part\"" "$@" "$src/dabwrong_shell.scad" \
    > "$work/$part.log" 2>&1 || { cat "$work/$part.log"; exit 1; }
  [ "$part" = shell ] && grep -h '^ECHO' "$work/$part.log" | sed 's/^ECHO: "\(.*\)"$/  \1/'
done

clash=()
for which in lid hood sensor sensor_lid; do
  echo "Fit check: shell/lid/hood/sensor ($which)"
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

args=("$out"/dabwrong_shell.stl "$out"/dabwrong_lid.stl "$out"/dabwrong_hood.stl "${clash[@]}")
[ -n "${COMPARE:-}" ] && args+=(--compare "$COMPARE")
[ -n "${GITHUB_STEP_SUMMARY:-}" ] && args+=(--summary "$GITHUB_STEP_SUMMARY")
python3 "$root/tools/housing/check_stl.py" "${args[@]}"
