"""AtomS3 screen states, drawn the way firmware/dabwrong-atoms3.yaml draws them.

Usage: python atoms3_screens.py OUT.png [--layouts LAYOUTS.png] [--fonts DIR]

OUT.png shows the Classic layout's states; LAYOUTS.png the Glass and Ring layouts, their
minimal versions and the first click of the button.

DIR holds the brand fonts that build.sh downloads (variable fonts), or the static
ones ESPHome caches in firmware/.esphome/font/. Keep the layout numbers in step
with the display lambda in the firmware.
"""
import argparse
import glob
import math
import os

from PIL import Image, ImageDraw, ImageFont

BLACK = (0x12, 0x13, 0x17)
WHITE = (0xF4, 0xF6, 0xF8)
MUTED = (0x8A, 0x90, 0x9A)
TRACK = (0x2A, 0x2D, 0x35)
WINDOW = (0x0E, 0x5C, 0x2C)
BLUE = (0x0A, 0x5A, 0xFF)
GREEN = (0x19, 0xE0, 0x5A)
AMBER = (0xFF, 0x8A, 0x00)
RED = (0xFF, 0x2A, 0x1F)
CYAN = (0x00, 0xC8, 0xFF)
PURPLE = (0xB4, 0x00, 0xFF)

IDLE_BELOW, HOT_SPAN = 60, 150
G_FILL, G_WARM, G_HOT = (0x12, 0xA0, 0x40), (0xE6, 0x9A, 0x00), (0xD2, 0x1C, 0x12)
PROFILE = {"LOW": (0, 255, 0), "MEDIUM": (255, 110, 0), "HIGH": (255, 0, 0)}


def load(fonts, family, weight, size):
    """Find a font for one family, by the names build.sh or ESPHome give it."""
    pats = [f"{family.replace(' ', '')}[[]wght[]].ttf", f"{family}@{weight}@*.ttf"]
    for p in pats:
        hits = glob.glob(os.path.join(fonts, p))
        if hits:
            f = ImageFont.truetype(hits[0], size)
            try:
                f.set_variation_by_axes([weight])
            except OSError:
                pass  # static font, already the right weight
            return f
    raise SystemExit(f"no {family} font in {fonts}")


def screen(fonts, t, label, accent, dark_band, target=250, tol=8, zone=1,
           flash=False, dunk=False, head_hot=False):
    img = Image.new("RGB", (128, 128), BLACK)
    d = ImageDraw.Draw(img)
    f_temp, f_state, f_small = fonts
    if dunk:
        d.rectangle([0, 0, 127, 127], fill=CYAN)
        d.text((64, 36), "DUNK TIME", font=f_state, fill=BLACK, anchor="mm")
        d.text((64, 76), f"{t:.0f}°", font=f_temp, fill=BLACK, anchor="mm")
        return img
    ink = WHITE
    if flash:
        d.rectangle([0, 0, 127, 127], fill=GREEN)
        ink = BLACK
    else:
        d.rectangle([0, 0, 127, 25], fill=accent)
    band_ink = WHITE if dark_band else BLACK
    d.text((64, 13), label, font=f_state, fill=BLACK if flash else band_ink, anchor="mm")
    d.ellipse([119, 4, 123, 8], fill=band_ink)
    if t is None:
        d.text((64, 58), "--", font=f_temp, fill=MUTED, anchor="mm")
    else:
        d.text((64, 58), f"{t:.0f}°", font=f_temp, fill=ink, anchor="mm")
    if head_hot:
        d.text((64, 89), "Sensor hot", font=f_small, fill=PURPLE, anchor="mm")
    else:
        d.text((64, 89), f"Target {target}° ±{tol}", font=f_small,
               fill=BLACK if flash else MUTED, anchor="mm")
    lo, hi = IDLE_BELOW, target + tol + HOT_SPAN
    x0, x1, y, h = 8, 120, 108, 8

    def xpos(v):
        f = min(max((v - lo) / max(hi - lo, 1), 0), 1)
        return x0 + round(f * (x1 - x0))

    d.rectangle([x0, y, x1 - 1, y + h - 1], fill=BLACK if flash else TRACK)
    w0, w1 = xpos(target - tol), xpos(target + tol)
    d.rectangle([w0, y, w0 + max(w1 - w0, 2) - 1, y + h - 1], fill=BLACK if flash else WINDOW)
    if t is not None and zone > 0:
        xn = xpos(t)
        d.rectangle([x0, y, x0 + max(xn - x0, 1) - 1, y + h - 1], fill=BLACK if flash else accent)
        d.rectangle([xn - 1, y - 4, xn + 1, y + h + 3], fill=ink)
    return img


