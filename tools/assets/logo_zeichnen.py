"""
Zeichnet das Logo und den Ladebalken-Rahmen (Aufgabe P2-12):
  game/Content/Slate/Logo/portalis_logo.png      – Schriftzug „PORTALIS“, Gold auf transparent, 1600 × 400.
                                                   Das „O“ ist ein Portal: Ring aus den vier Elementfarben
                                                   (Erde, Feuer, Frost, Natur) mit einem Tor darin.
  game/Content/Slate/Logo/ladebalken_rahmen.png  – Rahmen für den Ladebalken, dunkel mit goldener Kante
                                                   (wie die Aktionsleiste), 1200 × 64, Innenfläche transparent.
  docs/bilder/p2-12.png                          – Vorschau (Logo + Rahmen mit Beispiel-Füllung)
Schrift: Cinzel (SIL Open Font License 1.1), tools/assets/schriften/cinzel/ – siehe docs/credits.md.
Gezeichnet wird doppelt so groß und dann geglättet verkleinert.

Aufruf: python tools/assets/logo_zeichnen.py
"""
import math
import os

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
FONT = os.path.join(os.path.dirname(__file__), "schriften", "cinzel", "Cinzel-Variable.ttf")
OUT = os.path.join(ROOT, "game", "Content", "Slate", "Logo")
PREVIEW = os.path.join(ROOT, "docs", "bilder", "p2-12.png")

K = 2  # Vergrößerung beim Zeichnen

GOLD_HELL = (255, 236, 170)
GOLD = (232, 190, 96)
GOLD_DUNKEL = (150, 104, 38)
UMRISS = (34, 20, 8)

# Elementfarben (je hell/dunkel)
ELEMENTE = {
    "erde": ((214, 160, 70), (120, 78, 32)),
    "feuer": ((250, 120, 44), (150, 40, 14)),
    "frost": ((150, 214, 250), (50, 110, 170)),
    "natur": ((140, 200, 90), (50, 110, 40)),
}


def font(size, weight=700):
    f = ImageFont.truetype(FONT, size * K)
    try:
        f.set_variation_by_axes([weight])
    except (OSError, AttributeError):
        pass
    return f


def gradient(w, h, top, bottom, mid=None):
    """Senkrechter Verlauf (optional mit Glanzband in der Mitte)."""
    img = Image.new("RGB", (w, h))
    d = ImageDraw.Draw(img)
    for y in range(h):
        t = y / max(1, h - 1)
        if mid is not None and 0.38 < t < 0.52:
            c = mid
        else:
            a, b = (top, mid if mid and t <= 0.38 else bottom) if t <= 0.45 else (mid or top, bottom)
            tt = t / 0.45 if t <= 0.45 else (t - 0.45) / 0.55
            c = tuple(int(a[i] + (b[i] - a[i]) * tt) for i in range(3))
        d.line([(0, y), (w, y)], fill=c)
    return img


def gold_fill(mask):
    """Goldener Verlauf mit dunklem Umriss, Glanzkante und Schatten aus einer Graustufen-Maske."""
    w, h = mask.size
    grad = gradient(w, h, GOLD_HELL, GOLD_DUNKEL, mid=(255, 222, 140)).convert("RGBA")
    outline = mask.filter(ImageFilter.MaxFilter(7 * K + 1 if (7 * K) % 2 == 0 else 7 * K))
    shadow = outline.filter(ImageFilter.GaussianBlur(6 * K))
    out = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    out.paste((0, 0, 0, 150), (int(4 * K), int(6 * K)), shadow)                     # Schlagschatten
    out.paste((*UMRISS, 255), (0, 0), outline)                                      # dunkler Umriss
    out.paste(grad, (0, 0), mask)                                                   # Gold
    # Glanzkante oben: Maske minus nach unten verschobene Maske
    shifted = ImageChops.offset(mask, 0, 3 * K)
    edge = ImageChops.subtract(mask, shifted).filter(ImageFilter.GaussianBlur(0.6 * K))
    out.paste((255, 248, 220, 255), (0, 0), edge.point(lambda v: int(v * 0.7)))
    return out


