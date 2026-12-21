"""The M5StickC Plus build in its printed stand, under a quartz banger.

The stand and the cap come from the committed print files in
hardware/housing/stickc-stand/stl/ (made from dabwrong_stickc_stand.scad with its
defaults), put back in their assembled pose. The StickC, the sensor and the rig are
simple stand-ins. The screen is drawn by stickc_screens.py, the same way the firmware
draws it.

Usage: python stickc.py --out build/stickc.png [--res 2000x1250] [--samples 200]
"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from scene import *
import argparse

ap = argparse.ArgumentParser(); ap.add_argument('--out')
ap.add_argument('--res', default='2000x1250'); ap.add_argument('--samples', type=int, default=200)
ap.add_argument('--fonts', default=os.path.join(HERE, 'fonts'))
ap.add_argument('--stand', default='#121317'); ap.add_argument('--cap', default='#0A5AFF')
a = ap.parse_args()

REPO = os.path.abspath(os.path.join(HERE, '..', '..'))
STAND_STL = os.path.join(REPO, 'hardware/housing/stickc-stand/stl')

# ---------------------------------------------------------------- stand geometry (mirror the .scad defaults)
BANGER_H, BEAM_LEN, STAND_TILT = 130.0, 60.0, 12.0
HOOD_H = 10.0
STICK_L, STICK_W, STICK_T = 48.0, 24.0, 13.5
LEAN, CX, BASE_T, SEAT_H = 20.0, 24.0, 6.0, 18.0
LENS_X = CX + 50
LENS_Z = BANGER_H - BEAM_LEN * math.cos(math.radians(STAND_TILT))
LFRAME = Matrix.Translation((LENS_X, 0, LENS_Z)) @ Matrix.Rotation(math.radians(STAND_TILT), 4, 'Y')
SFRAME = Matrix.Translation((CX, 0, BASE_T + SEAT_H)) @ Matrix.Rotation(math.radians(LEAN), 4, 'Y')

sc, root = reset()
sc.cycles.transmission_bounces = 16; sc.cycles.max_bounces = 16


def stl(name, mat):
    import scene
    keep, scene.STL = scene.STL, STAND_STL
    try:
        return import_stl(name, root, mat)
    finally:
        scene.STL = keep


stand_m = mat_printed('stand', a.stand)
cap_m = mat_printed('cap', a.cap)
stl('dabwrong_stickc_stand', stand_m)                  # exported in its assembled pose
cap = stl('dabwrong_stickc_cap', cap_m)                # exported hood rim down: undo cap_print()
cap.matrix_parent_inverse = Matrix.Identity(4)
cap.matrix_basis = LFRAME @ Matrix.Rotation(math.pi, 4, 'X') @ Matrix.Translation((0, 0, -HOOD_H))


def mm_obj(o, frame):
    """Parent a stand-in built in mm to root, placed by a stand frame."""
    o.parent = root
    o.matrix_parent_inverse = Matrix.Identity(4)
    o.matrix_basis = frame @ o.matrix_basis
    return o


# ---------------------------------------------------------------- StickC Plus stand-in (sframe: screen faces -x)
body_m = mat_simple('stick_body', '#E8641E', rough=0.45, coat=0.2)
face_m = mat_simple('stick_face', '#16171b', rough=0.12, coat=0.6)
key_m = mat_simple('stick_key', '#d9dce1', rough=0.5)
body = rounded_box('stick', STICK_T, STICK_W, STICK_L, 1.8, body_m, None)
body.location = (-STICK_T / 2, 0, STICK_L / 2); mm_obj(body, SFRAME)
face = rounded_box('stick_face', 0.6, STICK_W - 3.2, 33.0, 0.25, face_m, None)
face.location = (-STICK_T - 0.15, 0, 30.0); mm_obj(face, SFRAME)
key = rounded_box('button_a', 1.0, 11.0, 6.0, 0.4, key_m, None)
key.location = (-STICK_T - 0.2, 0, 7.5); mm_obj(key, SFRAME)
for name, y, z, lz in (('button_b', STICK_W / 2 + 0.3, 33.0, 7.0), ('power', -STICK_W / 2 - 0.3, 37.0, 5.0)):
    k = rounded_box(name, 3.0, 1.0, lz, 0.3, key_m, None)
    k.location = (-STICK_T / 2 - 2.0, y, z); mm_obj(k, SFRAME)

# the screen, drawn like the firmware: ready, a full green glass
from PIL import Image
import stickc_screens as ss
from atoms3_screens import load
fonts = (load(a.fonts, 'JetBrains Mono', 700, 48), load(a.fonts, 'Unbounded', 800, 14), load(a.fonts, 'Figtree', 600, 14))
os.makedirs(os.path.join(HERE, 'build'), exist_ok=True)
scr_png = os.path.join(HERE, 'build', 'stickc-screen.png')
ss.glass(fonts, 260, bat=82).resize((ss.W * 4, ss.H * 4), Image.NEAREST).save(scr_png)
scr_m, nt, p = node_mat('stick_screen')
tex = nt.nodes.new('ShaderNodeTexImage'); tex.image = bpy.data.images.load(scr_png)
set_in(p, 'Base Color', (0, 0, 0, 1)); set_in(p, 'Roughness', 0.6); set_in(p, 'Specular IOR Level', 0.0)
nt.links.new(tex.outputs['Color'], p.inputs['Emission Color'])
set_in(p, 'Emission Strength', 1.0)
SW, SH = 14.2, 25.3            # 1.14" panel, 135 x 240
bpy.ops.mesh.primitive_plane_add(size=1)
scr = bpy.context.active_object; scr.name = 'stick_screen'
scr.data.materials.append(scr_m)
scr.scale = (SH, SW, 1)
scr.rotation_euler = (0, math.radians(-90), 0)      # face -x: local x goes up, y stays y
bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
# seen from the front (-x), right is -y and up is +z
for loop in scr.data.uv_layers.active.data:
    loop.uv = (1 - loop.uv[1], loop.uv[0])
scr.location = (-STICK_T - 0.46, 0, 31.5); mm_obj(scr, SFRAME)

# ---------------------------------------------------------------- sensor stand-in (lframe), mostly hidden in the tower
pcb_m = mat_simple('pcb', '#1f6b3a', rough=0.5)
can_m = mat_simple('can', '#0d0d0f', rough=0.35)
lens_m = mat_simple('lens', '#3a3f46', rough=0.05, metal=0.3)
bpy.ops.mesh.primitive_cylinder_add(radius=4.45, depth=20, vertices=48, location=(0, 0, -10))
can = bpy.context.active_object; can.data.materials.append(can_m); mm_obj(can, LFRAME)
bpy.ops.mesh.primitive_cylinder_add(radius=2.2, depth=0.3, vertices=48, location=(0, 0, 0.1))
lens = bpy.context.active_object; lens.data.materials.append(lens_m); mm_obj(lens, LFRAME)

# Grove plug and cable from the StickC's bottom end, down into the groove in the base
plug_m = mat_simple('plug', '#f1f2f4', rough=0.5)
cable_m = mat_simple('cable', '#24262b', rough=0.6)
plug = rounded_box('grove_plug', 6.0, 9.0, 8.0, 0.6, plug_m, None)
plug.location = (-STICK_T / 2, 0, -4.2); mm_obj(plug, SFRAME)
start = SFRAME @ Vector((-STICK_T / 2, 0, -8.0))
pts = [start, start + Vector((-1.5, 0, -4.0)), Vector((15.0, 0, 6.0)), Vector((20.0, 0, 3.3)),
       Vector((46.0, 0, 3.3)), Vector((55.0, 0, 6.0))]
cu = bpy.data.curves.new('cable', 'CURVE'); cu.dimensions = '3D'
cu.bevel_depth = 1.3; cu.bevel_resolution = 4
sp = cu.splines.new('NURBS'); sp.points.add(len(pts) - 1)
for i, q in enumerate(pts):
    sp.points[i].co = (*q, 1)
sp.use_endpoint_u = True; sp.order_u = 3
cob = bpy.data.objects.new('cable', cu); link(cob, root); cob.data.materials.append(cable_m)

# ---------------------------------------------------------------- banger and rig, in metres, beam end on the banger floor
glass = mat_glass('glass', '#f4f8ff', rough=0.0, ior=1.5)
quartz = mat_glass('quartz', '#ffffff', rough=0.02, ior=1.46)
frost = mat_glass('frost', '#ffffff', rough=0.35, ior=1.46)


def tube(name, r, depth, loc, rot=(0, 0, 0), mat=None, thick=0.0018, cap_bottom=True, cap_top=False, verts=96):
    bpy.ops.mesh.primitive_cylinder_add(radius=r, depth=depth, vertices=verts, location=loc, rotation=rot)
    o = bpy.context.active_object; o.name = name
    me = o.data
    bm = bmesh.new(); bm.from_mesh(me)
    rm = [f for f in bm.faces if (f.normal.z > 0.9 and not cap_top) or (f.normal.z < -0.9 and not cap_bottom)]
    bmesh.ops.delete(bm, geom=rm, context='FACES')
    bm.to_mesh(me); bm.free()
    s = o.modifiers.new('s', 'SOLIDIFY'); s.thickness = thick; s.offset = -1
    b = o.modifiers.new('b', 'BEVEL'); b.width = thick * 0.45; b.segments = 3; b.limit_method = 'ANGLE'
    sub = o.modifiers.new('ss', 'SUBSURF'); sub.levels = 1; sub.render_levels = 2
    for q in me.polygons: q.use_smooth = True
    me.materials.append(mat or glass)
    return o


beam_end = LFRAME @ Vector((0, 0, BEAM_LEN))
bx, bottom = beam_end.x * 0.001, beam_end.z * 0.001
tube('banger', 0.0125, 0.030, (bx, 0, bottom + 0.015), mat=quartz, thick=0.0025)
bpy.ops.mesh.primitive_cylinder_add(radius=0.0123, depth=0.004, vertices=96, location=(bx, 0, bottom + 0.002))
fl = bpy.context.active_object; fl.data.materials.append(frost)
bv = fl.modifiers.new('b', 'BEVEL'); bv.width = 0.0012; bv.segments = 4
for q in fl.data.polygons: q.use_smooth = True
arm_len = 0.075
tube('arm', 0.0072, arm_len, (bx + 0.0125 + arm_len / 2 - 0.002, 0, bottom + 0.010), rot=(0, math.pi / 2, 0), mat=quartz, thick=0.0016, cap_bottom=False)
rx = bx + 0.0125 + arm_len + 0.032
tube('body', 0.034, 0.105, (rx, 0.004, 0.0525), mat=glass, thick=0.003, cap_bottom=True)
tube('neck', 0.016, 0.095, (rx, 0.004, 0.105 + 0.0475), mat=glass, thick=0.0022, cap_bottom=False)
tube('joint', 0.0095, 0.038, (rx - 0.034 - 0.012, 0.004, bottom + 0.010), rot=(0, math.pi / 2, 0), mat=glass, thick=0.002, cap_bottom=False)
water = mat_glass('water', '#e6f2f2', rough=0.0, ior=1.33)
bpy.ops.mesh.primitive_cylinder_add(radius=0.0305, depth=0.03, vertices=96, location=(rx, 0.004, 0.0185))
wo = bpy.context.active_object; wo.data.materials.append(water)
for q in wo.data.polygons: q.use_smooth = True

# ---------------------------------------------------------------- studio, lights, camera (dark, like the rig shot)
sweep('#1d2026', rough=0.55, size=2, height=1.0, radius=0.3, y_back=0.45)
world('#1a1f2a', 0.02)
tgt = (0.06, 0, 0.065)
area_light('key', (-0.35, -0.35, 0.45), tgt, 0.5, 7)
area_light('rimL', (-0.35, 0.35, 0.25), tgt, 0.25, 10, color='#b9d0ff')
area_light('rimR', (0.35, 0.30, 0.22), tgt, 0.25, 9, color='#b9d0ff')
area_light('strip', (0.0, 0.40, 0.30), tgt, 0.6, 6, size_y=0.05)
area_light('fill', (-0.3, -0.2, 0.10), tgt, 0.3, 1.5)
add_camera((-0.15, -0.19, 0.15), (0.074, 0.004, 0.073), lens=31, fstop=16)
w, h = map(int, a.res.split('x'))
render(a.out, (w, h), a.samples)
