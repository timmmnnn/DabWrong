"""M5StickC Plus screen states, drawn the way firmware/dabwrong-stickc-plus.yaml draws them.

Usage: python stickc_screens.py OUT.png [--layouts LAYOUTS.png] [--fonts DIR]

OUT.png is the sheet of screen states; LAYOUTS.png, if given, is the sheet of the three
screen layouts (Glass, Ring, Graph) and the first press of button A.

DIR holds the brand fonts that build.sh downloads (variable fonts), or the static
ones ESPHome caches in firmware/.esphome/font/. Keep the layout numbers and the
glass colours in step with the display lambda in the firmware.
"""
import argparse
import math
import os

from PIL import Image, ImageDraw

from atoms3_screens import load

W, H, CX = 135, 240, 67
BLACK = (0x12, 0x13, 0x17)
WHITE = (0xF4, 0xF6, 0xF8)
MUTED = (0x8A, 0x90, 0x9A)
CYAN = (0x00, 0xC8, 0xFF)
G_FILL, G_WARM, G_HOT = (0x12, 0xA0, 0x40), (0xE6, 0x9A, 0x00), (0xD2, 0x1C, 0x12)
TRACK = (0x2A, 0x2D, 0x35)
GREEN = (0x19, 0xE0, 0x5A)
PROFILE = {"LOW": (0, 255, 0), "MEDIUM": (255, 110, 0), "HIGH": (255, 0, 0)}

IDLE_BELOW = 60


def mix(a, b, f):
    f = min(max(f, 0.0), 1.0)
    return tuple(round(x + (y - x) * f) for x, y in zip(a, b))


def glass(fonts, t, target=260, label="", line=None, bat=82, muted=False, flash=False,
          steady=False, ha=True, minimal=False):
    """The main screen: a glass that fills toward the target. Minimal: only the glass and
    the temperature."""
    f_temp, f_state, f_small = fonts
    img = Image.new("RGB", (W, H), BLACK)
    d = ImageDraw.Draw(img)
    level, over = 0.0, 0.0
    if t is not None:
        level = min(max((t - IDLE_BELOW) / max(target - IDLE_BELOW, 1), 0), 1)
        over = min(max((t - target) / 60.0, 0), 1)

    def shade(up):
        # green at the bottom, amber halfway, red at the top; all red at 60 °C over
        c = mix(G_FILL, G_WARM, up * 2) if up < 0.5 else mix(G_WARM, G_HOT, (up - 0.5) * 2)
        return mix(c, G_HOT, over)

    h = H if flash else round(level * H)
    if flash:
        d.rectangle([0, 0, W - 1, H - 1], fill=WHITE)
    else:
        for y in range(H - h, H):
            d.line([0, y, W - 1, y], fill=shade((H - 1 - y) / (H - 1)))
    ink = BLACK if flash else WHITE

    if minimal:
        d.text((CX, 120), "--" if t is None else f"{t:.0f}°", font=f_temp, fill=ink, anchor="mm")
        return img
    d.text((CX, 20), label, font=f_state, fill=ink, anchor="mm")
    if ha:
        d.ellipse([W - 9, 4, W - 5, 8], fill=ink)
    d.text((CX, 100), "--" if t is None else f"{t:.0f}°", font=f_temp, fill=ink, anchor="mm")
    d.text((CX, 150), line if line is not None else f"Target {target:.0f}°", font=f_small,
           fill=ink, anchor="mm")
    # battery: outline, nub, level, then the percentage
    d.rectangle([10, 220, 31, 231], outline=ink)
    d.rectangle([32, 223, 33, 228], fill=ink)
    d.rectangle([12, 222, 12 + max(round(bat / 100 * 18), 1) - 1, 229], fill=ink)
    d.text((38, 226), f"{bat:.0f}%", font=f_small, fill=ink, anchor="lm")
    if muted:
        d.text((W - 10, 226), "Muted", font=f_small, fill=ink, anchor="rm")
    if steady:
        d.text((CX, 188), "Steady", font=f_small, fill=ink, anchor="mm")
    return img


