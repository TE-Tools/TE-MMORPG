"""
Malt die Fähigkeits-Symbole neu – bunt und modern als kleine Gemälde (UI-STIL.md; Thomas, 01.12.:
„UI bunter, modernere Icons“, „wenn PC 2 noch nicht dran ist, mach du die Icons für die Skillungen“).

- Hintergrund: Verlauf in der Farbe der Skillung (Tank blau, Nahkampf rot, Fernkampf violett, Heiler grün-gold,
  Volk/Beruf in Element- bzw. Erdfarben), nie schwarz
- Motiv mit Farbverlauf, dunkler Kontur, Glanzlicht und farbigem Leuchten
- goldener, leicht gewölbter Rahmen

Ausgaben:
  game/Content/Slate/Icons/<fähigkeit>.png      (128 × 128, gleiche Namen wie bisher – die Leiste zeigt sie sofort)
  game/Content/Slate/Skillungen/<tank|nahkampf|fernkampf|heiler>.png   Wappen der vier Skillungen (E65)
  docs/bilder/faehigkeit-symbole.png            Übersicht
Aufruf: python tools/assets/faehigkeit_symbole_malen.py   (Python + Pillow, nur eigene Zeichnung)
"""
import math
import os
from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ICONS = os.path.join(ROOT, "game", "Content", "Slate", "Icons")
SPECS = os.path.join(ROOT, "game", "Content", "Slate", "Skillungen")
S = 512
C = S / 2

# Farben je Gruppe: (Hintergrund innen, Hintergrund außen)
BG = {
    "tank": ((90, 150, 230), (25, 50, 105)),
    "nah": ((235, 95, 70), (95, 25, 20)),
    "fern": ((175, 110, 245), (55, 25, 110)),
    "heil": ((150, 230, 120), (35, 95, 45)),
    "erde": ((225, 180, 105), (100, 65, 30)),
    "feuer": ((255, 160, 70), (130, 40, 15)),
    "luft": ((200, 245, 250), (60, 120, 150)),
    "natur": ((150, 225, 100), (40, 95, 35)),
    "wasser": ((110, 185, 255), (25, 70, 140)),
    "beruf": ((215, 190, 140), (95, 75, 45)),
}
STEEL = ((245, 248, 255), (140, 150, 175))
GOLD = ((255, 235, 150), (190, 130, 40))
FIRE = ((255, 240, 150), (240, 90, 20))
LIGHT = ((255, 255, 220), (255, 200, 90))
STONE = ((215, 190, 150), (120, 90, 60))
GREEN = ((210, 255, 170), (60, 160, 60))
BLUE = ((215, 240, 255), (60, 130, 230))
VIOLET = ((240, 210, 255), (150, 80, 230))
RED = ((255, 190, 170), (200, 40, 30))
WOOD = ((210, 160, 110), (120, 75, 40))
WIND = ((250, 255, 255), (140, 215, 230))


# ---------------------------------------------------------------- Malwerkzeug

def gradient(top, bottom):
    g = Image.new("RGBA", (S, S))
    d = ImageDraw.Draw(g)
    for y in range(S):
        t = y / (S - 1)
        d.line([(0, y), (S, y)], fill=tuple(int(top[i] + (bottom[i] - top[i]) * t) for i in range(3)) + (255,))
    return g


def background(inner, outer):
    img = Image.new("RGBA", (S, S), outer + (255,))
    glow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    ImageDraw.Draw(glow).ellipse([40, 20, S - 40, S - 60], fill=inner + (255,))
    img.alpha_composite(glow.filter(ImageFilter.GaussianBlur(70)))
    # leichte Lichtstreifen für Tiefe
    rays = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    rd = ImageDraw.Draw(rays)
    for i in range(10):
        a = math.radians(i * 36 + 10)
        rd.polygon([(C, C), (C + math.cos(a) * 400, C + math.sin(a) * 400), (C + math.cos(a + 0.12) * 400, C + math.sin(a + 0.12) * 400)], fill=(255, 255, 255, 22))
    img.alpha_composite(rays.filter(ImageFilter.GaussianBlur(6)))
    return img


