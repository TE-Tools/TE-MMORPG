"""
Ladebild „Portal“ (Thomas, 01.12.: „bitte Ladebildschirm ein schöneres, modernes Portal-Bild erstellen“) – selbst gemalt, keine Fremdgrafik.
Abendhimmel mit Sternen und Nebel, Bergketten, schwebende Inseln, in der Mitte ein steinerner Portalring mit den fünf
Element-Steinen (Feuer, Wasser, Natur, Erde, Luft) und einem leuchtenden Wirbel; Treppe hinauf, eine kleine Gestalt davor.

Ausgaben:
  game/Content/Slate/Ladebild/ladebild_portal.jpg           1920 × 1080, Ladebildschirm (PortalisLoadingScreen.cpp)
  game/Content/Slate/Hintergrund/charakterwahl.jpg          dunkler, für die Charakterauswahl
Aufruf: python tools/assets/ladebild_portal_malen.py   (Python, Pillow, NumPy)
"""
import math
import os
import random

import numpy as np
from PIL import Image, ImageDraw, ImageEnhance, ImageFilter

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
W, H = 1920, 1080
CX, CY = 960, 500
R_OUT, R_IN = 300, 236
ELEMENTS = [(255, 120, 40), (60, 150, 255), (110, 210, 90), (220, 165, 80), (170, 235, 245)]   # Feuer, Wasser, Natur, Erde, Luft
rnd = random.Random(64)


def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def sky():
    y = np.linspace(0, 1, H)[:, None]
    top, mid, low = np.array([14, 14, 48]), np.array([88, 52, 128]), np.array([250, 160, 120])
    t1 = np.clip(y / 0.55, 0, 1)
    t2 = np.clip((y - 0.55) / 0.2, 0, 1)
    col = top * (1 - t1) + mid * t1
    col = col * (1 - t2) + low * t2
    img = np.repeat(col[:, None, :], W, axis=1).reshape(H, W, 3)
    return Image.fromarray(img.astype(np.uint8), "RGB").convert("RGBA")


def add_glow(img, color, center, radius, alpha=0.6, blur=None):
    layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    x, y = center
    d.ellipse([x - radius, y - radius, x + radius, y + radius], fill=color + (int(255 * alpha),))
    layer = layer.filter(ImageFilter.GaussianBlur(blur or radius * 0.6))
    img.alpha_composite(layer)


def stars(img):
    d = ImageDraw.Draw(img)
    for _ in range(420):
        x, y = rnd.uniform(0, W), rnd.uniform(0, H * 0.55) ** 1.0
        b = rnd.randint(140, 255)
        r = rnd.choice((0.6, 0.8, 1.0, 1.4))
        d.ellipse([x - r, y - r, x + r, y + r], fill=(b, b, min(255, b + 20), int(255 * (1 - y / (H * 0.6)))))


def nebula(img):
    for col, (x, y), r in (((120, 70, 200), (380, 220), 360), ((40, 150, 200), (1500, 180), 340), ((220, 90, 160), (1150, 300), 280),
                          ((60, 120, 230), (700, 120), 260)):
        add_glow(img, col, (x, y), r, 0.35)


def mountains(img, base, amp, color, seed, step=14):
    r = random.Random(seed)
    pts = [(0, H)]
    h = base
    for x in range(0, W + step, step):
        h += r.uniform(-amp, amp) * 0.35
        h = max(base - amp, min(base + amp * 0.4, h))
        peak = math.sin(x / 210.0 + seed) * amp * 0.5 + math.sin(x / 77.0 + seed * 2) * amp * 0.18
        pts.append((x, h - peak))
    pts.append((W, H))
    layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ImageDraw.Draw(layer).polygon(pts, fill=color + (255,))
    img.alpha_composite(layer)


def floating_island(img, x, y, w, seed):
    r = random.Random(seed)
    layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    # Felsen (Kegel nach unten), Gras oben, Bäumchen, Wasserfall
    d.polygon([(x - w, y), (x + w, y), (x + w * 0.4, y + w * 0.9), (x, y + w * 1.4), (x - w * 0.5, y + w * 0.8)], fill=(58, 44, 64, 255))
    d.polygon([(x - w, y), (x + w, y), (x + w * 0.7, y + w * 0.25), (x - w * 0.8, y + w * 0.22)], fill=(84, 64, 84, 255))
    d.ellipse([x - w * 1.02, y - w * 0.12, x + w * 1.02, y + w * 0.14], fill=(70, 130, 90, 255))
    for k in range(r.randint(2, 4)):
        tx = x + r.uniform(-w * 0.7, w * 0.7)
        th = r.uniform(w * 0.35, w * 0.7)
        d.rectangle([tx - 2, y - th * 0.4, tx + 2, y], fill=(50, 38, 44, 255))
        d.ellipse([tx - th * 0.35, y - th * 1.05, tx + th * 0.35, y - th * 0.3], fill=(52, 104, 84, 255))
    wx = x + w * 0.35
    d.rectangle([wx - 3, y + w * 0.1, wx + 3, y + w * 1.6], fill=(170, 210, 255, 150))
    img.alpha_composite(layer.filter(ImageFilter.GaussianBlur(1.2)))


