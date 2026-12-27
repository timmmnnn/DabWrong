"""Pictures of every board DabWrong runs on: the hero, the board line-up and the social preview.

The shell and the StickC stand come from the committed print files in hardware/housing/, put
back in their assembled pose. The boards are stand-ins built here to M5Stack's sizes. Their
screens are drawn by atoms3_screens.py and stickc_screens.py, the same way the firmware
draws them. trace.cpp does the rendering, so this needs only a C++ compiler, Pillow and numpy.

Usage: python family.py OUT_DIR [--only hero-light,boards,...] [--samples 600] [--fonts DIR]
"""
import argparse
import math
import os
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
MOCK = os.path.dirname(HERE)
REPO = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
sys.path.insert(0, MOCK)
import atoms3_screens as s3  # noqa: E402
import stickc_screens as sc  # noqa: E402

BLACK, WHITE = (18, 19, 23), (244, 246, 248)
GREY, SOFT = (96, 102, 112), (170, 176, 188)


def lin(h):
    c = np.array([int(h.lstrip('#')[i:i + 2], 16) for i in (0, 2, 4)]) / 255
    return np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)


# ---------------------------------------------------------------- transforms (mm)
def T(x, y, z):
    m = np.eye(4); m[:3, 3] = x, y, z; return m


def R(axis, deg):
    a = math.radians(deg); c, s = math.cos(a), math.sin(a); m = np.eye(4)
    i, j = {'x': (1, 2), 'y': (2, 0), 'z': (0, 1)}[axis]
    m[i, i] = m[j, j] = c; m[i, j] = -s; m[j, i] = s
    return m


def flip_z(h):
    m = np.eye(4); m[2, 2] = -1; m[2, 3] = h; return m


