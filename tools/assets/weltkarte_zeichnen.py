"""
Zeichnet die Weltkarte von Vaelmar mit den vier Elementebenen (Aufgabe P2-13) – Pergament-Stil.
Lage der Länder (Entwurf, abgeleitet aus STORY.md / STARTGEBIETE.md / zones):
  Mitte  – Hohe Mark mit dem Brückenmarkt am Fluss Varn (gemeinsames Gebiet, Bund der Brücke)
  Westen – Erde:  Aldren (Falkenrast, Graufichtenwald, Silbermark)
  Norden – Natur: Velthari (Grünschleier/Lethwyn, Tiefwald), Grenzland Nebelhain
  Osten  – Frost: Rhimen (Frostkamm/Velmhir, Graue Tiefen), Grenzland Eisenzinnen
  Süden  – Feuer: Ezhari (Glutkessel/Asharra, Tal der tausend Feuer), Grenzland Glutsteppe
  Rand rechts oben – Jenseits der Pforten / die Andere Seite (Inseln im Nebel)
Ausgaben (docs/bilder/):
  weltkarte.png (3840 × 2160), weltkarte_ohne_text.png, weltkarte_klein.jpg (1920 × 1080),
  weltkarte_orte.json (Orte mit Bildkoordinaten für eine klickbare Karte)
Alles selbst gezeichnet (Zufallsrauschen, Formen), Schrift Cinzel (SIL OFL 1.1). Fester Zufallswert →
jeder Lauf ergibt dieselbe Karte.
Aufruf: python tools/assets/weltkarte_zeichnen.py
"""
import json
import math
import os

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
FONT = os.path.join(os.path.dirname(__file__), "schriften", "cinzel", "Cinzel-Variable.ttf")
ZONES = os.path.join(ROOT, "content-data", "zones")
OUT = os.path.join(ROOT, "docs", "bilder")

W, H = 3840, 2160      # Endgröße
S = 2                  # Zeichnen in doppelter Größe
WW, HH = W * S, H * S
SEED = 1130

# --- Farben ----------------------------------------------------------------------
PERGAMENT = np.array([234, 216, 172], float)
TINTE = (58, 38, 22)
TINTE_HELL = (98, 70, 44)
MEER = np.array([170, 182, 168], float)

REICHE = {   # Mittelpunkt (0..1), Ausdehnung, Farbe
    "mitte": ((0.43, 0.50), 0.13, (214, 196, 146)),
    "erde": ((0.19, 0.52), 0.17, (198, 176, 116)),
    "natur": ((0.40, 0.16), 0.17, (150, 172, 104)),
    "frost": ((0.68, 0.40), 0.15, (206, 216, 220)),
    "feuer": ((0.43, 0.84), 0.16, (204, 128, 86)),
}

