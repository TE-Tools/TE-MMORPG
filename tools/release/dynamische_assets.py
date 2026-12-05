# Packliste für Assets, die der C++-Code per Pfad lädt (LoadObject) – die findet der Packer sonst nicht.
# Füllt /Game/Portalis/Packen/DA_Packliste (UPortalisPackliste) mit genau diesen Assets; der Ordner wird immer gepackt,
# der Packer folgt den Verweisen. (Ein PrimaryAssetLabel hat der Packer mit -map ignoriert.)
# Kaputte Animationen (ohne Skelett, z. B. BARGHEST_TAIL_Anim) werden ausgelassen – sie ließen das Packen abstürzen.
# Aufruf über tools/release/freigabe.ps1 (vor dem Packen) oder:
#   UnrealEditor-Cmd.exe Portalis.uproject -run=pythonscript -script=tools/release/dynamische_assets.py
import os
import re
import unreal

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SOURCE = os.path.join(ROOT, "game", "Source")
LABEL_DIR = "/Game/Portalis/Packen"
LABEL_NAME = "DA_Packliste"
LOG = os.path.join(ROOT, "game", "Saved", "Logs", "dynamische_assets.log")

# Ordner, aus denen der Code Assets über zusammengesetzte Namen lädt (Tiere, Effekte, Animationen)
FOLDERS = [
    "/Game/AnimalVarietyPack",
    "/Game/Quaternius/ultimateanimatedanimals",
    "/Game/QuadrapedCreatures/Barghest",
    "/Game/QuadrapedCreatures/Griffon",
    "/Game/QuadrapedCreatures/MountainDragon",
    "/Game/Free_Magic/VFX_Niagara",
    "/Game/Characters/UEFN_Mannequin/Animations",
]
# Ordner, die ohnehin ganz gepackt werden (DefaultGame.ini → DirectoriesToAlwaysCook)
SKIP_PREFIXES = ("/Game/Portalis/", "/Game/Input/")

lines = []


def log(msg):
    lines.append(msg)
    unreal.log(msg)


def code_paths():
    """Alle festen /Game/…-Pfade aus dem C++-Code (Objektpfad ohne .Name)."""
    found = set()
    pat = re.compile(r'"(/Game/[^"]+)"')
    for base, _, files in os.walk(SOURCE):
        for f in files:
            if not f.endswith((".cpp", ".h")):
                continue
            with open(os.path.join(base, f), encoding="utf-8", errors="ignore") as fh:
                for m in pat.finditer(fh.read()):
                    p = m.group(1)
                    if "%" in p or p.endswith("/") or p.endswith("_"):
                        continue  # zusammengesetzte Namen: über FOLDERS abgedeckt
                    p = p.split(".")[0]
                    if not p.startswith(SKIP_PREFIXES):
                        found.add(p)
    # Auch Pfade aus content-data (z. B. Baumarten in grafik/wald-<karte>.json, P2-60)
    data_dir = os.path.join(ROOT, "content-data")
    for base, _, files in os.walk(data_dir):
        for f in files:
            if not f.endswith(".json"):
                continue
            with open(os.path.join(base, f), encoding="utf-8", errors="ignore") as fh:
                for m in pat.finditer(fh.read()):
                    p = m.group(1).split(".")[0]
                    if "%" not in p and not p.endswith("/") and not p.startswith(SKIP_PREFIXES):
                        found.add(p)
    return found


def usable(path):
    """False für Assets, die beim Packen abstürzen (Animation ohne Skelett)."""
    data = unreal.EditorAssetLibrary.find_asset_data(path)
    if not data.is_valid():
        return False
    cls = str(data.asset_class_path.asset_name)
    if cls in ("AnimSequence", "AnimMontage", "BlendSpace", "BlendSpace1D", "AimOffsetBlendSpace"):
        try:
            asset = unreal.EditorAssetLibrary.load_asset(path)
        except Exception:
            return False  # lädt nur mit Fehlern (z. B. Skelett fehlt)
        if asset is None:
            return False
        try:
            if asset.get_editor_property("skeleton") is None:
                return False
        except Exception:
            return False
    return True


def main():
    wanted = set()
    for p in code_paths():
        if unreal.EditorAssetLibrary.does_asset_exist(p):
            wanted.add(p)
        else:
            log(f"fehlt (Fab-Paket nicht kopiert?): {p}")
    for folder in FOLDERS:
        if not unreal.EditorAssetLibrary.does_directory_exist(folder):
            log(f"Ordner fehlt: {folder}")
            continue
        for a in unreal.EditorAssetLibrary.list_assets(folder, recursive=True, include_folder=False):
            wanted.add(a.split(".")[0])

    keep, broken = [], []
    for p in sorted(wanted):
        (keep if usable(p) else broken).append(p)
    for b in broken:
        log(f"ausgelassen (kaputt): {b}")

    path = f"{LABEL_DIR}/{LABEL_NAME}"
    liste = unreal.EditorAssetLibrary.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else None
    if liste is None:
        factory = unreal.DataAssetFactory()
        cls = unreal.load_class(None, "/Script/PortalisGame.PortalisPackliste")
        factory.set_editor_property("data_asset_class", cls)
        liste = unreal.AssetToolsHelpers.get_asset_tools().create_asset(LABEL_NAME, LABEL_DIR, cls, factory)
    # frühere Fassung (PrimaryAssetLabel, vom Packer ignoriert) entfernen – heute angelegt, nicht mehr gebraucht
    if unreal.EditorAssetLibrary.does_asset_exist(f"{LABEL_DIR}/PAL_DynamischGeladen"):
        unreal.EditorAssetLibrary.delete_asset(f"{LABEL_DIR}/PAL_DynamischGeladen")
    objs = []
    for p in keep:
        try:
            o = unreal.EditorAssetLibrary.load_asset(p)
        except Exception:
            log(f"ausgelassen (lädt nicht): {p}")
            continue
        if o is not None:
            objs.append(o)
    liste.set_editor_property("assets", objs)
    unreal.EditorAssetLibrary.save_loaded_asset(liste, only_if_is_dirty=False)
    log(f"Packliste {path}: {len(objs)} Assets, {len(broken)} ausgelassen")


main()
os.makedirs(os.path.dirname(LOG), exist_ok=True)
with open(LOG, "w", encoding="utf-8") as fh:
    fh.write("\n".join(lines) + "\n")
