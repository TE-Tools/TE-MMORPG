"""
Zeichnet Sinnbilder für Gegenstände (Taschen, Ausrüstung, Händler) – eins je Art, nicht je Gegenstand.
Welcher Gegenstand welches Bild bekommt, entscheidet das Spiel nach Platz/Art/Name (PortalisInventory.cpp, IconOf).

Ausgabe: game/Content/Slate/Gegenstaende/<art>.png (128 × 128, transparent), Übersicht docs/bilder/gegenstand-symbole.png
Aufruf: python tools/assets/gegenstand_symbole_zeichnen.py   (Python + Pillow, nur eigene Zeichnung)
"""
import math
import os
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "game", "Content", "Slate", "Gegenstaende")
S = 512                     # Zeichengröße, verkleinert auf 128
METAL = (205, 210, 220)
METAL_D = (120, 125, 140)
GOLD = (235, 192, 105)
WOOD = (140, 92, 52)
LEATHER = (150, 100, 60)
CLOTH = (176, 150, 120)
OUT_C = (25, 18, 12)


def base():
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    bg = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    d = ImageDraw.Draw(bg)
    d.rounded_rectangle([8, 8, S - 8, S - 8], radius=60, fill=(30, 26, 22, 255))
    glow = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    ImageDraw.Draw(glow).ellipse([90, 90, S - 90, S - 90], fill=(80, 66, 48, 255))
    bg = Image.alpha_composite(bg, glow.filter(ImageFilter.GaussianBlur(70)))
    return Image.alpha_composite(img, bg)


def poly(d, pts, fill, w=14):
    d.polygon(pts, fill=fill, outline=OUT_C, width=w)


def schwert(d):
    poly(d, [(256, 60), (290, 120), (282, 330), (230, 330), (222, 120)], METAL)
    d.line([(256, 80), (256, 320)], fill=METAL_D, width=8)
    poly(d, [(160, 330), (352, 330), (352, 362), (160, 362)], GOLD)
    poly(d, [(238, 362), (274, 362), (274, 440), (238, 440)], LEATHER)
    d.ellipse([232, 430, 280, 478], fill=GOLD, outline=OUT_C, width=12)


def axt(d):
    poly(d, [(240, 90), (272, 90), (272, 460), (240, 460)], WOOD)
    poly(d, [(272, 110), (420, 70), (450, 180), (420, 290), (272, 250)], METAL)
    d.arc([380, 70, 470, 290], -80, 80, fill=(240, 245, 250), width=10)


def stab(d):
    poly(d, [(244, 140), (270, 140), (290, 470), (262, 470)], WOOD)
    d.ellipse([196, 50, 316, 170], fill=(120, 190, 255), outline=OUT_C, width=14)
    d.ellipse([226, 80, 266, 120], fill=(230, 245, 255))
    poly(d, [(220, 160), (300, 160), (290, 190), (230, 190)], GOLD)


def schild(d):
    poly(d, [(120, 90), (392, 90), (392, 250), (256, 440), (120, 250)], METAL)
    poly(d, [(170, 130), (342, 130), (342, 240), (256, 370), (170, 240)], (150, 60, 45))
    d.line([(256, 130), (256, 370)], fill=GOLD, width=18)
    d.line([(170, 200), (342, 200)], fill=GOLD, width=18)


def kopf(d):
    d.chord([120, 110, 392, 380], 180, 360, fill=METAL, outline=OUT_C, width=14)
    poly(d, [(120, 245), (392, 245), (372, 400), (300, 400), (300, 300), (212, 300), (212, 400), (140, 400)], METAL)
    poly(d, [(236, 90), (276, 90), (276, 250), (236, 250)], GOLD)


def schultern(d):
    d.pieslice([60, 150, 260, 350], 180, 360, fill=METAL, outline=OUT_C, width=14)
    d.pieslice([252, 150, 452, 350], 180, 360, fill=METAL, outline=OUT_C, width=14)
    poly(d, [(80, 250), (440, 250), (420, 300), (100, 300)], GOLD)