def paint(img, mask, colors, glow=None, outline=True, shine=True):
    """Füllt eine Form mit Verlauf, Kontur, Glanzlicht und optionalem Leuchten."""
    if glow:
        halo = Image.new("RGBA", (S, S), glow + (0,))
        halo.putalpha(mask.filter(ImageFilter.MaxFilter(21)).filter(ImageFilter.GaussianBlur(22)).point(lambda v: int(v * 0.85)))
        img.alpha_composite(halo)
    shadow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    shadow.putalpha(ImageChops.offset(mask, 8, 12).filter(ImageFilter.GaussianBlur(8)).point(lambda v: int(v * 0.45)))
    img.alpha_composite(shadow)
    if outline:
        edge = Image.new("RGBA", (S, S), (30, 18, 10, 0))
        edge.putalpha(mask.filter(ImageFilter.MaxFilter(13)))
        img.alpha_composite(edge)
    fill = gradient(*colors)
    fill.putalpha(mask)
    img.alpha_composite(fill)
    if shine:
        hl = Image.new("L", (S, S), 0)
        ImageDraw.Draw(hl).ellipse([60, -120, S - 120, C - 20], fill=110)
        hl = ImageChops.multiply(hl, mask.filter(ImageFilter.MinFilter(9)))
        white = Image.new("RGBA", (S, S), (255, 255, 255, 0))
        white.putalpha(hl.filter(ImageFilter.GaussianBlur(6)))
        img.alpha_composite(white)


def M():
    m = Image.new("L", (S, S), 0)
    return m, ImageDraw.Draw(m)


def rot(mask, deg):
    return mask.rotate(deg, resample=Image.BICUBIC, center=(C, C))


def frame(img):
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([6, 6, S - 7, S - 7], radius=56, outline=(40, 24, 10), width=18)
    d.rounded_rectangle([14, 14, S - 15, S - 15], radius=50, outline=(240, 196, 100), width=12)
    d.rounded_rectangle([26, 26, S - 27, S - 27], radius=42, outline=(255, 235, 170), width=3)
    corner = Image.new("L", (S, S), 0)
    ImageDraw.Draw(corner).rounded_rectangle([6, 6, S - 7, S - 7], radius=56, fill=255)
    img.putalpha(corner)


# ---------------------------------------------------------------- Motive (Masken)

def m_sword(angle=45, scale=1.0, cx=C, cy=C):
    m, d = M()
    k = scale
    d.polygon([(cx, cy - 210 * k), (cx + 30 * k, cy - 160 * k), (cx + 26 * k, cy + 90 * k), (cx - 26 * k, cy + 90 * k), (cx - 30 * k, cy - 160 * k)], fill=255)
    d.rounded_rectangle([cx - 95 * k, cy + 88 * k, cx + 95 * k, cy + 120 * k], radius=12 * k, fill=255)
    d.rectangle([cx - 18 * k, cy + 118 * k, cx + 18 * k, cy + 200 * k], fill=255)
    d.ellipse([cx - 30 * k, cy + 192 * k, cx + 30 * k, cy + 250 * k], fill=255)
    return rot(m, angle)


def m_axe(angle=30):
    m, d = M()
    d.rectangle([C - 16, C - 200, C + 16, C + 220], fill=255)
    d.polygon([(C + 10, C - 190), (C + 170, C - 230), (C + 210, C - 110), (C + 170, C + 10), (C + 10, C - 40)], fill=255)
    return rot(m, angle)


def m_shield(scale=1.0):
    m, d = M()
    k = scale
    d.polygon([(C - 170 * k, C - 180 * k), (C + 170 * k, C - 180 * k), (C + 160 * k, C + 20 * k), (C, C + 210 * k), (C - 160 * k, C + 20 * k)], fill=255)
    return m


