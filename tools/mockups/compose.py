import json, math, sys
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops
import numpy as np
import os
HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, '..', '..'))
F = os.path.join(HERE, 'fonts') + '/'
def font(kind, size, wght=None):
    f = ImageFont.truetype(F + {'u': 'Unbounded[wght].ttf', 'f': 'Figtree[wght].ttf', 'm': 'JetBrainsMono[wght].ttf'}[kind], size)
    if wght:
        try: f.set_variation_by_axes([wght])
        except Exception as e: print('font var', e)
    return f
BLACK=(18,19,23); WHITE=(244,246,248); BLUE=(10,90,255); GREEN=(25,224,90); AMBER=(255,138,0); RED=(255,42,31); CYAN=(0,200,255); PURPLE=(180,0,255)
GREY=(140,146,156)

def rounded_mask(size, r):
    m = Image.new('L', size, 0); ImageDraw.Draw(m).rounded_rectangle([0, 0, size[0]-1, size[1]-1], r, fill=255); return m

def card(size, top, bottom, r=36):
    """Vertical gradient card with transparent rounded corners."""
    w, h = size
    t = np.linspace(0, 1, h)[:, None, None]
    a = np.array(top, np.float32)[None, None] * (1 - t) + np.array(bottom, np.float32)[None, None] * t
    img = Image.fromarray(np.repeat(a, w, 1).astype(np.uint8), 'RGB').convert('RGBA')
    img.putalpha(rounded_mask(size, r))
    return img

def shadow(im, offset=(0, 30), blur=40, alpha=110):
    a = im.split()[-1]
    sh = Image.new('RGBA', (im.width + blur * 4, im.height + blur * 4), (0, 0, 0, 0))
    m = Image.new('L', sh.size, 0); m.paste(a, (blur * 2, blur * 2))
    m = m.filter(ImageFilter.GaussianBlur(blur)).point(lambda v: v * alpha // 255)
    sh.putalpha(m)
    return sh, (offset[0] - blur * 2, offset[1] - blur * 2)

def phone(screen):
    """Wrap a screen image (w x h) in a phone body."""
    sw, sh = screen.size
    bz = 22
    W, H = sw + 2 * bz, sh + 2 * bz
    body = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(body)
    d.rounded_rectangle([0, 0, W - 1, H - 1], 96, fill=(14, 15, 18, 255), outline=(70, 74, 84, 255), width=4)
    d.rounded_rectangle([6, 6, W - 7, H - 7], 90, outline=(36, 38, 44, 255), width=3)
    scr = screen.convert('RGBA'); scr.putalpha(rounded_mask(screen.size, 74))
    body.alpha_composite(scr, (bz, bz))
    d = ImageDraw.Draw(body)
    iw = 190; d.rounded_rectangle([W / 2 - iw / 2, bz + 26, W / 2 + iw / 2, bz + 26 + 56], 28, fill=(0, 0, 0, 255))
    # side buttons
    d.rounded_rectangle([W - 3, 330, W + 3, 470], 3, fill=(60, 63, 72, 255))
    return body

def status_bar(img, color=(255, 255, 255)):
    d = ImageDraw.Draw(img)
    d.text((70, 44), '9:41', font=font('f', 34, 600), fill=color)
    x = img.width - 44
    d.rounded_rectangle([x - 58, 50, x, 76], 7, outline=color, width=3); d.rounded_rectangle([x - 54, 54, x - 14, 72], 4, fill=color)
    for i, hh in enumerate((10, 15, 20, 25)):
        d.rounded_rectangle([x - 118 + i * 13, 76 - hh, x - 109 + i * 13, 76], 2, fill=color)

def lock_screen(size=(620, 1340)):
    w, h = size
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    g = np.clip(yy / h, 0, 1)[..., None]
    top = np.array((8, 32, 110), np.float32); bot = np.array((6, 7, 10), np.float32)
    a = top * (1 - g) + bot * g
    # soft green glow lower down, like the grid lighting the room
    r = np.sqrt((xx - w * 0.5) ** 2 + (yy - h * 0.78) ** 2) / (w * 0.7)
    a += (np.clip(1 - r, 0, 1) ** 2)[..., None] * np.array((10, 120, 50), np.float32) * 0.7
    img = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).convert('RGBA')
    status_bar(img)
    d = ImageDraw.Draw(img)
    f = font('f', 30, 500); t = 'Monday 14 December'
    d.text(((w - d.textlength(t, f)) / 2, 160), t, font=f, fill=(230, 235, 245))
    f = font('f', 190, 600); t = '9:41'
    d.text(((w - d.textlength(t, f)) / 2, 190), t, font=f, fill=(240, 244, 250))
    # notification
    nx, ny, nw, nh = 26, 520, w - 52, 150
    region = img.crop((nx, ny, nx + nw, ny + nh)).filter(ImageFilter.GaussianBlur(20))
    glass = Image.new('RGBA', (nw, nh), (255, 255, 255, 60))
    region.alpha_composite(glass)
    region.putalpha(rounded_mask((nw, nh), 38))
    img.alpha_composite(region, (nx, ny))
    icon = Image.open(os.path.join(REPO, 'brand/logo/dabwrong-mark-180.png')).convert('RGBA').resize((76, 76), Image.LANCZOS)
    icon.putalpha(ImageChops.multiply(icon.split()[-1], rounded_mask((76, 76), 18)))
    img.alpha_composite(icon, (nx + 22, ny + 37))
    d = ImageDraw.Draw(img)
    d.text((nx + 118, ny + 30), 'DabWrong', font=font('f', 29, 700), fill=(255, 255, 255))
    d.text((nx + nw - 80, ny + 32), 'now', font=font('f', 25, 500), fill=(225, 230, 240))
    d.text((nx + 118, ny + 70), 'Banger ready at 252 °C', font=font('f', 29, 500), fill=(245, 248, 252))
    # second, older one
    ny2 = ny + nh + 14; nh2 = 118
    region = img.crop((nx + 14, ny2, nx + nw - 14, ny2 + nh2)).filter(ImageFilter.GaussianBlur(20))
    region.alpha_composite(Image.new('RGBA', region.size, (255, 255, 255, 38)))
    region.putalpha(rounded_mask(region.size, 34))
    img.alpha_composite(region, (nx + 14, ny2))
    icon2 = icon.resize((60, 60), Image.LANCZOS)
    img.alpha_composite(icon2, (nx + 34, ny2 + 29))
    d.text((nx + 116, ny2 + 22), 'DabWrong', font=font('f', 26, 700), fill=(235, 238, 245))
    d.text((nx + nw - 108, ny2 + 24), '2h ago', font=font('f', 23, 500), fill=(200, 205, 215))
    d.text((nx + 116, ny2 + 58), 'Time to clean the banger at 118 °C', font=font('f', 25, 500), fill=(220, 225, 235))
    # home bar
    d.rounded_rectangle([w / 2 - 80, h - 26, w / 2 + 80, h - 18], 4, fill=(255, 255, 255))
    return img