# ---------------------------------------------------------------- scene
class Scene:
    def __init__(self):
        self.tris, self.mats, self.lights, self.tex = [], [], [], []

    def mat(self, base, rough=.5, metal=0, spec=1, bevel=0, grain=0, emit=(0, 0, 0), tex=-1):
        base = lin(base) if isinstance(base, str) else base
        self.mats.append((*base, rough, metal, spec, bevel, grain, *emit, tex))
        return len(self.mats) - 1

    def screen(self, img, strength=1.0):
        a = np.asarray(img.convert('RGB')).astype(np.float32) / 255
        a = np.where(a <= 0.04045, a / 12.92, ((a + 0.055) / 1.055) ** 2.4)
        self.tex.append(a.astype(np.float32))
        m = self.mat((.004, .004, .005), rough=.12, emit=(strength,) * 3, tex=len(self.tex) - 1)
        return m, a.reshape(-1, 3).mean(0) * strength

    def add(self, v, mat, frame=np.eye(4), smooth=40, uv=None):
        """v: triangles, (n, 3, 3) in mm."""
        v = v @ frame[:3, :3].T + frame[:3, 3]
        fn = np.cross(v[:, 1] - v[:, 0], v[:, 2] - v[:, 0])
        keep = np.linalg.norm(fn, axis=1) > 1e-9
        v, fn = v[keep], fn[keep]
        uv = np.zeros((len(v), 6)) if uv is None else uv[keep]
        fu = fn / np.linalg.norm(fn, axis=1, keepdims=True)
        n = np.repeat(fu[:, None], 3, 1)
        if smooth:
            keys = np.round(v.reshape(-1, 3) * 500).astype(np.int64)
            _, inv = np.unique(keys, axis=0, return_inverse=True)
            inv = inv.reshape(-1); order = np.argsort(inv); cos = math.cos(math.radians(smooth))
            face = np.arange(len(inv)) // 3
            for grp in np.split(order, np.flatnonzero(np.diff(inv[order])) + 1):
                f = face[grp]; ok = (fu[f] @ fu[f].T) > cos
                s = ok @ fn[f]
                n[f, grp % 3] = s / np.linalg.norm(s, axis=1, keepdims=True)
        self.tris.append((v, n, uv, np.full(len(v), mat)))

    def light(self, pos, target, w, h, power, color='#ffffff'):
        p, t = np.array(pos, float), np.array(target, float)
        d = t - p; d /= np.linalg.norm(d)
        u = np.cross(d, (0, 0, 1)); u /= np.linalg.norm(u); v = np.cross(d, u)
        if np.dot(np.cross(u, v), d) < 0:
            v = -v
        e = lin(color) * power * 1e4 / (w * h)
        self.lights.append((*(p - u * w / 2 - v * h / 2), *(u * w), *(v * h), *e, 0))

    def glow(self, frame, w, h, rgb):
        """Light a screen or LED grid throws on what is round it."""
        o = frame @ np.array([-w / 2, -h / 2, .35, 1])
        u, v = frame[:3, 0] * w, frame[:3, 1] * h
        self.lights.append((*o[:3], *u, *v, *rgb, 1))

    def render(self, name, size, cam, samples, env=.05, work='build'):
        os.makedirs(work, exist_ok=True)
        exe = os.path.join(work, 'trace')
        src = os.path.join(HERE, 'trace.cpp')
        if not os.path.exists(exe) or os.path.getmtime(exe) < os.path.getmtime(src):
            subprocess.run([os.environ.get('CXX', 'c++'), '-O3', '-march=native', '-ffast-math', '-std=c++17',
                            '-pthread', src, '-o', exe], check=True)
        W, H = size
        v, n, uv, m = (np.concatenate([t[i] for t in self.tris]) for i in range(4))
        rec = np.zeros(len(v), dtype=[('f', '<f4', 24), ('i', '<i4', 2)])
        rec['f'] = np.concatenate([v.reshape(-1, 9), n.reshape(-1, 9), uv], 1); rec['i'][:, 0] = m
        pos, tgt, fov = np.array(cam['pos'], float), np.array(cam['at'], float), cam['fov']
        f = tgt - pos; dist = np.linalg.norm(f); f /= dist
        r = np.cross(f, (0, 0, 1)); r /= np.linalg.norm(r); u = np.cross(r, f)
        k = math.tan(math.radians(fov) / 2)
        with open(f'{work}/{name}.scene', 'wb') as o:
            o.write(np.array([len(v), len(self.mats), len(self.lights), len(self.tex)], '<i4').tobytes())
            o.write(np.array([*pos, *(r * k), *(u * k * H / W), *f, dist, cam.get('aperture', 0)], '<f4').tobytes())
            o.write(np.array([env] * 3 if np.isscalar(env) else env, '<f4').tobytes())
            o.write(rec.tobytes())
            for q in self.mats:
                o.write(np.array(q[:11], '<f4').tobytes() + np.array(q[11:], '<i4').tobytes())
            for q in self.lights:
                o.write(np.array(q[:12], '<f4').tobytes() + np.array(q[12:], '<i4').tobytes())
            for x in self.tex:
                o.write(np.array([x.shape[1], x.shape[0]], '<i4').tobytes() + x.astype('<f4').tobytes())
        subprocess.run([exe, f'{work}/{name}.scene', f'{work}/{name}.bin', str(W), str(H), str(samples)], check=True)
        a = np.fromfile(f'{work}/{name}.bin', '<f4').reshape(H, W, 14)
        os.remove(f'{work}/{name}.scene')
        return develop(a, cam.get('exposure', 1), cam.get('bloom', 1))


def box_blur(a, r):
    for ax in (0, 1):
        p = np.pad(a, [(r + 1, r) if i == ax else (0, 0) for i in range(a.ndim)], mode='edge').cumsum(ax, dtype=np.float64)
        hi = np.take(p, range(2 * r + 1, p.shape[ax]), ax); lo = np.take(p, range(0, p.shape[ax] - 2 * r - 1), ax)
        a = ((hi - lo) / (2 * r + 1)).astype(np.float32)
    return a