def m_star(points=8, r1=210, r2=80, cx=C, cy=C, phase=0):
    m, d = M()
    pts = []
    for i in range(points * 2):
        r = r1 if i % 2 == 0 else r2
        a = math.radians(phase + i * 180 / points - 90)
        pts.append((cx + math.cos(a) * r, cy + math.sin(a) * r))
    d.polygon(pts, fill=255)
    return m


def m_ring(r=170, w=38, cx=C, cy=C):
    m, d = M()
    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=255, width=w)
    return m


def m_circle(r=120, cx=C, cy=C):
    m, d = M()
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=255)
    return m


def m_cross(w=90, l=200):
    m, d = M()
    d.rounded_rectangle([C - w / 2, C - l, C + w / 2, C + l], radius=20, fill=255)
    d.rounded_rectangle([C - l, C - w / 2, C + l, C + w / 2], radius=20, fill=255)
    return m


def m_bolt():
    m, d = M()
    d.polygon([(C + 40, C - 220), (C - 110, C + 20), (C - 10, C + 20), (C - 60, C + 220), (C + 120, C - 40), (C + 10, C - 40)], fill=255)
    return m


def m_flame(cx=C, cy=C, k=1.0):
    m, d = M()
    d.ellipse([cx - 120 * k, cy - 20 * k, cx + 120 * k, cy + 200 * k], fill=255)
    d.polygon([(cx - 115 * k, cy + 80 * k), (cx - 60 * k, cy - 120 * k), (cx - 20 * k, cy - 40 * k), (cx + 10 * k, cy - 220 * k), (cx + 70 * k, cy - 60 * k), (cx + 100 * k, cy - 140 * k), (cx + 118 * k, cy + 80 * k)], fill=255)
    return m


def m_drop(k=1.0):
    m, d = M()
    d.ellipse([C - 130 * k, C - 30 * k, C + 130 * k, C + 210 * k], fill=255)
    d.polygon([(C - 118 * k, C + 40 * k), (C, C - 220 * k), (C + 118 * k, C + 40 * k)], fill=255)
    return m


def m_leaf(angle=0, k=1.0):
    m, d = M()
    d.ellipse([C - 90 * k, C - 200 * k, C + 90 * k, C + 200 * k], fill=255)
    return rot(m, angle)


def m_crystal(k=1.0, cx=C, cy=C):
    m, d = M()
    d.polygon([(cx, cy - 220 * k), (cx + 110 * k, cy - 60 * k), (cx + 70 * k, cy + 200 * k), (cx - 70 * k, cy + 200 * k), (cx - 110 * k, cy - 60 * k)], fill=255)
    return m


def m_waves(n=3, r0=90, step=60, start=-60, end=60, cx=C - 120, cy=C, w=26):
    m, d = M()
    for i in range(n):
        r = r0 + i * step
        d.arc([cx - r, cy - r, cx + r, cy + r], start, end, fill=255, width=w)
    return m


def m_spiral():
    m, d = M()
    for i in range(4):
        r = 60 + i * 45
        d.arc([C - r, C - r, C + r, C + r], i * 70, i * 70 + 250, fill=255, width=30)
    return m


def m_beam(angle=-35):
    m, d = M()
    d.rounded_rectangle([C - 50, C - 260, C + 50, C + 260], radius=50, fill=255)
    return rot(m, angle)


def m_arrows():
    m, d = M()
    for dy in (-110, 0, 110):
        d.polygon([(C - 190, C + dy - 24), (C + 60, C + dy - 24), (C + 60, C + dy - 60), (C + 200, C + dy), (C + 60, C + dy + 60), (C + 60, C + dy + 24), (C - 190, C + dy + 24)], fill=255)
    return m


def m_fist():
    m, d = M()
    d.rounded_rectangle([C - 130, C - 120, C + 130, C + 80], radius=50, fill=255)
    d.rounded_rectangle([C - 90, C + 60, C + 90, C + 200], radius=30, fill=255)
    return m


