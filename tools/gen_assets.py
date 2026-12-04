#!/usr/bin/env python3
"""Generator seluruh aset pixel art game (ORIGINAL, prosedural). Jalankan: python3 tools/gen_assets.py
Hasil: assets/sprites/*.png + sprites.cfg, assets/backgrounds/*.png (640x360), assets/ui/icons.png, assets/fx/*.png"""
import os, math, random
import numpy as np
from PIL import Image, ImageDraw
from pixlib import Canvas, finish, sheet, shade, mix, dither_gradient, to_img
from chars import CHARS, PAD, DIMS

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
A = os.path.join(ROOT, "assets")
W, H = 640, 360


def save(img, *p):
    path = os.path.join(A, *p)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    img.save(path)


# ============================================================ LATAR
def new_bg(top, bot, y1=230, levels=12):
    return to_img(dither_gradient(W, H, top, bot, levels, 0, y1))


def stars(img, rnd, n, ymax, col=(230, 230, 255)):
    for _ in range(n):
        x, y = rnd.randrange(W), rnd.randrange(ymax)
        img.putpixel((x, y), col + (255,) if rnd.random() < .7 else shade(col, .6) + (255,))


def _halo(img, cx, cy, rad, col, amax, step):
    ov = Image.new("RGBA", img.size, (0, 0, 0, 0)); d = ImageDraw.Draw(ov)
    for k in range(rad, 0, -step):
        d.ellipse([cx - k, cy - k, cx + k, cy + k], fill=col + (int(amax * (rad - k + step) / rad),))
    img.alpha_composite(ov)