def portal(size):
    """Ring aus vier Elementfarben mit Tor (zwei Pfeiler, Rundbogen) und Leuchten darin."""
    s = size * K
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    c = s / 2
    R = s * 0.47        # außen
    r = s * 0.34        # innen

    # Leuchten im Inneren: vier Farbflecken, stark weichgezeichnet
    glow = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    for i, (hell, _) in enumerate(ELEMENTE.values()):
        a = math.radians(-135 + 90 * i)
        x, y = c + r * 0.45 * math.cos(a), c + r * 0.45 * math.sin(a)
        gd.ellipse([x - r * 0.55, y - r * 0.55, x + r * 0.55, y + r * 0.55], fill=(*hell, 150))
    gd.ellipse([c - r * 0.35, c - r * 0.35, c + r * 0.35, c + r * 0.35], fill=(255, 250, 230, 200))
    glow = glow.filter(ImageFilter.GaussianBlur(s * 0.06))
    inner = Image.new("L", (s, s), 0)
    ImageDraw.Draw(inner).ellipse([c - r, c - r, c + r, c + r], fill=255)
    dark = Image.new("RGBA", (s, s), (20, 14, 10, 235))
    img.paste(dark, (0, 0), inner)
    img = Image.alpha_composite(img, Image.composite(glow, Image.new("RGBA", (s, s), (0, 0, 0, 0)), inner))
    d = ImageDraw.Draw(img)

    # Ring: vier Bögen (oben links Erde, oben rechts Feuer, unten rechts Frost, unten links Natur)
    box = [c - R, c - R, c + R, c + R]
    width = int(R - r)
    d.ellipse([c - R - 3 * K, c - R - 3 * K, c + R + 3 * K, c + R + 3 * K], outline=(*UMRISS, 255), width=int(width + 6 * K))
    for i, (hell, dunkel) in enumerate(ELEMENTE.values()):
        start = 180 + 90 * i
        d.arc(box, start, start + 90, fill=(*dunkel, 255), width=width)
        mid_box = [c - R + width * 0.18, c - R + width * 0.18, c + R - width * 0.18, c + R - width * 0.18]
        d.arc(mid_box, start + 2, start + 88, fill=(*hell, 255), width=int(width * 0.55))
    # goldene Kanten und Trennstege
    d.ellipse(box, outline=(*GOLD, 255), width=int(2.5 * K))
    d.ellipse([c - r, c - r, c + r, c + r], outline=(*GOLD, 255), width=int(2.5 * K))
    for i in range(4):
        a = math.radians(180 + 90 * i)
        p0 = (c + (r - 1) * math.cos(a), c + (r - 1) * math.sin(a))
        p1 = (c + (R + 1) * math.cos(a), c + (R + 1) * math.sin(a))
        d.line([p0, p1], fill=(*UMRISS, 255), width=int(7 * K))
        d.line([p0, p1], fill=(*GOLD_HELL, 255), width=int(3 * K))
    # Schlussstein oben
    ks = width * 0.55
    d.polygon([(c - ks, c - R - 4 * K), (c + ks, c - R - 4 * K), (c + ks * 0.6, c - r + 2 * K), (c - ks * 0.6, c - r + 2 * K)],
              fill=(*GOLD, 255), outline=(*UMRISS, 255), width=int(2 * K))

    # Tor im Inneren: zwei Pfeiler und ein Rundbogen, goldene Linien
    tw, th = r * 0.95, r * 1.25
    left, right = c - tw / 2, c + tw / 2
    bottom = c + th * 0.52
    arch_top = c - th * 0.48
    for x in (left, right - tw * 0.16):
        d.rectangle([x, arch_top + tw * 0.42, x + tw * 0.16, bottom], fill=(*UMRISS, 230), outline=(*GOLD, 255), width=int(2 * K))
    d.arc([left, arch_top, right, arch_top + tw], 180, 360, fill=(*UMRISS, 255), width=int(10 * K))
    d.arc([left, arch_top, right, arch_top + tw], 180, 360, fill=(*GOLD, 255), width=int(4 * K))
    d.line([(left - tw * 0.08, bottom), (right + tw * 0.08, bottom)], fill=(*GOLD, 255), width=int(4 * K))
    return img


