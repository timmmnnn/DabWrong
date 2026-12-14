import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from scene import *
import argparse
ap = argparse.ArgumentParser(); ap.add_argument('--out'); ap.add_argument('--mask')
ap.add_argument('--res', default='1600x1000'); ap.add_argument('--samples', type=int, default=200)
ap.add_argument('--state', default='ready'); ap.add_argument('--theme', default='dark')
a = ap.parse_args()
sc, root = reset()
sc.cycles.transmission_bounces = 16; sc.cycles.max_bounces = 16
# device: put the sensor exit point at world x=0
root.location = (-XA * 0.001, -W / 2 * 0.001, LID_T * 0.001)
build_device(root, grid=STATES[a.state])
dark = a.theme == 'dark'

glass = mat_glass('glass', '#f4f8ff', rough=0.0, ior=1.5)
quartz = mat_glass('quartz', '#ffffff', rough=0.02, ior=1.46)
frost = mat_glass('frost', '#ffffff', rough=0.35, ior=1.46)

def tube(name, r, depth, loc, rot=(0, 0, 0), mat=None, thick=0.0018, cap_bottom=True, cap_top=False, verts=96):
    bpy.ops.mesh.primitive_cylinder_add(radius=r, depth=depth, vertices=verts, location=loc, rotation=rot)
    o = bpy.context.active_object; o.name = name
    me = o.data
    bm = bmesh.new(); bm.from_mesh(me)
    # remove caps as asked (top: +z local, bottom: -z local)
    rm = []
    for f in bm.faces:
        n = f.normal
        if n.z > 0.9 and not cap_top: rm.append(f)
        if n.z < -0.9 and not cap_bottom: rm.append(f)
    bmesh.ops.delete(bm, geom=rm, context='FACES')
    bm.to_mesh(me); bm.free()
    s = o.modifiers.new('s', 'SOLIDIFY'); s.thickness = thick; s.offset = -1
    b = o.modifiers.new('b', 'BEVEL'); b.width = thick * 0.45; b.segments = 3; b.limit_method = 'ANGLE'
    sub = o.modifiers.new('ss', 'SUBSURF'); sub.levels = 1; sub.render_levels = 2
    for p in me.polygons: p.use_smooth = True
    me.materials.append(mat or glass)
    return o

# banger: 25 mm OD bucket, axis vertical, bottom 6 cm above the lens, offset along the beam
lens_z = (LID_T + H - 0.8) * 0.001
dz = 0.060
bx = -dz * math.tan(math.radians(TILT))
bottom = lens_z + dz
tube('banger', 0.0125, 0.030, (bx, 0, bottom + 0.015), mat=quartz, thick=0.0025)
# thick flat floor
bpy.ops.mesh.primitive_cylinder_add(radius=0.0123, depth=0.004, vertices=96, location=(bx, 0, bottom + 0.002))
fl = bpy.context.active_object; fl.data.materials.append(frost)
bv = fl.modifiers.new('b', 'BEVEL'); bv.width = 0.0012; bv.segments = 4
for p in fl.data.polygons: p.use_smooth = True
# horizontal arm from the bucket to the rig's joint
arm_len = 0.075
tube('arm', 0.0072, arm_len, (bx - 0.0125 - arm_len / 2 + 0.002, 0, bottom + 0.010), rot=(0, math.pi / 2, 0), mat=quartz, thick=0.0016, cap_bottom=False)
# rig body
rx = bx - 0.0125 - arm_len - 0.032
tube('body', 0.034, 0.105, (rx, 0.004, 0.0525), mat=glass, thick=0.003, cap_bottom=True)
tube('neck', 0.016, 0.095, (rx, 0.004, 0.105 + 0.0475), mat=glass, thick=0.0022, cap_bottom=False)
tube('joint', 0.0095, 0.038, (rx + 0.034 + 0.012, 0.004, bottom + 0.010), rot=(0, math.pi / 2, 0), mat=glass, thick=0.002, cap_bottom=False)
tube('downstem', 0.006, 0.07, (rx + 0.012, 0.004, 0.06), rot=(0, -0.55, 0), mat=glass, thick=0.0015, cap_bottom=False)
# water
water = mat_glass('water', '#e6f2f2', rough=0.0, ior=1.33)
bpy.ops.mesh.primitive_cylinder_add(radius=0.0305, depth=0.03, vertices=96, location=(rx, 0.004, 0.0185))
wo = bpy.context.active_object; wo.data.materials.append(water)
for p in wo.data.polygons: p.use_smooth = True

# surface + backdrop
if dark:
    sweep('#1d2026', rough=0.55, size=2, height=1.0, radius=0.3, y_back=0.45)
    world('#1a1f2a', 0.02)
else:
    sweep('#eceef1', rough=0.6, size=2, height=1.0, radius=0.3, y_back=0.45)
    world('#ffffff', 0.05)
tgt = (rx / 2 + 0.01, 0, 0.06)
area_light('key', (-0.35, -0.35, 0.45), tgt, 0.5, 7 if dark else 7)
area_light('rimL', (-0.35, 0.35, 0.25), tgt, 0.25, 10 if dark else 4, color='#b9d0ff')
area_light('rimR', (0.35, 0.30, 0.22), tgt, 0.25, 9 if dark else 4, color='#b9d0ff')
area_light('strip', (0.0, 0.40, 0.30), tgt, 0.6, 6 if dark else 3, size_y=0.05)
area_light('fill', (0.3, -0.35, 0.12), tgt, 0.3, 1.2)
add_camera((0.14, -0.31, 0.125), (-0.03, 0, 0.058), lens=50, fstop=16)
w, h = map(int, a.res.split('x'))
render(a.out, (w, h), a.samples)
if a.mask:
    led_mask_pass(a.mask, (w, h))