def shade_at(up, over):
    """The fill colour at a point along the fill (0 empty, 1 at the target)."""
    c = mix(G_FILL, G_WARM, up * 2) if up < 0.5 else mix(G_WARM, G_HOT, (up - 0.5) * 2)
    return mix(c, G_HOT, over)


def level_over(t, target):
    if t is None:
        return 0.0, 0.0
    return (min(max((t - IDLE_BELOW) / max(target - IDLE_BELOW, 1), 0), 1),
            min(max((t - target) / 60.0, 0), 1))


def bottom(d, f_small, ink, bat, muted):
    d.rectangle([10, 220, 31, 231], outline=ink)
    d.rectangle([32, 223, 33, 228], fill=ink)
    d.rectangle([12, 222, 12 + max(round(bat / 100 * 18), 1) - 1, 229], fill=ink)
    d.text((38, 226), f"{bat:.0f}%", font=f_small, fill=ink, anchor="lm")
    if muted:
        d.text((W - 10, 226), "Muted", font=f_small, fill=ink, anchor="rm")


def ring(fonts, t, target=260, label="", line=None, bat=82, muted=False, steady=False, ha=True,
         minimal=False):
    """The Ring layout: a 270° gauge round the temperature, full at the target. Minimal: only
    the ring and the number, in the middle of the screen."""
    f_temp, f_state, f_small = fonts
    img = Image.new("RGB", (W, H), BLACK)
    d = ImageDraw.Draw(img)
    level, over = level_over(t, target)
    rcx, rcy, r_out, r_in, n = (CX, 120, 64, 52, 90) if minimal else (CX, 106, 62, 50, 90)
    a0, sweep = math.radians(135), math.radians(270)
    filled = round(level * n)
    for i in range(n):
        s0, s1 = a0 + sweep * i / n, a0 + sweep * (i + 1) / n
        pts = [(rcx + round(r_out * math.cos(s0)), rcy + round(r_out * math.sin(s0))),
               (rcx + round(r_out * math.cos(s1)), rcy + round(r_out * math.sin(s1))),
               (rcx + round(r_in * math.cos(s1)), rcy + round(r_in * math.sin(s1))),
               (rcx + round(r_in * math.cos(s0)), rcy + round(r_in * math.sin(s0)))]
        d.polygon(pts, fill=shade_at((i + 0.5) / n, over) if i < filled else TRACK)
    e = a0 + sweep
    d.line([rcx + round((r_in - 3) * math.cos(e)), rcy + round((r_in - 3) * math.sin(e)),
            rcx + round((r_out + 3) * math.cos(e)), rcy + round((r_out + 3) * math.sin(e))],
           fill=WHITE)
    if minimal:
        d.text((rcx, rcy), "--" if t is None else f"{t:.0f}", font=f_temp, fill=WHITE, anchor="mm")
        return img
    d.text((CX, 20), label, font=f_state, fill=WHITE, anchor="mm")
    if ha:
        d.ellipse([W - 9, 4, W - 5, 8], fill=WHITE)
    d.text((rcx, rcy - 4), "--" if t is None else f"{t:.0f}", font=f_temp, fill=WHITE, anchor="mm")
    d.text((rcx, rcy + 30), "°C", font=f_small, fill=MUTED, anchor="mm")
    d.text((CX, 184), line if line is not None else f"Target {target:.0f}°", font=f_small,
           fill=WHITE, anchor="mm")
    if steady:
        d.text((CX, 204), "Steady", font=f_small, fill=MUTED, anchor="mm")
    bottom(d, f_small, WHITE, bat, muted)
    return img


