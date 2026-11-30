"""
Zeichnet die Fähigkeitssymbole (128 × 128 Pixel, PNG) für jede Fähigkeit in content-data/abilities/.
  - quadratisch, dunkler Rahmen mit goldener Kante
  - Bildmotiv passend zum Namen (Felsenhieb = Schwert mit Steinsplittern, Erdstoß = Erdring …)
  - Erd-Farben (Ocker, Braun, Stein, Moosgrün) für Krieger und Priester der Menschen (E50)
  - Hintergrund: Krieger warm-braun, Priester moosgrün; Licht der Priester in Ocker/Gold
Gezeichnet wird 4-fach vergrößert und dann geglättet verkleinert (wie mauszeiger_zeichnen.py).
Fähigkeiten ohne eigenes Motiv bekommen ein Runensiegel mit dem Anfangsbuchstaben.

Aufruf: python tools/assets/symbole_zeichnen.py
Ziel:   game/Content/Slate/Icons/<ability-id>.png
        game/Saved/Symbole/uebersicht.png (alle auf einen Blick, wird nicht committet)
"""
import glob
import json
import math
import os
import random

from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ABILITIES = os.path.join(ROOT, "content-data", "abilities")
OUT = os.path.join(ROOT, "game", "Content", "Slate", "Icons")
OVERVIEW = os.path.join(ROOT, "game", "Saved", "Symbole", "uebersicht.png")

N = 128   # Endgröße
S = 4     # Vergrößerung beim Zeichnen
W = N * S

# --- Erd-Farben (E50) ---------------------------------------------------------
OUTLINE = (22, 14, 8, 255)
OCKER = (206, 150, 62, 255)
OCKER_HELL = (238, 196, 112, 255)
OCKER_DUNKEL = (148, 98, 38, 255)
BRAUN = (112, 72, 40, 255)
BRAUN_DUNKEL = (70, 44, 24, 255)
STEIN = (146, 138, 124, 255)
STEIN_HELL = (190, 182, 166, 255)
STEIN_DUNKEL = (92, 86, 78, 255)
MOOS = (104, 132, 62, 255)
MOOS_HELL = (150, 176, 92, 255)
MOOS_DUNKEL = (58, 80, 36, 255)
STAHL = (196, 200, 204, 255)
STAHL_HELL = (240, 242, 244, 255)
STAHL_DUNKEL = (110, 114, 120, 255)
GOLD = (232, 190, 96, 255)
GOLD_HELL = (255, 236, 170, 255)
LICHT = (255, 238, 184, 255)
GLUT = (232, 110, 40, 255)
BLUTROT = (150, 46, 30, 255)
LEDER = (96, 56, 28, 255)

BG = {
    "krieger": ((120, 78, 42), (34, 20, 10)),     # warmes Braun
    "priester": ((86, 108, 58), (22, 30, 14)),    # Moosgrün
    "sonst": ((110, 102, 90), (30, 28, 24)),      # Stein
}


# --- Grundwerkzeuge ------------------------------------------------------------
def P(pts):
    """Punkte aus dem 128er-Raster auf die Zeichenfläche."""
    return [(x * S, y * S) for x, y in pts]


def B(x0, y0, x1, y1):
    return [x0 * S, y0 * S, x1 * S, y1 * S]


def rot(pts, cx, cy, deg):
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    return [(cx + (x - cx) * c - (y - cy) * s, cy + (x - cx) * s + (y - cy) * c) for x, y in pts]