def m_mountain():
    m, d = M()
    d.polygon([(C - 220, C + 170), (C - 80, C - 120), (C - 20, C - 20), (C + 60, C - 200), (C + 220, C + 170)], fill=255)
    return m


def m_hand():
    m, d = M()
    d.rounded_rectangle([C - 110, C - 20, C + 110, C + 190], radius=60, fill=255)
    for i, x in enumerate((-90, -30, 30, 90)):
        d.rounded_rectangle([C + x - 26, C - 180 + abs(i - 1.5) * 25, C + x + 26, C + 20], radius=26, fill=255)
    d.rounded_rectangle([C - 200, C - 10, C - 100, C + 60], radius=30, fill=255)
    return m


def m_heart():
    m, d = M()
    d.ellipse([C - 190, C - 160, C + 10, C + 40], fill=255)
    d.ellipse([C - 10, C - 160, C + 190, C + 40], fill=255)
    d.polygon([(C - 182, C - 20), (C, C + 200), (C + 182, C - 20)], fill=255)
    return m


def m_eye():
    m, d = M()
    d.ellipse([C - 210, C - 110, C + 210, C + 110], fill=255)
    d.ellipse([C - 70, C - 70, C + 70, C + 70], fill=0)
    d.ellipse([C - 34, C - 34, C + 34, C + 34], fill=255)
    return m


def m_wings():
    m, d = M()
    for side in (-1, 1):
        pts = [(C, C + 40)]
        for i in range(5):
            pts.append((C + side * (60 + i * 38), C - 160 + i * 35))
        pts.append((C + side * 230, C + 40))
        d.polygon(pts, fill=255)
    return m


def m_vines():
    m, d = M()
    for off in (-90, 0, 90):
        d.arc([C - 200 + off, C - 200, C + 120 + off, C + 220], 200, 340, fill=255, width=30)
    for x, y in ((C - 120, C - 120), (C + 60, C - 140), (C + 150, C - 40)):
        d.ellipse([x - 40, y - 24, x + 40, y + 24], fill=255)
    return m


def m_wave():
    m, d = M()
    d.chord([C - 230, C - 120, C + 230, C + 340], 180, 360, fill=255)
    d.ellipse([C + 20, C - 180, C + 220, C + 20], fill=255)
    d.ellipse([C + 80, C - 120, C + 200, C], fill=0)
    return m


def m_skull_axe():
    m = m_axe(-20)
    return m


def m_pick():
    m, d = M()
    d.rectangle([C - 16, C - 120, C + 16, C + 220], fill=255)
    d.chord([C - 210, C - 230, C + 210, C - 20], 200, 340, fill=255)
    return rot(m, 30)


def m_campfire():
    m, d = M()
    d.rounded_rectangle([C - 180, C + 120, C + 180, C + 170], radius=20, fill=255)
    return m


def m_wheat():
    m, d = M()
    d.line([(C, C + 220), (C, C - 160)], fill=255, width=22)
    for i in range(5):
        y = C - 150 + i * 50
        d.ellipse([C - 70, y - 24, C - 6, y + 24], fill=255)
        d.ellipse([C + 6, y - 24, C + 70, y + 24], fill=255)
    return m


def m_orb_rays():
    return ImageChops.lighter(m_circle(110), m_star(12, 220, 120))


def m_hourglass():
    m, d = M()
    d.polygon([(C - 150, C - 200), (C + 150, C - 200), (C + 20, C), (C + 150, C + 200), (C - 150, C + 200), (C - 20, C)], fill=255)
    return m


def m_mouth_shout():
    m = m_waves(3, 90, 55, -55, 55, C - 60, C, 28)
    return ImageChops.lighter(m, m_circle(70, C - 150, C))


def m_banner():
    m, d = M()
    d.rectangle([C - 140, C - 220, C - 110, C + 220], fill=255)
    d.polygon([(C - 110, C - 200), (C + 190, C - 150), (C + 120, C - 60), (C + 190, C + 30), (C - 110, C + 10)], fill=255)
    return m