def dashboard_screen(size=(620, 1340)):
    w, h = size
    src = Image.open(os.path.join(REPO, 'docs/images/dashboard-preview.png')).convert('RGB')
    img = Image.new('RGBA', size, (17, 17, 17, 255))
    status_bar(img)
    d = ImageDraw.Draw(img)
    # HA style top bar
    y0 = 100
    for i in range(3): d.rounded_rectangle([34, y0 + 18 + i * 12, 64, y0 + 22 + i * 12], 2, fill=(225, 225, 225))
    d.text((92, y0 + 6), 'DabWrong', font=font('f', 36, 600), fill=(235, 235, 235))
    y = y0 + 80
    chip = src.crop((656, 66, 784, 106)); s = 1.25
    chip = chip.resize((int(chip.width * s), int(chip.height * s)), Image.LANCZOS)
    img.paste(chip, ((w - chip.width) // 2, y)); y += chip.height + 18
    pad = 22; cw = w - 2 * pad
    col = src.crop((20, 120, 468, 780)); s = cw / col.width
    col = col.resize((cw, int(col.height * s)), Image.LANCZOS)
    img.paste(col, (pad, y)); y += col.height + 10
    gr = src.crop((484, 120, 932, 460)); gr = gr.resize((cw, int(gr.height * s)), Image.LANCZOS)
    img.paste(gr, (pad, y))
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([w / 2 - 80, h - 26, w / 2 + 80, h - 18], 4, fill=(230, 230, 230))
    return img

def app_mockup(out):
    W, H = 1760, 1180
    bg = card((W, H), (16, 24, 46), (10, 11, 14))
    p1 = phone(lock_screen()); p2 = phone(dashboard_screen())
    p1 = p1.resize((int(p1.width * 0.78), int(p1.height * 0.78)), Image.LANCZOS)
    p2 = p2.resize((int(p2.width * 0.78), int(p2.height * 0.78)), Image.LANCZOS)
    for p, x in ((p1, W // 2 - p1.width - 40), (p2, W // 2 + 40)):
        y = (H - p.height) // 2
        sh, (ox, oy) = shadow(p, (0, 30), 40, 160)
        bg.alpha_composite(sh, (x + ox, y + oy))
        bg.alpha_composite(p, (x, y))
    bg.save(out, optimize=True)

if __name__ == '__main__':
    app_mockup(sys.argv[1])