class Icon:
    def __init__(self, cls):
        top, edge = BG.get(cls, BG["sonst"])
        self.img = Image.new("RGBA", (W, W), (*edge, 255))
        d = ImageDraw.Draw(self.img)
        # radialer Verlauf von der Mitte (leicht oberhalb) nach außen
        steps = 48
        for i in range(steps):
            t = i / (steps - 1)
            r = (1 - t) * 0.78 * W
            col = tuple(int(edge[k] + (top[k] - edge[k]) * t) for k in range(3))
            cx, cy = W * 0.5, W * 0.44
            d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(*col, 255))
        self.img = self.img.filter(ImageFilter.GaussianBlur(6 * S))
        self.d = ImageDraw.Draw(self.img)

    # Ebenen mit Weichzeichner (Leuchten, Staub)
    def glow(self, cx, cy, r, color, alpha=170, blur=8):
        layer = Image.new("RGBA", (W, W), (0, 0, 0, 0))
        ImageDraw.Draw(layer).ellipse(B(cx - r, cy - r, cx + r, cy + r), fill=(*color[:3], alpha))
        self.img = Image.alpha_composite(self.img, layer.filter(ImageFilter.GaussianBlur(blur * S)))
        self.d = ImageDraw.Draw(self.img)

    def soft(self, draw_fn, blur=3):
        layer = Image.new("RGBA", (W, W), (0, 0, 0, 0))
        draw_fn(ImageDraw.Draw(layer))
        self.img = Image.alpha_composite(self.img, layer.filter(ImageFilter.GaussianBlur(blur * S)))
        self.d = ImageDraw.Draw(self.img)

    def poly(self, pts, fill, outline=True, ow=2.2):
        if outline:
            self.d.polygon(P(pts), fill=OUTLINE)
            # Umriss: Polygon leicht verkleinert innen füllen
            cx = sum(x for x, _ in pts) / len(pts)
            cy = sum(y for _, y in pts) / len(pts)
            inner = []
            for x, y in pts:
                dx, dy = x - cx, y - cy
                dist = math.hypot(dx, dy) or 1
                k = max(0.0, (dist - ow) / dist)
                inner.append((cx + dx * k, cy + dy * k))
            self.d.polygon(P(inner), fill=fill)
        else:
            self.d.polygon(P(pts), fill=fill)

    def line(self, pts, fill, w):
        self.d.line(P(pts), fill=fill, width=max(1, int(w * S)), joint="curve")

    def circle(self, cx, cy, r, fill=None, outline=None, w=0):
        self.d.ellipse(B(cx - r, cy - r, cx + r, cy + r), fill=fill, outline=outline, width=int(w * S))

    def frame(self):
        """Dunkler Rahmen mit goldener Kante und leichter Vignette."""
        vig = Image.new("RGBA", (W, W), (0, 0, 0, 0))
        vd = ImageDraw.Draw(vig)
        for i in range(14):
            vd.rectangle(B(i, i, N - i, N - i), outline=(0, 0, 0, int(120 * (1 - i / 14))), width=S)
        self.img = Image.alpha_composite(self.img, vig.filter(ImageFilter.GaussianBlur(2 * S)))
        d = ImageDraw.Draw(self.img)
        d.rectangle(B(0, 0, N, N), outline=(16, 10, 6, 255), width=5 * S)
        d.rectangle(B(4.5, 4.5, N - 4.5, N - 4.5), outline=OCKER_DUNKEL, width=int(2.5 * S))
        d.rectangle(B(5, 5, N - 5, N - 5), outline=GOLD, width=int(1.4 * S))
        d.line(B(5.5, 5.5, N - 6, 5.5), fill=GOLD_HELL, width=int(0.8 * S))          # Glanz oben
        d.rectangle(B(7, 7, N - 7, N - 7), outline=(16, 10, 6, 200), width=int(1.2 * S))
        for x, y in ((5, 5), (N - 5, 5), (5, N - 5), (N - 5, N - 5)):              # Eckniete
            d.ellipse(B(x - 3, y - 3, x + 3, y + 3), fill=OUTLINE)
            d.ellipse(B(x - 1.8, y - 1.8, x + 1.8, y + 1.8), fill=GOLD_HELL)
        self.d = d

    def save(self, path):
        self.frame()
        self.img.resize((N, N), Image.LANCZOS).save(path)


# --- Motive --------------------------------------------------------------------
def sword(ic, cx, cy, deg=-45, length=92, width=12):
    """Schwert, Mitte (cx, cy), Spitze in Richtung deg (−90 = nach oben)."""
    L, w = length, width
    blade = [(-w / 2, -L * 0.18), (w / 2, -L * 0.18), (w / 2, -L * 0.82), (0, -L * 0.98), (-w / 2, -L * 0.82)]
    shift = lambda pts: rot([(cx + x, cy + y + L * 0.38) for x, y in pts], cx, cy, deg + 90)
    ic.poly(shift(blade), STAHL, ow=2.4)
    ic.poly(shift([(0, -L * 0.2), (w / 2 - 2.2, -L * 0.2), (w / 2 - 2.2, -L * 0.8), (0, -L * 0.93)]), STAHL_HELL, outline=False)
    ic.line(shift([(0, -L * 0.22), (0, -L * 0.88)]), STAHL_DUNKEL, 1.2)
    ic.poly(shift([(-w * 1.6, -L * 0.2), (w * 1.6, -L * 0.2), (w * 1.6, -L * 0.12), (-w * 1.6, -L * 0.12)]), GOLD, ow=2)
    ic.poly(shift([(-w * 0.32, -L * 0.12), (w * 0.32, -L * 0.12), (w * 0.32, L * 0.06), (-w * 0.32, L * 0.06)]), LEDER, ow=1.8)
    k = shift([(0, L * 0.1)])[0]
    ic.circle(k[0], k[1], w * 0.55, fill=OUTLINE)
    ic.circle(k[0], k[1], w * 0.55 - 2, fill=GOLD)


def rock(ic, cx, cy, r, seed=1, col=STEIN, hi=STEIN_HELL):
    rnd = random.Random(seed)
    n = 7
    pts = []
    for i in range(n):
        a = 2 * math.pi * i / n + rnd.uniform(-0.25, 0.25)
        rr = r * rnd.uniform(0.75, 1.05)
        pts.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
    ic.poly(pts, col, ow=max(1.4, r * 0.18))
    facet = [(cx, cy), pts[4], pts[5], pts[6]]
    ic.poly(facet, hi, outline=False)


def shards(ic, cx, cy, spread, n=6, seed=2, size=6):
    rnd = random.Random(seed)
    for i in range(n):
        a = 2 * math.pi * i / n + rnd.uniform(-0.4, 0.4)
        d = spread * rnd.uniform(0.6, 1.0)
        x, y = cx + d * math.cos(a), cy + d * math.sin(a)
        s = size * rnd.uniform(0.6, 1.1)
        tri = rot([(x, y - s), (x + s * 0.7, y + s * 0.5), (x - s * 0.6, y + s * 0.6)], x, y, rnd.uniform(0, 360))
        ic.poly(tri, rnd.choice([STEIN, OCKER, STEIN_HELL]), ow=1.3)


