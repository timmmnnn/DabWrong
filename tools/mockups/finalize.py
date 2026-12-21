import json, os, sys, io
from PIL import Image, ImageDraw, ImageFilter
import cairosvg
from compose import font, card, rounded_mask, shadow, BLACK, WHITE, BLUE, GREEN, AMBER, RED, CYAN, GREY
from bloom import bloom
R = 'build'; O = sys.argv[1] if len(sys.argv) > 1 else 'media'
os.makedirs(O, exist_ok=True)
from compose import REPO
LOGO = os.path.join(REPO, 'brand/logo') + '/'
def svg(path, width):
    return Image.open(io.BytesIO(cairosvg.svg2png(url=path, output_width=width))).convert('RGBA')
def bl(name):
    src, m = f'{R}/{name}.png', f'{R}/{name}_m.png'
    dst = f'{R}/{name}_b.png'
    if os.path.exists(m):
        bloom(src, dst, m)
        return Image.open(dst).convert('RGBA')
    return Image.open(src).convert('RGBA')
def save(im, name, w=None):
    if w and im.width != w:
        im = im.resize((w, round(im.height * w / im.width)), Image.LANCZOS)
    p = f'{O}/{name}'
    if name.endswith('.jpg'):
        im.convert('RGB').save(p, quality=88, optimize=True, progressive=True)
    else:
        im.save(p, optimize=True)
    print(p, im.size, os.path.getsize(p) // 1024, 'KB')
def rounded(im, r=36):
    im = im.copy(); im.putalpha(ImageChops_mul(im.split()[-1], rounded_mask(im.size, r))); return im
from PIL import ImageChops
def ImageChops_mul(a, b): return ImageChops.multiply(a, b)

def heroes():
    for t in ('light', 'dark'):
        im = bl(f'hero-{t}')
        save(rounded(im.resize((1760, round(im.height * 1760 / im.width)), Image.LANCZOS), 34), f'hero-{t}.png')
def rig():
    im = bl('rig')
    save(rounded(im.resize((1760, round(im.height * 1760 / im.width)), Image.LANCZOS), 34), 'under-the-rig.png')
def stickc():
    im = bl('stickc')
    im = im.crop((round(im.width * 0.12), 0, im.width, im.height))
    save(rounded(im.resize((1760, round(im.height * 1760 / im.width)), Image.LANCZOS), 34), 'stickc-stand.png')

STATES = [('idle', 'Idle', 'Dim dot: on, below 60 °C'), ('heat', 'Heating', 'Blue fills as it heats'),
          ('hot', 'Too hot', 'Red empties as it cools'), ('nearly', 'Nearly there', 'Amber within 15 °C'),
          ('ready', 'Ready', 'Green flash, phone alert'), ('dunk', 'Dunk alarm', 'Cyan: time to clean')]
def states():
    W = 1760; cols, rows = 3, 2; pad = 34; gap = 22
    cw = (W - 2 * pad - (cols - 1) * gap) // cols
    ims = [bl(f'state-{s}') for s, _, _ in STATES]
    ih = round(ims[0].height * cw / ims[0].width)
    ch = ih + 120
    H = pad * 2 + rows * ch + (rows - 1) * gap
    bg = card((W, H), (24, 26, 32), (14, 15, 19))
    d = ImageDraw.Draw(bg)
    for i, ((s, t1, t2), im) in enumerate(zip(STATES, ims)):
        r, c = divmod(i, cols)
        x, y = pad + c * (cw + gap), pad + r * (ch + gap)
        tile = im.resize((cw, ih), Image.LANCZOS)
        tile.putalpha(ImageChops_mul(tile.split()[-1], rounded_mask(tile.size, 22)))
        bg.alpha_composite(tile, (x, y))
        dot = {'idle': (150, 150, 150), 'heat': BLUE, 'hot': RED, 'nearly': AMBER, 'ready': GREEN, 'dunk': CYAN}[s]
        d.ellipse([x + 6, y + ih + 30, x + 26, y + ih + 50], fill=dot)
        d.text((x + 40, y + ih + 22), t1, font=font('u', 30, 700), fill=WHITE)
        d.text((x + 40, y + ih + 66), t2, font=font('f', 26, 500), fill=(170, 176, 188))
    save(bg, 'led-states.png')

def colourways():
    names = [('colour-black', 'Matrix black', 'Heat blue hood'), ('colour-white', 'Quartz white', 'Matrix black hood'), ('colour-blue', 'Heat blue', 'Quartz white hood')]
    W = 1760; pad = 34; gap = 22; cw = (W - 2 * pad - 2 * gap) // 3
    ims = [bl(n) for n, _, _ in names]
    ih = round(ims[0].height * cw / ims[0].width)
    H = pad * 2 + ih + 110
    bg = card((W, H), (250, 251, 252), (236, 239, 243))
    d = ImageDraw.Draw(bg)
    for i, ((n, t1, t2), im) in enumerate(zip(names, ims)):
        x = pad + i * (cw + gap)
        tile = im.resize((cw, ih), Image.LANCZOS)
        tile.putalpha(ImageChops_mul(tile.split()[-1], rounded_mask(tile.size, 22)))
        bg.alpha_composite(tile, (pad + i * (cw + gap), pad))
        d.text((x + 8, pad + ih + 20), t1, font=font('u', 30, 700), fill=BLACK)
        d.text((x + 8, pad + ih + 62), t2, font=font('f', 26, 500), fill=(96, 102, 112))
    save(bg, 'colourways.png')

def exploded():
    im = Image.open(f'{R}/exploded.png').convert('RGBA')
    an = json.load(open(f'{R}/exploded.json'))
    bb = im.getbbox(); pad = 40
    im = im.crop((bb[0] - pad, bb[1] - pad, bb[2] + pad, bb[3] + pad))
    ox, oy = bb[0] - pad, bb[1] - pad
    W = 1760; H = im.height + 60
    bg = card((W, H), (250, 251, 252), (236, 239, 243))
    x0 = 260
    bg.alpha_composite(im, (x0, 30))
    d = ImageDraw.Draw(bg)
    labels = {
        'atom': ('M5Stack Atom Matrix', 'presses into the top, 5 × 5 LED grid'),
        'hood': ('Drip hood', 'plugs in, pull it off to clean'),
        'shell': ('Shell', '52 × 28 × 32 mm, prints without supports'),
        'sensor': ('GY-906-DCI sensor', 'MLX90614, 5° field of view'),
        'lid': ('Lid', 'pushes in, holds the sensor up'),
    }
    lx = x0 + im.width + 60
    for k, (t1, t2) in labels.items():
        ax, ay = an[k][0] - ox + x0, an[k][1] - oy + 30
        ty = ay - 30
        if k == 'hood':  # lead from the hood's lower edge so the line runs under the Atom
            ay += 58; ty = ay - 20
        d.line([ax, ay, lx - 16, ty + 22], fill=(150, 156, 166), width=3)
        d.ellipse([ax - 7, ay - 7, ax + 7, ay + 7], fill=BLACK)
        d.text((lx, ty), t1, font=font('u', 30, 700), fill=BLACK)
        d.text((lx, ty + 42), t2, font=font('f', 26, 500), fill=(96, 102, 112))
    save(bg, 'exploded.png')

def social():
    W, H = 1280, 640
    bg = Image.new('RGBA', (W, H), (12, 13, 17, 255))
    im = bl('hero-dark')
    # right side: the device
    crop_w = round(im.height * 0.62 * 1.0)
    sc = H / (im.height * 0.86)
    hi = im.resize((round(im.width * sc), round(im.height * sc)), Image.LANCZOS)
    cx = round(hi.width * 0.50); cy = round(hi.height * 0.50)
    part = hi.crop((cx - 380, cy - 320, cx + 380, cy + 320))
    # fade left edge
    m = Image.linear_gradient('L').rotate(90).resize(part.size)
    m = Image.eval(m, lambda v: min(255, int((255 - v) * 2.2)))
    part.putalpha(m)
    bg.alpha_composite(part, (W - part.width + 40, 0))
    logo = svg(LOGO + 'dabwrong-logo-white.svg', 430)
    bg.alpha_composite(logo, (72, 96))
    d = ImageDraw.Draw(bg)
    d.text((72, 270), 'Named wrong.', font=font('u', 58, 800), fill=WHITE)
    d.text((72, 344), 'Reads right.', font=font('u', 58, 800), fill=WHITE)
    d.text((74, 450), 'A DIY infrared dab thermometer.', font=font('f', 30, 500), fill=(200, 206, 216))
    d.text((74, 492), 'M5Stack Atom Matrix · ESPHome · Home Assistant', font=font('f', 26, 500), fill=(140, 148, 160))
    bg.convert('RGB').save(f'{O}/social-preview.png', optimize=True)
    print('social', os.path.getsize(f'{O}/social-preview.png') // 1024)

if __name__ == '__main__':
    for f in sys.argv[2:]:
        globals()[f]()