# --- Orte ----------------------------------------------------------------------------
# (id, Name, x, y, Art, Element) – Art: stadt | gebiet | dungeon | raid | ort
ORTE = [
    ("falkenrast", "Falkenrast", 0.225, 0.585, "stadt", "erde"),
    ("graufichtenwald", "Graufichtenwald", 0.175, 0.655, "gebiet", "erde"),
    ("versunkene-pforte", "Die Versunkene Pforte", 0.135, 0.715, "dungeon", "erde"),
    ("silbermark", "Die Silbermark", 0.125, 0.43, "gebiet", "erde"),
    ("hohenkron", "Hohenkron", 0.165, 0.38, "stadt", "erde"),
    ("sternkammer", "Die Sternkammer", 0.095, 0.345, "dungeon", "erde"),
    ("hohe-mark", "Die Hohe Mark", 0.355, 0.455, "gebiet", "mitte"),
    ("brueckenmarkt", "Brückenmarkt", 0.418, 0.515, "stadt", "mitte"),
    ("zollfeste", "Die Zollfeste", 0.452, 0.585, "dungeon", "mitte"),
    ("nebelhain", "Der Nebelhain", 0.335, 0.29, "gebiet", "natur"),
    ("wurzelgrab", "Das Wurzelgrab", 0.295, 0.245, "dungeon", "natur"),
    ("tiefwald", "Der Tiefwald", 0.275, 0.165, "gebiet", "natur"),
    ("wurzelkrone", "Die Wurzelkrone", 0.265, 0.095, "dungeon", "natur"),
    ("gruenschleier", "Der Grünschleier", 0.495, 0.12, "gebiet", "natur"),
    ("lethwyn", "Lethwyn", 0.515, 0.175, "stadt", "natur"),
    ("dornenhort", "Der Dornenhort", 0.395, 0.08, "dungeon", "natur"),
    ("eisenzinnen", "Die Eisenzinnen", 0.565, 0.355, "gebiet", "frost"),
    ("tiefe-esse", "Die Tiefe Esse", 0.605, 0.29, "dungeon", "frost"),
    ("frostkamm", "Der Frostkamm", 0.705, 0.25, "gebiet", "frost"),
    ("velmhir", "Velmhir", 0.69, 0.31, "stadt", "frost"),
    ("kalte-kammer", "Die Kalte Kammer", 0.745, 0.185, "dungeon", "frost"),
    ("graue-tiefen", "Die Grauen Tiefen", 0.68, 0.55, "gebiet", "frost"),
    ("koenigsschmiede", "Die Königsschmiede", 0.72, 0.62, "dungeon", "frost"),
    ("glutsteppe", "Die Glutsteppe", 0.395, 0.71, "gebiet", "feuer"),
    ("schweigendes-lager", "Das Schweigende Lager", 0.345, 0.765, "dungeon", "feuer"),
    ("glutkessel", "Der Glutkessel", 0.55, 0.885, "gebiet", "feuer"),
    ("asharra", "Asharra", 0.525, 0.82, "stadt", "feuer"),
    ("aschenherz", "Das Aschenherz", 0.585, 0.915, "dungeon", "feuer"),
    ("tal-der-tausend-feuer", "Das Tal der tausend Feuer", 0.285, 0.87, "gebiet", "feuer"),
    ("glutgrotte", "Die Glutgrotte", 0.245, 0.925, "dungeon", "feuer"),
    ("rotwacht", "Burg Rotwacht", 0.255, 0.79, "ort", "feuer"),
    ("gezeitenbucht", "Die Gezeitenbucht", 0.155, 0.865, "gebiet", "wasser"),   # Nerai, Südwestküste am Westmeer (P2-24)
    ("maelis", "Maelis", 0.115, 0.81, "stadt", "wasser"),
    ("kartenlose-warte", "Ithmar, die Kartenlose Warte", 0.86, 0.10, "raid", "andere"),
    ("saelen", "Saelen", 0.85, 0.30, "gebiet", "andere"),
    ("ondar", "Gärten von Ondar", 0.915, 0.205, "gebiet", "andere"),
    ("vel-karoth", "Vel Karoth", 0.86, 0.47, "gebiet", "andere"),
    ("herz-des-netzes", "Herz des Netzes", 0.925, 0.375, "gebiet", "andere"),
    ("schweigende-weite", "Die Schweigende Weite", 0.915, 0.575, "gebiet", "andere"),
]

REICH_TITEL = [  # Text, x, y, Größe, Abstand
    ("ALDREN", 0.155, 0.53, 64, 26, "Reich der Erde"),
    ("VELTHARI", 0.36, 0.195, 58, 24, "Land der Natur"),
    ("RHIMEN", 0.655, 0.44, 58, 24, "Land des Frosts"),
    ("EZHARI", 0.455, 0.78, 58, 24, "Land des Feuers"),
    ("JENSEITS DER PFORTEN", 0.89, 0.68, 34, 10, "die Andere Seite"),
]


def P(x, y):
    """0..1 → Zeichenfläche."""
    return x * WW, y * HH


def font(size, weight=600):
    f = ImageFont.truetype(FONT, int(size * S))
    try:
        f.set_variation_by_axes([weight])
    except (OSError, AttributeError):
        pass
    return f


# --- Rauschen und Felder (in kleiner Auflösung, dann vergrößert) -----------------------
LW, LH = 960, 540


def noise(rng, octaves=6, base=4):
    acc = np.zeros((LH, LW))
    amp, tot = 1.0, 0.0
    for o in range(octaves):
        n = base * 2 ** o
        small = rng.random((max(2, int(n * LH / LW)) + 1, n + 1))
        img = Image.fromarray((small * 255).astype(np.uint8)).resize((LW, LH), Image.BICUBIC)
        acc += amp * np.asarray(img, float) / 255
        tot += amp
        amp *= 0.5
    return acc / tot