def dust(ic, pts, color=OCKER, r=8, alpha=150):
    def f(d):
        for x, y in pts:
            d.ellipse(B(x - r, y - r * 0.7, x + r, y + r * 0.7), fill=(*color[:3], alpha))
    ic.soft(f, blur=3)


def earth_ring(ic, cx, cy, r, w=10):
    ic.circle(cx, cy, r + w / 2, outline=OUTLINE, w=w + 3)
    ic.circle(cx, cy, r + w / 2 - 1.5, outline=OCKER_DUNKEL, w=w)
    ic.circle(cx, cy, r + w / 2 - 1.5, outline=OCKER, w=w * 0.5)
    for i in range(10):                     # Risse
        a = 2 * math.pi * i / 10 + 0.2
        x0, y0 = cx + (r - 2) * math.cos(a), cy + (r - 2) * math.sin(a)
        x1, y1 = cx + (r + w + 3) * math.cos(a + 0.08), cy + (r + w + 3) * math.sin(a + 0.08)
        ic.line([(x0, y0), (x1, y1)], OUTLINE, 1.6)


def rays(ic, cx, cy, n, r0, r1, color=LICHT, w=3, offset=0):
    for i in range(n):
        a = 2 * math.pi * i / n + offset
        ic.line([(cx + r0 * math.cos(a), cy + r0 * math.sin(a)), (cx + r1 * math.cos(a), cy + r1 * math.sin(a))], color, w)


def star(ic, cx, cy, r, points=8, inner=0.42, fill=GOLD_HELL, deg=-90):
    pts = []
    for i in range(points * 2):
        rr = r if i % 2 == 0 else r * inner
        a = math.radians(deg) + math.pi * i / points
        pts.append((cx + rr * math.cos(a), cy + rr * math.sin(a)))
    ic.poly(pts, fill, ow=1.6)


def light(ic, cx, cy, r, strong=True):
    ic.glow(cx, cy, r * 1.3, OCKER_HELL, alpha=150, blur=10)
    ic.glow(cx, cy, r * 0.7, LICHT, alpha=230 if strong else 170, blur=5)


def shield(ic, cx, cy, w=60, h=70, fill=BRAUN, boss=OCKER):
    pts = [(cx - w / 2, cy - h / 2), (cx + w / 2, cy - h / 2), (cx + w / 2, cy + h * 0.05),
           (cx, cy + h / 2), (cx - w / 2, cy + h * 0.05)]
    ic.poly(pts, fill, ow=3)
    inner = [(cx - w / 2 + 6, cy - h / 2 + 6), (cx + w / 2 - 6, cy - h / 2 + 6), (cx + w / 2 - 6, cy + h * 0.03),
             (cx, cy + h / 2 - 8), (cx - w / 2 + 6, cy + h * 0.03)]
    ic.d.line(P(inner + inner[:1]), fill=OCKER_DUNKEL, width=int(2.2 * S))
    ic.circle(cx, cy - h * 0.05, w * 0.14, fill=OUTLINE)
    ic.circle(cx, cy - h * 0.05, w * 0.14 - 2, fill=boss)


def plus(ic, cx, cy, s, fill=LICHT):
    t = s * 0.34
    pts = [(cx - t, cy - s), (cx + t, cy - s), (cx + t, cy - t), (cx + s, cy - t), (cx + s, cy + t), (cx + t, cy + t),
           (cx + t, cy + s), (cx - t, cy + s), (cx - t, cy + t), (cx - s, cy + t), (cx - s, cy - t), (cx - t, cy - t)]
    ic.poly(pts, fill, ow=2.2)


def chevrons(ic, cx, cy, n=3, size=14, gap=12, color=OCKER_HELL, deg=0):
    for i in range(n):
        x = cx - (n - 1) * gap / 2 + i * gap
        pts = rot([(x - size * 0.4, cy - size), (x + size * 0.5, cy), (x - size * 0.4, cy + size),
                   (x - size * 0.05, cy + size), (x + size * 0.9, cy), (x - size * 0.05, cy - size)], cx, cy, deg)
        ic.poly(pts, color, ow=1.6)


def arcs(ic, cx, cy, n=3, r0=16, step=11, span=(-50, 50), color=OCKER_HELL, w=4):
    for i in range(n):
        r = r0 + i * step
        bb = B(cx - r, cy - r, cx + r, cy + r)
        ic.d.arc(bb, span[0], span[1], fill=OUTLINE, width=int((w + 2.4) * S))
        ic.d.arc(bb, span[0], span[1], fill=color, width=int(w * S))


