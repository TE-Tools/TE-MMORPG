"""
Bildchen (Sprites) für die Element-Effekte der Völker – selbst gemalt, keine Fremdgrafik (Thomas, 01.12.: „dann selber bauen bitte“).
Die Effekte selbst baut PC 2 in Niagara aus Unreals eigenen Vorlagen (tools/editor-scripts/effekte_bauen.py legt
Texturen und Partikel-Materialien an, siehe docs/AUFGABEN-PC2.md P2-33).

Ausgaben (256 × 256, RGBA, freigestellt): tools/assets/effekt_bilder/
  Natur   – blatt_gruen, blatt_hell, blatt_gold, bluete
  Luft    – feder, windschliere, wirbel
  Wasser  – tropfen, blase, schaum
  allgemein – glanz (weicher Lichtpunkt), funke
Helle, fast weiße Bilder (feder, windschliere, wirbel, blase, schaum, glanz, funke) färbt das Partikel-Material mit der
Leuchtfarbe des Charakters ein; Blätter und Tropfen bringen ihre eigene Farbe mit.
Übersicht: docs/bilder/effekt-bilder.png
Aufruf: python tools/assets/effekt_bilder_malen.py
"""
import math
import os
import random
from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "tools", "assets", "effekt_bilder")
S = 1024          # gemalt in 1024, gespeichert in 256
C = S / 2
random.seed(7)


def blank():
    return Image.new("RGBA", (S, S), (0, 0, 0, 0))


def mask():
    m = Image.new("L", (S, S), 0)
    return m, ImageDraw.Draw(m)


def gradient_fill(m, top, bottom, angle=0):
    g = Image.new("RGBA", (S, S))
    d = ImageDraw.Draw(g)
    for y in range(S):
        t = y / (S - 1)
        d.line([(0, y), (S, y)], fill=tuple(int(top[i] + (bottom[i] - top[i]) * t) for i in range(3)) + (255,))
    if angle:
        g = g.rotate(angle, resample=Image.BICUBIC, center=(C, C))
    g.putalpha(m)
    return g


def soft(m, r):
    return m.filter(ImageFilter.GaussianBlur(r))


def save(img, name):
    img.resize((256, 256), Image.LANCZOS).save(os.path.join(OUT, name + ".png"))


# ------------------------------------------------------------------ Natur

def leaf(top, bottom, vein, angle):
    m, d = mask()
    # Blattform: zwei Bögen, Spitze oben, kleiner Stiel unten
    pts = []
    for i in range(101):
        t = i / 100
        y = C + 360 - t * 720
        w = math.sin(math.pi * t) ** 0.8 * 210 * (1 - 0.25 * t)
        pts.append((C + w, y))
    for i in range(100, -1, -1):
        t = i / 100
        y = C + 360 - t * 720
        w = math.sin(math.pi * t) ** 0.8 * 210 * (1 - 0.25 * t)
        pts.append((C - w, y))
    d.polygon(pts, fill=255)
    img = blank()
    img.alpha_composite(gradient_fill(m, top, bottom, 20))
    # Adern
    veins = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    v = ImageDraw.Draw(veins)
    v.line([(C, C + 330), (C, C - 330)], fill=vein + (230,), width=14)
    for k in range(6):
        y = C + 240 - k * 105
        for side in (-1, 1):
            v.line([(C, y), (C + side * 150 * (1 - k * 0.1), y - 90)], fill=vein + (150,), width=7)
    veins.putalpha(ImageChops.multiply(veins.getchannel("A"), m.filter(ImageFilter.MinFilter(21))))
    img.alpha_composite(veins)
    # Stiel
    ImageDraw.Draw(img).line([(C, C + 350), (C, C + 440)], fill=tuple(int(c * 0.7) for c in bottom) + (255,), width=16)
    # Kante, Glanz
    edge = Image.new("RGBA", (S, S), tuple(int(c * 0.55) for c in bottom) + (0,))
    edge.putalpha(ImageChops.subtract(m, m.filter(ImageFilter.MinFilter(15))))
    img.alpha_composite(edge)
    hl, hd = mask()
    hd.ellipse([C - 170, C - 300, C - 10, C + 60], fill=90)
    shine = Image.new("RGBA", (S, S), (255, 255, 255, 0))
    shine.putalpha(ImageChops.multiply(soft(hl, 30), m))
    img.alpha_composite(shine)
    a = img.getchannel("A")
    img.putalpha(a)
    return img.rotate(angle, resample=Image.BICUBIC, center=(C, C))


