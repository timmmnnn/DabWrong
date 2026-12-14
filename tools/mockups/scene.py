"""DabWrong product renders with Blender (bpy). Units: scene in metres, models in mm under a 0.001 root."""
import bpy, bmesh, math, sys, json, os
from mathutils import Vector, Matrix, Euler

HERE = os.path.dirname(os.path.abspath(__file__))
STL = os.path.join(HERE, "stl")

def hexrgb(h, a=1.0):
    h = h.lstrip('#')
    c = [int(h[i:i+2], 16) / 255 for i in (0, 2, 4)]
    lin = [x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4 for x in c]
    return (*lin, a)

LED = {  # firmware colours shown as brand hex (what the eye sees)
    'G': '#19E05A', 'B': '#0A5AFF', 'A': '#FF8A00', 'R': '#FF2A1F', 'C': '#00C8FF', 'P': '#B400FF', 'W': '#9a9a9a',
}

# ---------------------------------------------------------------- geometry constants (mirror the .scad)
L, W, H = 52.0, 28.4, 30.0
LID_T = 1.6
PX0, S_IN = 25.6, 24.4
ATOM_C = (PX0 + S_IN / 2, W / 2)
Z_SEAT = 20.0
ATOM_W, ATOM_H = 24.0, 13.8
TILT = 12.0
XA = 11.0


def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.device = 'CPU'
    sc.cycles.samples = 160
    sc.cycles.use_denoising = True
    try:
        sc.cycles.denoiser = 'OPENIMAGEDENOISE'
    except Exception:
        pass
    sc.cycles.max_bounces = 8
    sc.cycles.transmission_bounces = 8
    sc.cycles.glossy_bounces = 4
    sc.render.resolution_percentage = 100
    sc.render.image_settings.file_format = 'PNG'
    sc.render.image_settings.color_mode = 'RGBA'
    for vt in (os.environ.get('VT', 'Standard'), 'AgX'):
        try:
            sc.view_settings.view_transform = vt
            print('view transform', vt)
            break
        except Exception as ex:
            print('no', vt, ex)
    sc.view_settings.exposure = float(os.environ.get('EXPO', '-1.0'))
    sc.unit_settings.system = 'METRIC'
    root = bpy.data.objects.new("root", None)
    sc.collection.objects.link(root)
    root.scale = (0.001, 0.001, 0.001)
    return sc, root


def node_mat(name):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nt = m.node_tree
    p = nt.nodes.get('Principled BSDF')
    return m, nt, p


def set_in(p, key, val):
    if key in p.inputs:
        p.inputs[key].default_value = val


def mat_printed(name, color, rough=0.55, layer=0.2, bump=0.12):
    """Matte 3D-printed plastic with faint layer lines along local Z (mm)."""
    m, nt, p = node_mat(name)
    set_in(p, 'Base Color', hexrgb(color))
    set_in(p, 'Roughness', rough)
    set_in(p, 'Specular IOR Level', 0.45)
    tc = nt.nodes.new('ShaderNodeTexCoord')
    sep = nt.nodes.new('ShaderNodeSeparateXYZ')
    mul = nt.nodes.new('ShaderNodeMath'); mul.operation = 'MULTIPLY'; mul.inputs[1].default_value = 2 * math.pi / layer
    sn = nt.nodes.new('ShaderNodeMath'); sn.operation = 'SINE'
    noise = nt.nodes.new('ShaderNodeTexNoise'); noise.inputs['Scale'].default_value = 0.6
    add = nt.nodes.new('ShaderNodeMath'); add.operation = 'ADD'
    mix = nt.nodes.new('ShaderNodeMath'); mix.operation = 'MULTIPLY'; mix.inputs[1].default_value = 0.15
    b = nt.nodes.new('ShaderNodeBump'); b.inputs['Strength'].default_value = bump; b.inputs['Distance'].default_value = 0.02
    nt.links.new(tc.outputs['Object'], sep.inputs[0])
    nt.links.new(sep.outputs['Z'], mul.inputs[0])
    nt.links.new(mul.outputs[0], sn.inputs[0])
    nt.links.new(tc.outputs['Object'], noise.inputs['Vector'])
    nt.links.new(noise.outputs['Fac'], mix.inputs[0])
    nt.links.new(sn.outputs[0], add.inputs[0])
    nt.links.new(mix.outputs[0], add.inputs[1])
    nt.links.new(add.outputs[0], b.inputs['Height'])
    nt.links.new(b.outputs['Normal'], p.inputs['Normal'])
    return m


def mat_simple(name, color, rough=0.4, metal=0.0, coat=0.0, alpha=1.0):
    m, nt, p = node_mat(name)
    set_in(p, 'Base Color', hexrgb(color))
    set_in(p, 'Roughness', rough)
    set_in(p, 'Metallic', metal)
    set_in(p, 'Coat Weight', coat)
    return m