def fields(rng):
    ys, xs = np.mgrid[0:LH, 0:LW]
    x, y = xs / LW, ys / LH
    # Festland: Hügel um jedes Reich + Rauschen
    land = np.zeros((LH, LW))
    n = noise(rng, 7, 3)
    warp = noise(rng, 4, 3) - 0.5                       # verbiegt die Formen, damit die Küste nicht rund wirkt
    for (cx, cy), r, _ in REICHE.values():
        d2 = ((x + warp * 0.10 - cx) * 1.0) ** 2 + ((y - warp * 0.08 - cy) * 0.62) ** 2
        land = np.maximum(land, np.exp(-d2 / (2 * (r * 1.12) ** 2)))
    land = land * 0.70 + n * 0.55
    # Buchten und Meeresarme zwischen den Reichen
    for bx, by, br in [(0.08, 0.84, 0.07), (0.58, 0.03, 0.06), (0.30, 0.99, 0.05), (0.03, 0.25, 0.05), (0.75, 0.98, 0.07), (0.66, 0.71, 0.035)]:
        land -= 0.45 * np.exp(-((x - bx) ** 2 + ((y - by) * 0.56) ** 2) / (2 * br ** 2))
    edge = np.minimum.reduce([x, 1 - x, y, 1 - y])
    land -= np.clip(0.07 - edge, 0, None) * 7           # Rand bleibt Meer
    land -= np.clip(x - 0.77, 0, None) * 2.6            # Osten: Übergang zur Anderen Seite
    land_mask = land > 0.58
    for oid, _, ox, oy, _, el in ORTE:                   # jeder Ort liegt sicher an Land
        if el != "andere":
            land_mask |= ((x - ox) ** 2 + ((y - oy) * 0.56) ** 2) < 0.03 ** 2

    # Reich-Gewichte für die Färbung
    weights = {}
    for k, ((cx, cy), r, _) in REICHE.items():
        d2 = (x - cx) ** 2 + ((y - cy) * 0.62) ** 2
        weights[k] = np.exp(-d2 / (2 * (r * 0.9) ** 2)) + 1e-6
    total = sum(weights.values())
    weights = {k: v / total for k, v in weights.items()}

    # Andere Seite: Nebelfeld rechts
    other = np.clip((x - 0.79) / 0.08, 0, 1) * np.clip(1.15 - y / 0.95, 0, 1)
    other *= 0.65 + 0.35 * noise(rng, 5, 4)
    islands = np.zeros((LH, LW), bool)
    rough = noise(rng, 4, 24) - 0.5
    for _, _, ox, oy, _, el in ORTE:
        if el == "andere":
            d2 = (x - ox) ** 2 + ((y - oy) * 0.56) ** 2
            islands |= ((np.exp(-d2 / (2 * 0.028 ** 2)) + 1.6 * rough) > 0.62) & (d2 < 0.07 ** 2)
    return land_mask, weights, other, islands, n


def distance(mask, steps):
    """Abstand (in Feldpunkten) zur Maske, durch schrittweises Wachsen – reicht für Küstenlinien."""
    dist = np.full(mask.shape, float(steps))
    cur = mask.copy()
    dist[cur] = 0
    for i in range(1, steps):
        g = cur.copy()
        g[1:, :] |= cur[:-1, :]; g[:-1, :] |= cur[1:, :]
        g[:, 1:] |= cur[:, :-1]; g[:, :-1] |= cur[:, 1:]
        if i % 2 == 0:  # jeden zweiten Schritt auch diagonal → rundere Ringe
            g[1:, 1:] |= cur[:-1, :-1]; g[:-1, :-1] |= cur[1:, 1:]
            g[1:, :-1] |= cur[:-1, 1:]; g[:-1, 1:] |= cur[1:, :-1]
        dist[g & ~cur] = i
        cur = g
    return dist


def signed(mask, steps=40):
    """Vorzeichenbehafteter Abstand: positiv außerhalb, negativ innerhalb, glatt auf Zeichengröße vergrößert."""
    sd = distance(mask, steps) - distance(~mask, steps)
    for _ in range(2):  # leicht glätten (3 × 3 Mittel)
        p = np.pad(sd, 1, mode="edge")
        sd = sum(p[1 + dy:1 + dy + sd.shape[0], 1 + dx:1 + dx + sd.shape[1]] for dy in (-1, 0, 1) for dx in (-1, 0, 1)) / 9
    img = Image.fromarray(sd.astype(np.float32), "F")
    return np.asarray(img.resize((WW, HH), Image.BICUBIC), np.float32) * (WW / LW)   # in Zeichenpixeln


def band(sd, lo, hi):
    """Maske (L-Bild) für lo ≤ Abstand < hi."""
    return Image.fromarray((((sd >= lo) & (sd < hi)) * 255).astype(np.uint8))


def up(arr, mode=Image.BICUBIC):
    """Feld 0..1 → Graustufenbild in Zeichengröße."""
    return Image.fromarray(np.clip(arr * 255, 0, 255).astype(np.uint8)).resize((WW, HH), mode)


# --- Hintergrund ------------------------------------------------------------------------
def background(rng, land_mask, weights, other, islands, n):
    # Pergament mit Flecken
    stains = noise(rng, 6, 3)
    base = PERGAMENT[None, None, :] * (0.88 + 0.16 * stains[..., None])
    # Meer
    sea = MEER[None, None, :] * (0.92 + 0.12 * stains[..., None])
    # Land: Reichfarbe zu 50 % ins Pergament
    tint = np.zeros((LH, LW, 3))
    for k, (_, _, col) in REICHE.items():
        tint += weights[k][..., None] * np.array(col, float)[None, None, :]
    land_col = base * 0.45 + tint * 0.55
    img = np.where(land_mask[..., None], land_col, sea)
    # Andere Seite: violett-graues Zwielicht, Inseln blass
    void_col = np.array([92, 82, 108], float)
    img = img * (1 - other[..., None] * 0.85) + void_col * other[..., None] * 0.85
    img = np.where(islands[..., None], np.array([206, 200, 214], float) * (0.9 + 0.1 * n[..., None]), img)
    pic = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8)).resize((WW, HH), Image.BICUBIC).convert("RGBA")

    # Küstenlinie mit Wellenringen (aus einem glatten Abstandsfeld)
    for m, col, rings in ((land_mask, TINTE, 4), (islands, (70, 60, 90), 1)):
        sd = signed(m)
        layer = Image.new("RGBA", (WW, HH), (0, 0, 0, 0))
        for i in range(rings):
            r0 = (14 + 16 * i) * S
            layer.paste((*col, int(110 * (1 - i / rings))), (0, 0), band(sd, r0, r0 + 2.2 * S))
        layer.paste((*TINTE_HELL, 60), (0, 0), band(sd, -26 * S, -2 * S).filter(ImageFilter.GaussianBlur(8 * S)))
        layer.paste((*col, 255), (0, 0), band(sd, -2.4 * S, 2.4 * S))
        pic = Image.alpha_composite(pic, layer)
    return pic, None


