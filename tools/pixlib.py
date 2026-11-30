"""Helper menggambar pixel art tanpa antialias (Pillow + numpy)."""
import math
import numpy as np
from PIL import Image, ImageDraw


def shade(c, f):
    """f>1 lebih terang, f<1 lebih gelap."""
    if f >= 1:
        return tuple(int(min(255, v + (255 - v) * (f - 1))) for v in c[:3])
    return tuple(int(v * f) for v in c[:3])


def mix(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


class Canvas:
    """Kanvas dengan margin transparan `pad` di semua sisi; koordinat menggambar tetap relatif ke area (w,h),
    sehingga bentuk tidak pernah terpotong tepi frame (outline pun muat)."""
    def __init__(self, w, h, pad=0):
        self.w, self.h, self.pad = w, h, pad
        self.img = Image.new("RGBA", (w + 2 * pad, h + 2 * pad), (0, 0, 0, 0))
        self.d = ImageDraw.Draw(self.img)

    def _r(self, v):
        return int(round(v)) + self.pad

    def poly(self, pts, col):
        self.d.polygon([(self._r(x), self._r(y)) for x, y in pts], fill=col + (255,))

    def rect(self, x0, y0, x1, y1, col):
        self.d.rectangle([self._r(x0), self._r(y0), self._r(x1), self._r(y1)], fill=col + (255,))

    def ell(self, x0, y0, x1, y1, col):
        self.d.ellipse([self._r(x0), self._r(y0), self._r(x1), self._r(y1)], fill=col + (255,))

    def line(self, p0, p1, col, w=1):
        self.d.line([(self._r(p0[0]), self._r(p0[1])), (self._r(p1[0]), self._r(p1[1]))], fill=col + (255,), width=w)

    def px(self, x, y, col):
        X, Y = self._r(x), self._r(y)
        if 0 <= X < self.img.width and 0 <= Y < self.img.height:
            self.img.putpixel((X, Y), col + (255,))

    def limb(self, p0, p1, w, col):
        """Segmen tebal (lengan/kaki/ekor) sebagai polygon agar tetap tegas."""
        dx, dy = p1[0] - p0[0], p1[1] - p0[1]
        L = math.hypot(dx, dy) or 1
        nx, ny = -dy / L * w / 2, dx / L * w / 2
        self.poly([(p0[0] + nx, p0[1] + ny), (p1[0] + nx, p1[1] + ny),
                   (p1[0] - nx, p1[1] - ny), (p0[0] - nx, p0[1] - ny)], col)


def finish(cv, outline=None, rim=True, rim_amt=0.30, form=True, sel=True):
    """Pipeline shading pixel-art:
       - rim-light hangat di tepi kiri-atas, bayangan DINGIN keunguan di tepi kanan-bawah (hue-shift)
       - volume vertikal halus (atas sedikit lebih terang, bawah lebih gelap)
       - outline selektif: warna kontur = warna piksel tetangga yang digelapkan (bukan hitam rata)"""
    a = np.array(cv.img).astype(np.float32)
    h, w = a.shape[:2]
    alpha = a[:, :, 3] > 0
    pad = np.pad(alpha, 1)
    rgb = a[:, :, :3]
    if form and alpha.any():
        ys = np.where(alpha.any(axis=1))[0]; y0, y1 = ys.min(), ys.max()
        t = ((np.arange(h) - y0) / max(1, y1 - y0))[:, None]
        k = (1.07 - 0.20 * np.clip(t, 0, 1))[:, :, None]
        rgb[:] = np.where(alpha[:, :, None], np.clip(rgb * k, 0, 255), rgb)
    if rim:
        ul = ~pad[0:h, 0:w]; up = ~pad[0:h, 1:w + 1]; dr = ~pad[2:h + 2, 2:w + 2]; dn = ~pad[2:h + 2, 1:w + 1]
        lit = alpha & (ul | up)
        shd = alpha & (dr | dn) & ~lit
        warm = np.array([10, 4, -8], np.float32); cold = np.array([-4, -2, 14], np.float32)
        rgb[lit] = np.clip(rgb[lit] + (255 - rgb[lit]) * rim_amt + warm, 0, 255)
        rgb[shd] = np.clip(rgb[shd] * (1 - rim_amt * 1.1) + cold, 0, 255)
    a[:, :, :3] = rgb
    nb = (pad[0:h, 1:w + 1] | pad[2:h + 2, 1:w + 1] | pad[1:h + 1, 0:w] | pad[1:h + 1, 2:w + 2])
    edge = nb & ~alpha
    out = np.zeros((h, w, 4), np.float32)
    if sel and outline is None:
        pa = np.pad(a, ((1, 1), (1, 1), (0, 0)))
        pm = np.pad(alpha.astype(np.float32), 1)
        acc = np.zeros((h, w, 3), np.float32); cnt = np.zeros((h, w), np.float32)
        for dy, dx in ((0, 1), (2, 1), (1, 0), (1, 2)):
            m = pm[dy:dy + h, dx:dx + w]
            acc += pa[dy:dy + h, dx:dx + w, :3] * m[:, :, None]; cnt += m
        avg = acc / np.maximum(cnt, 1)[:, :, None]
        col = avg * 0.22 + np.array([8, 4, 18], np.float32)
        a[edge] = np.concatenate([col[edge], np.full((edge.sum(), 1), 255, np.float32)], axis=1)
    else:
        oc = outline or (14, 10, 20)
        a[edge] = (oc[0], oc[1], oc[2], 255)
    return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), "RGBA")


def sheet(frames):
    w, h = frames[0].size
    out = Image.new("RGBA", (w * len(frames), h), (0, 0, 0, 0))
    for i, f in enumerate(frames):
        out.paste(f, (i * w, 0))
    return out


# ---------- Latar ----------
BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16.0


def dither_gradient(w, h, top, bot, levels=10, y0=0, y1=None):
    """Gradasi vertikal diposterisasi dengan ordered dithering (tampak 'pixel art')."""
    y1 = h if y1 is None else y1
    ys = np.clip((np.arange(h) - y0) / max(1, (y1 - y0)), 0, 1)[:, None] * np.ones((1, w))
    xs = np.arange(w)[None, :]
    th = BAYER[np.arange(h)[:, None] % 4, xs % 4]
    q = np.floor(ys * (levels - 1) + th) / (levels - 1)
    q = np.clip(q, 0, 1)
    out = np.zeros((h, w, 3))
    for c in range(3):
        out[:, :, c] = top[c] + (bot[c] - top[c]) * q
    return out.astype(np.uint8)


def to_img(arr):
    return Image.fromarray(arr, "RGB").convert("RGBA")
