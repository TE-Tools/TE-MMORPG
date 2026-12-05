"""
Gezeichnete Gebietskarten für die Taste M (Aufgabe P2-16, PC 2) – Pergament-Stil wie die Weltkarte (P2-13).

Eingaben (vorher im Editor erzeugen: tools/editor-scripts/gebietskarten_hoehen.py):
  game/Saved/Karten/<gebiet>_hoehe.bin   – echte Geländehöhen (400 × 400, float32)
  game/Saved/Karten/<gebiet>_baeume.json – Baumstandorte
Ausgaben:
  game/Content/Slate/Karte/<gebiet>.png  – 2048 × 2048, Draufsicht 2 × 2 km, Norden oben
  game/Content/Slate/Karte/<gebiet>.json – Orte in Bauplan-Metern + Bildpunkten, Umrechnung
  docs/bilder/p2-16-<gebiet>.jpg         – Vorschau

WICHTIG – Spiegelung: Unreal ist linkshändig. Mit x = Unreal-X („Osten“ im Bauplan) und y = Unreal-Y (Norden)
liegt +x im Spiel LINKS, wenn Norden oben ist. Die Karte zeigt das Gebiet so, wie man es im Spiel sieht:
  u = 1024 − x · K,  v = 1024 − y · K   (K = 2048 / 2030 Bildpunkte je Meter)
Aufruf: python tools/assets/gebietskarten_zeichnen.py [gebiet …]
"""
import json
import math
import os
import random
import struct
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
FONT = os.path.join(os.path.dirname(__file__), "schriften", "cinzel", "Cinzel-Variable.ttf")
SRC = os.path.join(ROOT, "game", "Saved", "Karten")
OUT = os.path.join(ROOT, "game", "Content", "Slate", "Karte")
PREVIEW = os.path.join(ROOT, "docs", "bilder")

N = 400
R = 1015.0
SIZE = 2048
K = SIZE / (2 * R)
TINTE = (58, 38, 22)
GOLD = (196, 150, 70)
PERGAMENT = np.array([234, 216, 172], float)


def uv(x, y):
    """Bauplan-Meter → Bildpunkt (gespiegelt wie im Spiel, Norden oben)."""
    return SIZE / 2 - x * K, SIZE / 2 - y * K


def font(size, weight=600):
    f = ImageFont.truetype(FONT, int(size))
    try:
        f.set_variation_by_axes([weight])
    except (OSError, AttributeError):
        pass
    return f


def dist_to_line(px, py, pts):
    best = 1e9
    for (ax, ay), (bx, by) in zip(pts, pts[1:]):
        dx, dy = bx - ax, by - ay
        t = max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / (dx * dx + dy * dy)))
        best = min(best, math.hypot(px - (ax + dx * t), py - (ay + dy * t)))
    return best


