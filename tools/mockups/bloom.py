import sys
from PIL import Image, ImageFilter, ImageChops
import numpy as np
def bloom(src, dst, maskp, gain=1.0, radius=None):
    im = Image.open(src).convert('RGB')
    a = np.asarray(im).astype(np.float32) / 255
    glow = Image.open(maskp).convert('RGB')
    r = radius or max(4, im.width // 120)
    g1 = np.asarray(glow.filter(ImageFilter.GaussianBlur(r))).astype(np.float32) / 255
    g2 = np.asarray(glow.filter(ImageFilter.GaussianBlur(r * 3))).astype(np.float32) / 255
    out = 1 - (1 - a) * (1 - np.clip((g1 * 0.8 + g2 * 0.6) * gain, 0, 1))  # screen blend
    Image.fromarray((np.clip(out, 0, 1) * 255).astype(np.uint8)).save(dst, optimize=True)
if __name__ == '__main__':
    bloom(sys.argv[1], sys.argv[2], sys.argv[3], *(float(x) for x in sys.argv[4:]))