def brust(d):
    poly(d, [(150, 80), (210, 80), (256, 130), (302, 80), (362, 80), (430, 150), (380, 210), (372, 440), (140, 440), (132, 210), (82, 150)], METAL)
    d.line([(256, 140), (256, 430)], fill=METAL_D, width=10)
    d.line([(170, 260), (342, 260)], fill=METAL_D, width=8)


def haende(d):
    poly(d, [(170, 200), (340, 200), (350, 440), (160, 440)], LEATHER)
    for i, x in enumerate((175, 220, 265, 310)):
        poly(d, [(x, 90 + (i % 2) * 20), (x + 36, 90 + (i % 2) * 20), (x + 36, 220), (x, 220)], LEATHER, 12)
    poly(d, [(110, 260), (170, 230), (180, 330), (120, 330)], LEATHER, 12)
    poly(d, [(150, 400), (360, 400), (360, 450), (150, 450)], METAL)


def handgelenke(d):
    for y in (150, 290):
        poly(d, [(130, y), (382, y), (382, y + 90), (130, y + 90)], LEATHER)
        for x in (170, 256, 342):
            d.ellipse([x - 16, y + 29, x + 16, y + 61], fill=GOLD, outline=OUT_C, width=6)


def taille(d):
    poly(d, [(60, 210), (452, 210), (452, 300), (60, 300)], LEATHER)
    d.rounded_rectangle([200, 190, 312, 320], radius=14, fill=GOLD, outline=OUT_C, width=14)
    d.rounded_rectangle([232, 222, 280, 288], radius=8, fill=(30, 26, 22))


def beine(d):
    poly(d, [(150, 80), (362, 80), (372, 460), (276, 460), (256, 200), (236, 460), (140, 460)], CLOTH)
    poly(d, [(150, 80), (362, 80), (362, 130), (150, 130)], LEATHER)


def fuesse(d):
    poly(d, [(170, 80), (290, 80), (290, 320), (420, 360), (430, 440), (150, 440), (150, 300)], LEATHER)
    poly(d, [(150, 410), (430, 410), (430, 450), (150, 450)], (70, 50, 35))
    d.line([(170, 130), (290, 130)], fill=GOLD, width=12)


def ruecken(d):
    poly(d, [(170, 80), (342, 80), (420, 450), (256, 410), (92, 450)], (120, 40, 40))
    d.ellipse([226, 70, 286, 130], fill=GOLD, outline=OUT_C, width=12)


def hals(d):
    d.arc([130, 70, 382, 330], 20, 160, fill=GOLD, width=18)
    d.arc([130, 70, 382, 330], 20, 160, fill=OUT_C, width=4)
    poly(d, [(256, 300), (316, 370), (256, 450), (196, 370)], (90, 200, 160))


def ring(d):
    d.ellipse([136, 170, 376, 410], outline=OUT_C, width=60)
    d.ellipse([146, 180, 366, 400], outline=GOLD, width=40)
    poly(d, [(256, 90), (310, 150), (256, 210), (202, 150)], (200, 60, 90))


def nahrung(d):
    d.chord([90, 200, 422, 450], 0, 180, fill=WOOD, outline=OUT_C, width=14)
    d.ellipse([110, 170, 402, 260], fill=(190, 120, 60), outline=OUT_C, width=12)
    for x, y in ((180, 200), (250, 190), (320, 205)):
        d.ellipse([x - 26, y - 18, x + 26, y + 18], fill=(225, 170, 90))
    for x in (200, 256, 312):
        d.arc([x - 30, 70, x + 30, 160], 200, 340, fill=(220, 220, 220), width=8)


def erz(d):
    poly(d, [(110, 300), (170, 170), (290, 130), (400, 210), (420, 330), (330, 420), (170, 410)], (110, 105, 100))
    for x, y in ((210, 250), (300, 230), (260, 330), (350, 320)):
        poly(d, [(x, y - 26), (x + 22, y), (x, y + 26), (x - 22, y)], (210, 140, 80), 6)