def mix(a, b, f):
    f = min(max(f, 0.0), 1.0)
    return tuple(round(x + (y - x) * f) for x, y in zip(a, b))


def level_over(t, target):
    if t is None:
        return 0.0, 0.0
    return (min(max((t - IDLE_BELOW) / max(target - IDLE_BELOW, 1), 0), 1),
            min(max((t - target) / 60.0, 0), 1))


def shade_at(up, over):
    """The fill colour at a point along the fill (0 empty, 1 at the target)."""
    c = mix(G_FILL, G_WARM, up * 2) if up < 0.5 else mix(G_WARM, G_HOT, (up - 0.5) * 2)
    return mix(c, G_HOT, over)


def glass(fonts, t, target=260, label="", line=None, flash=False, steady=False, ha=True,
          minimal=False):
    """The Glass layout: fills toward the target. Minimal: only the glass and the temperature."""
    f_temp, f_state, f_small = fonts
    img = Image.new("RGB", (128, 128), BLACK)
    d = ImageDraw.Draw(img)
    level, over = level_over(t, target)
    h = 128 if flash else round(level * 128)
    if flash:
        d.rectangle([0, 0, 127, 127], fill=WHITE)
    else:
        for y in range(128 - h, 128):
            d.line([0, y, 127, y], fill=shade_at((127 - y) / 127, over))
    ink = BLACK if flash else WHITE
    temp = "--" if t is None else f"{t:.0f}°"
    if minimal:
        d.text((64, 64), temp, font=f_temp, fill=ink, anchor="mm")
        return img
    d.text((64, 11), label, font=f_state, fill=ink, anchor="mm")
    if ha:
        d.ellipse([119, 4, 123, 8], fill=ink)
    d.text((64, 54), temp, font=f_temp, fill=ink, anchor="mm")
    d.text((64, 88), line if line is not None else f"Target {target:.0f}°", font=f_small,
           fill=ink, anchor="mm")
    if steady:
        d.text((64, 110), "Steady", font=f_small, fill=ink, anchor="mm")
    return img


def ring(fonts, t, target=260, line=None, steady=False, ha=True, minimal=False):
    """The Ring layout: a 270° gauge round the temperature, full at the target, with the
    target line in the gap at the bottom. Minimal: only the ring and the number."""
    f_temp, f_state, f_small = fonts
    img = Image.new("RGB", (128, 128), BLACK)
    d = ImageDraw.Draw(img)
    level, over = level_over(t, target)
    rcx, rcy, r_out, r_in, n = (64, 64, 60, 49, 90) if minimal else (64, 58, 56, 46, 90)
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
    temp = "--" if t is None else f"{t:.0f}"
    if minimal:
        d.text((rcx, rcy), temp, font=f_temp, fill=WHITE, anchor="mm")
        return img
    if ha:
        d.ellipse([119, 4, 123, 8], fill=WHITE)
    d.text((rcx, rcy - 4), temp, font=f_temp, fill=WHITE, anchor="mm")
    d.text((64, 119), line if line is not None else f"Target {target:.0f}°", font=f_small,
           fill=WHITE, anchor="mm")
    if steady:
        d.text((rcx, rcy + 24), "Steady", font=f_small, fill=MUTED, anchor="mm")
    return img