def denoise(a):
    """Edge-aware smoothing of the light only, guided by the colours, normals and noise level."""
    col, alb, nrm, var = a[..., :3], a[..., 6:9], a[..., 9:12], a[..., 13]
    base = alb + .03
    x = (col - a[..., 3:6]) / base
    v = box_blur(var / (base.mean(-1) ** 2), 2)
    ker = np.array([1, 4, 6, 4, 1]) / 16
    for step in (1, 2, 4):
        lum = x.mean(-1); acc = np.zeros_like(x); wsum = np.zeros_like(v); vacc = np.zeros_like(v)
        for i in range(-2, 3):
            for j in range(-2, 3):
                s = lambda q: np.roll(q, (i * step, j * step), (0, 1))  # noqa: E731
                w = ker[i + 2] * ker[j + 2]
                w = w * np.exp(-np.abs(s(lum) - lum) / (3.0 * np.sqrt(np.maximum(v, 0)) + 1e-4))
                w = w * np.maximum((s(nrm) * nrm).sum(-1), 0) ** 64
                w = w * np.exp(-np.abs(s(alb) - alb).sum(-1) / .02)
                acc += s(x) * w[..., None]; wsum += w; vacc += s(v) * w * w
        ok = wsum > 1e-4; q = np.maximum(wsum, 1e-4)
        x = np.where(ok[..., None], acc / q[..., None], x); v = np.where(ok, vacc / q ** 2, v)
    return x * base + a[..., 3:6]


def srgb(x):
    x = np.clip(x, 0, 1)
    return np.where(x <= .0031308, 12.92 * x, 1.055 * x ** (1 / 2.4) - .055)


def develop(a, exposure, bloom):
    x = denoise(a) * exposure
    W = a.shape[1]
    if bloom:                                   # screens and lights glow a little
        led = a[..., 3:6]
        g = sum(box_blur(box_blur(led, max(1, round(W * r))), max(1, round(W * r))) * k
                for r, k in ((.004, .10), (.014, .07), (.04, .05)))
        x = x + g * bloom
    k = .82                                     # soft shoulder above k, so whites don't clip hard
    x = np.where(x > k, k + (1 - k) * (1 - np.exp(-(x - k) / (1 - k))), x)
    dith = np.random.default_rng(1).random(x.shape) - .5
    return Image.fromarray(np.clip(srgb(x) * 255 + dith, 0, 255).astype(np.uint8), 'RGB')


# ---------------------------------------------------------------- shapes, triangles in mm
def stl(path):
    v = [[float(q) for q in line.split()[1:]] for line in open(os.path.join(REPO, 'hardware/housing', path))
         if line.strip().startswith('vertex')]
    return np.array(v).reshape(-1, 3, 3)


def outline(w, d, r, seg=10):
    pts = []
    for cx, cy, a0 in ((1, 1, 0), (-1, 1, 90), (-1, -1, 180), (1, -1, 270)):
        for i in range(seg + 1):
            a = math.radians(a0 + 90 * i / seg)
            pts.append((cx * (w / 2 - r) + r * math.cos(a), cy * (d / 2 - r) + r * math.sin(a)))
    return np.array(pts)


def prism(w, d, h, rc, re=.6, seg=5):
    """A block standing on z = 0 with corner radius rc and rounded top and bottom edges re."""
    loops = []
    for i in range(seg + 1):
        a = math.pi / 2 * i / seg; loops.append((re * (1 - math.sin(a)), re * (1 - math.cos(a))))
    prof = loops + [(q, h - z) for q, z in reversed(loops)]
    rings = [np.c_[outline(w - 2 * q, d - 2 * q, max(rc - q, .05)), np.full(44, z)] for q, z in prof]
    t = []
    for a, b in zip(rings, rings[1:]):
        for i in range(44):
            j = (i + 1) % 44; t += [(a[i], a[j], b[j]), (a[i], b[j], b[i])]
    for ring, sgn in ((rings[0], -1), (rings[-1], 1)):
        c = ring.mean(0)
        for i in range(44):
            j = (i + 1) % 44; t.append((c, ring[i], ring[j]) if sgn > 0 else (c, ring[j], ring[i]))
    return np.array(t)