def flame(ic, cx, cy, h=44, w=30):
    outer = [(cx, cy - h), (cx + w * 0.35, cy - h * 0.45), (cx + w * 0.5, cy - h * 0.05), (cx + w * 0.38, cy + h * 0.25),
             (cx, cy + h * 0.35), (cx - w * 0.38, cy + h * 0.25), (cx - w * 0.5, cy - h * 0.05), (cx - w * 0.2, cy - h * 0.55)]
    ic.glow(cx, cy - h * 0.2, w * 0.9, GLUT, alpha=110, blur=8)
    ic.poly(outer, GLUT, ow=2)
    ic.poly([(cx, cy - h * 0.55), (cx + w * 0.25, cy - h * 0.05), (cx + w * 0.18, cy + h * 0.2), (cx, cy + h * 0.27),
             (cx - w * 0.2, cy + h * 0.18), (cx - w * 0.22, cy - h * 0.1)], OCKER_HELL, outline=False)


def logs(ic, cx, cy, w=60):
    for deg in (-14, 14):
        pts = rot([(cx - w / 2, cy - 4), (cx + w / 2, cy - 4), (cx + w / 2, cy + 4), (cx - w / 2, cy + 4)], cx, cy, deg)
        ic.poly(pts, BRAUN, ow=2)


def leaf(ic, cx, cy, size=26, deg=0, fill=MOOS_HELL):
    pts = []
    for i in range(24):
        t = i / 23 * math.pi
        pts.append((cx + size * math.cos(t) * 1.0, cy - size * 0.42 * math.sin(t)))
    pts += [(x, 2 * cy - y) for x, y in reversed(pts[1:-1])]
    pts = rot(pts, cx, cy, deg)
    ic.poly(pts, fill, ow=2)
    a, b = rot([(cx - size * 0.9, cy), (cx + size * 0.9, cy)], cx, cy, deg)
    ic.line([a, b], MOOS_DUNKEL, 1.6)


def eye(ic, cx, cy, w=70, iris=OCKER):
    pts = []
    for i in range(30):
        t = i / 29 * math.pi
        pts.append((cx - w / 2 * math.cos(t), cy - w * 0.32 * math.sin(t)))
    pts += [(x, 2 * cy - y) for x, y in reversed(pts[1:-1])]
    ic.poly(pts, STEIN_HELL, ow=2.6)
    ic.circle(cx, cy, w * 0.2, fill=OUTLINE)
    ic.circle(cx, cy, w * 0.2 - 2, fill=iris)
    ic.circle(cx, cy, w * 0.08, fill=OUTLINE)
    ic.circle(cx - w * 0.06, cy - w * 0.07, w * 0.04, fill=STAHL_HELL)


def crystal(ic, cx, cy, h, w, fill=OCKER_HELL, deg=0):
    pts = rot([(cx, cy - h), (cx + w / 2, cy - h * 0.7), (cx + w / 2, cy), (cx, cy + w * 0.25), (cx - w / 2, cy), (cx - w / 2, cy - h * 0.7)], cx, cy, deg)
    ic.poly(pts, fill, ow=2)
    face = rot([(cx, cy - h), (cx + w / 2, cy - h * 0.7), (cx + w / 2, cy), (cx, cy + w * 0.25)], cx, cy, deg)
    ic.poly(face, OCKER, outline=False)


def heart(ic, cx, cy, s, fill=BLUTROT):
    pts = []
    for i in range(60):
        t = 2 * math.pi * i / 60
        x = 16 * math.sin(t) ** 3
        y = -(13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t))
        pts.append((cx + x * s / 16, cy + y * s / 16))
    ic.poly(pts, fill, ow=2.4)


def drop(ic, cx, cy, s, fill=STEIN_HELL):
    pts = [(cx, cy - s * 1.3)]
    for i in range(25):
        t = math.pi * (-0.15 + 1.3 * i / 24)
        pts.append((cx + s * math.cos(t), cy + s * math.sin(t) * 0.95 + s * 0.1))
    ic.poly(pts, fill, ow=2)


def arrow_up(ic, cx, cy, h=40, w=26, fill=OCKER_HELL):
    pts = [(cx, cy - h / 2), (cx + w / 2, cy - h / 2 + w / 2), (cx + w / 5, cy - h / 2 + w / 2), (cx + w / 5, cy + h / 2),
           (cx - w / 5, cy + h / 2), (cx - w / 5, cy - h / 2 + w / 2), (cx - w / 2, cy - h / 2 + w / 2)]
    ic.poly(pts, fill, ow=2)


def horn(ic, x0=22, y0=92, x1=66, y1=40, bend=(26, 46), w0=4, w1=24):
    """Kriegshorn: Mundstück (x0, y0) → Schalltrichter (x1, y1), gebogen über bend."""
    pts_c = []
    for i in range(21):
        t = i / 20
        x = (1 - t) ** 2 * x0 + 2 * (1 - t) * t * bend[0] + t ** 2 * x1
        y = (1 - t) ** 2 * y0 + 2 * (1 - t) * t * bend[1] + t ** 2 * y1
        pts_c.append((x, y, w0 + (w1 - w0) * t ** 1.8))
    left, right = [], []
    for i, (x, y, w) in enumerate(pts_c):
        xa, ya, _ = pts_c[max(i - 1, 0)]
        xb, yb, _ = pts_c[min(i + 1, 20)]
        dx, dy = xb - xa, yb - ya
        L = math.hypot(dx, dy) or 1
        nx, ny = -dy / L, dx / L
        left.append((x + nx * w / 2, y + ny * w / 2))
        right.append((x - nx * w / 2, y - ny * w / 2))
    ic.poly(left + list(reversed(right)), STEIN_HELL, ow=2.4)
    for k in (6, 11, 16):                                        # Bänder
        ic.line([left[k], right[k]], BRAUN, 3)
    ic.line([left[-1], right[-1]], OUTLINE, 4)
    ic.line([left[-1], right[-1]], OCKER, 2)
    return pts_c[-1][:2]