# --- Symbole ------------------------------------------------------------------------
def scatter(rng, mask_arr, weight, count, min_dist, avoid):
    """Zufällige Punkte im Land, gewichtet; Abstand zueinander und zu Orten."""
    pts = []
    tries = 0
    while len(pts) < count and tries < count * 60:
        tries += 1
        x, y = rng.uniform(0.04, 0.96), rng.uniform(0.07, 0.93)
        ix, iy = min(LW - 1, int(x * LW)), min(LH - 1, int(y * LH))
        if not mask_arr[iy, ix] or rng.random() > weight[iy, ix] * 1.6:
            continue
        if any((x - px) ** 2 + ((y - py) * 0.56) ** 2 < min_dist ** 2 for px, py in pts):
            continue
        if any((x - ax) ** 2 + ((y - ay) * 0.56) ** 2 < ar ** 2 for ax, ay, ar in avoid):
            continue
        pts.append((x, y))
    return sorted(pts, key=lambda p: p[1])   # von oben nach unten zeichnen (Überdeckung)


def mountain(d, x, y, s, snow=False, col=(150, 132, 108)):
    X, Y = P(x, y)
    h, w = 46 * s * S, 34 * s * S
    pts = [(X - w, Y), (X - w * 0.15, Y - h), (X + w * 0.1, Y - h * 0.82), (X + w, Y)]
    d.polygon(pts, fill=col, outline=TINTE, width=2 * S)
    d.polygon([(X - w * 0.15, Y - h), (X + w * 0.1, Y - h * 0.82), (X + w, Y), (X + w * 0.2, Y)], fill=tuple(int(c * 0.78) for c in col))
    for i in range(3):  # Schraffur
        t = 0.3 + 0.2 * i
        d.line([(X + w * 0.05 + w * t * 0.6, Y - h * (0.8 - t * 0.7)), (X + w * 0.25 + w * t * 0.6, Y - h * (0.62 - t * 0.6))], fill=TINTE_HELL, width=S)
    if snow:
        d.polygon([(X - w * 0.42, Y - h * 0.55), (X - w * 0.15, Y - h), (X + w * 0.1, Y - h * 0.82), (X + w * 0.38, Y - h * 0.5),
                   (X + w * 0.1, Y - h * 0.6), (X - w * 0.1, Y - h * 0.5)], fill=(246, 248, 250), outline=TINTE, width=S)
    d.line([(X - w, Y), (X + w, Y)], fill=TINTE, width=2 * S)


def volcano(d, x, y, s):
    X, Y = P(x, y)
    h, w = 54 * s * S, 46 * s * S
    d.polygon([(X - w, Y), (X - w * 0.25, Y - h), (X + w * 0.25, Y - h), (X + w, Y)], fill=(108, 82, 70), outline=TINTE, width=2 * S)
    d.polygon([(X - w * 0.25, Y - h), (X + w * 0.25, Y - h), (X + w * 0.12, Y - h * 0.82), (X - w * 0.12, Y - h * 0.82)], fill=(232, 96, 40))
    for k in (-0.1, 0.06):   # Lavazunge
        d.line([(X + w * k, Y - h * 0.85), (X + w * (k * 3 + 0.05), Y - h * 0.3)], fill=(236, 120, 46), width=3 * S)
    for i in range(3):       # Rauch
        r = (10 + 6 * i) * s * S
        cx, cy = X + (4 + 9 * i) * s * S, Y - h - (16 + 20 * i) * s * S
        d.ellipse([cx - r, cy - r * 0.7, cx + r, cy + r * 0.7], outline=TINTE_HELL, width=S)


