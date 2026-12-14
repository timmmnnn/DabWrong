import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from scene import *
import argparse
ap = argparse.ArgumentParser(); ap.add_argument('--out'); ap.add_argument('--theme', default='light')
ap.add_argument('--state', default='ready'); ap.add_argument('--res', default='1600x1000'); ap.add_argument('--samples', type=int, default=160)
ap.add_argument('--shell', default='#121317'); ap.add_argument('--hood', default='#0A5AFF')
ap.add_argument('--cam', default='hero'); ap.add_argument('--mask'); ap.add_argument('--explode', type=float, default=0); ap.add_argument('--lift', type=float, default=0); ap.add_argument('--anchors'); ap.add_argument('--transparent', action='store_true'); ap.add_argument('--nocable', action='store_true')
a = ap.parse_args()
sc, root = reset()
root.location = (-0.026, -0.0142, 0.0016 + a.lift)
build_device(root, shell_col=a.shell, hood_col=a.hood, grid=STATES[a.state], cable=not a.nocable, exploded=a.explode)
dark = a.theme == 'dark'
if not a.transparent: sweep('#1a1c22' if dark else '#eef0f3', rough=0.7, size=2.5, height=1.5, y_back=0.4)
world('#20242c' if dark else '#ffffff', 0.03 if dark else 0.06)
tgt = (0.0, 0.0, 0.017)
area_light('key', (-0.22, -0.18, 0.32), tgt, 0.35, 2.2 if dark else 3.0)
area_light('rim', (0.22, 0.26, 0.16), tgt, 0.18, 2.8 if dark else 1.4, color='#9fc0ff' if dark else '#ffffff')
area_light('fill', (0.25, -0.25, 0.08), tgt, 0.3, 0.4 if dark else 0.8)
area_light('top', (0.0, 0.05, 0.35), tgt, 0.25, 0.6)
cams = {
 'hero': ((-0.12, -0.19, 0.16), (0.004, 0.004, 0.014), 75),
 'top': ((-0.03, -0.11, 0.21), (0.004, 0.0, 0.016), 85),
 'side': ((0.0, -0.26, 0.05), (0.004, 0.0, 0.016), 90),
 'explode': ((-0.22, -0.36, 0.25), (0.0, 0.0, 0.062), 85),
 'colour': ((-0.11, -0.17, 0.13), (0.0, 0.0, 0.014), 80),
}
loc, t, lens = cams[a.cam]
add_camera(loc, t, lens=lens, fstop=22)
w, h = map(int, a.res.split('x'))
bpy.context.scene.render.resolution_x, bpy.context.scene.render.resolution_y = w, h
if a.anchors:
    import math as _m
    e = a.explode; t = _m.radians(TILT)
    ax = Vector((-_m.sin(t), 0, _m.cos(t)))
    anchors_2d({
        'atom': (ATOM_C[0] + 12, ATOM_C[1], Z_SEAT + 1.6 * e + ATOM_H),
        'hood': tuple(Vector((XA, W / 2, H + 10)) + ax * e),
        'shell': (L, 0, H * 0.6),
        'sensor': tuple(Vector((XA, W / 2, H - 12)) + ax * (-2.0 * e)),
        'lid': (L, 0, -3.3 * e - LID_T / 2),
    }, root, a.anchors)
render(a.out, (w, h), a.samples, transparent=a.transparent)
if a.mask:
    led_mask_pass(a.mask, (w, h))