def rune_seal(ic, letter):
    ic.circle(64, 64, 40, outline=OUTLINE, w=7)
    ic.circle(64, 64, 39, outline=OCKER, w=4)
    for i in range(8):
        a = 2 * math.pi * i / 8
        ic.circle(64 + 40 * math.cos(a), 64 + 40 * math.sin(a), 3.5, fill=OCKER_HELL, outline=OUTLINE, w=1.2)
    font = load_font(54)
    ic.d.text((64 * S, 66 * S), letter, font=font, fill=OCKER_HELL, anchor="mm", stroke_width=3 * S, stroke_fill=OUTLINE)


def load_font(size):
    for name in ("georgiab.ttf", "georgia.ttf", "DejaVuSerif-Bold.ttf", "arialbd.ttf", "arial.ttf"):
        try:
            return ImageFont.truetype(name, size * S)
        except OSError:
            continue
    return ImageFont.load_default(size * S)


# --- Zuordnung Fähigkeit → Motiv ------------------------------------------------
def m_felsenhieb(ic):
    dust(ic, [(80, 46), (90, 38)], STEIN, r=12)
    sword(ic, 58, 70, deg=-45, length=100)
    shards(ic, 86, 40, 20, n=7, seed=3, size=7)


def m_ansturm(ic):
    dust(ic, [(26, 84), (38, 80), (50, 76), (30, 70)], OCKER, r=13)
    for y, l in ((40, 40), (64, 54), (88, 40)):
        ic.line([(20, y), (20 + l, y)], OCKER_HELL, 3)
    chevrons(ic, 82, 64, n=2, size=20, gap=18, color=OCKER_HELL)


def m_erdstoss(ic):
    ic.glow(64, 64, 26, OCKER, alpha=120)
    earth_ring(ic, 64, 64, 30, w=10)
    rock(ic, 64, 64, 14, seed=5)
    shards(ic, 64, 64, 50, n=8, seed=9, size=6)


def m_steinwurf(ic):
    dust(ic, [(30, 92), (40, 84), (50, 76)], STEIN, r=7, alpha=120)
    for i, (x, y) in enumerate(((34, 88), (46, 77), (57, 67))):
        ic.circle(x, y, 2.4 + i, fill=STEIN_HELL)
    rock(ic, 80, 46, 20, seed=11)


def m_donnerstampfer(ic):
    ic.poly([(10, 84), (118, 84), (118, 118), (10, 118)], BRAUN_DUNKEL, outline=False)       # Boden
    ic.glow(64, 84, 22, OCKER, alpha=150, blur=6)
    arcs(ic, 64, 84, n=3, r0=26, step=12, span=(195, 345), color=OCKER_HELL, w=3.5)      # Druckwellen
    for a, b in (((64, 86), (52, 104)), ((52, 104), (56, 116)), ((64, 86), (80, 100)), ((80, 100), (96, 104)),
                 ((64, 86), (40, 92))):
        ic.line([a, b], OCKER_HELL, 2.4)
    pts = [(52, 26), (70, 26), (72, 66), (88, 70), (90, 82), (46, 82), (48, 66)]           # Stiefel
    ic.poly(pts, BRAUN, ow=3)
    ic.line([(48, 74), (89, 74)], OCKER_DUNKEL, 2)
    ic.line([(51, 34), (71, 34)], OCKER_DUNKEL, 2)
    shards(ic, 64, 78, 46, n=6, seed=19, size=5)


def m_erdgespuer(ic):
    ic.poly([(10, 82), (118, 82), (118, 118), (10, 118)], BRAUN_DUNKEL, outline=False)     # Erdreich
    ic.line([(10, 82), (118, 82)], OUTLINE, 2)
    ic.line([(16, 104), (40, 94), (58, 106), (90, 96), (112, 108)], OCKER, 4)   # Erzader
    rock(ic, 30, 112, 5, seed=61)
    crystal(ic, 90, 98, 12, 9, fill=GOLD_HELL)
    eye(ic, 64, 46, w=72, iris=OCKER)


def m_kraeuterblick(ic):
    leaf(ic, 40, 94, 18, deg=-30)
    leaf(ic, 86, 94, 18, deg=30)
    leaf(ic, 63, 100, 16, deg=-90)
    eye(ic, 64, 48, w=72, iris=MOOS)


def m_felsbrecher(ic):
    rock(ic, 62, 80, 30, seed=21)
    for a, b in (((62, 54), (56, 72)), ((56, 72), (66, 84)), ((66, 84), (58, 104))):
        ic.line([a, b], OUTLINE, 3)
    pts = rot([(64, 18), (98, 26), (98, 34), (64, 30)], 72, 30, -20)             # Hammerkopf
    ic.poly(pts, STAHL, ow=2.4)
    ic.line([(78, 30), (102, 66)], LEDER, 5)
    shards(ic, 62, 58, 26, n=5, seed=4, size=6)