def tree(d, x, y, s, col=(118, 140, 82), tall=False):
    X, Y = P(x, y)
    r = 15 * s * S
    d.line([(X, Y), (X, Y - r * (1.6 if tall else 1.0))], fill=TINTE, width=2 * S)
    cy = Y - r * (2.2 if tall else 1.6)
    if tall:
        d.ellipse([X - r * 0.9, cy - r * 1.3, X + r * 0.9, cy + r * 0.9], fill=col, outline=TINTE, width=2 * S)
    else:
        d.ellipse([X - r, cy - r, X + r, cy + r], fill=col, outline=TINTE, width=2 * S)
    d.arc([X - r * 0.6, cy - r * 0.6, X + r * 0.2, cy + r * 0.2], 180, 270, fill=(198, 214, 160), width=S)


def pine(d, x, y, s, col=(96, 118, 96), snow=True):
    X, Y = P(x, y)
    h, w = 34 * s * S, 13 * s * S
    d.polygon([(X - w, Y - h * 0.2), (X, Y - h), (X + w, Y - h * 0.2)], fill=col, outline=TINTE, width=S + 1)
    if snow:
        d.polygon([(X - w * 0.35, Y - h * 0.75), (X, Y - h), (X + w * 0.35, Y - h * 0.75)], fill=(246, 248, 250))
    d.line([(X, Y - h * 0.2), (X, Y)], fill=TINTE, width=2 * S)


def hill(d, x, y, s):
    X, Y = P(x, y)
    w = 30 * s * S
    d.arc([X - w, Y - w * 0.8, X + w, Y + w * 0.8], 200, 340, fill=TINTE_HELL, width=2 * S)
    d.arc([X - w * 0.55, Y - w * 0.45, X + w * 0.55, Y + w * 0.45], 215, 325, fill=TINTE_HELL, width=S)


def grass(d, x, y, s, col=(150, 96, 52)):
    X, Y = P(x, y)
    for k in (-1, 0, 1):
        d.line([(X + k * 5 * S * s, Y), (X + k * 9 * S * s, Y - 12 * S * s)], fill=col, width=S + 1)


def castle(d, x, y, s=1.0):
    X, Y = P(x, y)
    w, h = 26 * s * S, 22 * s * S
    d.rectangle([X - w, Y - h, X + w, Y], fill=(226, 210, 172), outline=TINTE, width=2 * S)
    for k in (-1, 1):
        d.rectangle([X + k * w - 8 * S * s, Y - h * 1.7, X + k * w + 8 * S * s, Y], fill=(226, 210, 172), outline=TINTE, width=2 * S)
        d.polygon([(X + k * w - 10 * S * s, Y - h * 1.7), (X + k * w, Y - h * 2.3), (X + k * w + 10 * S * s, Y - h * 1.7)], fill=(160, 52, 40), outline=TINTE)
    d.rectangle([X - 6 * S * s, Y - 12 * S * s, X + 6 * S * s, Y], fill=TINTE)


def portal_icon(d, x, y, col, s=1.0):
    """Kleines Tor (Dungeon/Raid)."""
    X, Y = P(x, y)
    w, h = 13 * s * S, 20 * s * S
    d.rectangle([X - w, Y - h * 0.4, X + w, Y + h * 0.5], fill=col, outline=TINTE, width=2 * S)
    d.pieslice([X - w, Y - h * 1.1, X + w, Y + h * 0.3], 180, 360, fill=col, outline=TINTE, width=2 * S)
    d.rectangle([X - w * 0.45, Y - h * 0.3, X + w * 0.45, Y + h * 0.5], fill=(30, 20, 40))
    d.pieslice([X - w * 0.45, Y - h * 0.75, X + w * 0.45, Y + h * 0.15], 180, 360, fill=(30, 20, 40))


def city_icon(d, x, y, el):
    X, Y = P(x, y)
    col = {"erde": (226, 210, 172), "natur": (170, 196, 120), "frost": (214, 232, 244), "feuer": (220, 150, 100), "mitte": (236, 218, 160), "wasser": (150, 200, 228)}[el]
    r = 17 * S
    d.ellipse([X - r - 4 * S, Y - r - 4 * S, X + r + 4 * S, Y + r + 4 * S], fill=TINTE)
    d.ellipse([X - r, Y - r, X + r, Y + r], fill=col)
    d.ellipse([X - r * 0.4, Y - r * 0.4, X + r * 0.4, Y + r * 0.4], fill=TINTE)


def river(d, pts, width=7):
    """Fluss als geglättete Linie (Catmull-Rom)."""
    sm = []
    for i in range(len(pts) - 1):
        p0, p1 = pts[max(i - 1, 0)], pts[i]
        p2, p3 = pts[i + 1], pts[min(i + 2, len(pts) - 1)]
        for t in np.linspace(0, 1, 16, endpoint=False):
            t2, t3 = t * t, t * t * t
            sm.append(tuple(0.5 * ((2 * p1[k]) + (-p0[k] + p2[k]) * t + (2 * p0[k] - 5 * p1[k] + 4 * p2[k] - p3[k]) * t2 +
                                   (-p0[k] + 3 * p1[k] - 3 * p2[k] + p3[k]) * t3) for k in range(2)))
    sm.append(pts[-1])
    xy = [P(*p) for p in sm]
    d.line(xy, fill=TINTE, width=int((width + 4) * S), joint="curve")
    d.line(xy, fill=(132, 160, 176), width=int(width * S), joint="curve")


