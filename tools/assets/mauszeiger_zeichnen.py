"""
Zeichnet die Mauszeiger des Spiels (32 × 32 Pixel, PNG mit Transparenz):
  Zeiger.png   – goldener Pfeil (normal)
  Schwert.png  – Schwert, über Gegnern
  Sprechen.png – Sprechblase, über ansprechbaren Figuren
Gezeichnet wird 8-fach vergrößert und dann geglättet verkleinert. Spitze/Hotspot jeweils oben links.
Aufruf: python tools/assets/mauszeiger_zeichnen.py
Ziel: game/Content/Slate/Cursors/
"""
import os
from PIL import Image, ImageDraw

S = 8            # Vergrößerung beim Zeichnen
N = 32           # Endgröße
OUT = os.path.join(os.path.dirname(__file__), "..", "..", "game", "Content", "Slate", "Cursors")

GOLD = (236, 192, 98, 255)
GOLD_DARK = (150, 104, 38, 255)
OUTLINE = (24, 16, 8, 255)
SILVER = (214, 222, 230, 255)
SILVER_DARK = (120, 130, 142, 255)
LEATHER = (96, 56, 28, 255)
PAPER = (246, 238, 214, 255)


def canvas():
    img = Image.new("RGBA", (N * S, N * S), (0, 0, 0, 0))
    return img, ImageDraw.Draw(img)


def p(points):
    return [(x * S, y * S) for x, y in points]


def save(img, name):
    os.makedirs(OUT, exist_ok=True)
    img.resize((N, N), Image.LANCZOS).save(os.path.join(OUT, name))


def pointer():
    img, d = canvas()
    arrow = [(1, 1), (1, 23), (7, 18), (11, 27), (15, 25), (11, 16.5), (19, 16.5)]
    d.polygon(p(arrow), fill=OUTLINE)
    inner = [(2.6, 4.2), (2.6, 19.6), (7.4, 15.6), (11.6, 24.6), (13, 24), (8.8, 15), (15.4, 15)]
    d.polygon(p(inner), fill=GOLD)
    d.polygon(p([(2.6, 4.2), (2.6, 19.6), (6, 16.8)]), fill=(255, 226, 150, 255))   # Glanzkante
    save(img, "Zeiger.png")


def sword():
    img, d = canvas()
    # Klinge von oben links (Spitze) nach unten rechts
    blade_outline = [(1, 1), (5, 2), (21, 18), (18, 21), (2, 5)]
    d.polygon(p(blade_outline), fill=OUTLINE)
    d.polygon(p([(2.2, 2.2), (5, 3.2), (19.8, 18), (18, 19.8), (3.2, 5)]), fill=SILVER)
    d.polygon(p([(2.2, 2.2), (5, 3.2), (19.8, 18), (19, 18.8)]), fill=(250, 252, 255, 255))
    d.line(p([(3.5, 3.5), (18.6, 18.6)]), fill=SILVER_DARK, width=S)
    # Parierstange
    guard = [(14, 24), (24, 14), (26.5, 16.5), (16.5, 26.5)]
    d.polygon(p(guard), fill=OUTLINE)
    d.polygon(p([(15.5, 24), (24, 15.5), (25, 16.5), (16.5, 25)]), fill=GOLD)
    # Griff und Knauf
    d.line(p([(21, 21), (27, 27)]), fill=OUTLINE, width=int(4.2 * S))
    d.line(p([(21, 21), (27, 27)]), fill=LEATHER, width=int(2.4 * S))
    d.ellipse(p([(26, 26), (31, 31)]), fill=OUTLINE)
    d.ellipse(p([(26.9, 26.9), (30.1, 30.1)]), fill=GOLD)
    save(img, "Schwert.png")


def talk():
    img, d = canvas()
    # kleiner Pfeil oben links als Spitze
    d.polygon(p([(1, 1), (1, 11), (4, 8), (9, 6)]), fill=OUTLINE)
    d.polygon(p([(2.3, 3.4), (2.3, 8.6), (4.2, 6.8), (6.6, 5.9)]), fill=GOLD)
    # Sprechblase
    d.rounded_rectangle(p([(6, 8), (31, 25)]), radius=6 * S, fill=OUTLINE)
    d.polygon(p([(11, 24), (10, 31), (18, 24)]), fill=OUTLINE)
    d.rounded_rectangle(p([(7.4, 9.4), (29.6, 23.6)]), radius=5 * S, fill=PAPER)
    d.polygon(p([(12.3, 23), (11.8, 28.4), (16.4, 23)]), fill=PAPER)
    for x in (12.5, 18.5, 24.5):   # drei Punkte
        d.ellipse(p([(x - 1.6, 14.9), (x + 1.6, 18.1)]), fill=GOLD_DARK)
    save(img, "Sprechen.png")


pointer()
sword()
talk()
print("Mauszeiger gespeichert in", os.path.abspath(OUT))
