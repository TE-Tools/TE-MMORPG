"""
Portal-Rahmen für die Oberfläche (Thomas, 01.12.: „Es geht um Portalis: bunte Farben, Portale bitte mit ins UI nehmen“):
goldener Ring mit den fünf Element-Farben wie das Programm-Symbol (tools/assets/icon_zeichnen.py), innen durchsichtig.

Ausgaben (game/Content/Slate/Rahmen/):
  portalring_minikarte.png (512) – Ring auf einer bronzenen Platte; innen durchsichtig (dort liegt die Karte), Ecken der Platte verdecken die Kartenecken
  portalring_portraet.png  (256) – nur der Ring, innen und außen durchsichtig (um das runde Porträt)
Aufruf: python tools/assets/portal_rahmen_zeichnen.py
"""
import math
import os
from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "game", "Content", "Slate", "Rahmen")
S = 1024
C = S / 2
GOLD = (240, 196, 100, 255)
GOLD_LIGHT = (255, 232, 160, 255)
OUTLINE = (40, 26, 14, 255)
PLATE = (150, 112, 66, 235)
ELEMENTS = [(255, 120, 40), (60, 140, 235), (110, 190, 80), (196, 150, 80), (170, 225, 235)]  # Feuer, Wasser, Natur, Erde, Luft


def ring(img, r_out, r_in, glow=True):
    d = ImageDraw.Draw(img)
    # Element-Segmente mit goldenen Fugen
    seg = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    sd = ImageDraw.Draw(seg)
    n = len(ELEMENTS)
    for i, col in enumerate(ELEMENTS):
        start = -90 + i * 360 / n + 2.0
        end = -90 + (i + 1) * 360 / n - 2.0
        sd.pieslice([C - r_out, C - r_out, C + r_out, C + r_out], start, end, fill=col + (255,))
    sd.ellipse([C - r_in, C - r_in, C + r_in, C + r_in], fill=(0, 0, 0, 0))
    if glow:
        halo = seg.filter(ImageFilter.GaussianBlur(14))
        img.alpha_composite(halo)
    img.alpha_composite(seg)
    d = ImageDraw.Draw(img)
    for r, w in ((r_out, 10), (r_in, 10)):
        d.ellipse([C - r - 6, C - r - 6, C + r + 6, C + r + 6], outline=OUTLINE, width=w + 6)
        d.ellipse([C - r - 3, C - r - 3, C + r + 3, C + r + 3], outline=GOLD, width=w)
    # Schlussstein oben und kleine Edelsteine an den Fugen
    d.polygon([(C - 34, C - r_out - 20), (C + 34, C - r_out - 20), (C + 22, C - r_out + 50), (C - 22, C - r_out + 50)], fill=OUTLINE)
    d.polygon([(C - 26, C - r_out - 12), (C + 26, C - r_out - 12), (C + 16, C - r_out + 42), (C - 16, C - r_out + 42)], fill=GOLD_LIGHT)
    for i in range(len(ELEMENTS)):
        a = math.radians(-90 + i * 72)
        x, y = C + math.cos(a) * (r_out + r_in) / 2, C + math.sin(a) * (r_out + r_in) / 2
        d.ellipse([x - 14, y - 14, x + 14, y + 14], fill=GOLD_LIGHT, outline=OUTLINE, width=5)


def main():
    os.makedirs(OUT, exist_ok=True)

    # Minikarte: Platte mit runden Ecken, Ring, innen frei
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([10, 10, S - 10, S - 10], radius=180, fill=PLATE, outline=GOLD, width=10)
    r_out, r_in = 470, 405
    ring(img, r_out, r_in)
    hole = Image.new("L", (S, S), 255)
    ImageDraw.Draw(hole).ellipse([C - r_in + 4, C - r_in + 4, C + r_in - 4, C + r_in - 4], fill=0)
    alpha = Image.composite(img.getchannel("A"), Image.new("L", (S, S), 0), hole)
    img.putalpha(alpha)
    img.resize((512, 512), Image.LANCZOS).save(os.path.join(OUT, "portalring_minikarte.png"))

    # Porträt: nur der Ring
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    ring(img, 470, 380)
    img.resize((256, 256), Image.LANCZOS).save(os.path.join(OUT, "portalring_portraet.png"))
    print("geschrieben:", os.path.relpath(OUT, ROOT))


if __name__ == "__main__":
    main()