def graph(fonts, history, target=260, tol=8, label="", line=None, bat=82, muted=False,
          steady=False, ha=True):
    """The Graph layout: the last two minutes, one reading a second, newest on the right."""
    f_temp, f_state, f_small = fonts
    img = Image.new("RGB", (W, H), BLACK)
    d = ImageDraw.Draw(img)
    t = history[-1] if history else None
    d.text((CX, 20), label, font=f_state, fill=WHITE, anchor="mm")
    if ha:
        d.ellipse([W - 9, 4, W - 5, 8], fill=WHITE)
    d.text((CX, 58), "--" if t is None else f"{t:.0f}°", font=f_temp, fill=WHITE, anchor="mm")
    d.text((CX, 96), line if line is not None else f"Target {target:.0f}°", font=f_small,
           fill=WHITE, anchor="mm")
    n = 120
    hist = [None] * (n - len(history)) + list(history[-n:])
    gx, gy, gw, gh = 7, 110, 120, 92
    vals = [v for v in hist if v is not None]
    ymin = min([max(min(target - 30, IDLE_BELOW), 0)] + vals)
    ymax = max([target + 30] + vals)
    ymin, ymax = math.floor(ymin / 10) * 10, math.ceil(ymax / 10) * 10
    span = max(ymax - ymin, 20)

    def y_of(v):
        return gy + gh - round((v - ymin) / span * gh)

    d.rectangle([gx - 1, gy - 1, gx + gw, gy + gh], outline=TRACK)
    wy0, wy1 = max(y_of(target + tol), gy), min(y_of(target - tol), gy + gh)
    if wy1 > wy0:
        d.rectangle([gx, wy0, gx + gw - 1, wy1 - 1], fill=(0x10, 0x3A, 0x22))
    ty = y_of(target)
    for x in range(gx, gx + gw, 6):
        d.line([x, ty, x + 2, ty], fill=WHITE)
    prev = None
    for k, v in enumerate(hist):
        x = gx + k * gw // n
        if v is None:
            prev = None
            continue
        y = min(max(y_of(v), gy), gy + gh)
        if prev is not None:
            lv, ov = level_over(v, target)
            c = shade_at(lv, ov)
            d.line([prev[0], prev[1], x, y], fill=c)
            d.line([prev[0], prev[1] - 1, x, y - 1], fill=c)
        prev = (x, y)
    d.text((gx + 2, gy + 8), f"{ymin + span:.0f}", font=f_small, fill=MUTED, anchor="lm")
    d.text((gx + 2, gy + gh - 8), f"{ymin:.0f}", font=f_small, fill=MUTED, anchor="lm")
    d.text((gx + gw - 2, gy + gh - 8), "2 min", font=f_small, fill=MUTED, anchor="rm")
    if steady:
        d.text((gx + gw - 2, gy + 8), "Steady", font=f_small, fill=MUTED, anchor="rm")
    bottom(d, f_small, WHITE, bat, muted)
    return img


def session(target=260):
    """Two minutes of a heat-up past the target and the cool back down: 120 readings."""
    out = []
    for k in range(120):
        if k < 55:
            v = 70 + (318 - 70) * (1 - math.exp(-k / 18))
        else:
            v = 318 - (318 - 255) * (1 - math.exp(-(k - 55) / 50))
        out.append(round(v, 1))
    return out


def profile(fonts, name, temp, index, first_press=False):
    """Picking a profile with button A."""
    f_temp, f_state, f_small = fonts
    accent = PROFILE[name]
    img = Image.new("RGB", (W, H), BLACK)
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, W - 1, 31], fill=accent)
    d.text((CX, 16), name, font=f_state, fill=BLACK, anchor="mm")
    d.text((CX, 90), f"{temp:.0f}°", font=f_temp, fill=accent, anchor="mm")
    if first_press:
        d.text((CX, 150), "Press again", font=f_small, fill=WHITE, anchor="mm")
        d.text((CX, 170), "to change", font=f_small, fill=WHITE, anchor="mm")
    else:
        d.text((CX, 150), "Target set", font=f_small, fill=MUTED, anchor="mm")
    for i in range(3):
        x, y, r = CX - 16 + i * 16, 210, 5
        if i == index:
            d.ellipse([x - r, y - r, x + r, y + r], fill=accent)
        else:
            d.ellipse([x - r, y - r, x + r, y + r], outline=MUTED)
    return img


