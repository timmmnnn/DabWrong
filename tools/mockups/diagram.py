import math, sys
from PIL import Image, ImageDraw, ImageFilter
from compose import font, card, BLACK, WHITE, BLUE, GREEN, GREY
S = 2  # supersample
W, H = 1760, 960
img = card((W * S, H * S), (250, 251, 252), (238, 241, 245), r=36 * S)
lay = Image.new('RGBA', img.size, (0, 0, 0, 0)); d = ImageDraw.Draw(lay)
def P(*xy): return [v * S for v in xy]
mm = 5.2
bx0, by = 150, 860
L, Hh = 52 * mm, 31.6 * mm
sx = bx0 + 11 * mm; top = by - Hh
t = math.radians(12)
# beam
dist = 60 * mm
fx, fy = sx - dist * math.tan(t), top - dist
beam = Image.new('RGBA', img.size, (0, 0, 0, 0)); bd = ImageDraw.Draw(beam)
ux, uy = -math.sin(t), -math.cos(t); px_, py_ = math.cos(t), -math.sin(t)
w0, w1 = 16, 30
poly = [(sx + px_ * w0 / 2, top + py_ * w0 / 2), (fx + px_ * w1 / 2, fy + py_ * w1 / 2), (fx - px_ * w1 / 2, fy - py_ * w1 / 2), (sx - px_ * w0 / 2, top - py_ * w0 / 2)]
bd.polygon([(x * S, y * S) for x, y in poly], fill=(255, 106, 40, 110))
beam = beam.filter(ImageFilter.GaussianBlur(3 * S))
d = ImageDraw.Draw(img)
# banger
cw, ch = 25 * mm, 30 * mm
cx = fx; floor = fy
q = (120, 140, 165)
d.rounded_rectangle(P(cx - cw / 2, floor - ch, cx + cw / 2, floor + 4 * mm), 6 * S, outline=q + (255,), width=4 * S, fill=(225, 233, 242, 255))
d.rectangle(P(cx - cw / 2 + 2, floor - ch - 2, cx + cw / 2 - 2, floor - ch + 10), fill=(246, 248, 250, 255))
d.rounded_rectangle(P(cx - cw / 2 + 3, floor, cx + cw / 2 - 3, floor + 4 * mm - 3), 4 * S, fill=(205, 214, 226, 255))
# arm to the rig
ay = floor - 8 * mm
d.rectangle(P(20, ay - 7 * mm, cx - cw / 2 - 2, ay + 7 * mm), fill=(225, 233, 242, 255))
d.line(P(20, ay - 7 * mm, cx - cw / 2, ay - 7 * mm), fill=q, width=4 * S); d.line(P(20, ay + 7 * mm, cx - cw / 2, ay + 7 * mm), fill=q, width=4 * S)
# spot glow
glow = Image.new('RGBA', img.size, (0, 0, 0, 0)); ImageDraw.Draw(glow).ellipse(P(fx - 22, fy - 8, fx + 22, fy + 8), fill=(255, 90, 30, 230))
img.alpha_composite(glow.filter(ImageFilter.GaussianBlur(5 * S)))
d = ImageDraw.Draw(img)
# device
d.rounded_rectangle(P(bx0, top, bx0 + L, by), 4 * mm * S / 2, fill=BLACK + (255,))
ax0 = bx0 + 25.6 * mm
d.rounded_rectangle(P(ax0 + 2, top - 3.8 * mm, ax0 + 24 * mm, top + 6), 6, fill=(30, 32, 38, 255))
d.rectangle(P(ax0 + 6, top - 3.8 * mm - 4, ax0 + 24 * mm - 4, top - 3.8 * mm + 2), fill=GREEN + (255,))
g2 = Image.new('RGBA', img.size, (0, 0, 0, 0)); ImageDraw.Draw(g2).rectangle(P(ax0 + 6, top - 3.8 * mm - 10, ax0 + 24 * mm - 4, top - 3.8 * mm), fill=GREEN + (200,))
img.alpha_composite(g2.filter(ImageFilter.GaussianBlur(8 * S)))
d = ImageDraw.Draw(img)
# hood (tilted)
hw, hh = 17 * mm, 10 * mm
for side in (-1, 1):
    a0, a1 = side * 5.7 * mm, side * 8.5 * mm
    wall = []
    for a_, b_ in ((a0, -2), (a1, -2), (a1, hh), (a0, hh)):
        wall.append(((sx + px_ * a_ + ux * b_) * S, (top + py_ * a_ + uy * b_) * S))
    d.polygon(wall, fill=BLUE + (255,))
