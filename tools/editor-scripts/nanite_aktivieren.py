"""
Schaltet Nanite für die Modelle der Fab-Pakete ein (bessere Leistung bei vielen Objekten).

Aufruf ohne Fenster:
  UnrealEditor-Cmd.exe <Portalis.uproject> -run=pythonscript -script="<dieses Skript>" -unattended -nosplash

Protokoll: game/Saved/Rundgang/nanite.log
Nur die Modelle in ORDNER werden geändert; Skelett-Modelle (Figuren) bleiben unberührt.
"""
import os
import unreal

ORDNER = ["/Game/ElderboomVillage"]

log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "nanite.log")
os.makedirs(os.path.dirname(log_path), exist_ok=True)
lines = []


def log(msg):
    unreal.log("[Nanite] " + msg)
    lines.append(msg)


registry = unreal.AssetRegistryHelpers.get_asset_registry()
schon, neu, fehler = 0, 0, 0
for ordner in ORDNER:
    assets = registry.get_assets_by_path(ordner, recursive=True)
    for data in assets:
        if str(data.asset_class_path.asset_name) != "StaticMesh":
            continue
        mesh = data.get_asset()
        settings = mesh.get_editor_property("nanite_settings")
        if settings.enabled:
            schon += 1
            continue
        try:
            settings.enabled = True
            mesh.set_editor_property("nanite_settings", settings)
            unreal.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False)
            neu += 1
            log(f"Nanite an: {mesh.get_path_name()}")
        except Exception as e:  # einzelne Fehler protokollieren, weitermachen
            fehler += 1
            log(f"FEHLER bei {mesh.get_path_name()}: {e}")

log(f"Fertig: {neu} umgestellt, {schon} hatten Nanite schon, {fehler} Fehler")
with open(log_path, "w", encoding="utf-8") as f:
    f.write("\n".join(lines) + "\n")