def blossom():
    img = blank()
    for k in range(5):
        m, d = mask()
        d.ellipse([C - 120, C - 380, C + 120, C - 40], fill=255)
        m = m.rotate(k * 72, resample=Image.BICUBIC, center=(C, C))
        img.alpha_composite(gradient_fill(m, (255, 225, 240), (240, 140, 185)))
    m, d = mask()
    d.ellipse([C - 90, C - 90, C + 90, C + 90], fill=255)
    img.alpha_composite(gradient_fill(m, (255, 240, 150), (240, 170, 60)))
    return img


# ------------------------------------------------------------------ Luft

def feather():
    img = blank()
    m, d = mask()
    # Fahne: lange, leicht gebogene Form
    pts = []
    for i in range(101):
        t = i / 100
        y = C + 400 - t * 800
        bend = math.sin(t * math.pi) * 40
        w = math.sin(math.pi * min(1, t * 1.05)) ** 0.6 * 150
        pts.append((C + bend + w, y))
    for i in range(100, -1, -1):
        t = i / 100
        y = C + 400 - t * 800
        bend = math.sin(t * math.pi) * 40
        w = math.sin(math.pi * min(1, t * 1.05)) ** 0.6 * 120
        pts.append((C + bend - w, y))
    d.polygon(pts, fill=255)
    # Kerben in der Fahne
    for k in range(7):
        y = C + 250 - k * 90
        side = 1 if k % 2 else -1
        d.polygon([(C + side * 170, y - 20), (C + side * 60, y + 10), (C + side * 170, y + 25)], fill=0)
    m = soft(m, 3)
    img.alpha_composite(gradient_fill(m, (255, 255, 255), (215, 230, 240)))
    v = ImageDraw.Draw(img)
    v.line([(C + 5, C + 470), (C + 30, C - 380)], fill=(190, 205, 215, 255), width=12)
    # feine Strahlen
    lines = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    ld = ImageDraw.Draw(lines)
    for k in range(40):
        y = C + 360 - k * 18
        ld.line([(C + 20, y), (C + 160, y - 60)], fill=(180, 195, 210, 70), width=3)
        ld.line([(C + 20, y), (C - 130, y - 60)], fill=(180, 195, 210, 70), width=3)
    lines.putalpha(ImageChops.multiply(lines.getchannel("A"), m))
    img.alpha_composite(lines)
    return img.rotate(-25, resample=Image.BICUBIC, center=(C, C))


def wind_streak():
    m, d = mask()
    for k, (r, w, a0, a1) in enumerate(((330, 46, 200, 330), (250, 30, 215, 320), (400, 22, 225, 300))):
        d.arc([C - r, C - r + 120, C + r, C + r + 120], a0, a1, fill=255, width=w)
    m = soft(m, 10)
    img = Image.new("RGBA", (S, S), (255, 255, 255, 0))
    # Enden ausblenden
    fade, fd = mask()
    for x in range(S):
        v = int(255 * math.sin(math.pi * x / (S - 1)) ** 1.2)
        fd.line([(x, 0), (x, S)], fill=v)
    img.putalpha(ImageChops.multiply(m, fade))
    return img


def swirl():
    m, d = mask()
    for i in range(900):
        t = i / 900
        a = t * math.pi * 4
        r = 40 + t * 380
        x, y = C + math.cos(a) * r, C + math.sin(a) * r * 0.75
        w = 6 + 26 * math.sin(math.pi * t)
        d.ellipse([x - w, y - w, x + w, y + w], fill=int(255 * math.sin(math.pi * t) ** 0.7))
    img = Image.new("RGBA", (S, S), (255, 255, 255, 0))
    img.putalpha(soft(m, 8))
    return img


# ------------------------------------------------------------------ Wasser

def drop():
    m, d = mask()
    d.ellipse([C - 230, C - 60, C + 230, C + 400], fill=255)
    d.polygon([(C - 205, C + 80), (C, C - 430), (C + 205, C + 80)], fill=255)
    m = soft(m, 2)
    img = blank()
    img.alpha_composite(gradient_fill(m, (200, 240, 255), (40, 130, 230)))
    # innerer Schatten und Glanz
    rim = Image.new("RGBA", (S, S), (20, 80, 170, 0))
    rim.putalpha(ImageChops.subtract(m, soft(m.filter(ImageFilter.MinFilter(41)), 20)).point(lambda v: int(v * 0.8)))
    img.alpha_composite(rim)
    hl, hd = mask()
    hd.ellipse([C - 140, C - 10, C - 50, C + 170], fill=255)
    hd.ellipse([C + 60, C + 230, C + 120, C + 290], fill=200)
    shine = Image.new("RGBA", (S, S), (255, 255, 255, 0))
    shine.putalpha(soft(hl, 10))
    img.alpha_composite(shine)
    # leicht durchscheinend
    img.putalpha(img.getchannel("A").point(lambda v: int(v * 0.9)))
    return img


