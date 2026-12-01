"""
Importiert Quaternius-Tiere (CC0, geladen mit tools/assets/quaternius_laden.py) nach /Game/Quaternius/<Paket>/<Tier>/
mit Skelett und Animationen (Aufgabe P2-26, PC 2). Wiederholbar: vorhandene Tiere werden übersprungen.
Quelle: Umgebungsvariable PORTALIS_QUATERNIUS, sonst <Repo>/downloads/quaternius.
Protokoll: game/Saved/Rundgang/quaternius_import.log (Tier, Größe, Animationen)
"""
import os
import unreal

repo = os.path.abspath(os.path.join(unreal.Paths.project_dir(), ".."))
src = os.environ.get("PORTALIS_QUATERNIUS") or os.path.join(repo, "downloads", "quaternius")
PACKS = {
    "ultimateanimatedanimals": ["Wolf", "Fox", "Deer", "Stag", "Bull", "Husky"],
    "animatedfish": ["Shark", "Fish1", "Fish2", "Fish3", "Manta ray"],
}
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "quaternius_import.log")


def log(m):
    unreal.log("[Quaternius] " + m)
    lines.append(m)


eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
reg = unreal.AssetRegistryHelpers.get_asset_registry()

try:
    for pack, animals in PACKS.items():
        for animal in animals:
            fbx = os.path.join(src, pack, "FBX", animal + ".fbx")
            name = animal.replace(" ", "")
            dst = f"/Game/Quaternius/{pack}/{name}"
            if not os.path.exists(fbx):
                log(f"{animal}: FBX fehlt ({fbx})")
                continue
            if not eal.does_directory_exist(dst) or not eal.list_assets(dst):
                t = unreal.AssetImportTask()
                t.filename = fbx
                t.destination_path = dst
                t.destination_name = name
                t.automated = True
                t.replace_existing = True
                t.save = True
                ui = unreal.FbxImportUI()
                ui.import_mesh = True
                ui.import_as_skeletal = True
                ui.import_animations = True
                ui.import_materials = True
                ui.import_textures = True
                ui.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
                t.options = ui
                tools.import_asset_tasks([t])
            sk, anims = None, []
            for d in reg.get_assets_by_path(dst, recursive=True):
                cls = str(d.asset_class_path.asset_name)
                if cls == "SkeletalMesh":
                    sk = unreal.load_asset(str(d.package_name))
                elif cls == "AnimSequence":
                    anims.append(str(d.asset_name))
            if sk:
                b = sk.get_bounds()
                log(f"{pack}/{name}: Größe {b.box_extent.x * 2:.0f} x {b.box_extent.y * 2:.0f} x {b.box_extent.z * 2:.0f} cm, "
                    f"Mitte {b.origin}, Animationen: {', '.join(sorted(anims))}")
            else:
                log(f"{pack}/{name}: KEIN Skelett-Modell importiert")
except Exception as e:
    import traceback
    log("FEHLER: " + str(e))
    log(traceback.format_exc())

os.makedirs(os.path.dirname(log_path), exist_ok=True)
with open(log_path, "w", encoding="utf-8") as f:
    f.write("\n".join(lines) + "\n")