def symbols(rng, pic, land_mask, weights, islands):
    d = ImageDraw.Draw(pic)
    avoid = [(x, y, 0.045 if a in ("stadt", "gebiet") else 0.03) for _, _, x, y, a, _ in ORTE]
    for _, name, x, y, a, _ in ORTE:   # Beschriftungen sind breit: Platz links und rechts freihalten
        half = len(name) * (0.0042 if a == "gebiet" else 0.003)
        avoid += [(x - half * 0.6, y + 0.01, 0.03), (x + half * 0.6, y + 0.01, 0.03)]
    avoid += [(x, y, 0.06) for _, x, y, *_ in REICH_TITEL]

    def w(k, lo=0.35):
        return np.clip((weights[k] - lo) / (1 - lo), 0, 1)

    # Flüsse: Varn (Nord → Brückenmarkt → Süd), Bach in Aldren, Lavarinne im Süden
    river(d, [(0.47, 0.30), (0.44, 0.39), (0.43, 0.47), (0.418, 0.53), (0.44, 0.60), (0.47, 0.66), (0.49, 0.74), (0.475, 0.80)], 8)
    river(d, [(0.27, 0.47), (0.25, 0.53), (0.21, 0.60), (0.18, 0.69), (0.165, 0.77)], 5)
    river(d, [(0.58, 0.16), (0.60, 0.24), (0.645, 0.33), (0.66, 0.40)], 5)
    # Lavasee im Glutkessel
    lx, ly = P(0.575, 0.845)
    d.ellipse([lx - 34 * S, ly - 18 * S, lx + 34 * S, ly + 18 * S], fill=(236, 110, 40), outline=TINTE, width=3 * S)
    d.ellipse([lx - 18 * S, ly - 8 * S, lx + 10 * S, ly + 6 * S], fill=(250, 190, 90))
    # Brücke am Brückenmarkt
    bx, by = P(0.418, 0.53)
    d.rectangle([bx - 26 * S, by - 6 * S, bx + 26 * S, by + 6 * S], fill=(206, 184, 140), outline=TINTE, width=2 * S)

    # Landschaftszeichen je Reich
    for x, y in scatter(rng, land_mask, w("frost", 0.3), 70, 0.026, avoid):
        mountain(d, x, y, rng.uniform(0.9, 1.4), snow=True, col=(176, 186, 196))
    for x, y in scatter(rng, land_mask, np.clip(w("frost", 0.12) - w("frost", 0.5), 0, 1), 26, 0.026, avoid):
        pine(d, x, y, rng.uniform(0.9, 1.2))
    for x, y in scatter(rng, land_mask, w("natur", 0.3), 150, 0.016, avoid):
        tree(d, x, y, rng.uniform(0.9, 1.35), col=(96 + int(rng.integers(0, 30)), 132, 76), tall=rng.random() < 0.3)
    for x, y in scatter(rng, land_mask, w("feuer", 0.35), 14, 0.06, avoid):
        volcano(d, x, y, rng.uniform(0.9, 1.3))
    for x, y in scatter(rng, land_mask, w("feuer", 0.15), 90, 0.018, avoid):
        grass(d, x, y, rng.uniform(0.8, 1.2))
    for x, y in scatter(rng, land_mask, w("erde", 0.3), 45, 0.03, avoid):
        hill(d, x, y, rng.uniform(0.9, 1.3))
    for x, y in scatter(rng, land_mask, w("erde", 0.3), 60, 0.017, avoid):
        tree(d, x, y, rng.uniform(0.8, 1.05), col=(126, 146, 90))
    for x, y in scatter(rng, land_mask, w("mitte", 0.3), 22, 0.03, avoid):
        hill(d, x, y, rng.uniform(0.8, 1.1))
    # Grenzländer: Eisenzinnen (Fels), Nebelhain (Nebel), Glutsteppe (Gras)
    for x, y in [(0.55, 0.30), (0.585, 0.40), (0.535, 0.41), (0.61, 0.36), (0.52, 0.33)]:
        mountain(d, x, y, 1.25, snow=False, col=(150, 140, 128))
    for x, y in [(0.30, 0.31), (0.36, 0.34), (0.31, 0.35)]:
        for k in range(3):
            X, Y = P(x + k * 0.012, y + k * 0.006)
            d.arc([X - 40 * S, Y - 10 * S, X + 40 * S, Y + 10 * S], 190, 350, fill=(236, 236, 226), width=4 * S)
    castle(d, 0.255, 0.79, 0.9)          # Burg Rotwacht
    castle(d, 0.565, 0.31, 0.7)          # Kronfeste auf den Eisenzinnen

    # Andere Seite: Wirbel und Pfortenweg (gestrichelt) von der Hohen Mark nach Ithmar
    for cx, cy, r in [(0.905, 0.30, 0.05), (0.92, 0.48, 0.04)]:
        X, Y = P(cx, cy)
        for i in range(4):
            rr = r * WW * (0.4 + 0.2 * i)
            d.arc([X - rr, Y - rr * 0.6, X + rr, Y + rr * 0.6], 30 * i, 30 * i + 220, fill=(170, 150, 200), width=2 * S)
    path = [(0.43, 0.47), (0.55, 0.40), (0.66, 0.26), (0.76, 0.16), (0.835, 0.12)]
    pts = []
    for i in range(len(path) - 1):
        for t in np.linspace(0, 1, 40, endpoint=False):
            pts.append(P(path[i][0] + (path[i + 1][0] - path[i][0]) * t, path[i][1] + (path[i + 1][1] - path[i][1]) * t))
    for i in range(0, len(pts) - 1, 2):
        d.line([pts[i], pts[i + 1]], fill=(120, 90, 160), width=3 * S)

    # Ortszeichen
    for oid, _, x, y, art, el in ORTE:
        if art == "stadt":
            city_icon(d, x, y, el)
        elif art in ("dungeon", "raid"):
            portal_icon(d, x, y, (190, 170, 220) if el == "andere" else (210, 190, 150), 1.25 if art == "raid" else 1.0)
    return pic