def m_funkenschlag(ic):
    logs(ic, 64, 96, 60)
    rock(ic, 46, 58, 15, seed=7)
    pts = [(70, 44), (98, 44), (98, 52), (70, 52)]                                # Feuerstahl
    ic.poly(rot(pts, 84, 48, -25), STAHL, ow=2)
    for i in range(9):
        a = math.radians(200 + i * 18)
        ic.line([(58 + 6 * math.cos(a), 52 + 6 * math.sin(a)), (58 + 22 * math.cos(a), 52 + 22 * math.sin(a))], GOLD_HELL, 1.8)
    ic.glow(58, 52, 10, GLUT, alpha=180, blur=4)


def m_herausforderungsruf(ic):
    bx, by = horn(ic, 22, 98, 62, 44, bend=(24, 50))
    arcs(ic, bx - 4, by + 4, n=3, r0=14, step=11, span=(-75, 15))
    rays(ic, 64, 64, 12, 50, 56, OCKER, 2)


def m_spott(ic):
    bx, by = horn(ic, 20, 96, 56, 50, bend=(22, 56), w1=20)
    arcs(ic, bx - 2, by + 2, n=2, r0=14, step=12, span=(-60, 30), color=GLUT)
    ic.d.text((100 * S, 60 * S), "!", font=load_font(46), fill=GLUT, anchor="mm", stroke_width=3 * S, stroke_fill=OUTLINE)


def m_schlachtruf(ic):
    bx, by = horn(ic, 18, 92, 56, 40, bend=(20, 46), w1=22)
    arcs(ic, bx - 4, by + 4, n=3, r0=12, step=10, span=(-75, 15), color=OCKER_HELL)
    for x in (86, 100, 114):
        arrow_up(ic, x - 6, 100, h=22, w=12, fill=MOOS_HELL)


def m_hinrichten(ic):
    sword(ic, 64, 58, deg=90, length=100, width=14)
    drop(ic, 92, 96, 8, fill=BLUTROT)
    drop(ic, 36, 100, 6, fill=BLUTROT)


def m_kampfhaltung(ic):
    sword(ic, 64, 64, deg=-60, length=96)
    sword(ic, 64, 64, deg=-120, length=96)
    ic.glow(64, 40, 14, GLUT, alpha=120, blur=6)


def m_kehlschlag(ic):
    arcs(ic, 64, 64, n=3, r0=12, step=10, span=(150, 390), color=STEIN_HELL)
    ic.line([(26, 100), (102, 28)], OUTLINE, 11)
    ic.line([(26, 100), (102, 28)], GLUT, 6)


def m_kniesehne(ic):
    sword(ic, 56, 52, deg=-30, length=80)
    for x in (84, 100):
        pts = [(x, 112), (x + 9, 100), (x + 4, 100), (x + 4, 82), (x - 4, 82), (x - 4, 100), (x - 9, 100)]
        ic.poly(pts, OCKER_HELL, ow=2)


def m_letztes_bollwerk(ic):
    shield(ic, 64, 60, 68, 80, fill=BRAUN)
    heart(ic, 64, 58, 15, fill=BLUTROT)


def m_rache(ic):
    shield(ic, 50, 64, 50, 62, fill=BRAUN_DUNKEL)
    sword(ic, 76, 62, deg=-50, length=84)
    ic.glow(82, 40, 12, GLUT, alpha=130, blur=5)


def m_schildblock(ic):
    shield(ic, 64, 62, 72, 84, fill=BRAUN)
    for i in range(3):
        ic.line([(18, 38 + i * 26), (32, 44 + i * 26)], OCKER_HELL, 3)


def m_schildschlag(ic):
    chevrons(ic, 34, 64, n=2, size=14, gap=12, color=OCKER)
    shield(ic, 72, 62, 58, 70, fill=BRAUN)
    shards(ic, 104, 62, 12, n=5, seed=13, size=5)


def m_schlachtrausch(ic):
    ic.glow(64, 64, 34, GLUT, alpha=150, blur=10)
    sword(ic, 64, 66, deg=-90, length=96)
    rays(ic, 64, 60, 10, 30, 44, GLUT, 3, offset=0.3)


def m_schutzhaltung(ic):
    shield(ic, 64, 64, 74, 86, fill=STEIN_DUNKEL, boss=STEIN_HELL)
    rock(ic, 64, 60, 12, seed=17)


def m_toedlicher_stoss(ic):
    sword(ic, 64, 64, deg=-45, length=104, width=13)
    ic.line([(20, 108), (40, 88)], BLUTROT, 4)
    plus(ic, 96, 96, 10, fill=BLUTROT)
    ic.line([(84, 108), (108, 84)], OUTLINE, 5)


def m_wirbelwind(ic):
    for i, r in enumerate((44, 34, 24)):
        ic.d.arc(B(64 - r, 64 - r, 64 + r, 64 + r), i * 40, i * 40 + 250, fill=OCKER_HELL, width=int(3 * S))
    for deg in (0, 120, 240):
        sword(ic, 64 + 22 * math.cos(math.radians(deg)), 64 + 22 * math.sin(math.radians(deg)), deg=deg + 70, length=60, width=9)