def quad(w, h):
    a, b, c, d = (-w / 2, -h / 2, 0), (w / 2, -h / 2, 0), (w / 2, h / 2, 0), (-w / 2, h / 2, 0)
    return np.array([(a, b, c), (a, c, d)], float), np.array([(0, 1, 1, 1, 1, 0), (0, 1, 1, 0, 0, 0)], float)


def cyl(r, h, seg=48):
    p = [(r * math.cos(2 * math.pi * i / seg), r * math.sin(2 * math.pi * i / seg)) for i in range(seg)]
    t = []
    for i in range(seg):
        (a, b), (c, d) = p[i], p[(i + 1) % seg]
        t += [((a, b, 0), (c, d, 0), (c, d, h)), ((a, b, 0), (c, d, h), (a, b, h)), ((0, 0, h), (a, b, h), (c, d, h))]
    return np.array(t, float)


def hose(pts, r, seg=16, n=14):
    """A cable through pts."""
    P = np.array([pts[0], *pts, pts[-1]], float); c = []
    for i in range(1, len(P) - 2):
        for k in range(n):
            t = k / n; a, b, q, d = P[i - 1:i + 3]
            c.append(.5 * (2 * b + (q - a) * t + (2 * a - 5 * b + 4 * q - d) * t * t + (3 * b - a - 3 * q + d) * t ** 3))
    c = np.array([*c, P[-2]]); rings = []; up = np.array([0, 0, 1.])
    for i in range(len(c)):
        d = c[min(i + 1, len(c) - 1)] - c[max(i - 1, 0)]; d /= np.linalg.norm(d)
        u = np.cross(d, up if abs(d[2]) < .95 else (1, 0, 0)); u /= np.linalg.norm(u); w = np.cross(u, d)
        rings.append([c[i] + r * (math.cos(2 * math.pi * k / seg) * u + math.sin(2 * math.pi * k / seg) * w) for k in range(seg)])
    t = []
    for a, b in zip(rings, rings[1:]):
        for i in range(seg):
            j = (i + 1) % seg; t += [(a[i], a[j], b[j]), (a[i], b[j], b[i])]
    return np.array(t)


def sweep(back=420, r=260, half=1600, front=-900, height=1200):
    pts = [(front, 0), (back - r, 0)] + [(back - r + r * math.sin(a), r - r * math.cos(a)) for a in np.linspace(.03, math.pi / 2, 40)] + [(back, height)]
    t = []
    for (y0, z0), (y1, z1) in zip(pts, pts[1:]):
        a, b, c, d = (-half, y0, z0), (half, y0, z0), (half, y1, z1), (-half, y1, z1)
        t += [(a, b, c), (a, c, d)]
    return np.array(t, float)


# ---------------------------------------------------------------- the boards
GREEN = (0x19, 0xE0, 0x5A)


def led_grid(cells=25 * 'G', px=600, face=20.6, pitch=4.2, tile=3.5):
    """The Atom Matrix's 5 x 5 LEDs behind their diffuser, all green: ready."""
    y, x = np.mgrid[0:px, 0:px]; mm = face / px
    out = np.zeros((px, px, 3), np.float32)
    for i, c in enumerate(cells):
        r, q = divmod(i, 5)
        cx, cy = face / 2 + (q - 2) * pitch, face / 2 + (r - 2) * pitch
        dx, dy = np.abs(x * mm + mm / 2 - cx), np.abs(y * mm + mm / 2 - cy)
        e = np.hypot(np.maximum(dx - tile / 2 + .6, 0), np.maximum(dy - tile / 2 + .6, 0)) - .6
        k = np.clip(.5 - e / mm / 2, 0, 1)
        rgb = np.array(GREEN if c == 'G' else (42, 45, 53)) / 255
        hot = .62 + .38 * np.exp(-(dx ** 2 + dy ** 2) / 2.2) if c == 'G' else 1
        lit = rgb * np.asarray(hot)[..., None] + (.35 * np.exp(-(dx ** 2 + dy ** 2) / 1.1)[..., None] if c == 'G' else 0)
        out += k[..., None] * np.minimum(lit, 1)
    return Image.fromarray((np.clip(out, 0, 1) * 255).astype(np.uint8), 'RGB')