img.alpha_composite(beam)
d = ImageDraw.Draw(img)
# cable
d.line(P(0, by + 2, 760, by + 2), fill=(205, 210, 218), width=3 * S)
# labels
lf = font('f', 26 * S, 600); sf = font('f', 22 * S, 500)
def label(x, y, title, sub=None, anchor_pt=None):
    if anchor_pt:
        d.line(P(anchor_pt[0], anchor_pt[1], x - 14, y + 16), fill=(150, 156, 166), width=2 * S)
        d.ellipse(P(anchor_pt[0] - 5, anchor_pt[1] - 5, anchor_pt[0] + 5, anchor_pt[1] + 5), fill=(150, 156, 166))
    d.text((x * S, y * S), title, font=lf, fill=BLACK)
    if sub: d.text((x * S, (y + 36) * S), sub, font=sf, fill=(98, 104, 114))
label(330, 150, 'Quartz banger', 'reads the floor, not the air', (cx + cw / 2 + 6, floor - ch / 2))
label(330, 330, 'Infrared beam', '5° field of view, a spot about 1 cm', (sx - 0.5 * dist * math.tan(t) + 10, top - dist * 0.5))
label(470, 640, 'LED grid', 'green when it\'s ready', (ax0 + 12 * mm, top - 3.8 * mm - 6))
label(330, 490, 'Drip hood', 'shades the lens from drips', (sx + 9 * mm, top - 7 * mm))
# distance marker
mx = bx0 - 55
d.line(P(mx, fy, mx, top), fill=(150, 156, 166), width=2 * S)
for yy in (fy, top): d.line(P(mx - 10, yy, mx + 10, yy), fill=(150, 156, 166), width=2 * S)
dl = '5–7 cm'
tmp = Image.new('RGBA', (220 * S, 50 * S), (0, 0, 0, 0)); ImageDraw.Draw(tmp).text((0, 0), dl, font=font('m', 24 * S, 700), fill=BLACK)
tmp = tmp.rotate(90, expand=True); img.alpha_composite(tmp, (int((mx - 44) * S), int(((fy + top) / 2 - 60) * S)))
d = ImageDraw.Draw(img)
# right: steps
x0 = 960
d.text((x0 * S, 96 * S), 'How it works', font=font('u', 46 * S, 800), fill=BLACK)
steps = [
    ('Measure', 'Four times a second, the 5° sensor reads infrared from the banger floor, plus its own temperature.'),
    ('Correct', 'Emissivity for quartz and your calibration offset turn that into a true surface temperature.'),
    ('Decide', 'Heating, too hot, nearly there or ready, with a small dead band so it never flickers.'),
    ('Alert', 'The grid goes green, the buzzer chimes and Home Assistant tells your phone.'),
]
y = 200
cols = [BLUE, (255, 42, 31), (255, 138, 0), GREEN]
for i, (t1, t2) in enumerate(steps):
    d.rounded_rectangle(P(x0, y, x0 + 64, y + 64), 16 * S, fill=BLACK + (255,))
    for k in range(4):
        r_, c_ = divmod(k, 2)
        d.rounded_rectangle(P(x0 + 14 + c_ * 20, y + 14 + r_ * 20, x0 + 30 + c_ * 20, y + 30 + r_ * 20), 4 * S, fill=cols[i] if k <= i or i == 3 else (52, 55, 62))
    d.text(((x0 + 92) * S, (y - 2) * S), f'{i + 1}. {t1}', font=font('u', 30 * S, 700), fill=BLACK)
    # wrap
    words, line, yy = t2.split(), '', y + 46
    bf = font('f', 26 * S, 500)
    for wd in words:
        test = (line + ' ' + wd).strip()
        if d.textlength(test, bf) > 640 * S:
            d.text(((x0 + 92) * S, yy * S), line, font=bf, fill=(70, 76, 86)); yy += 36; line = wd
        else:
            line = test
    d.text(((x0 + 92) * S, yy * S), line, font=bf, fill=(70, 76, 86))
    y = yy + 72
img = img.resize((W, H), Image.LANCZOS)
img.save(sys.argv[1], optimize=True)