def logo():
    W, H = 1600 * K, 400 * K
    size = 230
    f = font(size)
    letters = "PORTALIS"
    spacing = 14 * K
    portal_size = int(size * 1.1)
    widths = []
    for ch in letters:
        widths.append(portal_size * K if ch == "O" else f.getbbox(ch)[2] - f.getbbox(ch)[0])
    total = sum(widths) + spacing * (len(letters) - 1)
    x = (W - total) / 2
    baseline = H * 0.70
    mask = Image.new("L", (W, H), 0)
    md = ImageDraw.Draw(mask)
    o_pos = None
    for ch, w in zip(letters, widths):
        if ch == "O":
            o_pos = (int(x), int(baseline - w * 0.82))
        else:
            md.text((x - f.getbbox(ch)[0], baseline), ch, font=f, fill=255, anchor="ls")
        x += w + spacing
    img = gold_fill(mask)
    p = portal(portal_size)
    shadow = Image.new("RGBA", p.size, (0, 0, 0, 0))
    shadow.paste((0, 0, 0, 140), (0, 0), p.split()[3])
    img.alpha_composite(shadow.filter(ImageFilter.GaussianBlur(6 * K)), (o_pos[0] + 4 * K, o_pos[1] + 6 * K))
    img.alpha_composite(p, o_pos)
    # feine Zierlinie unter dem Schriftzug mit Raute in der Mitte
    d = ImageDraw.Draw(img)
    y = int(baseline + 66 * K)
    for w, col in ((7 * K, (*UMRISS, 255)), (3 * K, (*GOLD, 255))):
        d.line([(W * 0.22, y), (W * 0.47, y)], fill=col, width=w)
        d.line([(W * 0.53, y), (W * 0.78, y)], fill=col, width=w)
    rr = 12 * K
    d.polygon([(W / 2, y - rr), (W / 2 + rr, y), (W / 2, y + rr), (W / 2 - rr, y)], fill=(*GOLD_HELL, 255), outline=(*UMRISS, 255), width=int(2 * K))
    return img.resize((W // K, H // K), Image.LANCZOS)


def frame():
    """Ladebalken-Rahmen 1200 × 64: dunkle Leiste mit goldener Kante, Innenfläche transparent (dort liegt der Balken)."""
    W, H = 1200 * K, 64 * K
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    rad = 14 * K
    d.rounded_rectangle([0, 0, W - 1, H - 1], radius=rad, fill=(*UMRISS, 255))
    d.rounded_rectangle([3 * K, 3 * K, W - 3 * K, H - 3 * K], radius=rad - 3 * K, fill=(48, 32, 18, 255))
    d.rounded_rectangle([5 * K, 5 * K, W - 5 * K, H - 5 * K], radius=rad - 5 * K, outline=(*GOLD_DUNKEL, 255), width=int(3 * K))
    d.rounded_rectangle([6 * K, 6 * K, W - 6 * K, H - 6 * K], radius=rad - 6 * K, outline=(*GOLD, 255), width=int(1.6 * K))
    d.line([(rad, 6.5 * K), (W - rad, 6.5 * K)], fill=(*GOLD_HELL, 255), width=int(1 * K))           # Glanz oben
    # Innenfläche (transparent) mit dunklem Innenrand
    ix0, iy0, ix1, iy1 = 22 * K, 16 * K, W - 22 * K, H - 16 * K
    d.rounded_rectangle([ix0 - 2 * K, iy0 - 2 * K, ix1 + 2 * K, iy1 + 2 * K], radius=6 * K, fill=(16, 10, 6, 255))
    hole = Image.new("L", (W, H), 0)
    ImageDraw.Draw(hole).rounded_rectangle([ix0, iy0, ix1, iy1], radius=5 * K, fill=255)
    img.putalpha(ImageChops.subtract(img.split()[3], hole))
    # Ziersteine an den Enden
    for cx in (12 * K, W - 12 * K):
        cy = H / 2
        r = 8 * K
        d.polygon([(cx, cy - r), (cx + r * 0.8, cy), (cx, cy + r), (cx - r * 0.8, cy)], fill=(*GOLD, 255), outline=(*UMRISS, 255), width=int(2 * K))
    return img.resize((W // K, H // K), Image.LANCZOS), (ix0 // K, iy0 // K, ix1 // K, iy1 // K)


def preview(logo_img, frame_img, inner):
    W = 1640
    sheet = Image.new("RGBA", (W, 640), (26, 20, 16, 255))
    sd = ImageDraw.Draw(sheet)
    for i in range(320):   # dunkler Verlauf als Hintergrund wie ein Ladebildschirm
        c = int(26 + 22 * (1 - abs(i - 160) / 160))
        sd.line([(0, i + 40), (W, i + 40)], fill=(c, int(c * 0.8), int(c * 0.6), 255))
    sheet.alpha_composite(logo_img, (20, 20))
    fx, fy = (W - frame_img.width) // 2, 480
    x0, y0, x1, y1 = inner
    fill_w = int((x1 - x0) * 0.62)
    bar = Image.new("RGBA", (fill_w, y1 - y0), (0, 0, 0, 0))
    bd = ImageDraw.Draw(bar)
    for y in range(bar.height):
        t = y / max(1, bar.height - 1)
        c = tuple(int(GOLD_HELL[i] + (GOLD_DUNKEL[i] - GOLD_HELL[i]) * t) for i in range(3))
        bd.line([(0, y), (fill_w, y)], fill=(*c, 255))
    sheet.alpha_composite(bar, (fx + x0, fy + y0))
    sheet.alpha_composite(frame_img, (fx, fy))
    try:
        f = ImageFont.truetype(FONT, 22)
        f.set_variation_by_axes([500])
    except (OSError, AttributeError):
        f = ImageFont.load_default()
    sd = ImageDraw.Draw(sheet)
    sd.text((W // 2, fy - 26), "Mit Tab wählst du den nächsten Gegner aus. Wer nicht hinsieht, trifft nicht.", font=f, fill=(236, 220, 180, 255), anchor="ms")
    os.makedirs(os.path.dirname(PREVIEW), exist_ok=True)
    sheet.convert("RGB").save(PREVIEW, optimize=True)


def main():
    os.makedirs(OUT, exist_ok=True)
    lg = logo()
    lg.save(os.path.join(OUT, "portalis_logo.png"), optimize=True)
    fr, inner = frame()
    fr.save(os.path.join(OUT, "ladebalken_rahmen.png"), optimize=True)
    preview(lg, fr, inner)
    print("Logo und Rahmen gespeichert in", OUT)
    print("Innenfläche des Rahmens (Pixel, x0 y0 x1 y1):", inner)
    print("Vorschau:", PREVIEW)


if __name__ == "__main__":
    main()