def fonts_for(d, sizes):
    return tuple(s3.load(d, f, w, s) for (f, w), s in zip((('JetBrains Mono', 700), ('Unbounded', 800), ('Figtree', 600)), sizes))


def atom_matrix(s, frame):
    body = s.mat('#17181c', rough=.42)
    s.add(prism(24, 24, 12.6, 1.6, .5), body, frame)
    s.add(prism(23.6, 23.6, 1.4, 1.4, .45), s.mat('#101114', rough=.22), frame @ T(0, 0, 12.5))
    m, avg = s.screen(led_grid(), 1.5)
    q, uv = quad(20.6, 20.6); f = frame @ T(0, 0, 13.93)
    s.add(q, m, f, 0, uv); s.glow(f, 20.6, 20.6, avg * 1.2)


def atom_s3(s, frame, fonts, img=None):
    white = s.mat('#e9ebee', rough=.38)
    s.add(prism(24, 24, 7.4, 3.6, .35), white, frame)
    s.add(prism(24, 24, 5.4, 3.6, .8), white, frame @ T(0, 0, 7.5))
    s.add(prism(17.2, 17.2, .3, .8, .1), s.mat('#08090b', rough=.1), frame @ T(0, 0, 12.75))
    img = img or s3.ring(fonts, 260)
    m, avg = s.screen(img.resize((768, 768), Image.NEAREST), 1.15)
    q, uv = quad(15.2, 15.2); f = frame @ T(0, 0, 13.08)
    s.add(q, m, f, 0, uv); s.glow(f, 15.2, 15.2, avg)
    usb = frame @ T(12.02, 0, 3.6) @ R('y', 90)
    s.add(prism(3.2, 9.0, .2, 1.5, .05), s.mat('#0b0c0e', rough=.4), usb)


def stickc(s, frame, fonts, img=None):
    """The StickC Plus standing up: bottom end at z = 0, screen facing -x, back at x = 0."""
    L, W, D = 48.0, 24.0, 13.5
    up = frame @ T(-D / 2, 0, 0)
    s.add(prism(D, W, L, 2.2, 1.6), s.mat('#ea5f16', rough=.4), up)
    face = frame @ T(-D, 0, 0) @ R('y', -90) @ R('z', -90)          # x right, y up, z out of the screen
    s.add(prism(20.6, 33.6, .5, 1.2, .2), s.mat('#0b0c0f', rough=.1), face @ T(0, 30.2, -.15))
    img = img or sc.glass(fonts, 260, bat=82)
    m, avg = s.screen(img.resize((sc.W * 5, sc.H * 5), Image.NEAREST), 1.15)
    q, uv = quad(14.2, 25.3); f = face @ T(0, 31.0, .4)
    s.add(q, m, f, 0, uv); s.glow(f, 14.2, 25.3, avg)
    key = s.mat('#d5d8dd', rough=.45)
    s.add(prism(11.5, 6.2, 1.0, 1.4, .4), key, face @ T(0, 7.6, -.1))
    s.add(prism(2.6, 7.5, .9, .8, .3), key, frame @ T(-D / 2, -W / 2 + .1, 33) @ R('x', 90) @ R('z', 0))
    s.add(prism(2.6, 5.5, .9, .8, .3), key, frame @ T(-D / 2, W / 2 - .1, 37) @ R('x', -90))


# ---------------------------------------------------------------- the builds
SHELL_W, SHELL_H, TILT = 28.4, 30.0, 12.0


