#!/usr/bin/env python3
"""Check the DabWrong print files.

For each STL: one closed, manifold body, flat on the bed and small enough
for any printer. Overhangs steeper than 45 degrees are listed (not failed),
so a change that adds one shows up in review.

  --clash FILE   overlap between two assembled parts; fails above 0.01 mm3
  --compare DIR  fails if the STLs in DIR differ in shape from these
                 (volume within 0.5 %, size within 0.05 mm)
  --summary FILE append a Markdown report (for $GITHUB_STEP_SUMMARY)

Needs: pip install trimesh numpy scipy
"""
import argparse
import os
import sys

import warnings

import numpy as np
import trimesh

BED_MM = 180          # fits a 180 mm bed with room to spare
OVERHANG_DEG = 45     # from vertical, like slicers
PETG_G_CM3 = 1.27

warnings.filterwarnings("ignore", category=RuntimeWarning)  # zero-volume overlap meshes


def load(path):
    return trimesh.load(path, force="mesh", process=True)


def overhangs(m):
    """Connected patches facing down more steeply than OVERHANG_DEG, above the bed."""
    z0 = m.bounds[0][2]
    n = m.face_normals
    c = m.triangles_center
    on_bed = (n[:, 2] < -0.999) & (c[:, 2] < z0 + 0.01)
    down = (n[:, 2] < -np.cos(np.radians(OVERHANG_DEG))) & ~on_bed
    idx = np.flatnonzero(down)
    if len(idx) == 0:
        return []
    adj = m.face_adjacency
    keep = down[adj[:, 0]] & down[adj[:, 1]]
    groups = trimesh.graph.connected_components(adj[keep], nodes=idx, min_len=1)
    out = []
    for g in groups:
        area = m.area_faces[g].sum()
        if area < 0.5:
            continue
        zs = m.triangles[g][:, :, 2]
        out.append((area, zs.min(), zs.max()))
    return sorted(out, key=lambda o: o[1])


def check_part(path, problems, lines):
    name = os.path.basename(path)
    m = load(path)
    size = m.bounds[1] - m.bounds[0]
    bodies = len(m.split(only_watertight=False))
    z0 = m.bounds[0][2]
    n = m.face_normals
    bed = (n[:, 2] < -0.999) & (m.triangles_center[:, 2] < z0 + 0.01)
    bed_area = m.area_faces[bed].sum()

    if not m.is_watertight:
        problems.append(f"{name}: not closed (has holes or non-manifold edges)")
    if not m.is_winding_consistent:
        problems.append(f"{name}: inconsistent face winding")
    if bodies != 1:
        problems.append(f"{name}: {bodies} separate bodies, expected 1")
    if m.volume <= 0:
        problems.append(f"{name}: volume is {m.volume:.1f} mm3")
    if abs(z0) > 0.01:
        problems.append(f"{name}: lowest point is at z={z0:.2f}, not on the bed")
    if bed_area < 50:
        problems.append(f"{name}: only {bed_area:.0f} mm2 touches the bed")
    if max(size[:2]) > BED_MM or size[2] > BED_MM:
        problems.append(f"{name}: {size.round(1).tolist()} mm won't fit a {BED_MM} mm bed")

    lines.append(f"### {name}")
    lines.append("")
    lines.append(f"- Size: {size[0]:.1f} x {size[1]:.1f} x {size[2]:.1f} mm, "
                 f"{m.volume / 1000:.1f} cm3 solid (at most {m.volume / 1000 * PETG_G_CM3:.0f} g of PETG)")
    lines.append(f"- Closed and manifold: {'yes' if m.is_watertight else 'NO'}, bodies: {bodies}")
    lines.append(f"- On the bed: {bed_area:.0f} mm2")
    oh = overhangs(m)
    if oh:
        lines.append(f"- Overhangs over {OVERHANG_DEG} degrees:")
        for area, za, zb in oh:
            lines.append(f"  - {area:.0f} mm2 at {za:.1f} to {zb:.1f} mm above the bed")
    else:
        lines.append(f"- Overhangs over {OVERHANG_DEG} degrees: none")
    lines.append("")
    return m


def check_clash(path, problems, lines):
    name = os.path.basename(path)
    if not os.path.exists(path) or os.path.getsize(path) == 0:
        lines.append(f"- {name}: no overlap")
        return
    m = load(path)
    vol = abs(m.volume) if len(m.faces) else 0.0
    if vol > 0.01:
        problems.append(f"{name}: parts overlap by {vol:.2f} mm3 near {m.bounds.round(1).tolist()}")
        lines.append(f"- {name}: OVERLAP {vol:.2f} mm3")
    else:
        lines.append(f"- {name}: touching only")


def compare(new, old_dir, problems, lines):
    name = os.path.basename(new)
    old_path = os.path.join(old_dir, name)
    if not os.path.exists(old_path):
        problems.append(f"{name}: missing from {old_dir}")
        return
    a, b = load(new), load(old_path)
    dv = abs(a.volume - b.volume) / max(a.volume, 1e-9)
    db = np.abs(a.bounds - b.bounds).max()
    if dv > 0.005 or db > 0.05:
        problems.append(f"{name}: committed STL is out of date with the .scad "
                        f"(volume {b.volume:.0f} vs {a.volume:.0f} mm3). Run tools/housing/export.sh and commit.")
        lines.append(f"- {name}: OUT OF DATE")
    else:
        lines.append(f"- {name}: matches the source")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("stl", nargs="+")
    ap.add_argument("--clash", action="append", default=[])
    ap.add_argument("--compare")
    ap.add_argument("--summary")
    args = ap.parse_args()

    problems, lines = [], ["## Housing print files", ""]
    for path in args.stl:
        check_part(path, problems, lines)
    if args.clash:
        lines += ["### Fit check (assembled)", ""]
        for path in args.clash:
            check_clash(path, problems, lines)
        lines.append("")
    if args.compare:
        lines += [f"### Committed STLs in {args.compare}", ""]
        for path in args.stl:
            compare(path, args.compare, problems, lines)
        lines.append("")
    if problems:
        lines += ["### Problems", ""] + [f"- {p}" for p in problems] + [""]
    else:
        lines += ["All checks passed.", ""]

    report = "\n".join(lines)
    print(report)
    if args.summary:
        with open(args.summary, "a") as f:
            f.write(report + "\n")
    sys.exit(1 if problems else 0)


if __name__ == "__main__":
    main()