# --- Gebiete ------------------------------------------------------------------------------
# Orte: (Name, x, y, Art, Zusatz) – Art: stadt | ort | gegner | dungeon | pass | haendler
GEBIETE = {
    "falkenrast": {
        "titel": "FALKENRAST", "unter": "Aldren · Stufe 1–10",
        "farben": ((206, 196, 146), (176, 164, 112), (150, 134, 104), (226, 222, 214)),
        "orte": [
            ("Falkenrast", 0, 0, "stadt", ""),
            ("Strauchdiebe", -43, 246, "gegner", "St. 1"),
            ("Wildererinnen", -235, 86, "gegner", "St. 2"),
            ("Felslinge", -191, -161, "gegner", "St. 2"),
            ("Wolfsrudel", 43, -246, "gegner", "St. 3"),
            ("See", -380, -330, "ort", ""),
            ("Fluss", 300, 380, "ort", ""),
        ],
        "wege": [],
    },
    "glutkessel": {
        "titel": "DER GLUTKESSEL", "unter": "Ezhari · Stufe 1–10",
        "farben": ((128, 104, 86), (104, 84, 72), (84, 70, 64), (150, 140, 132)),
        "orte": [
            ("Asharra", 0, 0, "stadt", "Herdstein"),
            ("Schlackenfelder", 600, -100, "gegner", "Junge Glutlinge St. 3"),
            ("Ascheebene", 250, 200, "gegner", "Junge Glutlinge St. 3"),
            ("Obsidianbruch", 450, -500, "gegner", "Schlackenkriecher St. 5"),
            ("Obsidianhain", -550, 200, "ort", "Bergbau"),
            ("Ufer der Ahnen", 500, 450, "ort", "Lavasee"),
            ("Dampfquellen", -200, -550, "haendler", "Lager der Fremden"),
            ("Die Erloschene Pforte", -500, 650, "dungeon", "Das Aschenherz"),
            ("Pass", 0, -950, "pass", "zur Hohen Mark"),
        ],
        "wege": [
            [(0, -165), (0, -300), (-120, -430), (-200, -550)],
            [(0, -300), (180, -380), (330, -420), (450, -500)],
            [(165, 0), (300, -30), (440, -60), (600, -100)],
            [(-60, -300), (-300, -120), (-450, 60), (-550, 200)],
            [(-550, 200), (-420, 330), (-250, 430), (-330, 540), (-450, 600)],
            [(0, -300), (10, -560), (-10, -760), (0, -950)],
        ],
    },
    "frostkamm": {
        "titel": "DER FROSTKAMM", "unter": "Rhimen · Stufe 1–10",
        "farben": ((232, 234, 232), (210, 216, 220), (184, 190, 200), (248, 250, 252)),
        "orte": [
            ("Velmhir", -150, 0, "stadt", "Halle des Stillen Frosts"),
            ("Moränen", 60, -440, "gegner", "Schneehühner St. 1"),
            ("Frostwald", -450, -450, "gegner", "Schneewölfe St. 3"),
            ("Eisfall", -600, 300, "gegner", "Erschrockene Reiflinge St. 4"),
            ("Gefrorener See", 450, 50, "gegner", "Seeschatten St. 6"),
            ("Spaltenfeld", 0, 600, "gegner", "Spaltenwürmer St. 7"),
            ("Die Eingeschlossene Pforte", 250, 800, "dungeon", "Die Kalte Kammer · Raureifwächter St. 9"),
            ("Heiße Quellen", 450, -470, "haendler", "Lager der Fremden"),
            ("Pass", 0, -950, "pass", "zur Hohen Mark"),
        ],
        "wege": [
            [(-60, 0), (100, 18), (250, 38), (318, 48)],
            [(-60, -30), (-40, -200), (-10, -380), (0, -600), (0, -800), (0, -950)],
            [(-40, -200), (-250, -330), (-450, -450)],
            [(-10, -380), (250, -420), (415, -440)],
            [(-80, 120), (-300, 215), (-545, 292)],
            [(-40, 60), (-10, 200), (0, 350), (10, 600)],
        ],
    },
    "gruenschleier": {
        "titel": "DER GRÜNSCHLEIER", "unter": "Velthari · Stufe 1–10",
        "farben": ((190, 196, 140), (164, 172, 112), (140, 136, 100), (176, 168, 140)),
        "orte": [
            ("Lethwyn", 0, 0, "stadt", "Sieben Kronenbäume"),
            ("Kronenwald", 150, -200, "gegner", "Rindenkäfer St. 1"),
            ("Lichtung der Blüten", -500, 0, "gegner", "Dornfüchse St. 3 · Welklinge St. 4"),
            ("Pilzhain", -400, -600, "gegner", "Leuchtschnecken St. 5"),
            ("Moor", 550, -500, "gegner", "Moorgeister St. 6"),
            ("Wasserfall", 300, 400, "gegner", "Steinwurzeln St. 8"),
            ("Die Verwurzelte Pforte", -600, 600, "dungeon", "Der Dornenhort · Steinwurzeln St. 8"),
            ("Händlerlichtung", 800, 100, "haendler", "Bund der Brücke"),
            ("Pass", 950, 100, "pass", "zur Hohen Mark"),
        ],
        "wege": [
            [(-135, 0), (-300, 12), (-440, 0)],
            [(90, 95), (200, 250), (262, 372)],
            [(90, -95), (300, -300), (490, -455)],
            [(-95, -95), (-250, -350), (-375, -555)],
            [(135, 10), (400, 55), (560, 75), (700, 95), (800, 100), (1010, 100)],
            [(-95, 95), (-300, 300), (-545, 548)],
            [(262, 372), (370, 300), (440, 250)],
        ],
    },
    "gezeitenbucht": {
        "titel": "DIE GEZEITENBUCHT", "unter": "Nerai · Stufe 1–8",
        "farben": ((200, 196, 150), (170, 184, 120), (150, 140, 110), (226, 214, 172)),
        "orte": [
            ("Maelis", 0, 0, "stadt", "Pfahlstadt der Nerai auf dem Riff"),
            ("Hafen", 64, -89, "ort", "Steg, Boote und Portal"),
            ("Leuchtturmfelsen", -150, -140, "ort", "Leuchtturm der Bucht"),
            ("Oststrand", 170, 110, "gegner", "Strandkrabben St. 1–2"),
            ("Weststrand", -95, 140, "gegner", "Strandkrabben St. 1–2"),
            ("Lagune", 150, -200, "gegner", "Riffhaie St. 3–4"),
            ("Felsinseln", -280, -250, "gegner", "Gischtgeister St. 4–5"),
            ("Gezeitentümpel", -215, 75, "gegner", "Gischtgeister St. 4–5"),
            ("Flussdelta", 300, 190, "gegner", "Schlickkriecher St. 5–6"),
            ("Grotte der Gezeiten", -380, 155, "gegner", "Tiefenrufer St. 6–7 · Questort"),
            ("Äußeres Riff", 40, -375, "gegner", "Tiefenrufer St. 6–7"),
            ("Steinkreis der Gezeiten", -200, 330, "gegner", "Gezeitenwächter St. 8"),
        ],
        "wege": [
            [(0, 62), (10, 200), (0, 350)],
            [(-30, 66), (-130, 78), (-200, 80)],
            [(40, 70), (180, 110), (300, 170), (340, 260)],
            [(-20, 80), (-120, 200), (-200, 330)],
        ],
    },
}