def shell(s, frame, board, fonts, shell_col='#1b1c21', hood_col='#0A5AFF', cable=True):
    """The printed shell with a board in its pocket. Origin: the middle of the shell on the desk."""
    f = frame @ T(-26, -SHELL_W / 2, 1.6)
    p = s.mat(shell_col, rough=.62, bevel=.55, grain=.05)
    s.add(stl('stl/dabwrong_shell.stl'), p, f @ flip_z(SHELL_H))
    s.add(stl('stl/dabwrong_lid.stl'), p, f @ T(0, 0, -1.6))
    ax = f @ T(11, SHELL_W / 2, SHELL_H) @ R('y', -TILT)
    s.add(stl('stl/dabwrong_hood.stl'), s.mat(hood_col, rough=.5, bevel=.35, grain=.04), ax @ T(0, 0, -2.5) @ flip_z(12.5))
    s.add(cyl(4.05, 20), s.mat('#1b1c1f', rough=.35), ax @ T(0, 0, -20.8))
    s.add(cyl(2.3, .3), s.mat('#3a3f46', rough=.06), ax @ T(0, 0, -.8))
    b = f @ T(25.6 + 12.2, SHELL_W / 2, 20)
    atom_matrix(s, b) if board == 'matrix' else atom_s3(s, b, fonts)
    if cable:
        c = s.mat('#1b1c20', rough=.5)
        s.add(prism(4.6, 9, 13, 2, .6), c, f @ T(51, SHELL_W / 2, 23) @ R('y', 90))
        s.add(prism(3.6, 5, 7, 1.6, .5), c, f @ T(63.5, SHELL_W / 2, 23) @ R('y', 90))
        s.add(hose([(69, 14.2, 23), (78, 16, 20.5), (90, 24, 8), (106, 42, .4), (150, 84, .2), (260, 170, .2), (420, 260, .2)], 1.6), c, f)


def stand(s, frame, fonts, stand_col='#1b1c21', cap_col='#0A5AFF'):
    """The StickC stand, from its default sizes. Origin: the middle of the base on the desk."""
    f = frame @ T(-41, 0, 0)
    p = s.mat(stand_col, rough=.62, bevel=.6, grain=.05)
    s.add(stl('stickc-stand/stl/dabwrong_stickc_stand.stl'), p, f)
    lens = f @ T(74, 0, 130 - 60 * math.cos(math.radians(12))) @ R('y', 12)
    s.add(stl('stickc-stand/stl/dabwrong_stickc_cap.stl'), s.mat(cap_col, rough=.5, bevel=.3, grain=.04), lens @ R('x', 180) @ T(0, 0, -10))
    s.add(cyl(4.4, 20), s.mat('#0d0d0f', rough=.35), lens @ T(0, 0, -20))
    sf = f @ T(24, 0, 24) @ R('y', 20)
    stickc(s, sf, fonts)
    s.add(prism(6, 9, 8, .8, .4), s.mat('#eceef0', rough=.5), sf @ T(-6.75, 0, -8.2))
    a = (sf @ np.array([-6.75, 0, -8, 1]))[:3]; inv = np.linalg.inv(f)
    a = (inv @ np.array([*a, 1]))[:3]
    s.add(hose([a, a + (-1.2, 0, -4), (15, 0, 6), (20, 0, 3.2), (46, 0, 3.2)], 1.3), s.mat('#24262b', rough=.6), f)


def studio(s, dark, at=(0, 0, 25), scale=1.0):
    s.add(sweep(), s.mat('#23262e' if dark else '#eceef1', rough=.55 if dark else .75, spec=1 if dark else .5), smooth=60)
    q = lambda *p: tuple(np.array(p) * scale)  # noqa: E731
    n0 = len(s.lights)
    if dark:
        s.light(q(-260, -260, 380), at, 260, 260, 34)
        s.light(q(300, 260, 240), at, 160, 260, 70, '#bcd1ff')
        s.light(q(-330, 230, 200), at, 160, 240, 60, '#bcd1ff')
        s.light(q(40, -380, 150), at, 300, 100, 20)
    else:
        s.light(q(-260, -240, 420), at, 380, 380, 78)
        s.light(q(300, 180, 330), at, 260, 260, 40)
        s.light(q(60, -420, 200), at, 420, 200, 24)
    for i in range(n0, len(s.lights)):          # closer lights, same brightness on the subject
        v = list(s.lights[i]); v[9:12] = [e * scale ** 2 for e in v[9:12]]; s.lights[i] = tuple(v)