def mat_emit(name, color, strength):
    m, nt, p = node_mat(name)
    set_in(p, 'Base Color', hexrgb(color))
    set_in(p, 'Emission Color', hexrgb(color))
    set_in(p, 'Emission Strength', strength)
    set_in(p, 'Roughness', 0.3)
    return m


def mat_glass(name, tint='#ffffff', rough=0.0, ior=1.46):
    m, nt, p = node_mat(name)
    set_in(p, 'Base Color', hexrgb(tint))
    set_in(p, 'Roughness', rough)
    set_in(p, 'Transmission Weight', 1.0)
    set_in(p, 'IOR', ior)
    return m


def link(obj, parent=None):
    bpy.context.scene.collection.objects.link(obj)
    if parent is not None:
        obj.parent = parent
    return obj


def import_stl(name, parent, mat, bevel=0.45, smooth_angle=35):
    path = os.path.join(STL, name + ".stl")
    before = set(bpy.data.objects)
    bpy.ops.wm.stl_import(filepath=path)
    obj = [o for o in bpy.data.objects if o not in before][0]
    obj.name = name
    obj.parent = parent
    me = obj.data
    bm = bmesh.new(); bm.from_mesh(me)
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-4)
    bmesh.ops.dissolve_limit(bm, angle_limit=math.radians(0.5), verts=bm.verts, edges=bm.edges)
    bm.to_mesh(me); bm.free()
    if bevel:
        mod = obj.modifiers.new("bevel", 'BEVEL')
        mod.width = bevel
        mod.segments = 3
        mod.limit_method = 'ANGLE'
        mod.angle_limit = math.radians(50)
        mod.harden_normals = False
        mod.miter_outer = 'MITER_ARC'
    tri = obj.modifiers.new("tri", 'TRIANGULATE')
    for poly in me.polygons:
        poly.use_smooth = True
    try:
        me.set_sharp_from_angle(angle=math.radians(smooth_angle))
    except Exception:
        pass
    me.materials.append(mat)
    return obj


def rounded_box(name, sx, sy, sz, r, mat, parent, segs=4):
    bpy.ops.mesh.primitive_cube_add(size=1)
    o = bpy.context.active_object
    o.name = name
    o.scale = (sx, sy, sz)
    bpy.ops.object.transform_apply(scale=True)
    md = o.modifiers.new('bv', 'BEVEL'); md.width = r; md.segments = segs; md.limit_method = 'NONE'
    for poly in o.data.polygons:
        poly.use_smooth = True
    o.data.materials.append(mat)
    o.parent = parent
    return o


# ---------------------------------------------------------------- the device
def grid_from(spec):
    """spec: 25-char string row-major from top-left; '.' = off. Rows given top (far) to bottom (near)."""
    s = spec.replace(' ', '').replace('\n', '')
    assert len(s) == 25, s
    return [None if ch == '.' else ch for ch in s]


STATES = {
    'off':     grid_from('..... ..... ..... ..... .....'),
    'idle':    grid_from('..... ..... ..W.. ..... .....'),
    'heat':    grid_from('..... ..... ...BB BBBBB BBBBB'),
    'hot':     grid_from('..... RRRRR RRRRR RRRRR RRRRR'),
    'nearly':  grid_from('..... ..... ..... ...AA AAAAA'),
    'ready':   grid_from('GGGGG GGGGG GGGGG GGGGG GGGGG'),
    'dunk':    grid_from('CCCCC CCCCC CCCCC CCCCC CCCCC'),
    'headhot': grid_from('P...P ..... ..... BBBBB BBBBB'),
    'tick':    grid_from('..... ....G ...G. G.G.. .G...'),
}