def water_masks(gid, xs, ys, h):
    """Wasser-, Eis- und Lava-Masken je Gebiet (gleiche Regeln wie beim Bau)."""
    water = np.zeros_like(h, bool)
    ice = np.zeros_like(h, bool)
    lava = np.zeros_like(h, bool)
    if gid == "falkenrast":
        rc = 260 + 55 * np.sin(ys / 170) + 22 * np.sin(ys / 61 + 1.3)
        water = (np.abs(xs - rc) < 13) | (np.hypot(xs + 380, ys + 330) < 130)
    elif gid == "glutkessel":
        lava = h < 0.3
    elif gid == "frostkamm":
        lake = ((xs - 450) / 125) ** 2 + ((ys - 50) / 90) ** 2 < 1
        ice = lake
        water = (h < 2.05) & ~lake & (ys > 30)
        for sx, sy, sr in ((440, -430, 15), (484, -462, 11), (450, -500, 9)):
            water |= np.hypot(xs - sx, ys - sy) < sr
        # Gletscherzunge
        cx = 40 * np.sin(ys / 380)
        hw = 125 + 45 * np.clip((ys - 350) / 450, 0, 1)
        ice |= (ys > 345) & (np.abs(xs - cx) < hw * 0.92) & (ys < 900)
    elif gid == "gruenschleier":
        ax, ay, bx, by = 100, 450, 500, 350
        nx, ny = -(by - ay), bx - ax
        side = ((xs - ax) * nx + (ys - ay) * ny) / math.hypot(nx, ny)
        water = (h < 4.05) | ((side > 0) & (h < 20.05) & (np.abs(xs - 300) < 60) & (ys > 400))
    elif gid == "gezeitenbucht":
        # Meer auf Höhe 0 m (Lagune, Riff, offene See) plus Fluss nördlich der Küste
        coast = 55 + 0.0006 * xs ** 2 + 10 * np.sin(xs / 57)
        river = 340 + 35 * np.sin(ys / 150)
        water = (h < 0.05) | ((np.abs(xs - river) < 9) & (ys > coast) & (ys < 620))
    return water, ice, lava