def dunk(fonts, t):
    f_temp, f_state, _ = fonts
    img = Image.new("RGB", (W, H), CYAN)
    d = ImageDraw.Draw(img)
    d.text((CX, 70), "DUNK TIME", font=f_state, fill=BLACK, anchor="mm")
    d.text((CX, 130), f"{t:.0f}°", font=f_temp, fill=BLACK, anchor="mm")
    return img


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("--layouts")
    ap.add_argument("--fonts", default=os.path.join(os.path.dirname(__file__), "fonts"))
    a = ap.parse_args()
    fonts = (load(a.fonts, "JetBrains Mono", 700, 48),
             load(a.fonts, "Unbounded", 800, 14),
             load(a.fonts, "Figtree", 600, 14))
    states = [
        ("Idle", glass(fonts, 24)),
        ("Heating", glass(fonts, 184, label="HEATING")),
        ("Too hot", glass(fonts, 318, label="COOLING")),
        ("Cooling down", glass(fonts, 274, label="COOLING", line="Ready in 25 s")),
        ("Ready, flashing", glass(fonts, 259, label="COOLING", flash=True)),
        ("Profile picked", profile(fonts, "MEDIUM", 260, 1)),
        ("Dunk alarm", dunk(fonts, 118)),
        ("Buzzer off", glass(fonts, 247, muted=True, steady=True, bat=54)),
    ]
    sheet(states, a.out, a.fonts)
    if a.layouts:
        h = session()
        t_now = h[-1]
        layouts = [
            ("Glass", glass(fonts, t_now, label="COOLING", line="Ready in 15 s")),
            ("Ring", ring(fonts, t_now, label="COOLING", line="Ready in 15 s")),
            ("Graph", graph(fonts, h, label="COOLING", line="Ready in 15 s")),
            ("Glass minimal", glass(fonts, 231, minimal=True)),
            ("Ring minimal", ring(fonts, 231, minimal=True)),
            ("First press of A", profile(fonts, "MEDIUM", 260, 1, first_press=True)),
        ]
        sheet(layouts, a.layouts, a.fonts, cols=3)


def sheet(states, out, font_dir, cols=4):
    """Screens side by side, cols to a row, each in a plain stick body with its name."""
    scale, pad, cap = 2, 34, 48
    rows = (len(states) + cols - 1) // cols
    sw, sh = W * scale, H * scale
    cw, ch = sw + 2 * pad, sh + 2 * pad + 70 + cap
    img_sheet = Image.new("RGB", (cols * cw, rows * ch), (0x0B, 0x0C, 0x0F))
    d = ImageDraw.Draw(img_sheet)
    f_cap = load(font_dir, "Figtree", 600, 26)
    for i, (name, img) in enumerate(states):
        x, y = (i % cols) * cw + pad, (i // cols) * ch + pad
        # a plain stick body around the screen, with button A below it
        d.rounded_rectangle([x - 20, y - 22, x + sw + 19, y + sh + 86], radius=30,
                            fill=(0x1E, 0x20, 0x26), outline=(0x2E, 0x31, 0x39), width=3)
        d.rounded_rectangle([x + sw // 2 - 34, y + sh + 26, x + sw // 2 + 33, y + sh + 62],
                            radius=10, fill=(0x2A, 0x2D, 0x35))
        img_sheet.paste(img.resize((sw, sh), Image.NEAREST), (x, y))
        d.text(((i % cols) * cw + cw // 2, y + sh + 86 + cap // 2 + 12), name, font=f_cap,
               fill=WHITE, anchor="mm")
    img_sheet.save(out, optimize=True)


if __name__ == "__main__":
    main()