def u(*masks):
    out = masks[0]
    for x in masks[1:]:
        out = ImageChops.lighter(out, x)
    return out


# ---------------------------------------------------------------- Symbole: (Gruppe, [(Maske, Farben, Leuchten)])
def sparks(n=6, r=190, size=30, phase=0):
    m, d = M()
    for i in range(n):
        a = math.radians(phase + i * 360 / n)
        x, y = C + math.cos(a) * r, C + math.sin(a) * r
        d.polygon([(x, y - size), (x + size / 3, y), (x, y + size), (x - size / 3, y)], fill=255)
    return m


ICONSET = {
    # Tank
    "felsenhieb": ("tank", [(m_sword(40), STEEL, (255, 220, 150)), (sparks(5, 170, 34, 20), STONE, None)]),
    "schildschlag": ("tank", [(m_shield(1.0), STEEL, (150, 200, 255)), (m_star(6, 90, 40, C, C - 10), GOLD, None)]),
    "donnerstampfer": ("tank", [(m_ring(180, 40), GOLD, (255, 230, 150)), (m_ring(110, 30), STONE, None), (m_bolt(), LIGHT, (255, 255, 200))]),
    "rache": ("tank", [(m_shield(0.75), STEEL, None), (m_sword(-35, 0.8, C + 40, C), RED, (255, 120, 90))]),
    "schildblock": ("tank", [(m_shield(1.05), GOLD, (255, 240, 160)), (m_cross(50, 120), STEEL, None)]),
    "letztes-bollwerk": ("tank", [(m_mountain(), STONE, None), (m_shield(0.6), GOLD, (255, 240, 170))]),
    "steinhaut": ("tank", [(m_fist(), STONE, (255, 210, 140)), (m_crystal(0.4, C + 120, C - 120), GOLD, None)]),
    "schlachtruf": ("tank", [(m_banner(), RED, (255, 150, 110)), (m_star(5, 60, 26, C + 30, C - 90), GOLD, None)]),
    "spott": ("tank", [(m_mouth_shout(), RED, (255, 130, 100))]),
    "herausforderungsruf": ("tank", [(m_waves(4, 70, 50, 0, 360, C, C, 26), GOLD, (255, 220, 120)), (m_circle(50), RED, None)]),
    "schutzhaltung": ("tank", [(m_shield(1.0), BLUE, (140, 200, 255))]),
    "steinwurf": ("tank", [(m_circle(110, C + 40, C - 30), STONE, None), (m_arrows(), WIND, None)]),
    # Nahkampf
    "toedlicher-stoss": ("nah", [(m_sword(0, 1.05), STEEL, (255, 120, 80)), (m_drop(0.35), RED, None)]),
    "wirbelwind": ("nah", [(m_spiral(), WIND, (255, 220, 200)), (m_sword(60, 0.55), STEEL, None)]),
    "hinrichten": ("nah", [(m_axe(-25), STEEL, (255, 80, 60)), (sparks(4, 180, 40), RED, None)]),
    "klingenwall": ("nah", [(m_sword(45, 0.9), STEEL, (160, 210, 255)), (m_sword(-45, 0.9), STEEL, None)]),
    "zweiter-atem": ("nah", [(m_heart(), RED, (255, 160, 140)), (m_waves(2, 120, 50, -40, 40, C - 250, C, 20), WIND, None)]),
    "schlachtrausch": ("nah", [(m_flame(), FIRE, (255, 120, 40)), (m_sword(0, 0.6), STEEL, None)]),
    "kampfeswut": ("nah", [(m_sword(30, 1.0), FIRE, (255, 150, 60)), (m_star(8, 110, 50, C - 110, C - 110), LIGHT, None)]),
    "kampfhaltung": ("nah", [(m_sword(-45, 0.9), STEEL, None), (m_sword(45, 0.9), STEEL, (255, 140, 100))]),
    "kniesehne": ("nah", [(m_sword(-70, 0.8), STEEL, None), (m_hourglass(), BLUE, None)]),
    "kehlschlag": ("nah", [(m_fist(), STONE, (255, 200, 150)), (m_cross(40, 160), RED, None)]),
    "ansturm": ("nah", [(m_arrows(), STONE, (255, 210, 140))]),
    # Fernkampf
    "lichtschlag": ("fern", [(m_circle(95, C + 30, C - 30), LIGHT, (255, 230, 140)), (m_waves(3, 70, 45, 100, 170, C + 30, C - 30, 20), FIRE, None)]),
    "splitterwort": ("fern", [(m_crystal(0.55, C - 90, C - 40), VIOLET, (220, 160, 255)), (m_crystal(0.4, C + 100, C + 60), VIOLET, None), (m_crystal(0.35, C + 60, C - 140), LIGHT, None)]),
    "lichtlanze": ("fern", [(m_beam(-40), LIGHT, (255, 230, 150)), (m_crystal(0.4, C + 120, C - 140), GOLD, None)]),
    "strahl-des-urteils": ("fern", [(m_beam(0), LIGHT, (255, 250, 200)), (m_ring(150, 26), GOLD, None)]),
    "kristallbarriere": ("fern", [(m_ring(190, 30), VIOLET, (210, 160, 255)), (m_crystal(0.7), BLUE, None)]),
    "steinschwere": ("fern", [(m_hand(), STONE, None), (m_waves(3, 60, 40, 60, 120, C, C - 220, 20), VIOLET, (200, 150, 255))]),
    "sternenzorn": ("fern", [(m_star(5, 210, 85), GOLD, (255, 230, 140)), (sparks(8, 210, 24), LIGHT, None)]),
    "fokus": ("fern", [(m_eye(), VIOLET, (230, 180, 255))]),
    "kristallsaeule": ("fern", [(m_crystal(1.0), VIOLET, (210, 150, 255)), (m_crystal(0.45, C - 140, C + 70), BLUE, None), (m_crystal(0.45, C + 140, C + 70), BLUE, None)]),
    "gebot-des-schweigens": ("fern", [(m_mouth_shout(), VIOLET, None), (m_cross(40, 200), RED, (255, 120, 100))]),
    "lichtschritt": ("fern", [(m_wings(), LIGHT, (255, 240, 180))]),
    # Heiler
    "linderndes-licht": ("heil", [(m_cross(90, 190), LIGHT, (255, 245, 180))]),
    "rasches-licht": ("heil", [(m_cross(70, 150), LIGHT, (255, 245, 180)), (m_bolt(), GOLD, None)]),
    "erneuerung": ("heil", [(m_leaf(-30), GREEN, (190, 255, 150)), (m_waves(2, 160, 50, 200, 330, C, C, 22), LIGHT, None)]),
    "heilkreis": ("heil", [(m_ring(190, 34), GOLD, (255, 240, 160)), (m_cross(60, 110), LIGHT, None)]),
    "gebetskreis": ("heil", [(m_ring(190, 34), GOLD, (255, 240, 160)), (m_cross(60, 110), LIGHT, None)]),
    "lichtschild": ("heil", [(m_shield(1.0), LIGHT, (255, 245, 190)), (m_cross(40, 90), GOLD, None)]),
    "laeuterung": ("heil", [(m_drop(0.9), BLUE, (190, 230, 255)), (sparks(6, 190, 28), LIGHT, None)]),
    "lichtflut": ("heil", [(m_orb_rays(), LIGHT, (255, 245, 170))]),
    "segen-des-steins": ("heil", [(m_hand(), GOLD, (255, 230, 150)), (m_crystal(0.35, C, C - 200), STONE, None)]),
    "stille-andacht": ("heil", [(m_circle(150), BLUE, (180, 220, 255)), (m_star(4, 80, 30), LIGHT, None)]),
    "ruf-zurueck": ("heil", [(m_spiral(), GOLD, (255, 230, 150))]),
    # Volksfähigkeiten (E65, Teil 4)
    "standhaft": ("erde", [(m_mountain(), STONE, (255, 220, 150)), (m_ring(200, 20), GOLD, None)]),
    "glut-der-ahnen": ("feuer", [(m_flame(), FIRE, (255, 140, 50))]),
    "windsprung": ("luft", [(m_wings(), WIND, (230, 255, 255)), (m_arrows(), WIND, None)]),
    "rankengriff": ("natur", [(m_vines(), GREEN, (180, 255, 140))]),
    "gezeitenwelle": ("wasser", [(m_wave(), BLUE, (170, 220, 255))]),
    # Berufe und Sonstiges (Erde)
    "erdgespuer": ("beruf", [(m_eye(), STONE, (255, 220, 150))]),
    "felsbrecher": ("beruf", [(m_pick(), STONE, None)]),
    "funkenschlag": ("beruf", [(m_campfire(), WOOD, None), (m_flame(C, C - 30, 0.7), FIRE, (255, 150, 60))]),
    "ruhe-am-feuer": ("beruf", [(m_campfire(), WOOD, None), (m_flame(C, C - 30, 0.6), FIRE, (255, 150, 60)), (m_heart(), RED, None)]),
    "kraeuterblick": ("beruf", [(m_leaf(20, 0.8), GREEN, (190, 255, 150)), (m_eye(), LIGHT, None)]),
    "segen-der-ernte": ("beruf", [(m_wheat(), GOLD, (255, 230, 140))]),
}

