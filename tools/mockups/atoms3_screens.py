"""AtomS3 screen states, drawn the way firmware/dabwrong-atoms3.yaml draws them.

Usage: python atoms3_screens.py OUT.png [--fonts DIR]

DIR holds the brand fonts that build.sh downloads (variable fonts), or the static
ones ESPHome caches in firmware/.esphome/font/. Keep the layout numbers in step
with the display lambda in the firmware.
"""
import argparse
import glob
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


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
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
    scale, pad, cap = 3, 28, 44
    cols, rows = 4, 2
    cw, ch = 128 * scale + 2 * pad, 128 * scale + 2 * pad + cap
    sheet = Image.new("RGB", (cols * cw, rows * ch), (0x0B, 0x0C, 0x0F))
    d = ImageDraw.Draw(sheet)
    f_cap = load(a.fonts, "Figtree", 600, 26)
    for i, (name, img) in enumerate(states):
        cx, cy = (i % cols) * cw, (i // cols) * ch
        # the AtomS3 body around the screen
        d.rounded_rectangle([cx + pad - 14, cy + pad - 14, cx + cw - pad + 13, cy + pad + 128 * scale + 13],
                            radius=26, fill=(0x1E, 0x20, 0x26))
        sheet.paste(img.resize((128 * scale, 128 * scale), Image.NEAREST), (cx + pad, cy + pad))
        d.text((cx + cw // 2, cy + pad + 128 * scale + cap // 2 + 10), name, font=f_cap,
               fill=WHITE, anchor="mm")
    sheet.save(a.out, optimize=True)


if __name__ == "__main__":
    main()