def m_zweiter_atem(ic):
    arcs(ic, 36, 64, n=3, r0=10, step=10, span=(-60, 60), color=MOOS_HELL, w=3)
    heart(ic, 76, 66, 24, fill=BLUTROT)
    plus(ic, 98, 36, 10, fill=MOOS_HELL)


# Priester ---------------------------------------------------------------------
def m_lichtschlag(ic):
    light(ic, 64, 64, 34)
    star(ic, 64, 64, 30, points=4, inner=0.28, fill=GOLD_HELL)


def m_lichtlanze(ic):
    ic.glow(64, 64, 30, OCKER_HELL, alpha=120)
    pts = rot([(64, 10), (72, 34), (68, 34), (68, 112), (60, 112), (60, 34), (56, 34)], 64, 64, 40)
    ic.poly(pts, LICHT, ow=2.2)
    for c in ((96, 34), (104, 48)):
        star(ic, c[0], c[1], 6, points=4, inner=0.3, fill=GLUT)


def m_strahl_des_urteils(ic):
    ic.glow(64, 64, 36, LICHT, alpha=140, blur=10)
    ic.poly([(52, 8), (76, 8), (88, 112), (40, 112)], (255, 238, 184, 200), outline=False)
    ic.poly([(58, 8), (70, 8), (76, 112), (52, 112)], (255, 252, 236, 255), outline=False)
    earth_ring(ic, 64, 108, 14, w=5)


def m_kristallsaeule(ic):
    ic.glow(64, 92, 30, OCKER, alpha=120)
    ic.d.ellipse(B(24, 92, 104, 112), outline=OCKER_HELL, width=int(3 * S))
    crystal(ic, 64, 88, 62, 22)
    crystal(ic, 40, 96, 34, 14, deg=-18)
    crystal(ic, 88, 96, 38, 15, deg=16)


def m_splitterwort(ic):
    light(ic, 64, 64, 22, strong=False)
    for i in range(6):
        a = 2 * math.pi * i / 6
        crystal(ic, 64 + 34 * math.cos(a), 64 + 34 * math.sin(a), 14, 7, deg=math.degrees(a) + 90)
    star(ic, 64, 64, 10, points=4, inner=0.3)


def m_sternenzorn(ic):
    ic.glow(64, 64, 40, OCKER_HELL, alpha=110)
    star(ic, 64, 64, 34, points=8, inner=0.45)
    star(ic, 30, 30, 9, points=4, inner=0.3, fill=GLUT)
    star(ic, 98, 98, 9, points=4, inner=0.3, fill=GLUT)


def m_gebot_des_schweigens(ic):
    arcs(ic, 50, 64, n=3, r0=10, step=10, span=(-50, 50), color=STEIN_HELL, w=3)
    ic.circle(64, 64, 40, outline=OUTLINE, w=10)
    ic.circle(64, 64, 40, outline=GOLD, w=6)
    ic.line([(36, 92), (92, 36)], OUTLINE, 10)
    ic.line([(36, 92), (92, 36)], GOLD, 6)


def m_erneuerung(ic):
    light(ic, 64, 64, 20, strong=False)
    for i in range(3):
        a0 = i * 120
        ic.d.arc(B(26, 26, 102, 102), a0 + 10, a0 + 95, fill=OUTLINE, width=int(9 * S))
        ic.d.arc(B(26, 26, 102, 102), a0 + 10, a0 + 95, fill=MOOS_HELL, width=int(5 * S))
        a = math.radians(a0 + 95)
        ic.poly(rot([(64 + 38, 64 - 8), (64 + 48, 64 + 4), (64 + 30, 64 + 4)], 64, 64, math.degrees(a)), MOOS_HELL, ow=1.8)
    plus(ic, 64, 64, 14)


def m_gebetskreis(ic):
    light(ic, 64, 64, 24, strong=False)
    for i in range(5):
        a = -math.pi / 2 + 2 * math.pi * i / 5
        x, y = 64 + 36 * math.cos(a), 64 + 36 * math.sin(a)
        ic.circle(x, y, 9, fill=OUTLINE)
        ic.circle(x, y, 7, fill=OCKER_HELL)
    plus(ic, 64, 64, 15)


def m_linderndes_licht(ic):
    ic.glow(64, 60, 34, OCKER_HELL, alpha=110, blur=12)
    leaf(ic, 40, 96, 16, deg=-35)
    leaf(ic, 88, 96, 16, deg=35)
    plus(ic, 64, 58, 22)


def m_rasches_licht(ic):
    light(ic, 70, 64, 24)
    plus(ic, 70, 64, 20)
    for y in (46, 64, 82):
        ic.line([(14, y), (40, y)], OCKER_HELL, 3)


def m_laeuterung(ic):
    light(ic, 64, 60, 22, strong=False)
    drop(ic, 64, 64, 22, fill=STEIN_HELL)
    for x, y in ((30, 34), (98, 40), (96, 96)):
        star(ic, x, y, 7, points=4, inner=0.3)


def m_lichtschild(ic):
    ic.glow(64, 64, 42, OCKER_HELL, alpha=130)
    for r, col in ((44, OCKER), (36, OCKER_HELL)):
        ic.circle(64, 64, r, outline=OUTLINE, w=6)
        ic.circle(64, 64, r, outline=col, w=3)
    shield(ic, 64, 64, 40, 48, fill=OCKER, boss=LICHT)


