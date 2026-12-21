"""M5StickC Plus screen states, drawn the way firmware/dabwrong-stickc-plus.yaml draws them.

Usage: python stickc_screens.py OUT.png [--fonts DIR]

DIR holds the brand fonts that build.sh downloads (variable fonts), or the static
ones ESPHome caches in firmware/.esphome/font/. Keep the layout numbers and the
glass colours in step with the display lambda in the firmware.
"""
import argparse
import os

from PIL import Image, ImageDraw

from atoms3_screens import load

W, H, CX = 135, 240, 67
BLACK = (0x12, 0x13, 0x17)
WHITE = (0xF4, 0xF6, 0xF8)
MUTED = (0x8A, 0x90, 0x9A)
CYAN = (0x00, 0xC8, 0xFF)
G_FILL, G_WARM, G_HOT = (0x12, 0xA0, 0x40), (0xE6, 0x9A, 0x00), (0xD2, 0x1C, 0x12)
PROFILE = {"LOW": (0, 255, 0), "MEDIUM": (255, 110, 0), "HIGH": (255, 0, 0)}

IDLE_BELOW = 60


def mix(a, b, f):
    f = min(max(f, 0.0), 1.0)
    return tuple(round(x + (y - x) * f) for x, y in zip(a, b))


def glass(fonts, t, target=260, label="", line=None, bat=82, muted=False, flash=False,
          steady=False, ha=True):
    """The main screen: a glass that fills toward the target."""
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


def profile(fonts, name, temp, index):
    """Picking a profile with button A."""
    f_temp, f_state, f_small = fonts
    accent = PROFILE[name]
    img = Image.new("RGB", (W, H), BLACK)
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, W - 1, 31], fill=accent)
    d.text((CX, 16), name, font=f_state, fill=BLACK, anchor="mm")
    d.text((CX, 90), f"{temp:.0f}°", font=f_temp, fill=accent, anchor="mm")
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
    scale, pad, cap = 2, 34, 48
    cols, rows = 4, 2
    sw, sh = W * scale, H * scale
    cw, ch = sw + 2 * pad, sh + 2 * pad + 70 + cap
    sheet = Image.new("RGB", (cols * cw, rows * ch), (0x0B, 0x0C, 0x0F))
    d = ImageDraw.Draw(sheet)
    f_cap = load(a.fonts, "Figtree", 600, 26)
    for i, (name, img) in enumerate(states):
        x, y = (i % cols) * cw + pad, (i // cols) * ch + pad
        # a plain stick body around the screen, with button A below it
        d.rounded_rectangle([x - 20, y - 22, x + sw + 19, y + sh + 86], radius=30,
                            fill=(0x1E, 0x20, 0x26), outline=(0x2E, 0x31, 0x39), width=3)
        d.rounded_rectangle([x + sw // 2 - 34, y + sh + 26, x + sw // 2 + 33, y + sh + 62],
                            radius=10, fill=(0x2A, 0x2D, 0x35))
        sheet.paste(img.resize((sw, sh), Image.NEAREST), (x, y))
        d.text(((i % cols) * cw + cw // 2, y + sh + 86 + cap // 2 + 12), name, font=f_cap,
               fill=WHITE, anchor="mm")
    sheet.save(a.out, optimize=True)


if __name__ == "__main__":
    main()