def build_device(parent, shell_col='#121317', hood_col='#0A5AFF', lid_col=None, grid=None,
                 led_strength=2.2, exploded=0.0, cable=True):
    """Builds the assembled device under `parent` (mm space). exploded: mm spread for an exploded view."""
    dev = bpy.data.objects.new("device", None); link(dev, parent)
    shell_m = mat_printed('shell', shell_col)
    hood_m = mat_printed('hood', hood_col, rough=0.5)
    lid_m = mat_printed('lid', lid_col or shell_col)
    e = exploded
    sh = import_stl('shell', dev, shell_m)
    lid = import_stl('lid', dev, lid_m); lid.location.z = -3.3 * e
    hood = import_stl('hood', dev, hood_m, bevel=0.3)
    # hood moves out along the sensor axis
    ax = Vector((-math.sin(math.radians(TILT)), 0, math.cos(math.radians(TILT))))
    hood.location = ax * (1.0 * e)
    can_m = mat_simple('can', '#1b1c1f', rough=0.35, metal=0.9)
    pcb_m = mat_simple('pcb', '#1f3f9e', rough=0.45, coat=0.4)
    can = import_stl('can', dev, can_m, bevel=0.15)
    pcb = import_stl('pcb', dev, pcb_m, bevel=0.1)
    for o in (can, pcb):
        o.location = ax * (-2.0 * e)
    # lens disc at the top of the can
    lens_m = mat_simple('lens', '#0a0b0d', rough=0.05, coat=1.0)
    bpy.ops.mesh.primitive_cylinder_add(radius=2.2, depth=0.3, vertices=48)
    lens = bpy.context.active_object; lens.parent = dev; lens.data.materials.append(lens_m)
    # can top centre: frame origin (XA, W/2, H), axis -lens_recess
    rot = Matrix.Rotation(math.radians(-TILT), 4, 'Y')
    top = Vector((XA, W / 2, H)) + (rot @ Vector((0, 0, -0.8 - 1.2 - 0.15)))  # slightly under can top
    lens.location = top + Vector((0, 0, 1.25)) + ax * (-2.0 * e)
    lens.rotation_euler = (0, math.radians(-TILT), 0)

    # ---------- Atom Matrix
    atom = bpy.data.objects.new("atom", None); link(atom, dev)
    atom.location = (ATOM_C[0], ATOM_C[1], Z_SEAT + 1.6 * e)
    body_m = mat_simple('atom_body', '#16171b', rough=0.42, coat=0.2)
    body = rounded_box('atom_body', ATOM_W, ATOM_W, ATOM_H - 1.2, 1.4, body_m, atom)
    body.location = (0, 0, (ATOM_H - 1.2) / 2)
    # frosted face
    face_m, nt, p = node_mat('atom_face')
    set_in(p, 'Base Color', hexrgb('#1c1e23'))
    set_in(p, 'Roughness', 0.45)
    set_in(p, 'Coat Weight', 0.3)
    set_in(p, 'Coat Roughness', 0.2)
    face = rounded_box('atom_face', ATOM_W - 0.6, ATOM_W - 0.6, 1.4, 0.6, face_m, atom)
    face.location = (0, 0, ATOM_H - 1.2 + 0.5)
    # grid of LED windows
    pitch = 4.2
    off_m = mat_simple('led_off', '#24262b', rough=0.75)
    dot_m = mat_simple('led_dot', '#3c3f46', rough=0.3)
    mats = {}
    for i in range(25):
        r, c = divmod(i, 5)
        x = (c - 2) * pitch
        y = (2 - r) * pitch  # row 0 is far (+Y)
        col = grid[i] if grid else None
        if col:
            if col not in mats:
                mats[col] = mat_emit('led_' + col, LED[col], led_strength * (0.25 if col == 'W' else 1.0))
            m = mats[col]
            tile = rounded_box(f'led{i}', 3.4, 3.4, 0.12, 0.5, m, atom, segs=3)
            tile.location = (x, y, ATOM_H + 0.0)
        else:
            tile = rounded_box(f'led{i}', 3.4, 3.4, 0.1, 0.5, off_m, atom, segs=3)
            tile.location = (x, y, ATOM_H - 0.01)
            dot = rounded_box(f'dot{i}', 1.1, 1.1, 0.1, 0.2, dot_m, atom, segs=1)
            dot.location = (x, y, ATOM_H + 0.02)
    # USB-C plug + cable out of the end wall (+X)
    if cable:
        plug_m = mat_simple('plug', '#1b1c20', rough=0.5)
        steel = mat_simple('steel', '#c8c8c8', rough=0.25, metal=1.0)
        plug = rounded_box('plug', 14, 7.4, 4.6, 1.8, plug_m, dev)
        plug.location = (L + 5.0, W / 2, Z_SEAT + 3.0)
        boot = rounded_box('boot', 8, 4.8, 3.4, 1.2, plug_m, dev)
        boot.location = (L + 14.0, W / 2, Z_SEAT + 3.0)
        cu = bpy.data.curves.new('cable', 'CURVE'); cu.dimensions = '3D'
        cu.bevel_depth = 1.6; cu.bevel_resolution = 6
        sp = cu.splines.new('BEZIER'); sp.bezier_points.add(3)
        pts = [(L + 17, W / 2, Z_SEAT + 3), (L + 45, W / 2 + 4, Z_SEAT - 6), (L + 60, W / 2 + 25, -LID_T + 1.6),
               (L + 160, W / 2 - 20, -LID_T + 1.6)]
        for bp, co in zip(sp.bezier_points, pts):
            bp.co = co; bp.handle_left_type = bp.handle_right_type = 'AUTO'
        cob = bpy.data.objects.new('cable', cu); link(cob, dev)
        cob.data.materials.append(plug_m)
    return dev