def moon(img, cx, cy, r, col, halo):
    _halo(img, cx, cy, r + 36, halo, 70, 4)
    d = ImageDraw.Draw(img)
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=col + (255,))
    for dx, dy, rr in ((-r // 3, -r // 4, r // 5), (r // 4, r // 5, r // 4), (-r // 5, r // 2, r // 7)):
        d.ellipse([cx + dx - rr, cy + dy - rr, cx + dx + rr, cy + dy + rr], fill=shade(col, .86) + (255,))


def ridge(img, rnd, base, amp, col, seed, step=4, haze=None):
    r = random.Random(seed)
    ph = [r.random() * 6.28 for _ in range(4)]
    pts = [(0, H)]
    for x in range(0, W + step, step):
        y = base - amp * (0.55 * math.sin(x / 90 + ph[0]) + 0.3 * math.sin(x / 37 + ph[1]) + 0.15 * math.sin(x / 15 + ph[2]))
        pts.append((x, int(y)))
    pts.append((W, H))
    ImageDraw.Draw(img).polygon(pts, fill=col + (255,))


def pines(img, y_base, n, hmin, hmax, col, seed, x0=0, x1=W):
    r = random.Random(seed); d = ImageDraw.Draw(img)
    for _ in range(n):
        x = r.randrange(x0, x1); h = r.randint(hmin, hmax); w = h // 3 + 3
        d.rectangle([x - 1, y_base - 3, x + 1, y_base + 4], fill=shade(col, .7) + (255,))
        for t in range(4):
            yy = y_base - 2 - t * h // 4; ww = w - t * w // 5
            d.polygon([(x - ww, yy), (x + ww, yy), (x, yy - h // 2 + t * 2)], fill=col + (255,))


def dead_trees(img, y_base, n, col, seed):
    r = random.Random(seed); d = ImageDraw.Draw(img)
    for _ in range(n):
        x = r.randrange(W); h = r.randint(40, 90)
        d.line([(x, y_base), (x, y_base - h)], fill=col + (255,), width=3)
        for k in range(3):
            yy = y_base - h + k * 14 + 6; s = 1 if r.random() < .5 else -1
            d.line([(x, yy + 8), (x + s * r.randint(10, 22), yy - r.randint(4, 12))], fill=col + (255,), width=2)


def ground(img, y0, c1, c2, seed, speck=(70, 90, 70)):
    r = random.Random(seed); a = np.array(img)
    g = dither_gradient(W, H, c1, c2, 8, y0, H)
    a[y0:, :, :3] = g[y0:]
    for _ in range(900):
        x, y = r.randrange(W), r.randrange(y0, H)
        a[y, x, :3] = speck
    return Image.fromarray(a, "RGBA")


def glow(img, cx, cy, rad, col, a=60):
    _halo(img, cx, cy, rad, col, min(120, a), 4)


def house(img, x, y, w, h, wall, roof, lit=True, seed=0):
    d = ImageDraw.Draw(img)
    d.rectangle([x, y - h, x + w, y], fill=wall + (255,))
    d.polygon([(x - 4, y - h), (x + w + 4, y - h), (x + w // 2, y - h - h // 2 - 4)], fill=roof + (255,))
    d.rectangle([x + w - 8, y - h - h // 2 - 2, x + w - 4, y - h], fill=shade(wall, .7) + (255,))
    for i in range(max(1, w // 18)):
        wx = x + 6 + i * 16
        col = (255, 196, 90) if lit and (i + seed) % 2 == 0 else (30, 28, 40)
        d.rectangle([wx, y - h + 8, wx + 6, y - h + 15], fill=col + (255,))
    d.rectangle([x + w // 2 - 3, y - 12, x + w // 2 + 3, y], fill=(40, 28, 24, 255))


def vignette(img, amt=0.55):
    a = np.array(img).astype(np.float32)
    yy, xx = np.mgrid[0:H, 0:W]
    d = np.sqrt(((xx - W / 2) / (W / 2)) ** 2 + ((yy - H * 0.45) / (H * 0.7)) ** 2)
    f = 1 - np.clip(d - 0.55, 0, 1) * amt
    a[:, :, :3] *= f[:, :, None]
    return Image.fromarray(a.astype(np.uint8), "RGBA")


def bg_title():
    r = random.Random(1)
    im = new_bg((8, 6, 22), (84, 40, 72), 220); stars(im, r, 120, 150)
    moon(im, 450, 110, 52, (236, 222, 200), (200, 120, 160))
    ridge(im, r, 210, 40, (40, 26, 52), 2); ridge(im, r, 235, 25, (26, 18, 38), 3)
    d = ImageDraw.Draw(im)
    # reruntuhan benteng di tebing
    for x, w, h in ((380, 30, 90), (410, 18, 120), (436, 34, 70), (470, 16, 100), (492, 40, 60), (350, 22, 50)):
        d.rectangle([x, 232 - h, x + w, 240], fill=(16, 12, 24, 255))
        for k in range(0, w, 8): d.rectangle([x + k, 232 - h - 6, x + k + 4, 232 - h], fill=(16, 12, 24, 255))
    for x, y in ((398, 150), (420, 140), (452, 170)): d.rectangle([x, y, x + 3, y + 5], fill=(255, 190, 90, 255))
    d.polygon([(470, 80), (490, 70), (520, 78), (540, 62), (524, 86), (492, 88)], fill=(10, 8, 16, 255))  # siluet naga melintas bulan
    pines(im, 262, 26, 50, 110, (14, 12, 26), 5); pines(im, 300, 18, 80, 150, (8, 6, 16), 6)
    im = ground(im, 290, (10, 8, 20), (4, 3, 10), 7, (30, 24, 44))
    return vignette(im, .6)


def bg_village():
    r = random.Random(11)
    im = new_bg((10, 12, 34), (70, 50, 86), 190); stars(im, r, 90, 120)
    moon(im, 130, 70, 28, (226, 218, 200), (150, 130, 190))
    ridge(im, r, 150, 26, (34, 28, 56), 12); ridge(im, r, 180, 18, (24, 20, 42), 13)
    pines(im, 190, 18, 40, 80, (18, 22, 36), 14)
    for i, (x, w, h) in enumerate(((330, 56, 34), (410, 44, 30), (480, 64, 38), (560, 46, 28))):
        house(im, x, 202, w, h, (70, 52, 56), (46, 30, 40), True, i)
    glow(im, 436, 192, 40, (255, 170, 60), 70)
    im = ground(im, 204, (30, 36, 34), (10, 12, 14), 15, (56, 70, 52))
    d = ImageDraw.Draw(im)
    for x in range(300, 640, 10): d.line([(x, 210), (x, 220)], fill=(54, 38, 30, 255), width=2)
    d.line([(300, 213), (640, 213)], fill=(54, 38, 30, 255), width=2)
    return vignette(im, .5)


def bg_forest():
    r = random.Random(21)
    im = new_bg((12, 10, 28), (84, 56, 78), 200); stars(im, r, 60, 100)
    moon(im, 520, 64, 22, (222, 214, 196), (140, 120, 170))
    ridge(im, r, 140, 30, (36, 30, 58), 22)
    pines(im, 176, 30, 40, 80, (22, 24, 44), 23); pines(im, 196, 26, 60, 110, (16, 20, 34), 24)
    im = ground(im, 206, (22, 28, 30), (8, 10, 12), 25, (46, 60, 44))
    pines(im, 238, 7, 130, 190, (6, 8, 14), 26, 0, 120); pines(im, 238, 7, 130, 190, (6, 8, 14), 27, 520, 640)
    return vignette(im, .55)


def bg_shop():
    r = random.Random(31)
    a = np.zeros((H, W, 4), np.uint8); a[:, :, 3] = 255
    a[:, :, :3] = dither_gradient(W, H, (40, 28, 26), (22, 14, 16), 8, 0, H)
    im = Image.fromarray(a, "RGBA"); d = ImageDraw.Draw(im)
    for x in range(0, W, 24): d.line([(x, 0), (x, 210)], fill=(30, 20, 20, 255), width=1)         # papan kayu
    d.rectangle([0, 206, W, H], fill=(52, 34, 26, 255)); d.rectangle([0, 206, W, 210], fill=(90, 62, 40, 255))
    for sx in (40, 330):                                                                                   # rak ramuan
        d.rectangle([sx, 60, sx + 250, 66], fill=(96, 66, 42, 255)); d.rectangle([sx, 120, sx + 250, 126], fill=(96, 66, 42, 255))
        for row, y in enumerate((60, 120)):
            for k in range(9):
                col = [(210, 50, 60), (230, 130, 40), (80, 190, 110), (130, 100, 220)][(k + row) % 4]
                bx = sx + 10 + k * 27
                d.rectangle([bx, y - 20, bx + 10, y - 1], fill=col + (255,)); d.rectangle([bx + 3, y - 26, bx + 7, y - 20], fill=(200, 190, 170, 255))
    for lx in (180, 470):                                                                                  # lentera
        d.line([(lx, 0), (lx, 30)], fill=(20, 14, 14, 255)); glow(im, lx, 40, 70, (255, 180, 70), 90)
        d.rectangle([lx - 6, 30, lx + 6, 48], fill=(255, 206, 110, 255))
    d.rectangle([140, 160, 500, 206], fill=(84, 56, 36, 255)); d.rectangle([140, 156, 500, 162], fill=(120, 82, 52, 255))  # meja
    return vignette(im, .5)


def bg_smith():
    r = random.Random(41)
    a = np.zeros((H, W, 4), np.uint8); a[:, :, 3] = 255
    a[:, :, :3] = dither_gradient(W, H, (26, 24, 30), (14, 12, 16), 8, 0, H)
    im = Image.fromarray(a, "RGBA"); d = ImageDraw.Draw(im)
    for y in range(0, 206, 18):
        for x in range((y // 18) % 2 * 20, W, 40): d.rectangle([x, y, x + 38, y + 16], outline=(36, 34, 42, 255))
    d.rectangle([0, 206, W, H], fill=(34, 30, 34, 255)); d.rectangle([0, 206, W, 209], fill=(60, 54, 60, 255))
    glow(im, 470, 150, 150, (255, 120, 30), 120)
    d.rectangle([420, 90, 540, 206], fill=(40, 34, 38, 255)); d.rectangle([436, 130, 524, 206], fill=(255, 130, 40, 255))
    d.rectangle([448, 150, 512, 206], fill=(255, 210, 90, 255))
    d.polygon([(400, 206), (440, 190), (520, 190), (560, 206)], fill=(24, 22, 26, 255))                      # landasan
    d.rectangle([60, 40, 62, 120], fill=(20, 18, 22, 255))
    for k, x in enumerate(range(80, 330, 40)):
        d.line([(x, 40), (x, 70 + k % 3 * 10)], fill=(20, 18, 22, 255)); d.polygon([(x - 8, 70 + k % 3 * 10), (x + 8, 70 + k % 3 * 10), (x, 100 + k % 3 * 10)], fill=(120, 126, 140, 255))
    return vignette(im, .5)


def bg_battle(kind):
    r = random.Random({"forest": 51, "road": 61, "cliff": 71}[kind])
    if kind == "forest":
        im = new_bg((8, 14, 30), (52, 76, 96), 210); stars(im, r, 60, 110)
        moon(im, 140, 70, 26, (214, 226, 240), (110, 150, 200))
        ridge(im, r, 150, 30, (26, 40, 62), 52); pines(im, 180, 26, 50, 100, (16, 28, 44), 53)
        pines(im, 202, 20, 80, 130, (10, 18, 30), 54)
        im = ground(im, 214, (30, 46, 52), (8, 14, 18), 55, (60, 84, 90))
        pines(im, 250, 5, 150, 200, (4, 8, 14), 56, 0, 90); pines(im, 250, 5, 150, 200, (4, 8, 14), 57, 560, 640)
    elif kind == "road":
        im = new_bg((24, 12, 26), (130, 66, 62), 210); stars(im, r, 40, 80)
        moon(im, 500, 80, 30, (236, 190, 150), (210, 110, 90))
        ridge(im, r, 160, 34, (52, 28, 44), 62); dead_trees(im, 190, 9, (22, 12, 24), 63)
        im = ground(im, 214, (56, 36, 38), (20, 12, 16), 64, (96, 66, 60))
        d = ImageDraw.Draw(im)
        d.polygon([(250, 360), (390, 360), (350, 214), (290, 214)], fill=(70, 50, 46, 255))                    # jalan tanah
        for x, h in ((70, 70), (110, 46), (540, 80), (580, 50)):                                              # pilar runtuh
            d.rectangle([x, 214 - h, x + 18, 218], fill=(40, 30, 40, 255)); d.polygon([(x, 214 - h), (x + 18, 214 - h), (x + 12, 214 - h - 8)], fill=(40, 30, 40, 255))
    else:
        im = new_bg((24, 6, 10), (176, 52, 24), 214); stars(im, r, 30, 70, (255, 200, 160))
        moon(im, 320, 92, 40, (236, 90, 60), (255, 120, 40))
        ridge(im, r, 150, 50, (60, 16, 20), 72); ridge(im, r, 182, 36, (34, 10, 14), 73)
        glow(im, 120, 190, 100, (255, 100, 30), 130); glow(im, 540, 196, 100, (255, 100, 30), 130)
        im = ground(im, 216, (40, 12, 14), (10, 4, 6), 74, (84, 30, 26))
        d = ImageDraw.Draw(im)
        for x0 in (40, 200, 430, 560):                                                                          # aliran lava
            pts = [(x0, 216)]; x = x0
            for y in range(222, 360, 10): x += r.randint(-8, 8); pts.append((x, y))
            d.line(pts, fill=(255, 130, 40, 255), width=3); d.line(pts, fill=(255, 220, 110, 255), width=1)
        for x in range(0, W, 46):
            h = r.randint(20, 60); d.polygon([(x, 216), (x + 20, 216 - h), (x + 40, 216)], fill=(18, 6, 8, 255))
    return vignette(im, .6)


def bg_ending(good):
    r = random.Random(81 if good else 82)
    if good:
        im = new_bg((60, 40, 96), (250, 170, 90), 220, 14)
        d = ImageDraw.Draw(im)
        glow(im, 320, 214, 170, (255, 220, 140), 160)
        d.ellipse([290, 186, 350, 246], fill=(255, 240, 190, 255))
        ridge(im, r, 220, 26, (92, 60, 90), 83); ridge(im, r, 240, 18, (52, 34, 60), 84)
        for i, x in enumerate((60, 150, 450, 540)): house(im, x, 262, 46, 28, (48, 34, 44), (30, 20, 30), True, i)
        pines(im, 270, 14, 50, 90, (24, 18, 32), 85)
        im = ground(im, 266, (30, 24, 34), (10, 8, 14), 86, (60, 50, 60))
    else:
        im = new_bg((6, 2, 8), (60, 12, 20), 230); stars(im, r, 50, 120, (200, 160, 170))
        moon(im, 320, 110, 44, (170, 36, 40), (120, 20, 30))
        ridge(im, r, 220, 20, (24, 8, 14), 87); dead_trees(im, 250, 12, (10, 4, 8), 88)
        im = ground(im, 250, (18, 6, 10), (4, 2, 4), 89, (44, 16, 20))
    return vignette(im, .7)



# ============================================================ ARENA VOID (boss pamungkas)
def bg_void():
    r = random.Random(91)
    im = new_bg((6, 2, 16), (50, 18, 84), 232, 14); stars(im, r, 150, 190, (206, 176, 255))
    cx, cy = 320, 88
    _halo(im, cx, cy, 190, (150, 70, 255), 110, 4)
    d = ImageDraw.Draw(im)
    for rx, ry, col in ((150, 26, (70, 30, 130)), (120, 20, (120, 56, 200)), (92, 15, (180, 100, 255)), (66, 10, (236, 200, 255))):
        d.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], outline=col + (255,), width=3)
    d.ellipse([cx - 36, cy - 36, cx + 36, cy + 36], fill=(4, 2, 10, 255))
    d.ellipse([cx - 40, cy - 40, cx + 40, cy + 40], outline=(206, 150, 255, 255), width=2)
    for rx, ry, col in ((150, 26, (70, 30, 130)), (120, 20, (120, 56, 200)), (92, 15, (180, 100, 255)), (66, 10, (236, 200, 255))):
        d.arc([cx - rx, cy - ry, cx + rx, cy + ry], 15, 165, fill=col + (255,), width=3)      # bagian depan cakram
    for x, y, w, h in ((40, 120, 90, 26), (500, 100, 110, 30), (560, 170, 60, 18), (150, 168, 70, 20)):   # pulau batu melayang
        d.polygon([(x, y), (x + w, y), (x + w - 14, y + h), (x + w // 2, y + h + 10), (x + 14, y + h)], fill=(22, 12, 40, 255))
        d.rectangle([x, y - 3, x + w, y], fill=(40, 24, 66, 255))
    for x, h in ((20, 120), (84, 80), (556, 100), (610, 70)):                                           # pilar runtuh
        d.rectangle([x, 216 - h, x + 20, 220], fill=(18, 10, 32, 255)); d.polygon([(x, 216 - h), (x + 20, 216 - h), (x + 14, 216 - h - 12), (x + 4, 216 - h - 6)], fill=(18, 10, 32, 255))
    im = ground(im, 216, (30, 16, 48), (6, 2, 14), 92, (70, 40, 110))
    d = ImageDraw.Draw(im)
    for x0 in range(30, 640, 70):                                                                        # retakan berpendar
        pts = [(x0, 216)]; x = x0
        for y in range(222, 360, 9): x += r.randint(-9, 9); pts.append((x, y))
        d.line(pts, fill=(150, 70, 255, 255), width=2); d.line(pts, fill=(226, 190, 255, 255), width=1)
    d.rectangle([0, 216, W, 219], fill=(60, 34, 96, 255))
    return vignette(im, .7)


# ============================================================ FX: LUBANG HITAM, GLOW, AWAN
def fx_blackhole():
    N = 128; yy, xx = np.mgrid[0:N, 0:N]; cx = cy = N / 2 - 0.5
    dx, dy = xx - cx, yy - cy; r = np.hypot(dx, dy); th = np.arctan2(dy, dx)
    pal = np.array([(10, 5, 22), (44, 18, 86), (112, 52, 204), (190, 120, 255), (244, 226, 255)], np.uint8)
    bay = np.tile(BAYER_, (N // 4, N // 4))
    fr = []
    for i in range(8):
        grow = min(1.0, (i + 1) / 4); R = 62 * grow; core = 0.30 * R + 2
        ph = i * 0.85
        base = np.clip(1 - r / max(R, 1), 0, 1)
        arms = np.clip(np.sin(3 * th - 0.16 * r + ph * 1.3) * 1.6, 0, 1) ** 1.4          # 3 lengan spiral yang berputar
        ring = np.exp(-((r - core * 1.25) / (0.07 * R + 1)) ** 2)
        val = np.clip(1.05 * np.sqrt(base) * arms + 0.18 * base + 0.9 * ring, 0, 1.3)
        lvl = np.clip(np.floor(val * 4 + bay - 0.5), 0, 4).astype(int)
        rgb = pal[lvl]
        alpha = ((r <= core) | ((r <= R) & (np.sqrt(base) * (0.35 + arms) * 1.4 + bay * 0.4 > 0.55))) * 255
        rgb[r <= core] = pal[0]
        a = np.dstack([rgb, alpha.astype(np.uint8)])
        fr.append(Image.fromarray(a, "RGBA"))
    return sheet(fr)


def fx_glow():
    N = 128; yy, xx = np.mgrid[0:N, 0:N]; r = np.hypot(xx - N / 2 + .5, yy - N / 2 + .5) / (N / 2)
    a = np.clip(1 - r, 0, 1) ** 2.2
    arr = np.dstack([np.full((N, N), 255), np.full((N, N), 255), np.full((N, N), 255), (a * 255)]).astype(np.uint8)
    return Image.fromarray(arr, "RGBA")


def fx_clouds():
    Wc, Hc = 640, 140; X = np.arange(Wc)[None, :] / Wc; Y = np.arange(Hc)[:, None] / Hc
    rr = random.Random(3); n = np.zeros((Hc, Wc))
    for k in range(7):
        fx_ = rr.choice([1, 2, 3, 4, 5, 6]); fy_ = rr.choice([1, 2, 3]); ph = rr.random() * 6.28; amp = 1.0 / (1 + k * 0.6)
        n += amp * np.sin(2 * np.pi * fx_ * X + 2.2 * np.sin(2 * np.pi * fy_ * Y + ph) + ph * 1.7)
    n = (n - n.min()) / (n.max() - n.min())
    env = np.exp(-((Y - 0.5) / 0.30) ** 2)
    v = n * env
    bay = np.tile(BAYER_, (Hc // 4 + 1, Wc // 4))[:Hc, :Wc]
    lvl = np.clip(np.floor((v - 0.34) * 9 + bay), 0, 3)
    alpha = np.array([0, 60, 120, 180])[lvl.astype(int)]
    arr = np.dstack([np.full((Hc, Wc), 210), np.full((Hc, Wc), 200), np.full((Hc, Wc), 236), alpha]).astype(np.uint8)
    return Image.fromarray(arr, "RGBA")


from pixlib import BAYER as BAYER_
BAYER_ = (BAYER_ * 16).astype(float) / 16.0

# titik cahaya per latar: (x, y, radius, (r,g,b), kedip)
WARM = (255, 170, 70); MOONB = (150, 180, 255); MOONW = (230, 220, 200); RED = (255, 90, 50); VIO = (160, 80, 255)
def lights():
    L = {k: [] for k in ("title", "village", "forest", "shop", "smith", "b_forest", "b_road", "b_cliff", "b_void", "end_bad", "end_good")}
    L["title"] = [(450, 110, 130, MOONW, 0), (399, 152, 26, WARM, 1), (421, 142, 26, WARM, 1), (453, 172, 24, WARM, 1)]
    for i, (x, w, h) in enumerate(((330, 56, 34), (410, 44, 30), (480, 64, 38), (560, 46, 28))):
        for k in range(max(1, w // 18)):
            if (k + i) % 2 == 0: L["village"].append((x + 6 + k * 16 + 3, 202 - h + 11, 30, WARM, 1))
    L["village"].append((130, 70, 90, MOONB, 0)); L["forest"] = [(520, 64, 80, MOONB, 0)]
    L["shop"] = [(180, 40, 90, WARM, 1), (470, 40, 90, WARM, 1)]
    L["smith"] = [(480, 176, 150, (255, 130, 40), 1)]
    L["b_forest"] = [(140, 70, 100, MOONB, 0)]; L["b_road"] = [(500, 80, 100, (255, 190, 140), 0)]
    L["b_cliff"] = [(320, 92, 130, RED, 1), (120, 190, 100, (255, 110, 30), 1), (540, 196, 100, (255, 110, 30), 1)]
    L["b_void"] = [(320, 88, 190, VIO, 1), (320, 230, 140, (130, 60, 220), 1)]
    L["end_bad"] = [(320, 110, 120, (200, 40, 50), 0)]; L["end_good"] = [(320, 214, 220, (255, 200, 120), 0)]
    for i, x in enumerate((60, 150, 450, 540)): L["end_good"].append((x + 12, 262 - 28 + 12, 28, WARM, 1))
    return L

# ============================================================ IKON 16x16
ICON_NAMES = ["heart", "mind", "coin", "star", "energy", "karma", "potion_red", "potion_orange", "potion_green",
              "sword", "armor", "amulet", "talk", "eye", "boots", "bag", "arrow", "skull", "lock", "potion_cyan", "potion_pink"]


def icon(name):
    c = Canvas(16, 16); P = c.poly; E = c.ell; R = c.rect
    if name == "heart":
        E(1, 2, 8, 9, (214, 54, 70)); E(7, 2, 14, 9, (214, 54, 70)); P([(1, 7), (14, 7), (8, 14)], (214, 54, 70)); R(4, 4, 5, 5, (255, 170, 180))
    elif name == "mind":
        P([(8, 1), (14, 8), (8, 15), (2, 8)], (150, 96, 220)); P([(8, 1), (14, 8), (8, 8)], (190, 150, 250)); R(7, 6, 8, 9, (255, 240, 255))
    elif name == "coin":
        E(2, 2, 13, 13, (232, 186, 60)); E(5, 5, 10, 10, (190, 140, 36)); R(7, 6, 8, 9, (255, 236, 150))
    elif name == "star":
        P([(8, 1), (10, 6), (15, 6), (11, 9), (13, 14), (8, 11), (3, 14), (5, 9), (1, 6), (6, 6)], (84, 156, 240)); R(7, 5, 8, 7, (200, 230, 255))
    elif name == "energy":
        P([(9, 1), (3, 9), (7, 9), (6, 15), (13, 6), (9, 6)], (250, 220, 70))
    elif name == "karma":
        E(2, 2, 13, 13, (236, 232, 240)); P([(8, 2), (13, 8), (8, 14), (8, 8)], (30, 24, 40)); E(5, 3, 10, 8, (236, 232, 240)); E(5, 8, 10, 13, (30, 24, 40))
    elif name.startswith("potion"):
        col = {"potion_red": (220, 56, 70), "potion_orange": (240, 140, 44), "potion_green": (90, 200, 120), "potion_cyan": (70, 200, 230), "potion_pink": (236, 130, 190)}[name]
        R(6, 1, 9, 5, (200, 190, 170)); E(2, 5, 13, 15, col); R(6, 4, 9, 7, col); R(4, 8, 6, 9, shade(col, 1.6))
    elif name == "sword":
        c.limb((3, 13), (13, 3), 3, (214, 222, 238)); c.limb((2, 14), (5, 11), 3, (160, 110, 60)); c.limb((4, 8), (8, 12), 2, (230, 186, 70))
    elif name == "armor":
        P([(2, 2), (14, 2), (13, 10), (8, 15), (3, 10)], (150, 158, 178)); P([(8, 2), (14, 2), (13, 10), (8, 15)], (110, 118, 140)); R(7, 4, 8, 11, (230, 186, 70))
    elif name == "amulet":
        c.line((3, 1), (8, 8), (180, 150, 80)); c.line((13, 1), (8, 8), (180, 150, 80)); E(4, 7, 11, 14, (230, 186, 70)); E(6, 9, 9, 12, (70, 200, 220))
    elif name == "talk":
        E(1, 2, 14, 11, (236, 232, 224)); P([(4, 10), (3, 15), (9, 11)], (236, 232, 224)); R(4, 6, 5, 7, (40, 34, 50)); R(7, 6, 8, 7, (40, 34, 50)); R(10, 6, 11, 7, (40, 34, 50))
    elif name == "eye":
        P([(1, 8), (8, 3), (15, 8), (8, 13)], (236, 232, 224)); E(5, 5, 10, 11, (90, 190, 220)); R(7, 7, 8, 9, (20, 16, 28))
    elif name == "boots":
        P([(4, 2), (9, 2), (9, 9), (14, 11), (14, 14), (3, 14)], (150, 104, 66)); R(3, 13, 14, 14, (70, 46, 30))
    elif name == "bag":
        E(2, 5, 13, 15, (160, 112, 70)); R(5, 2, 10, 6, (120, 80, 50)); R(5, 6, 10, 7, (230, 186, 70))
    elif name == "arrow":
        P([(3, 2), (13, 8), (3, 14)], (250, 214, 100))
    elif name == "skull":
        E(2, 1, 13, 11, (236, 232, 218)); R(4, 10, 11, 14, (236, 232, 218)); R(4, 5, 6, 7, (30, 24, 36)); R(9, 5, 11, 7, (30, 24, 36)); R(7, 9, 8, 10, (30, 24, 36))
    elif name == "lock":
        R(3, 7, 12, 14, (200, 160, 70)); E(4, 1, 11, 10, (150, 150, 170)); R(6, 4, 9, 8, (0, 0, 0, 0)) if False else None; R(7, 9, 8, 12, (40, 30, 30))
    return finish(c, (14, 10, 20), rim=False)


# ============================================================ FX (64x64)
def fx_slash():
    fr = []
    for i in range(5):
        c = Canvas(64, 64); t = (i + 1) / 5
        a0, a1 = -50, -50 + 100 * min(1, t * 1.6)
        pts_o, pts_i = [], []
        for a in np.linspace(a0, a1, 14):
            ca, sa = math.cos(math.radians(a - 90)), math.sin(math.radians(a - 90))
            wid = 4 * math.sin(math.pi * (a - a0) / max(1, (a1 - a0) + 1e-3)) if a1 > a0 else 1
            pts_o.append((32 + ca * 26 + 18, 32 + sa * 26 + 18)); pts_i.append((32 + ca * (26 - wid - 3) + 18, 32 + sa * (26 - wid - 3) + 18))
        c.poly(pts_o + pts_i[::-1], (255, 255, 255))
        im = c.img
        if i >= 3:
            arr = np.array(im); arr[:, :, 3] = (arr[:, :, 3] * (0.6 if i == 3 else 0.3)).astype(np.uint8); im = Image.fromarray(arr, "RGBA")
        fr.append(im)
    return sheet(fr)


def fx_claw():
    fr = []
    for i in range(5):
        c = Canvas(64, 64)
        for k in range(3):
            if i >= k:
                x = 16 + k * 14; L = min(1, (i - k + 1) / 2)
                c.limb((x, 8), (x + 14 * L, 8 + 46 * L), 4 if i - k < 3 else 2, (255, 255, 255))
        im = c.img
        if i == 4:
            arr = np.array(im); arr[:, :, 3] = (arr[:, :, 3] * 0.45).astype(np.uint8); im = Image.fromarray(arr, "RGBA")
        fr.append(im)
    return sheet(fr)


def fx_fire():
    fr = []; r = random.Random(5)
    for i in range(6):
        c = Canvas(64, 64); s = 8 + i * 4 if i < 4 else 24 - (i - 3) * 4
        for col, k in (((200, 40, 20), 1.0), ((250, 130, 30), .75), ((255, 226, 120), .45)):
            for _ in range(5):
                cx, cy = 32 + r.randint(-s // 2, s // 2), 36 + r.randint(-s // 2, s // 2) - i
                rr = int(s * k * r.uniform(.5, 1))
                c.ell(cx - rr, cy - rr, cx + rr, cy + rr, col)
        fr.append(finish(c, (60, 8, 10), rim=False))
    return sheet(fr)


def fx_heal():
    fr = []; r = random.Random(9); pts = [(r.randint(10, 52), r.randint(20, 56)) for _ in range(9)]
    for i in range(6):
        c = Canvas(64, 64)
        for k, (x, y) in enumerate(pts):
            yy = y - i * 5 - k % 3 * 2
            if yy < 2: continue
            c.rect(x - 1, yy, x + 1, yy, (255, 255, 255)); c.rect(x, yy - 1, x, yy + 1, (255, 255, 255))
        fr.append(c.img)
    return sheet(fr)


# ============================================================ MAIN
def main():
    cfg = ["# Konfigurasi sprite (dibaca src/gfx/animation.c)",
           "# spr <kunci> <file> <frameW> <frameH> <jumlahIdle> <idleFps> <gayaKematian 0=jatuh 1=hancur 2=runtuh 3=tersedot> <jarakKakiDariBawah>",
           "# Urutan frame: idle..., windup, strike, hurt"]
    for key, fn, poses, fps, ds in CHARS:
        big = [fn(p) for p in poses]
        w0, h0 = DIMS[key]
        arr = [np.array(f)[:, :, 3] > 0 for f in big]
        ys = np.concatenate([np.where(a.any(axis=1))[0] for a in arr]); xs = np.concatenate([np.where(a.any(axis=0))[0] for a in arr])
        ex = max(PAD - xs.min(), xs.max() - (PAD + w0 - 1), 0) + 3          # simetris terhadap titik tengah (anchor X)
        et = max(PAD - ys.min(), 0) + 3; eb = max(ys.max() - (PAD + h0 - 1), 0) + 3
        box = (PAD - ex, PAD - et, PAD + w0 + ex, PAD + h0 + eb)
        frames = [f.crop(box) for f in big]
        for fi, f in enumerate(frames):   # jaminan: tidak ada piksel menyentuh tepi frame
            a = np.array(f)[:, :, 3]
            assert a[0].sum() == 0 and a[-1].sum() == 0 and a[:, 0].sum() == 0 and a[:, -1].sum() == 0, f"{key} frame {fi} menyentuh tepi"
        sh = sheet(frames); save(sh, "sprites", f"{key}.png")
        cfg.append(f"spr {key} sprites/{key}.png {sh.width // len(poses)} {sh.height} 4 {fps} {ds} {eb + 2}")
    cfg.append("# fx <kunci> <file> <frameW> <frameH> <jumlahFrame> <fps>")
    for key, fn, fps in (("slash", fx_slash, 18), ("claw", fx_claw, 16), ("fire", fx_fire, 14), ("heal", fx_heal, 10)):
        im = fn(); save(im, "fx", f"{key}.png"); cfg.append(f"fx {key} fx/{key}.png 64 64 {im.width // 64} {fps}")
    bh = fx_blackhole(); save(bh, "fx", "blackhole.png"); cfg.append(f"fx blackhole fx/blackhole.png 128 128 {bh.width // 128} 12")
    save(fx_glow(), "fx", "glow.png"); cfg.append("tex glow fx/glow.png"); save(fx_clouds(), "fx", "clouds.png"); cfg.append("tex clouds fx/clouds.png")
    cfg.append("# bg <kunci> <file>")
    for key, fn in (("title", bg_title), ("village", bg_village), ("forest", bg_forest), ("shop", bg_shop), ("smith", bg_smith),
                    ("b_forest", lambda: bg_battle("forest")), ("b_road", lambda: bg_battle("road")), ("b_cliff", lambda: bg_battle("cliff")), ("b_void", bg_void),
                    ("end_bad", lambda: bg_ending(False)), ("end_good", lambda: bg_ending(True))):
        save(fn(), "backgrounds", f"{key}.png"); cfg.append(f"bg {key} backgrounds/{key}.png")
    cfg.append("# light <bg> x y radius r g b kedip")
    for bgk, lst in lights().items():
        for (x, y, rad, col, fl) in lst: cfg.append(f"light {bgk} {x} {y} {rad} {col[0]} {col[1]} {col[2]} {fl}")
    ic = Image.new("RGBA", (16 * len(ICON_NAMES), 16), (0, 0, 0, 0))
    for i, n in enumerate(ICON_NAMES): ic.paste(icon(n), (i * 16, 0))
    save(ic, "ui", "icons.png"); cfg.append(f"icons ui/icons.png 16 {len(ICON_NAMES)}")
    with open(os.path.join(A, "assets.cfg"), "w") as f: f.write("\n".join(cfg) + "\n")
    print("OK ->", A)


if __name__ == "__main__":
    main()