def family(dark, fonts):
    s = Scene(); studio(s, dark)
    shell(s, T(-60, -22, 0) @ R('z', 20), 'matrix', fonts, cable=False)
    stand(s, T(4, 34, 0) @ R('z', 62), fonts)
    shell(s, T(62, -24, 0) @ R('z', -8), 's3', fonts, cable=True)
    return s


def rounded(im, r=34):
    im = im.convert('RGBA'); k = 3
    m = Image.new('L', (im.width * k, im.height * k), 0)
    ImageDraw.Draw(m).rounded_rectangle([0, 0, m.width - 1, m.height - 1], r * k, fill=255)
    im.putalpha(m.resize(im.size, Image.LANCZOS)); return im


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('out'); ap.add_argument('--only', default='hero-light,hero-dark,boards,social-preview')
    ap.add_argument('--samples', type=int, default=600); ap.add_argument('--fonts', default=os.path.join(MOCK, 'fonts'))
    ap.add_argument('--scale', type=float, default=1); ap.add_argument('--work', default=os.path.join(MOCK, 'build'))
    a = ap.parse_args()
    f_s3 = fonts_for(a.fonts, (40, 13, 13)); f_sc = fonts_for(a.fonts, (48, 14, 14))
    want = a.only.split(','); os.makedirs(a.out, exist_ok=True)
    hero = dict(pos=(-60, -450, 270), at=(4, 0, 37), fov=25.8)
    size = (round(1760 * a.scale), round(1012 * a.scale))

    global shell, stand
    _shell, _stand = shell, stand
    shell = lambda s, fr, b, fonts, **k: _shell(s, fr, b, f_s3, **k)      # noqa: E731
    stand = lambda s, fr, fonts, **k: _stand(s, fr, f_sc, **k)           # noqa: E731
    for t in ('light', 'dark'):
        if f'hero-{t}' in want:
            im = family(t == 'dark', None).render(f'hero-{t}', size, dict(hero, exposure=1, bloom=1 if t == 'dark' else .35), a.samples,
                                                  env=.02 if t == 'dark' else .10, work=a.work)
            rounded(im, round(34 * a.scale)).save(f'{a.out}/hero-{t}.png', optimize=True)
    if 'boards' in want:
        boards(a, f_s3, f_sc).save(f'{a.out}/boards.png', optimize=True)
    if 'social-preview' in want:
        social(a).save(f'{a.out}/social-preview.png', optimize=True)


def type_(d, fam, size, wght):
    n = {'u': 'Unbounded', 'f': 'Figtree'}[fam]
    f = ImageFont.truetype(os.path.join(d, f'{n}[wght].ttf'), size); f.set_variation_by_axes([wght]); return f


BOARDS = [
    ('matrix', 'Atom Matrix', '5 × 5 light grid', ['Reads at a glance', 'The printed shell is made for it', 'Buzzer optional']),
    ('s3', 'AtomS3', '0.85" colour screen', ['Shows the temperature', 'Same size as the Matrix', 'Buzzer optional']),
    ('stickc', 'M5StickC Plus', '1.14" colour screen', ['Buzzer built in', 'Battery built in', 'Has its own printed stand']),
]