def kraut(d):
    d.line([(256, 450), (256, 180)], fill=(70, 120, 50), width=16)
    for side in (-1, 1):
        for y in (250, 330):
            d.ellipse([256 + side * 10 - (110 if side < 0 else 0), y - 40, 256 + side * 10 + (110 if side > 0 else 0), y + 40], fill=(110, 180, 80), outline=OUT_C, width=10)
    d.ellipse([206, 90, 306, 190], fill=(230, 200, 90), outline=OUT_C, width=12)


def stoff(d):
    for i, col in enumerate(((176, 150, 120), (150, 110, 80), (200, 180, 150))):
        y = 150 + i * 90
        d.rounded_rectangle([110, y, 402, y + 100], radius=30, fill=col, outline=OUT_C, width=12)
    d.line([(150, 330), (370, 330)], fill=(120, 90, 60), width=6)


def edelstein(d):
    poly(d, [(256, 80), (390, 200), (256, 440), (122, 200)], (150, 90, 220))
    poly(d, [(256, 80), (300, 200), (256, 440), (212, 200)], (190, 140, 250), 6)
    d.line([(122, 200), (390, 200)], fill=OUT_C, width=8)


def quest(d):
    poly(d, [(140, 100), (372, 100), (372, 420), (140, 420)], (225, 205, 150))
    d.ellipse([110, 80, 170, 140], fill=(200, 175, 120), outline=OUT_C, width=10)
    d.ellipse([110, 380, 170, 440], fill=(200, 175, 120), outline=OUT_C, width=10)
    for y in (170, 220, 270, 320):
        d.line([(190, y), (330, y)], fill=(120, 90, 60), width=10)
    d.ellipse([290, 330, 360, 400], fill=(180, 40, 40), outline=OUT_C, width=8)


def sonstiges(d):
    d.chord([120, 160, 392, 450], 0, 360, fill=LEATHER, outline=OUT_C, width=14)
    poly(d, [(200, 110), (312, 110), (290, 190), (222, 190)], LEATHER)
    d.line([(200, 190), (312, 190)], fill=GOLD, width=14)


def tasche(d):
    d.rounded_rectangle([110, 160, 402, 440], radius=50, fill=CLOTH, outline=OUT_C, width=14)
    d.arc([170, 70, 342, 230], 180, 360, fill=OUT_C, width=22)
    d.rounded_rectangle([140, 230, 372, 300], radius=20, fill=LEATHER, outline=OUT_C, width=10)


ICONS = dict(schwert=schwert, axt=axt, stab=stab, schild=schild, kopf=kopf, schultern=schultern, brust=brust, haende=haende,
             handgelenke=handgelenke, taille=taille, beine=beine, fuesse=fuesse, ruecken=ruecken, hals=hals, ring=ring,
             nahrung=nahrung, erz=erz, kraut=kraut, stoff=stoff, edelstein=edelstein, quest=quest, sonstiges=sonstiges, tasche=tasche)


def main():
    os.makedirs(OUT, exist_ok=True)
    sheet = Image.new("RGBA", (len(ICONS) * 140, 170), (235, 230, 220, 255))
    sd = ImageDraw.Draw(sheet)
    for i, (name, fn) in enumerate(ICONS.items()):
        img = base()
        fn(ImageDraw.Draw(img))
        small = img.resize((128, 128), Image.LANCZOS)
        small.save(os.path.join(OUT, name + ".png"))
        sheet.paste(small, (i * 140 + 6, 6), small)
        sd.text((i * 140 + 10, 142), name, fill=(40, 30, 20))
    out = os.path.join(ROOT, "docs", "bilder", "gegenstand-symbole.png")
    sheet.convert("RGB").save(out)
    print(f"{len(ICONS)} Symbole nach {os.path.relpath(OUT, ROOT)}, Übersicht {os.path.relpath(out, ROOT)}")


if __name__ == "__main__":
    main()
