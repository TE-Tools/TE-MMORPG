"""
Zeichnet das Programm-Symbol von „Portalis – Way of Elements“ (E64):
goldener Ring mit fünf Element-Farben (Erde, Feuer, Luft, Natur, Wasser – E52), dunkles Portal mit goldenem Torbogen in der Mitte,
im Stil des Logos (tools/assets/logo_zeichnen.py, PC 2).

Ausgaben:
  game/Build/Windows/Application.ico   – Symbol der späteren Spiel-.exe (Unreal nimmt es beim Packen)
  game/Content/Slate/Logo/portalis_icon.png (512 px) – für Launcher, Homepage, Verknüpfung
  tools/spiel/portalis.ico             – Symbol der Desktop-Verknüpfung

Aufruf: python tools/assets/icon_zeichnen.py   (Python + Pillow, nur eigene Zeichnung)
"""
import math
import os
from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
S = 1024                      # Arbeitsgröße, am Ende verkleinert (glatte Kanten)
C = S / 2

GOLD = (236, 196, 110, 255)
GOLD_DARK = (120, 84, 30, 255)
OUTLINE = (40, 26, 14, 255)
# Reihenfolge im Uhrzeigersinn ab oben: Feuer, Wasser, Natur, Erde, Luft
ELEMENTS = [
    (255, 120, 40),    # Feuer
    (60, 140, 235),    # Wasser
    (110, 190, 80),    # Natur
    (196, 150, 80),    # Erde
    (170, 225, 235),   # Luft
]


def ring_segments(draw, r_out, r_in):
    n = len(ELEMENTS)
    gap = 3.0  # Grad Abstand zwischen den Segmenten (goldene Fuge)
    for i, col in enumerate(ELEMENTS):
        start = -90 + i * 360 / n + gap / 2
        end = -90 + (i + 1) * 360 / n - gap / 2
        draw.pieslice([C - r_out, C - r_out, C + r_out, C + r_out], start, end, fill=col + (255,))
    draw.ellipse([C - r_in, C - r_in, C + r_in, C + r_in], fill=(0, 0, 0, 0))


def main():
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)

    r_outer = 470
    # Schatten
    shadow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    ImageDraw.Draw(shadow).ellipse([C - r_outer + 14, C - r_outer + 24, C + r_outer + 14, C + r_outer + 24], fill=(0, 0, 0, 120))
    img = Image.alpha_composite(img, shadow.filter(ImageFilter.GaussianBlur(18)))
    d = ImageDraw.Draw(img)

    # Äußerer Goldrand mit dunkler Kontur
    d.ellipse([C - r_outer, C - r_outer, C + r_outer, C + r_outer], fill=OUTLINE)
    d.ellipse([C - r_outer + 14, C - r_outer + 14, C + r_outer - 14, C + r_outer - 14], fill=GOLD)

    # Fünf Element-Segmente
    seg = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    ring_segments(ImageDraw.Draw(seg), r_outer - 40, r_outer - 150)
    # leichte Schattierung der Segmente (oben heller)
    shade = Image.new("L", (S, S), 0)
    sd = ImageDraw.Draw(shade)
    for y in range(S):
        sd.line([(0, y), (S, y)], fill=int(60 * y / S))
    dark = Image.new("RGBA", (S, S), (0, 0, 0, 255))
    seg_shaded = Image.composite(dark, seg, shade.point(lambda v: v))
    seg_shaded.putalpha(seg.getchannel("A"))
    img = Image.alpha_composite(img, seg_shaded)
    d = ImageDraw.Draw(img)

    # Innerer Goldrand
    r_in = r_outer - 150
    d.ellipse([C - r_in - 12, C - r_in - 12, C + r_in + 12, C + r_in + 12], outline=OUTLINE, width=8)
    d.ellipse([C - r_in - 4, C - r_in - 4, C + r_in + 4, C + r_in + 4], outline=GOLD, width=10)

    # Portal: dunkles Inneres mit farbigem Schimmer der fünf Welten
    # (ImageDraw ersetzt Pixel statt sie zu mischen – deshalb Schimmer auf eigener Ebene über dem dunklen Grund)
    portal = Image.new("RGBA", (S, S), (18, 16, 24, 255))
    shimmer = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    sd2 = ImageDraw.Draw(shimmer)
    for i, col in enumerate(ELEMENTS):
        ang = math.radians(-90 + (i + 0.5) * 72)
        x, y = C + math.cos(ang) * r_in * 0.5, C + math.sin(ang) * r_in * 0.5
        sd2.ellipse([x - 110, y - 110, x + 110, y + 110], fill=col + (110,))
    portal = Image.alpha_composite(portal, shimmer.filter(ImageFilter.GaussianBlur(55)))
    mask = Image.new("L", (S, S), 0)
    ImageDraw.Draw(mask).ellipse([C - r_in, C - r_in, C + r_in, C + r_in], fill=255)
    portal.putalpha(mask)
    img = Image.alpha_composite(img, portal)
    d = ImageDraw.Draw(img)

    # Goldener Torbogen mit hellem Licht darin
    w, h = 170, 250
    top = C - h * 0.55
    glow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    ImageDraw.Draw(glow).ellipse([C - 70, C - 90, C + 70, C + 110], fill=(255, 225, 160, 150))
    img = Image.alpha_composite(img, glow.filter(ImageFilter.GaussianBlur(30)))
    d = ImageDraw.Draw(img)
    for col, wid in ((OUTLINE, 40), (GOLD, 24)):
        d.arc([C - w / 2, top, C + w / 2, top + w], 180, 360, fill=col, width=wid)
        d.line([(C - w / 2, top + w / 2), (C - w / 2, top + h)], fill=col, width=wid)
        d.line([(C + w / 2, top + w / 2), (C + w / 2, top + h)], fill=col, width=wid)
        d.line([(C - w / 2 - 30, top + h), (C + w / 2 + 30, top + h)], fill=col, width=wid)

    # Schlussstein oben
    d.polygon([(C - 40, C - r_outer - 6), (C + 40, C - r_outer - 6), (C + 26, C - r_outer + 70), (C - 26, C - r_outer + 70)], fill=OUTLINE)
    d.polygon([(C - 30, C - r_outer + 2), (C + 30, C - r_outer + 2), (C + 19, C - r_outer + 60), (C - 19, C - r_outer + 60)], fill=GOLD)

    # Ausgaben
    paths = {
        "ico_game": os.path.join(ROOT, "game", "Build", "Windows", "Application.ico"),
        "ico_link": os.path.join(ROOT, "tools", "spiel", "portalis.ico"),
        "png": os.path.join(ROOT, "game", "Content", "Slate", "Logo", "portalis_icon.png"),
    }
    for p in paths.values():
        os.makedirs(os.path.dirname(p), exist_ok=True)
    sizes = [(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)]
    big = img.resize((256, 256), Image.LANCZOS)
    big.save(paths["ico_game"], sizes=sizes)
    big.save(paths["ico_link"], sizes=sizes)
    img.resize((512, 512), Image.LANCZOS).save(paths["png"])
    for p in paths.values():
        print("geschrieben:", os.path.relpath(p, ROOT))


if __name__ == "__main__":
    main()