def bubble():
    m, d = mask()
    d.ellipse([C - 380, C - 380, C + 380, C + 380], fill=255)
    inner = soft(m.filter(ImageFilter.MinFilter(61)), 40)
    ring = ImageChops.subtract(m, inner)
    ring = ImageChops.lighter(ring, m.point(lambda v: int(v * 0.12)))
    hl, hd = mask()
    hd.ellipse([C - 260, C - 280, C - 90, C - 130], fill=255)
    hd.arc([C - 300, C - 300, C + 300, C + 300], 20, 70, fill=200, width=26)
    alpha = ImageChops.lighter(ring, soft(hl, 14))
    img = Image.new("RGBA", (S, S), (255, 255, 255, 0))
    img.putalpha(soft(alpha, 3))
    return img


def foam():
    m, d = mask()
    for _ in range(26):
        r = random.uniform(60, 170)
        a = random.uniform(0, math.tau)
        dist = random.uniform(0, 260)
        x, y = C + math.cos(a) * dist, C + math.sin(a) * dist * 0.7
        d.ellipse([x - r, y - r, x + r, y + r], fill=random.randint(150, 255))
    m = soft(m, 22)
    edge, ed = mask()
    ed.ellipse([C - 470, C - 400, C + 470, C + 400], fill=255)
    img = Image.new("RGBA", (S, S), (255, 255, 255, 0))
    img.putalpha(ImageChops.multiply(m, soft(edge, 60)))
    return img


# ------------------------------------------------------------------ allgemein

def glow():
    m, d = mask()
    d.ellipse([C - 300, C - 300, C + 300, C + 300], fill=255)
    core, cd = mask()
    cd.ellipse([C - 90, C - 90, C + 90, C + 90], fill=255)
    a = ImageChops.lighter(soft(m, 120).point(lambda v: int(v * 0.8)), soft(core, 40))
    img = Image.new("RGBA", (S, S), (255, 255, 255, 0))
    img.putalpha(a)
    return img


def spark():
    m, d = mask()
    for ang in (0, 90, 45, 135):
        L = 460 if ang % 90 == 0 else 250
        w = 30 if ang % 90 == 0 else 18
        r = math.radians(ang)
        dx, dy = math.cos(r) * L, math.sin(r) * L
        nx, ny = -math.sin(r) * w, math.cos(r) * w
        d.polygon([(C - dx, C - dy), (C + nx, C + ny), (C + dx, C + dy), (C - nx, C - ny)], fill=255)
    a = ImageChops.lighter(soft(m, 6), glow().getchannel("A").point(lambda v: int(v * 0.6)))
    img = Image.new("RGBA", (S, S), (255, 255, 255, 0))
    img.putalpha(a)
    return img


def main():
    os.makedirs(OUT, exist_ok=True)
    items = [
        ("blatt_gruen", leaf((170, 230, 110), (45, 130, 45), (230, 255, 190), 20)),
        ("blatt_hell", leaf((215, 245, 150), (110, 175, 60), (245, 255, 210), -35)),
        ("blatt_gold", leaf((255, 220, 110), (200, 110, 30), (255, 240, 190), 50)),
        ("bluete", blossom()),
        ("feder", feather()),
        ("windschliere", wind_streak()),
        ("wirbel", swirl()),
        ("tropfen", drop()),
        ("blase", bubble()),
        ("schaum", foam()),
        ("glanz", glow()),
        ("funke", spark()),
    ]
    for name, img in items:
        save(img, name)
    # Übersicht auf zwei Hintergründen (hell und dunkel), damit man weiße Bilder sieht
    cols = len(items)
    sheet = Image.new("RGBA", (cols * 140, 2 * 150 + 20), (240, 232, 214, 255))
    d = ImageDraw.Draw(sheet)
    d.rectangle([0, 150, cols * 140, 300], fill=(48, 60, 80, 255))
    for i, (name, _) in enumerate(items):
        im = Image.open(os.path.join(OUT, name + ".png")).resize((128, 128), Image.LANCZOS)
        sheet.alpha_composite(im, (i * 140 + 6, 6))
        sheet.alpha_composite(im, (i * 140 + 6, 156))
        d.text((i * 140 + 8, 300), name, fill=(40, 30, 20))
    sheet.convert("RGB").save(os.path.join(ROOT, "docs", "bilder", "effekt-bilder.png"))
    print(f"{len(items)} Effekt-Bilder in tools/assets/effekt_bilder, Übersicht docs/bilder/effekt-bilder.png")


if __name__ == "__main__":
    main()
