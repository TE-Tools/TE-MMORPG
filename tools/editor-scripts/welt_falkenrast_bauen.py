"""
Baut die Karte „Falkenrast“: ElderBoom-Dorf in einem großen Gelände (ca. 2 x 2 km)
mit Hügeln, Randbergen, Flusstal und Seebecken.

Aufruf ohne Fenster:
  UnrealEditor-Cmd.exe <Portalis.uproject> -run=pythonscript -script="<dieses Skript>" -unattended -nosplash

Die Karte wird bei jedem Lauf neu aus der ElderBoom-Karte erzeugt (wiederholbar).
Protokoll: game/Saved/Rundgang/falkenrast_bauen.log
"""
import os
import unreal

SRC_MAP = "/Game/ElderboomVillage/Maps/L_ElderboomVillage"
DST_MAP = "/Game/Portalis/Maps/Falkenrast"
GAME_MODE = "/Game/Blueprints/GM_Sandbox.GM_Sandbox_C"

lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "falkenrast_bauen.log")
os.makedirs(os.path.dirname(log_path), exist_ok=True)


def log(m):
    unreal.log("[Falkenrast] " + m)
    lines.append(m)


assets = unreal.EditorAssetLibrary
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor_sub = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)

try:
    if assets.does_asset_exist(DST_MAP):
        raise RuntimeError("Zielkarte existiert noch – vorher game/Content/Portalis/Maps/Falkenrast.umap löschen "
                           "(macht tools/editor-scripts/falkenrast_neu_bauen.ps1)")
    if not assets.duplicate_asset(SRC_MAP, DST_MAP):
        raise RuntimeError("Kopieren fehlgeschlagen")
    if not level_sub.load_level(DST_MAP):
        raise RuntimeError("Öffnen fehlgeschlagen")
    world = editor_sub.get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.load_class(None, GAME_MODE))

    settings = unreal.PortalisTerrainSettings()
    if assets.does_asset_exist("/Game/Portalis/Materialien/M_Portalis_Boden"):
        settings.material_path = "/Game/Portalis/Materialien/M_Portalis_Boden.M_Portalis_Boden"
        log("Bodenmaterial: M_Portalis_Boden (Poly Haven, mit 3D-Gras)")
    for l in unreal.PortalisWorldBuilder.build_falkenrast_terrain(settings).splitlines():
        log(l)
    for l in unreal.PortalisWorldBuilder.build_falkenrast_water(settings).splitlines():
        log(l)
    baeume = [f"/Game/ElderboomVillage/Meshes/{n}.{n}" for n in (
        "SM_BlackAlder_Forest_01", "SM_BlackAlder_Forest_05_PP", "SM_BlackAlder_Field_02",
        "SM_BlackAlder_Field_04", "SM_BlackAlder_Field_04_PP")]
    for l in unreal.PortalisWorldBuilder.build_falkenrast_forest(settings, baeume, 30000).splitlines():
        log(l)

    if not level_sub.save_current_level():
        raise RuntimeError("Speichern fehlgeschlagen")
    log("Gespeichert. FERTIG")
except Exception as e:
    log(f"FEHLER: {e}")
    raise
finally:
    with open(log_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