def vortex():
    """Wirbel im Portal: Spiralbänder in den fünf Element-Farben, heller Kern (NumPy)."""
    size = R_IN * 2
    yy, xx = np.mgrid[-R_IN:R_IN, -R_IN:R_IN].astype(np.float32)
    r = np.sqrt(xx ** 2 + yy ** 2) / R_IN
    th = np.arctan2(yy, xx)
    swirl = th + 3.2 * np.log(r + 0.05)
    band = 0.5 + 0.5 * np.sin(swirl * 5.0)
    # Farbe nach Winkel in fünf Abschnitten, weich übergeblendet
    hue = ((swirl / (2 * np.pi)) % 1.0) * 5.0
    i0 = np.floor(hue).astype(int) % 5
    i1 = (i0 + 1) % 5
    f = (hue - np.floor(hue))[..., None]
    cols = np.array(ELEMENTS, dtype=np.float32)
    col = cols[i0] * (1 - f) + cols[i1] * f
    bright = (0.35 + 0.65 * band) * (0.55 + 0.45 * (1 - r))
    core = np.clip(1.0 - r / 0.35, 0, 1) ** 1.6
    rgb = col * bright[..., None] + np.array([255, 250, 235]) * core[..., None] * 1.1
    rgb = np.clip(rgb, 0, 255)
    alpha = np.clip((1.0 - r) * 6.0, 0, 1) * 255
    img = np.dstack([rgb, alpha]).astype(np.uint8)
    out = Image.fromarray(img, "RGBA").filter(ImageFilter.GaussianBlur(1.5))
    return out


def portal(img):
    # Lichtstrahlen hinter dem Ring
    rays = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(rays)
    for k in range(18):
        a = math.radians(k * 20 + 5)
        a2 = a + math.radians(6)
        L = 1100
        col = ELEMENTS[k % 5]
        d.polygon([(CX, CY), (CX + math.cos(a) * L, CY + math.sin(a) * L), (CX + math.cos(a2) * L, CY + math.sin(a2) * L)], fill=col + (38,))
    img.alpha_composite(rays.filter(ImageFilter.GaussianBlur(18)))
    add_glow(img, (200, 170, 255), (CX, CY), R_OUT + 120, 0.45)
    # Wirbel
    v = vortex()
    img.alpha_composite(v, (CX - R_IN, CY - R_IN))
    # Steinring aus Blöcken mit Goldkante
    ring = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(ring)
    n = 20
    for k in range(n):
        a0 = math.radians(k * 360 / n + 1.2)
        a1 = math.radians((k + 1) * 360 / n - 1.2)
        pts = []
        for a in np.linspace(a0, a1, 8):
            pts.append((CX + math.cos(a) * R_OUT, CY + math.sin(a) * R_OUT))
        for a in np.linspace(a1, a0, 8):
            pts.append((CX + math.cos(a) * R_IN, CY + math.sin(a) * R_IN))
        shade = 92 + (k * 37) % 30
        d.polygon(pts, fill=(shade, shade - 10, shade + 6, 255), outline=(40, 32, 44, 255))
    for rr, w in ((R_OUT + 4, 8), (R_IN - 4, 7)):
        d.ellipse([CX - rr, CY - rr, CX + rr, CY + rr], outline=(235, 192, 100, 255), width=w)
    img.alpha_composite(ring)
    # Element-Steine mit Leuchten
    for i, col in enumerate(ELEMENTS):
        a = math.radians(-90 + i * 72)
        x, y = CX + math.cos(a) * (R_OUT + R_IN) / 2, CY + math.sin(a) * (R_OUT + R_IN) / 2
        add_glow(img, col, (x, y), 46, 0.8, 22)
        g = ImageDraw.Draw(img)
        g.polygon([(x, y - 26), (x + 20, y), (x, y + 26), (x - 20, y)], fill=lerp(col, (255, 255, 255), 0.15) + (255,), outline=(255, 232, 160, 255))
        g.polygon([(x, y - 26), (x + 20, y), (x, y)], fill=lerp(col, (255, 255, 255), 0.5) + (255,))
    # Schlussstein oben
    g = ImageDraw.Draw(img)
    g.polygon([(CX - 34, CY - R_OUT - 26), (CX + 34, CY - R_OUT - 26), (CX + 22, CY - R_OUT + 40), (CX - 22, CY - R_OUT + 40)], fill=(236, 196, 110, 255), outline=(80, 56, 30, 255))