# --- Rahmen, Windrose, Kartusche, Text -------------------------------------------------
def frame(pic):
    d = ImageDraw.Draw(pic)
    m = 18 * S
    d.rectangle([0, 0, WW, HH], outline=TINTE, width=m)
    d.rectangle([m + 6 * S, m + 6 * S, WW - m - 6 * S, HH - m - 6 * S], outline=(196, 150, 70), width=5 * S)
    d.rectangle([m + 16 * S, m + 16 * S, WW - m - 16 * S, HH - m - 16 * S], outline=TINTE, width=2 * S)
    for x, y in ((m + 6 * S, m + 6 * S), (WW - m - 6 * S, m + 6 * S), (m + 6 * S, HH - m - 6 * S), (WW - m - 6 * S, HH - m - 6 * S)):
        r = 22 * S
        d.polygon([(x, y - r), (x + r, y), (x, y + r), (x - r, y)], fill=(196, 150, 70), outline=TINTE, width=2 * S)
    # Vignette
    vig = Image.new("L", (WW, HH), 0)
    vd = ImageDraw.Draw(vig)
    for i in range(40):
        vd.rectangle([i * 8 * S, i * 8 * S, WW - i * 8 * S, HH - i * 8 * S], outline=int(110 * (1 - i / 40)), width=8 * S)
    pic.paste((60, 38, 20, 255), (0, 0), vig.filter(ImageFilter.GaussianBlur(30 * S)).point(lambda v: v // 2))


def compass(pic, cx, cy, r, with_text):
    d = ImageDraw.Draw(pic)
    X, Y = P(cx, cy)
    R = r * S
    d.ellipse([X - R * 0.72, Y - R * 0.72, X + R * 0.72, Y + R * 0.72], outline=TINTE, width=3 * S)
    d.ellipse([X - R * 0.62, Y - R * 0.62, X + R * 0.62, Y + R * 0.62], outline=(196, 150, 70), width=2 * S)
    for i in range(8):
        a = math.radians(-90 + 45 * i)
        L = R if i % 2 == 0 else R * 0.55
        tip = (X + L * math.cos(a), Y + L * math.sin(a))
        l = (X + R * 0.13 * math.cos(a - math.pi / 2), Y + R * 0.13 * math.sin(a - math.pi / 2))
        rr = (X + R * 0.13 * math.cos(a + math.pi / 2), Y + R * 0.13 * math.sin(a + math.pi / 2))
        d.polygon([l, tip, (X, Y)], fill=(196, 150, 70) if i % 2 == 0 else (226, 210, 172), outline=TINTE)
        d.polygon([rr, tip, (X, Y)], fill=TINTE if i % 2 == 0 else (160, 130, 90), outline=TINTE)
    if with_text:
        f = font(30, 700)
        for lab, a in (("N", -90), ("O", 0), ("S", 90), ("W", 180)):
            t = math.radians(a)
            d.text((X + (R + 26 * S) * math.cos(t), Y + (R + 26 * S) * math.sin(t)), lab, font=f, fill=TINTE, anchor="mm")


def label(d, x, y, text, size, weight=600, fill=TINTE, spacing=0, anchor="mm", halo=True):
    f = font(size, weight)
    X, Y = P(x, y)
    if spacing:
        widths = [d.textlength(c, font=f) + spacing * S for c in text]
        total = sum(widths) - spacing * S
        cx = X - total / 2
        for c, w in zip(text, widths):
            if halo:
                d.text((cx, Y), c, font=f, fill=(240, 226, 190, 200), anchor="lm", stroke_width=5 * S, stroke_fill=(240, 226, 190, 150))
            d.text((cx, Y), c, font=f, fill=fill, anchor="lm")
            cx += w
        return
    if halo:
        d.text((X, Y), text, font=f, fill=fill, anchor=anchor, stroke_width=5 * S, stroke_fill=(240, 226, 190, 210))
    d.text((X, Y), text, font=f, fill=fill, anchor=anchor)


def texts(pic, levels):
    layer = Image.new("RGBA", (WW, HH), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    for name, x, y, size, sp, sub in REICH_TITEL:
        col = (232, 222, 246) if "PFORTEN" in name else (74, 48, 28)
        if "PFORTEN" in name:
            label(d, x, y, name, size, 700, col, sp, halo=False)
            label(d, x, y + 0.03, sub, size * 0.6, 500, (210, 200, 230), halo=False)
        else:
            label(d, x, y, name, size, 700, (*col, 190), sp)
            label(d, x, y + 0.032, sub, size * 0.46, 500, (*TINTE_HELL, 220))
    for oid, name, x, y, art, el in ORTE:
        lv = levels.get(oid)
        sub = f"Stufe {lv[0]}–{lv[1]}" if lv and lv[0] != lv[1] else (f"Stufe {lv[0]}" if lv else "")
        andere = el == "andere"
        fill = (236, 228, 250) if andere else TINTE
        halo = not andere
        if art == "gebiet":
            label(d, x, y, name, 30, 700, fill, halo=halo)
            if sub:
                label(d, x, y + 0.022, sub, 20, 500, (220, 210, 236) if andere else TINTE_HELL, halo=halo)
        elif art == "stadt":
            label(d, x, y + 0.03, name, 27, 700, fill, halo=halo)
        else:
            label(d, x, y + 0.028, name, 19, 600, (220, 210, 236) if andere else TINTE_HELL, halo=halo)
    # Meeresnamen
    label(d, 0.06, 0.92, "Das Westmeer", 30, 500, (80, 92, 88), halo=False)
    label(d, 0.72, 0.93, "Die Südsee", 30, 500, (80, 92, 88), halo=False)
    # Titelkartusche
    X0, Y0, X1, Y1 = P(0.035, 0.045)[0], P(0.035, 0.045)[1], P(0.205, 0.0)[0], P(0, 0.175)[1]
    d.rounded_rectangle([X0, Y0, X1, Y1], radius=20 * S, fill=(236, 220, 180, 235), outline=TINTE, width=4 * S)
    d.rounded_rectangle([X0 + 10 * S, Y0 + 10 * S, X1 - 10 * S, Y1 - 10 * S], radius=14 * S, outline=(196, 150, 70), width=3 * S)
    label(d, 0.12, 0.085, "VAELMAR", 66, 800, TINTE, 10, halo=False)
    label(d, 0.12, 0.137, "Die vier Elementebenen", 24, 500, TINTE_HELL, halo=False)
    pic.alpha_composite(layer)


def load_levels():
    out = {}
    for f in os.listdir(ZONES):
        if f.endswith(".json"):
            with open(os.path.join(ZONES, f), encoding="utf-8") as fh:
                z = json.load(fh)
            out[z["id"]] = z["levelRange"]
    return out


def main():
    rng = np.random.default_rng(SEED)
    levels = load_levels()
    land_mask, weights, other, islands, n = fields(rng)
    pic, _ = background(rng, land_mask, weights, other, islands, n)
    pic = symbols(rng, pic, land_mask, weights, islands)
    compass(pic, 0.06, 0.80, 120, with_text=False)
    frame(pic)
    clean = pic.copy()
    compass(pic, 0.06, 0.80, 120, with_text=True)
    texts(pic, levels)

    os.makedirs(OUT, exist_ok=True)
    big = pic.resize((W, H), Image.LANCZOS).convert("RGB")
    big.save(os.path.join(OUT, "weltkarte.png"), optimize=True)
    clean.resize((W, H), Image.LANCZOS).convert("RGB").save(os.path.join(OUT, "weltkarte_ohne_text.png"), optimize=True)
    big.resize((1920, 1080), Image.LANCZOS).save(os.path.join(OUT, "weltkarte_klein.jpg"), quality=90, optimize=True)

    zones = set(levels)
    orte = [{
        "id": oid, "name": name, "art": art, "element": el,
        "x": round(x * W), "y": round(y * H), "xRel": round(x, 4), "yRel": round(y, 4),
        **({"levelRange": levels[oid]} if oid in levels else {}),
        "zoneInDaten": oid in zones,
    } for oid, name, x, y, art, el in ORTE]
    with open(os.path.join(OUT, "weltkarte_orte.json"), "w", encoding="utf-8") as fh:
        json.dump({"bild": {"breite": W, "hoehe": H}, "orte": orte}, fh, ensure_ascii=False, indent=2)
        fh.write("\n")
    print(f"Weltkarte gespeichert in {OUT} ({len(orte)} Orte)")


if __name__ == "__main__":
    main()
