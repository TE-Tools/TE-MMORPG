"""
Lädt die Bodentexturen von Poly Haven (CC0, kostenlos) und wandelt sie in 8-Bit-RGB-PNG um,
so wie tools/editor-scripts/material_boden_bauen.py sie erwartet: T_<name>_{diff,nor,arm}.png (2048 × 2048).

Ziel: Umgebungsvariable PORTALIS_POLYHAVEN, sonst <Repo>/downloads/polyhaven (in .gitignore).
Aufruf: python tools/assets/polyhaven_laden.py
Bereits vorhandene Dateien werden übersprungen.
"""
import io
import os
import urllib.request

from PIL import Image

NAMES = ("leafy_grass", "forest_ground_04", "grass_path_2", "rock_face_03",            # Erde: Falkenrast
         "burned_ground_01", "cracked_red_ground", "red_laterite_soil_stones", "dark_rock",  # Feuer: Glutkessel
         "snow_02", "rocky_gravel", "snow_floor", "rock_face_04",                           # Frost: Frostkamm
         "forest_leaves_03", "mud_forest", "wood_chip_path", "rock_pitted_mossy",           # Natur: Grünschleier
         "bark_willow", "moss_wood", "mossy_rock",                                           # Lethwyn: Rinde, lebendes Holz
         "aerial_grass_rock", "rocky_trail",                                               # Luft: Windkamm (Bergwiese, Pfad)
         "coast_sand_01", "sandy_gravel", "coast_land_rocks_01",                            # Wasser: Gezeitenbucht (Boden)
         "white_plaster_rough_01", "weathered_planks", "seaworn_sandstone_brick")           # Maelis: Muschelkalk, Treibholz, Riffstein
MAPS = {"diff": "diff", "nor": "nor_dx", "arm": "arm"}   # Unreal braucht DirectX-Normalen
BASE = "https://dl.polyhaven.org/file/ph-assets/Textures/png/2k/{n}/{n}_{m}_2k.png"

repo = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
out = os.environ.get("PORTALIS_POLYHAVEN") or os.path.join(repo, "downloads", "polyhaven")
os.makedirs(out, exist_ok=True)

for name in NAMES:
    for short, remote in MAPS.items():
        target = os.path.join(out, f"T_{name}_{short}.png")
        if os.path.exists(target):
            print("vorhanden:", os.path.basename(target))
            continue
        url = BASE.format(n=name, m=remote)
        print("lade", url)
        req = urllib.request.Request(url, headers={"User-Agent": "Portalis-Asset-Loader"})
        data = urllib.request.urlopen(req, timeout=120).read()
        img = Image.open(io.BytesIO(data))
        if img.mode not in ("RGB", "L"):
            img = img.convert("RGB")   # 16-Bit/RGBA → 8-Bit RGB (Unreal liest sonst weiß)
        if img.mode == "L":
            img = img.convert("RGB")
        img.save(target)
print("Fertig:", out)