def look_at(cam, target):
    d = Vector(target) - cam.location
    cam.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()


def add_camera(loc, target, lens=85, fstop=None, focus=None):
    cd = bpy.data.cameras.new('cam'); cd.lens = lens; cd.clip_start = 0.005
    cam = bpy.data.objects.new('cam', cd); link(cam)
    cam.location = loc
    look_at(cam, target)
    if fstop:
        cd.dof.use_dof = True
        cd.dof.aperture_fstop = fstop
        cd.dof.focus_distance = focus or (Vector(target) - Vector(loc)).length
    bpy.context.scene.camera = cam
    return cam


def area_light(name, loc, target, size, energy, color='#ffffff', shape='RECTANGLE', size_y=None):
    ld = bpy.data.lights.new(name, 'AREA'); ld.energy = energy; ld.size = size
    ld.color = hexrgb(color)[:3]
    if size_y:
        ld.shape = shape; ld.size_y = size_y
    lo = bpy.data.objects.new(name, ld); link(lo)
    lo.location = loc
    look_at(lo, target)
    return lo


def world(color='#ffffff', strength=0.3):
    w = bpy.data.worlds.new('w'); bpy.context.scene.world = w
    w.use_nodes = True
    bg = w.node_tree.nodes['Background']
    bg.inputs['Color'].default_value = hexrgb(color)
    bg.inputs['Strength'].default_value = strength


def sweep(color, rough=0.6, size=1.2, height=0.6, radius=0.18, z=0.0, y_back=0.25):
    """Seamless studio backdrop (cyclorama) in metres."""
    m = mat_simple('backdrop', color, rough=rough)
    bm = bmesh.new()
    prof = []
    n = 16
    for i in range(n + 1):  # floor then curve then wall, in Y-Z
        pass
    pts = [(-2.0, 0.0)]
    pts.append((y_back - radius, 0.0))
    for i in range(1, n):
        a = math.pi / 2 * i / n
        pts.append((y_back - radius + radius * math.sin(a), radius - radius * math.cos(a)))
    pts.append((y_back, radius))
    pts.append((y_back, height))
    rows = []
    for x in (-size, size):
        rows.append([bm.verts.new((x, y, z + zz)) for (y, zz) in pts])
    for j in range(len(pts) - 1):
        bm.faces.new((rows[0][j], rows[1][j], rows[1][j + 1], rows[0][j + 1]))
    me = bpy.data.meshes.new('sweep'); bm.to_mesh(me); bm.free()
    for p in me.polygons:
        p.use_smooth = True
    o = bpy.data.objects.new('sweep', me); link(o)
    me.materials.append(m)
    return o


def render(path, res=(1600, 1000), samples=None, transparent=False):
    sc = bpy.context.scene
    sc.render.resolution_x, sc.render.resolution_y = res
    if samples:
        sc.cycles.samples = samples
    sc.render.film_transparent = transparent
    sc.render.filepath = path
    bpy.ops.render.render(write_still=True)
    print("wrote", path)


def led_mask_pass(path, res):
    """Re-render with only the LED emitters visible, for a bloom mask."""
    for m in bpy.data.materials:
        if m.name.startswith('led_') and m.name not in ('led_off', 'led_dot'):
            continue
        p = m.node_tree.nodes.get('Principled BSDF')
        if p:
            for k, v in (('Base Color', (0, 0, 0, 1)), ('Emission Strength', 0.0), ('Transmission Weight', 0.0), ('Coat Weight', 0.0), ('Specular IOR Level', 0.0), ('Roughness', 1.0)):
                set_in(p, k, v)
            if 'Normal' in p.inputs:
                for l in list(p.inputs['Normal'].links):
                    m.node_tree.links.remove(l)
    for o in bpy.data.objects:
        if o.type == 'LIGHT':
            o.data.energy = 0
    if bpy.context.scene.world:
        bpy.context.scene.world.node_tree.nodes['Background'].inputs['Strength'].default_value = 0
    sc = bpy.context.scene
    sc.cycles.samples = 16
    sc.cycles.use_denoising = False
    render(path, res, 16)


def anchors_2d(points_mm, root, path):
    """Project named mm-space points (device frame) to pixel coords for labels."""
    from bpy_extras.object_utils import world_to_camera_view
    sc = bpy.context.scene
    bpy.context.view_layer.update()
    out = {}
    for k, p in points_mm.items():
        wp = root.matrix_world @ Vector(p)
        c = world_to_camera_view(sc, sc.camera, wp)
        out[k] = (c.x * sc.render.resolution_x, (1 - c.y) * sc.render.resolution_y)
    json.dump(out, open(path, 'w'), indent=1)
