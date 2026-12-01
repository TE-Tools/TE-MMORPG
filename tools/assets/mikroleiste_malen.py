"""
Symbole der Mikroleiste (unten rechts), im Stil der Fähigkeitssymbole (Thomas, 01.12.: „Minibutton-Menü auch moderner machen“).
Nutzt die Malwerkzeuge aus faehigkeit_symbole_malen.py (Verlauf, Kontur, Glanz, Leuchten, Goldrahmen).
Ausgabe: game/Content/Slate/Mikroleiste/<charakter|taschen|questlog|fuehrer|karte|menue>.png (128 × 128)
Aufruf: python tools/assets/mikroleiste_malen.py
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from PIL import Image, ImageChops, ImageDraw  # noqa: E402
import faehigkeit_symbole_malen as F  # noqa: E402

S, C = F.S, F.C
OUT = os.path.join(F.ROOT, "game", "Content", "Slate", "Mikroleiste")
BG = {
    "charakter": ((110, 170, 240), (25, 55, 115)),
    "taschen": ((225, 170, 100), (100, 55, 25)),
    "questlog": ((255, 215, 110), (140, 85, 20)),
    "fuehrer": ((185, 125, 245), (60, 30, 115)),
    "karte": ((140, 215, 120), (35, 95, 45)),
    "menue": ((175, 195, 215), (50, 65, 90)),
}


def m_helmet():
    m, d = F.M()
    d.chord([C - 170, C - 200, C + 170, C + 140], 180, 360, fill=255)
    d.rectangle([C - 170, C - 30, C + 170, C + 120], fill=255)
    d.rectangle([C - 120, C + 10, C + 120, C + 40], fill=0)          # Sehschlitz
    d.rectangle([C - 18, C + 40, C + 18, C + 150], fill=0)            # Nasenschutz-Spalt
    d.polygon([(C - 30, C - 260), (C + 30, C - 260), (C + 12, C - 180), (C - 12, C - 180)], fill=255)   # Kamm
    return m


def m_bag():
    m, d = F.M()
    d.rounded_rectangle([C - 190, C - 90, C + 190, C + 210], radius=70, fill=255)
    d.polygon([(C - 120, C - 90), (C - 60, C - 190), (C + 60, C - 190), (C + 120, C - 90)], fill=255)
    return m


def m_bag_strap():
    m, d = F.M()
    d.rounded_rectangle([C - 200, C - 30, C + 200, C + 20], radius=20, fill=255)
    d.ellipse([C - 40, C - 40, C + 40, C + 40], fill=255)
    return m


def m_scroll():
    m, d = F.M()
    d.rounded_rectangle([C - 150, C - 170, C + 150, C + 170], radius=20, fill=255)
    d.ellipse([C - 210, C - 210, C + 210, C - 130], fill=255)
    d.ellipse([C - 210, C + 130, C + 210, C + 210], fill=255)
    return m


def m_scroll_lines():
    m, d = F.M()
    for k in range(4):
        y = C - 90 + k * 55
        d.rounded_rectangle([C - 100, y, C + (100 if k < 3 else 30), y + 18], radius=9, fill=255)
    return m


def m_book():
    m, d = F.M()
    d.polygon([(C - 220, C - 150), (C - 10, C - 120), (C - 10, C + 190), (C - 220, C + 160)], fill=255)
    d.polygon([(C + 220, C - 150), (C + 10, C - 120), (C + 10, C + 190), (C + 220, C + 160)], fill=255)
    return m


def m_compass_star():
    return F.m_star(4, 120, 34, C, C + 20, 0)


def m_map():
    m, d = F.M()
    d.polygon([(C - 220, C - 150), (C - 75, C - 190), (C + 75, C - 150), (C + 220, C - 190),
               (C + 220, C + 150), (C + 75, C + 190), (C - 75, C + 150), (C - 220, C + 190)], fill=255)
    return m


def m_map_route():
    m, d = F.M()
    pts = [(C - 150, C + 110), (C - 90, C + 40), (C - 20, C + 60), (C + 40, C - 10), (C + 90, C - 60)]
    for i in range(len(pts) - 1):
        if i % 1 == 0:
            d.line([pts[i], pts[i + 1]], fill=255, width=16)
    x, y = C + 120, C - 90
    d.line([(x - 40, y - 40), (x + 40, y + 40)], fill=255, width=26)
    d.line([(x - 40, y + 40), (x + 40, y - 40)], fill=255, width=26)
    return m


def m_gear():
    m, d = F.M()
    teeth = 8
    for i in range(teeth):
        a = math.radians(i * 360 / teeth)
        x, y = C + math.cos(a) * 185, C + math.sin(a) * 185
        tooth, td = F.M()
        td.rounded_rectangle([C - 45, C - 230, C + 45, C - 120], radius=14, fill=255)
        m = ImageChops.lighter(m, tooth.rotate(-i * 360 / teeth, resample=Image.BICUBIC, center=(C, C)))
    d = ImageDraw.Draw(m)
    d.ellipse([C - 165, C - 165, C + 165, C + 165], fill=255)
    d.ellipse([C - 70, C - 70, C + 70, C + 70], fill=0)
    return m


ICONS = {
    "charakter": [(m_helmet(), F.STEEL, (170, 210, 255))],
    "taschen": [(m_bag(), F.WOOD, (255, 210, 140)), (m_bag_strap(), F.GOLD, None)],
    "questlog": [(m_scroll(), ((255, 245, 215), (215, 185, 130)), (255, 230, 150)), (m_scroll_lines(), ((140, 100, 50), (110, 75, 35)), None)],
    "fuehrer": [(m_book(), ((240, 215, 255), (170, 120, 225)), (220, 170, 255)), (m_compass_star(), F.GOLD, None)],
    "karte": [(m_map(), ((250, 240, 205), (205, 180, 130)), (210, 255, 170)), (m_map_route(), F.RED, None)],
    "menue": [(m_gear(), F.STEEL, (200, 225, 255))],
}


def main():
    os.makedirs(OUT, exist_ok=True)
    for name, layers in ICONS.items():
        img = F.background(*BG[name])
        for mask, colors, glow in layers:
            F.paint(img, mask, colors, glow)
        F.frame(img)
        img.resize((128, 128), Image.LANCZOS).save(os.path.join(OUT, name + ".png"))
    sheet = Image.new("RGBA", (6 * 140, 150), (236, 228, 210, 255))
    for i, name in enumerate(ICONS):
        im = Image.open(os.path.join(OUT, name + ".png"))
        sheet.alpha_composite(im, (i * 140 + 6, 10))
    sheet.convert("RGB").save(os.path.join(F.ROOT, "docs", "bilder", "mikroleiste-symbole.png"))
    print("Mikroleiste: 6 Symbole in game/Content/Slate/Mikroleiste")


if __name__ == "__main__":
    main()