def profile(fonts, name, temp, index, first_press=False):
    """Picking a profile with the button."""
    f_temp, f_state, f_small = fonts
    accent = PROFILE[name]
    img = Image.new("RGB", (128, 128), BLACK)
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, 127, 25], fill=accent)
    d.text((64, 13), name, font=f_state, fill=BLACK, anchor="mm")
    d.text((64, 54), f"{temp:.0f}°", font=f_temp, fill=accent, anchor="mm")
    if first_press:
        d.text((64, 84), "Press again", font=f_small, fill=WHITE, anchor="mm")
        d.text((64, 99), "to change", font=f_small, fill=WHITE, anchor="mm")
    else:
        d.text((64, 89), "Target set", font=f_small, fill=MUTED, anchor="mm")
    for i in range(3):
        x, y, r = 52 + i * 12, 117, 4
        if i == index:
            d.ellipse([x - r, y - r, x + r, y + r], fill=accent)
        else:
            d.ellipse([x - r, y - r, x + r, y + r], outline=MUTED)
    return img


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("--layouts")
    ap.add_argument("--fonts", default=os.path.join(os.path.dirname(__file__), "fonts"))
    a = ap.parse_args()
    fonts = (load(a.fonts, "JetBrains Mono", 700, 40),
             load(a.fonts, "Unbounded", 800, 13),
             load(a.fonts, "Figtree", 600, 13))
    states = [
        ("Idle", screen(fonts, 24, "IDLE", MUTED, False, zone=0)),
        ("Heating", screen(fonts, 182, "HEATING", BLUE, True, zone=1)),
        ("Cooling", screen(fonts, 334, "COOLING", RED, True, zone=3)),
        ("Almost there", screen(fonts, 268, "ALMOST", AMBER, False, zone=3)),
        ("Ready, flashing", screen(fonts, 252, "READY", GREEN, False, zone=2, flash=True)),
        ("Ready", screen(fonts, 249, "READY", GREEN, False, zone=2)),
        ("Dunk alarm", screen(fonts, 118, "", CYAN, False, dunk=True)),
        ("Sensor too hot", screen(fonts, 290, "COOLING", RED, True, zone=3, head_hot=True)),
    ]
    sheet(states, a.out, a.fonts)
    if a.layouts:
        layouts = [
            ("Glass, heating", glass(fonts, 184, label="HEATING")),
            ("Glass, cooling", glass(fonts, 274, label="COOLING", line="Ready in 15 s")),
            ("Ring", ring(fonts, 231, steady=True)),
            ("Glass minimal", glass(fonts, 231, minimal=True)),
            ("Ring minimal", ring(fonts, 231, minimal=True)),
            ("Ready, flashing", glass(fonts, 259, label="COOLING", flash=True)),
            ("First click", profile(fonts, "MEDIUM", 260, 1, first_press=True)),
            ("Profile picked", profile(fonts, "HIGH", 300, 2)),
        ]
        sheet(layouts, a.layouts, a.fonts)


def sheet(states, out, font_dir, cols=4):
    """Screens side by side, cols to a row, each in a plain AtomS3 body with its name."""
    scale, pad, cap = 3, 28, 44
    rows = (len(states) + cols - 1) // cols
    cw, ch = 128 * scale + 2 * pad, 128 * scale + 2 * pad + cap
    img_sheet = Image.new("RGB", (cols * cw, rows * ch), (0x0B, 0x0C, 0x0F))
    d = ImageDraw.Draw(img_sheet)
    f_cap = load(font_dir, "Figtree", 600, 26)
    for i, (name, img) in enumerate(states):
        cx, cy = (i % cols) * cw, (i // cols) * ch
        # the AtomS3 body around the screen
        d.rounded_rectangle([cx + pad - 14, cy + pad - 14, cx + cw - pad + 13, cy + pad + 128 * scale + 13],
                            radius=26, fill=(0x1E, 0x20, 0x26))
        img_sheet.paste(img.resize((128 * scale, 128 * scale), Image.NEAREST), (cx + pad, cy + pad))
        d.text((cx + cw // 2, cy + pad + 128 * scale + cap // 2 + 10), name, font=f_cap,
               fill=WHITE, anchor="mm")
    img_sheet.save(out, optimize=True)


if __name__ == "__main__":
    main()