SPEC_EMBLEMS = {
    "tank": ("tank", [(m_shield(1.1), STEEL, (160, 210, 255)), (m_sword(0, 0.55), GOLD, None)]),
    "nahkampf": ("nah", [(m_sword(-40, 0.95), STEEL, (255, 140, 100)), (m_sword(40, 0.95), STEEL, None)]),
    "fernkampf": ("fern", [(m_orb_rays(), VIOLET, (230, 180, 255))]),
    "heiler": ("heil", [(m_leaf(0, 0.9), GREEN, (190, 255, 150)), (m_cross(50, 110), LIGHT, (255, 250, 200))]),
}


def render(group, layers):
    img = background(*BG[group])
    for mask, colors, glow in layers:
        paint(img, mask, colors, glow)
    frame(img)
    return img.resize((128, 128), Image.LANCZOS)


def main():
    os.makedirs(ICONS, exist_ok=True)
    os.makedirs(SPECS, exist_ok=True)
    items = list(ICONSET.items())
    for name, (group, layers) in items:
        render(group, layers).save(os.path.join(ICONS, name + ".png"))
    for name, (group, layers) in SPEC_EMBLEMS.items():
        render(group, layers).resize((128, 128)).save(os.path.join(SPECS, name + ".png"))
    allx = items + [("skillung-" + k, v) for k, v in SPEC_EMBLEMS.items()]
    cols = 12
    rows = (len(allx) + cols - 1) // cols
    sheet = Image.new("RGBA", (cols * 140, rows * 160), (236, 228, 210, 255))
    d = ImageDraw.Draw(sheet)
    for i, (name, _) in enumerate(allx):
        path = os.path.join(SPECS, name[9:] + ".png") if name.startswith("skillung-") else os.path.join(ICONS, name + ".png")
        im = Image.open(path)
        x, y = (i % cols) * 140 + 6, (i // cols) * 160 + 6
        sheet.paste(im, (x, y), im)
        d.text((x, y + 130), name[:20], fill=(40, 30, 20))
    sheet.convert("RGB").save(os.path.join(ROOT, "docs", "bilder", "faehigkeit-symbole.png"))
    print(f"{len(items)} Fähigkeits-Symbole, {len(SPEC_EMBLEMS)} Skillungs-Wappen, Übersicht docs/bilder/faehigkeit-symbole.png")


if __name__ == "__main__":
    main()