def m_lichtschritt(ic):
    dust(ic, [(30, 70), (42, 70)], OCKER_HELL, r=10)
    for x, a in ((28, 120), (52, 180), (78, 255)):
        ic.circle(x, 64, 9, fill=(255, 238, 184, a))
    chevrons(ic, 98, 64, n=1, size=18, color=LICHT)


def m_ruf_zurueck(ic):
    ic.poly([(48, 112), (80, 112), (72, 14), (56, 14)], (255, 238, 184, 170), outline=False)
    light(ic, 64, 40, 18)
    arrow_up(ic, 64, 64, h=56, w=30, fill=LICHT)
    rock(ic, 64, 108, 10, seed=31)


def m_ruhe_am_feuer(ic):
    logs(ic, 64, 100, 62)
    flame(ic, 64, 82, h=42, w=34)
    star(ic, 98, 34, 10, points=4, inner=0.3)
    ic.d.text((98 * S, 60 * S), "+", font=load_font(22), fill=GOLD_HELL, anchor="mm", stroke_width=2 * S, stroke_fill=OUTLINE)


def m_segen_der_ernte(ic):
    ic.glow(64, 54, 30, OCKER_HELL, alpha=110)
    for dx, deg in ((-14, -14), (0, 0), (14, 14)):
        x = 64 + dx
        ic.line(rot([(x, 112), (x, 50)], x, 112, deg), MOOS_DUNKEL, 3)
        for k in range(5):
            cx, cy = rot([(x, 52 + k * 8)], x, 112, deg)[0]
            ic.d.ellipse(B(cx - 4, cy - 6, cx + 4, cy + 6), fill=OCKER_HELL, outline=OUTLINE, width=int(1.2 * S))
    leaf(ic, 36, 96, 14, deg=-40)


def m_segen_des_steins(ic):
    ic.glow(64, 60, 34, OCKER_HELL, alpha=120)
    rock(ic, 64, 70, 28, seed=41)
    rays(ic, 64, 70, 8, 34, 46, OCKER_HELL, 3)
    star(ic, 64, 64, 9, points=4, inner=0.3)


def m_steinschwere(ic):
    rock(ic, 64, 46, 26, seed=51, col=STEIN_DUNKEL, hi=STEIN)
    for x in (40, 64, 88):
        pts = [(x, 112), (x + 10, 98), (x + 4, 98), (x + 4, 80), (x - 4, 80), (x - 4, 98), (x - 10, 98)]
        ic.poly(pts, OCKER, ow=2)


def m_stille_andacht(ic):
    light(ic, 64, 40, 18, strong=False)
    drop(ic, 64, 70, 24, fill=(150, 176, 200, 255))
    for x in (26, 102):
        ic.line([(x, 40), (x, 100)], OCKER, 2)


MOTIVE = {k[2:].replace("_", "-"): v for k, v in globals().items() if k.startswith("m_") and callable(v)}


def draw(ability):
    ic = Icon(ability.get("class", "sonst"))
    fn = MOTIVE.get(ability["id"])
    if fn:
        fn(ic)
    else:
        rune_seal(ic, ability["name"][:1].upper())
    return ic


def overview(entries):
    cols = 8
    cell_w, cell_h = 150, 176
    rows = math.ceil(len(entries) / cols)
    sheet = Image.new("RGB", (cols * cell_w + 20, rows * cell_h + 20), (28, 24, 20))
    d = ImageDraw.Draw(sheet)
    try:
        font = ImageFont.truetype("arial.ttf", 13)
    except OSError:
        font = ImageFont.load_default()
    for i, (ab, path) in enumerate(entries):
        x = 10 + (i % cols) * cell_w + (cell_w - N) // 2
        y = 10 + (i // cols) * cell_h
        sheet.paste(Image.open(path), (x, y))
        label = ab["name"] + ("" if ab["id"] in MOTIVE else " (Rune)")
        d.text((x + N // 2, y + N + 8), label, font=font, fill=(236, 220, 180), anchor="ma")
        d.text((x + N // 2, y + N + 26), ab.get("class", ""), font=font, fill=(150, 140, 120), anchor="ma")
    os.makedirs(os.path.dirname(OVERVIEW), exist_ok=True)
    sheet.save(OVERVIEW)


def main():
    os.makedirs(OUT, exist_ok=True)
    abilities = []
    for f in sorted(glob.glob(os.path.join(ABILITIES, "*.json"))):
        with open(f, encoding="utf-8") as fh:
            abilities.append(json.load(fh))
    entries = []
    for ab in abilities:
        path = os.path.join(OUT, ab["id"] + ".png")
        draw(ab).save(path)
        entries.append((ab, path))
    overview(entries)
    without = [a["id"] for a in abilities if a["id"] not in MOTIVE]
    print(f"{len(entries)} Symbole gespeichert in {OUT}")
    print(f"Übersicht: {OVERVIEW}")
    if without:
        print("Ohne eigenes Motiv (Runensiegel):", ", ".join(without))


if __name__ == "__main__":
    main()