def boards(a, f_s3, f_sc):
    """The three boards side by side, all at the same scale."""
    W, pad, gap = 1760, 34, 22; cw = (W - 2 * pad - 2 * gap) // 3; ih = 560; H = pad * 2 + ih + 240
    bg = Image.new('RGBA', (W, H)); y = np.linspace(0, 1, H)[:, None, None]
    g = np.array([24, 26, 32]) * (1 - y) + np.array([14, 15, 19]) * y
    bg = rounded(Image.fromarray(np.repeat(g, W, 1).astype(np.uint8), 'RGB'), 36); d = ImageDraw.Draw(bg)
    for i, (key, name, sub, facts) in enumerate(BOARDS):
        s = Scene(); studio(s, True, (0, 0, 10), .6)
        if key == 'stickc':                       # lying on its back
            stickc(s, R('z', 72) @ T(-24, 0, 0) @ R('y', 90), f_sc)
        else:
            fr = R('z', -18)
            atom_matrix(s, fr) if key == 'matrix' else atom_s3(s, fr, f_s3)
        cam = dict(pos=(0, -130, 200), at=(0, 0, 5), fov=15, bloom=1)
        im = s.render(f'board-{key}', (round(cw * a.scale), round(ih * a.scale)), cam, a.samples, env=.02, work=a.work)
        im = rounded(im.resize((cw, ih), Image.LANCZOS), 22); x = pad + i * (cw + gap)
        bg.alpha_composite(im, (x, pad)); y0 = pad + ih + 26
        d.text((x + 8, y0), name, font=type_(a.fonts, 'u', 34, 700), fill=WHITE)
        d.text((x + 8, y0 + 50), sub, font=type_(a.fonts, 'f', 30, 600), fill=SOFT)
        for k, line in enumerate(facts):
            d.text((x + 8, y0 + 98 + 38 * k), line, font=type_(a.fonts, 'f', 28, 500), fill=(214, 219, 227))
    return bg


def logo(font_dir, h, dark=True):
    """brand/logo/dabwrong-logo-white.svg, drawn here because Pillow can't read SVG."""
    k = 4; u = h * k / 100; im = Image.new('RGBA', (round(410 * u), round(100 * u))); d = ImageDraw.Draw(im)
    d.rounded_rectangle([0, 0, 100 * u, 100 * u], 22 * u, fill=(10, 90, 255))
    tick = {(4, 1), (3, 2), (0, 3), (2, 3), (1, 4)}
    for r in range(5):
        for c in range(5):
            x, y = (18 + 16 * c) * u, (18 + 16 * r) * u
            d.ellipse([x - 5.6 * u, y - 5.6 * u, x + 5.6 * u, y + 5.6 * u], fill=GREEN if (c, r) in tick else (8, 70, 199))
    f = type_(font_dir, 'u', round(44 * u), 800); w = d.textlength('DabWrong', font=f)
    f = type_(font_dir, 'u', round(44 * u * 277 * u / w), 800)
    d.text((124 * u, 50 * u), 'DabWrong', font=f, fill=WHITE, anchor='lm')
    return im.resize((im.width // k, im.height // k), Image.LANCZOS)


def social(a):
    W, H = 1280, 640
    s = Scene(); studio(s, True)
    global shell, stand
    shell(s, T(-46, -34, 0) @ R('z', 20), 'matrix', None, cable=False)
    stand(s, T(4, 34, 0) @ R('z', 62), None)
    shell(s, T(50, -36, 0) @ R('z', -8), 's3', None, cable=False)
    cam = dict(pos=(-60, -450, 270), at=(-58, 0, 33), fov=35, bloom=1)
    im = s.render('social', (round(W * a.scale), round(H * a.scale)), cam, a.samples, env=.02, work=a.work).resize((W, H), Image.LANCZOS)
    x = np.linspace(0, 1, W)[None, :, None]; k = np.clip((x - .36) / .22, 0, 1); k = k * k * (3 - 2 * k)
    im = Image.fromarray((np.asarray(im) * k + np.array([12, 13, 17]) * (1 - k)).astype(np.uint8), 'RGB').convert('RGBA')
    im.alpha_composite(logo(a.fonts, 92), (64, 72)); d = ImageDraw.Draw(im)
    f = type_(a.fonts, 'u', 50, 800)
    d.text((64, 226), 'Named wrong.', font=f, fill=WHITE); d.text((64, 292), 'Reads right.', font=f, fill=WHITE)
    d.text((66, 392), 'A DIY infrared dab thermometer.', font=type_(a.fonts, 'f', 30, 600), fill=(214, 219, 227))
    f = type_(a.fonts, 'f', 27, 500)
    d.text((66, 446), 'Atom Matrix · AtomS3 · M5StickC Plus', font=f, fill=SOFT)
    d.text((66, 484), 'ESPHome · Home Assistant', font=f, fill=SOFT)
    return im.convert('RGB')


if __name__ == '__main__':
    main()