def draw(gid):
    cfg = GEBIETE[gid]
    raw = open(os.path.join(SRC, f"{gid}_hoehe.bin"), "rb").read()
    h = np.array(struct.unpack(f"<{N * N}f", raw), float).reshape(N, N)   # [j = y, i = x]
    if gid == "gezeitenbucht":
        h = np.maximum(h, 0.0)   # Meeresgrund flach zeichnen – sonst Höhenlinien als Kasten am Geländerand
    g = np.linspace(-R, R, N)
    xs, ys = np.meshgrid(g, g)
    water, ice, lava = water_masks(gid, xs, ys, h)

    # Bildausrichtung: Zeile = −y (Norden oben), Spalte = −x (wie im Spiel)
    flip = lambda a: a[::-1, ::-1]
    hf, wf, icf, lf = flip(h), flip(water), flip(ice), flip(lava)

    # Schummerung (Licht von oben links)
    gy, gx = np.gradient(hf, 2 * R / N)
    slope = np.arctan(np.hypot(gx, gy))
    aspect = np.arctan2(-gy, gx)
    az, alt = math.radians(315), math.radians(45)
    shade = np.sin(alt) * np.cos(slope) + np.cos(alt) * np.sin(slope) * np.cos(az - aspect)
    shade = np.clip(0.55 + 0.6 * (shade - 0.5), 0.45, 1.15)

    lo, hi = np.percentile(hf, 2), np.percentile(hf, 99.5)
    t = np.clip((hf - lo) / max(1.0, hi - lo), 0, 1)
    c0, c1, c2, c3 = (np.array(c, float) for c in cfg["farben"])
    col = np.where(t[..., None] < 0.4, c0 + (c1 - c0) * (t[..., None] / 0.4),
                   np.where(t[..., None] < 0.8, c1 + (c2 - c1) * ((t[..., None] - 0.4) / 0.4), c2 + (c3 - c2) * ((t[..., None] - 0.8) / 0.2)))
    col = col * shade[..., None]
    col = col * 0.82 + PERGAMENT * 0.18
    col[wf] = np.array([150, 176, 178])
    col[icf] = np.array([206, 224, 236]) * np.clip(shade[icf][:, None] * 0.25 + 0.8, 0.8, 1.05)
    col[lf] = np.array([214, 96, 34])
    base = Image.fromarray(np.clip(col, 0, 255).astype(np.uint8)).resize((SIZE, SIZE), Image.BICUBIC)

    # Pergament-Körnung
    rng = np.random.default_rng(len(gid) * 97)
    grain = Image.fromarray((rng.random((256, 256)) * 255).astype(np.uint8)).resize((SIZE, SIZE), Image.BICUBIC).filter(ImageFilter.GaussianBlur(2))
    base = Image.blend(base, Image.merge("RGB", (grain, grain, grain)), 0.06)
    pic = base.convert("RGBA")
    layer = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)

    # Höhenlinien alle 20 m (alle 100 m kräftiger)
    big = np.array(Image.fromarray(hf.astype(np.float32), mode="F").resize((SIZE // 2, SIZE // 2), Image.BILINEAR))
    for step, alpha, width in ((20, 34, 1), (100, 70, 2)):
        q = np.floor(big / step)
        edge = (q[1:, :-1] != q[:-1, :-1]) | (q[:-1, 1:] != q[:-1, :-1])
        yy, xx = np.nonzero(edge)
        for y0, x0 in zip(yy[::1], xx[::1]):
            d.rectangle([x0 * 2, y0 * 2, x0 * 2 + width, y0 * 2 + width], fill=(*TINTE, alpha))

    # Ufer- und Lavalinien
    for m, c in ((wf, (70, 96, 104, 200)), (icf, (90, 120, 150, 160)), (lf, (120, 40, 10, 220))):
        mm = np.array(Image.fromarray(m.astype(np.uint8) * 255).resize((SIZE, SIZE), Image.BILINEAR)) > 127
        e = mm ^ np.array(Image.fromarray(mm.astype(np.uint8) * 255).filter(ImageFilter.MinFilter(5))).astype(bool)
        yy, xx = np.nonzero(e)
        for y0, x0 in zip(yy[::2], xx[::2]):
            d.point((x0, y0), fill=c)

    # Bäume
    trees = json.load(open(os.path.join(SRC, f"{gid}_baeume.json"), encoding="utf-8"))
    rnd = random.Random(7)
    pine = gid == "frostkamm"
    step = max(1, len(trees) // 6000)
    for x, y in trees[::step]:
        u, v = uv(x, y)
        s = rnd.uniform(5, 8) if not pine else rnd.uniform(4, 6)
        if pine:
            d.polygon([(u, v - s * 1.6), (u - s, v + s * 0.6), (u + s, v + s * 0.6)], fill=(84, 104, 88, 235), outline=(*TINTE, 200))
            d.line([(u - s * 0.6, v - s * 0.4), (u + s * 0.6, v - s * 0.4)], fill=(236, 240, 242, 220), width=1)
        else:
            d.line([(u, v), (u, v + s * 0.9)], fill=(*TINTE, 200), width=2)
            d.ellipse([u - s, v - s * 1.5, u + s, v + s * 0.3], fill=(98, 122, 70, 230), outline=(*TINTE, 210))

    # Wege
    for pts in cfg["wege"]:
        pp = [uv(x, y) for x, y in pts]
        seg = []
        for (ax, ay), (bx, by) in zip(pp, pp[1:]):
            L = math.hypot(bx - ax, by - ay)
            n = max(1, int(L / 14))
            for k in range(n):
                if k % 2 == 0:
                    t0, t1 = k / n, min(1, (k + 1) / n)
                    seg.append(((ax + (bx - ax) * t0, ay + (by - ay) * t0), (ax + (bx - ax) * t1, ay + (by - ay) * t1)))
        for a, b in seg:
            d.line([a, b], fill=(120, 76, 40, 235), width=5)

    pic = Image.alpha_composite(pic, layer)
    d = ImageDraw.Draw(pic)

    # Orte: Zeichen + Name + Zusatz
    places = []
    for name, x, y, art, extra in cfg["orte"]:
        u, v = uv(x, y)
        u = max(120, min(SIZE - 120, u))
        v = max(150, min(SIZE - 110, v))
        if art == "stadt":
            r = 22
            d.ellipse([u - r, v - r, u + r, v + r], fill=GOLD, outline=TINTE, width=4)
            for k in range(4):
                a = math.radians(45 + k * 90)
                d.line([(u, v), (u + math.cos(a) * r * 0.7, v + math.sin(a) * r * 0.7)], fill=TINTE, width=3)
            size = 54
        elif art == "dungeon":
            r = 20
            d.ellipse([u - r, v - r, u + r, v + r], outline=(120, 60, 150), width=6)
            d.ellipse([u - r * 0.55, v - r * 0.55, u + r * 0.55, v + r * 0.55], fill=(170, 120, 220))
            size = 34
        elif art == "gegner":
            r = 14
            d.polygon([(u, v - r), (u + r, v), (u, v + r), (u - r, v)], fill=(170, 52, 36), outline=TINTE, width=3)
            d.line([(u - r * 0.5, v - r * 0.5), (u + r * 0.5, v + r * 0.5)], fill=(240, 226, 190), width=3)
            d.line([(u + r * 0.5, v - r * 0.5), (u - r * 0.5, v + r * 0.5)], fill=(240, 226, 190), width=3)
            size = 32
        elif art == "haendler":
            r = 14
            d.rectangle([u - r, v - r, u + r, v + r], fill=(220, 190, 110), outline=TINTE, width=3)
            size = 32
        elif art == "pass":
            d.polygon([(u, v - 18), (u + 16, v + 12), (u - 16, v + 12)], fill=(150, 130, 100), outline=TINTE, width=3)
            size = 32
        else:
            d.ellipse([u - 8, v - 8, u + 8, v + 8], fill=TINTE)
            size = 32
        f = font(size, 700 if art == "stadt" else 600)
        ty = v - 34 - size * 0.4 if v > 260 and art != "pass" else v + 44   # Pass: Name unter dem Zeichen (liegt oft neben einem anderen Ort)
        d.text((u, ty), name, font=f, fill=TINTE, anchor="mm", stroke_width=6, stroke_fill=(240, 226, 190, 230))
        if extra:
            d.text((u, ty + size * 0.85), extra, font=font(22, 600), fill=(90, 60, 36), anchor="mm", stroke_width=4, stroke_fill=(240, 226, 190, 220))
        places.append({"name": name, "x": x, "y": y, "u": round(u), "v": round(v), "art": art, "info": extra})

    # Kartusche mit Titel
    f = font(74, 800)
    tw = d.textlength(cfg["titel"], font=f)
    cx, cy = SIZE / 2, 86
    d.rounded_rectangle([cx - tw / 2 - 60, cy - 58, cx + tw / 2 + 60, cy + 66], radius=26, fill=(238, 222, 184, 236), outline=TINTE, width=4)
    d.rounded_rectangle([cx - tw / 2 - 48, cy - 46, cx + tw / 2 + 48, cy + 54], radius=20, outline=GOLD, width=3)
    d.text((cx, cy - 8), cfg["titel"], font=f, fill=TINTE, anchor="mm")
    d.text((cx, cy + 40), cfg["unter"], font=font(28, 600), fill=(96, 66, 40), anchor="mm")

    # Nordpfeil und Maßstab
    nx, ny = SIZE - 150, SIZE - 210
    d.polygon([(nx, ny - 70), (nx + 26, ny + 20), (nx, ny), (nx - 26, ny + 20)], fill=GOLD, outline=TINTE, width=3)
    d.polygon([(nx, ny - 70), (nx, ny), (nx - 26, ny + 20)], fill=TINTE)
    d.text((nx, ny - 100), "N", font=font(46, 800), fill=TINTE, anchor="mm", stroke_width=5, stroke_fill=(240, 226, 190, 220))
    sx, sy = 110, SIZE - 120
    L = 200 * K
    for k in range(4):
        d.rectangle([sx + k * L / 4, sy, sx + (k + 1) * L / 4, sy + 14], fill=TINTE if k % 2 == 0 else (240, 226, 190), outline=TINTE, width=2)
    d.text((sx, sy - 22), "0", font=font(24, 600), fill=TINTE, anchor="mm")
    d.text((sx + L, sy - 22), "200 m", font=font(24, 600), fill=TINTE, anchor="mm")

    # Rahmen
    m = 14
    d.rectangle([0, 0, SIZE - 1, SIZE - 1], outline=TINTE, width=m)
    d.rectangle([m + 5, m + 5, SIZE - m - 6, SIZE - m - 6], outline=GOLD, width=4)
    d.rectangle([m + 14, m + 14, SIZE - m - 15, SIZE - m - 15], outline=TINTE, width=2)
    vig = Image.new("L", (SIZE, SIZE), 0)
    vd = ImageDraw.Draw(vig)
    for i in range(30):
        vd.rectangle([i * 6, i * 6, SIZE - i * 6, SIZE - i * 6], outline=int(90 * (1 - i / 30)), width=6)
    pic.paste((60, 38, 20, 255), (0, 0), vig.filter(ImageFilter.GaussianBlur(24)).point(lambda v: v // 2))

    os.makedirs(OUT, exist_ok=True)
    out_png = os.path.join(OUT, f"{gid}.png")
    pic.convert("RGB").save(out_png, optimize=True)
    info = {
        "gebiet": gid, "titel": cfg["titel"], "groesseBild": SIZE, "kantenlaengeMeter": 2 * R,
        "bildpunkteJeMeter": round(K, 5),
        "umrechnung": "u = 1024 - x * bildpunkteJeMeter, v = 1024 - y * bildpunkteJeMeter (x, y in Bauplan-Metern, gespiegelt wie im Spiel, Norden oben)",
        "mitteWeltCm": [2330, 2830] if gid == "falkenrast" else [0, 0],
        "orte": places,
    }
    with open(os.path.join(OUT, f"{gid}.json"), "w", encoding="utf-8") as fjs:
        json.dump(info, fjs, ensure_ascii=False, indent=2)
    pic.convert("RGB").resize((1024, 1024), Image.LANCZOS).save(os.path.join(PREVIEW, f"p2-16-{gid}.jpg"), quality=88)
    print(f"{gid}: {out_png} ({len(places)} Orte, {len(trees)} Bäume)")


if __name__ == "__main__":
    for gid in (sys.argv[1:] or list(GEBIETE)):
        if os.path.exists(os.path.join(SRC, f"{gid}_hoehe.bin")):
            draw(gid)
        else:
            print(f"{gid}: keine Höhen – erst gebietskarten_hoehen.py im Editor laufen lassen")