def stairs_and_ground(img):
    layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    # Felsplateau
    d.polygon([(0, 880), (520, 820), (760, 806), (1160, 806), (1400, 820), (W, 870), (W, H), (0, H)], fill=(44, 34, 52, 255))
    # Treppe zum Portal (perspektivisch)
    top_y, bot_y = CY + R_OUT - 6, 1080
    steps = 9
    for s in range(steps):
        t0, t1 = s / steps, (s + 1) / steps
        y0 = top_y + (bot_y - top_y) * t0 ** 1.3
        y1 = top_y + (bot_y - top_y) * t1 ** 1.3
        w0, w1 = 120 + 330 * t0, 120 + 330 * t1
        c = 120 + int(50 * (1 - t0))
        d.polygon([(CX - w0, y0), (CX + w0, y0), (CX + w1, y1), (CX - w1, y1)], fill=(c, c - 18, c + 4, 255))
        d.line([(CX - w0, y0), (CX + w0, y0)], fill=(240, 205, 140, 200), width=3)
    img.alpha_composite(layer)
    # Licht des Portals auf der Treppe
    add_glow(img, (230, 200, 255), (CX, CY + R_OUT + 80), 260, 0.35)
    # Gestalt vor dem Portal (Umriss, Umhang)
    g = ImageDraw.Draw(img)
    fx, fy = CX - 40, CY + R_OUT + 70
    g.polygon([(fx - 18, fy + 70), (fx - 10, fy + 10), (fx, fy), (fx + 10, fy + 10), (fx + 22, fy + 70)], fill=(24, 18, 30, 255))
    g.ellipse([fx - 9, fy - 20, fx + 9, fy - 1], fill=(24, 18, 30, 255))
    g.line([(fx + 14, fy + 8), (fx + 30, fy - 34)], fill=(24, 18, 30, 255), width=4)   # Stab
    add_glow(img, (255, 230, 150), (fx + 31, fy - 36), 10, 0.9, 6)
    # Vordergrund: Felsen und Gräser
    fg = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(fg)
    d.polygon([(0, 960), (180, 900), (320, 940), (420, 1080), (0, 1080)], fill=(22, 16, 28, 255))
    d.polygon([(W, 940), (1720, 890), (1580, 950), (1500, 1080), (W, 1080)], fill=(22, 16, 28, 255))
    for _ in range(160):
        side = rnd.choice((0, 1))
        x = rnd.uniform(0, 420) if side == 0 else rnd.uniform(1500, W)
        y = rnd.uniform(930, 1080)
        hgt = rnd.uniform(18, 55)
        d.line([(x, y), (x + rnd.uniform(-10, 10), y - hgt)], fill=(30, 46, 40, 255), width=2)
    img.alpha_composite(fg)


def motes(img):
    layer = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    for _ in range(140):
        a = rnd.uniform(0, 2 * math.pi)
        dist = rnd.uniform(R_OUT + 10, 640)
        x, y = CX + math.cos(a) * dist, CY + math.sin(a) * dist * 0.8
        r = rnd.uniform(1.5, 4.5)
        col = rnd.choice(ELEMENTS)
        d.ellipse([x - r, y - r, x + r, y + r], fill=col + (rnd.randint(140, 255),))
    img.alpha_composite(layer.filter(ImageFilter.GaussianBlur(1.2)))
    img.alpha_composite(layer.filter(ImageFilter.GaussianBlur(6)))


def vignette(img):
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    d = np.sqrt(((xx - CX) / (W * 0.62)) ** 2 + ((yy - CY) / (H * 0.7)) ** 2)
    a = np.clip((d - 0.55) * 1.3, 0, 0.75) * 255
    v = np.zeros((H, W, 4), np.uint8)
    v[..., 3] = a.astype(np.uint8)
    img.alpha_composite(Image.fromarray(v, "RGBA"))


def main():
    img = sky()
    nebula(img)
    stars(img)
    add_glow(img, (255, 190, 140), (CX, 760), 700, 0.35)        # Abendlicht am Horizont
    mountains(img, 720, 170, (92, 70, 120), 1)
    mountains(img, 780, 130, (66, 50, 92), 2)
    floating_island(img, 330, 300, 90, 3)
    floating_island(img, 1600, 250, 70, 4)
    floating_island(img, 1420, 470, 40, 5)
    mountains(img, 840, 90, (46, 36, 66), 3)
    portal(img)
    stairs_and_ground(img)
    motes(img)
    vignette(img)
    out = img.convert("RGB")
    out = ImageEnhance.Contrast(out).enhance(1.05)
    os.makedirs(os.path.join(ROOT, "game", "Content", "Slate", "Ladebild"), exist_ok=True)
    os.makedirs(os.path.join(ROOT, "game", "Content", "Slate", "Hintergrund"), exist_ok=True)
    out.save(os.path.join(ROOT, "game", "Content", "Slate", "Ladebild", "ladebild_portal.jpg"), quality=92)
    dark = ImageEnhance.Brightness(out.filter(ImageFilter.GaussianBlur(2))).enhance(0.62)
    dark.save(os.path.join(ROOT, "game", "Content", "Slate", "Hintergrund", "charakterwahl.jpg"), quality=90)
    print("Ladebild und Hintergrund der Charakterauswahl gemalt")


if __name__ == "__main__":
    main()
