"""
Schaltet alle Grundmaterialien des Elderboom-Dorfs (Fab, nicht im Repo) für Nanite, Instanz-Gruppen und – wo
nötig – Figuren frei. Ohne das zeigt Unreal graue Ersatzmaterialien („missing usage flag Nanite“), z. B. in Falkenrast,
nachdem ein gemeinsames Grundmaterial neu übersetzt wurde (PC 2, 02.12.). Jeder PC führt es einmal aus
(steht in falkenrast_bauen.ps1 / hohemark_bauen.ps1).
Protokoll: game/Saved/Rundgang/elderboom_freigaben.log
"""
import os
import unreal

lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "elderboom_freigaben.log")


def log(m):
    unreal.log("[Elderboom] " + m)
    lines.append(m)


try:
    bases = {}
    for path in eal.list_assets("/Game/ElderboomVillage/Materials", recursive=True, include_folder=False):
        a = unreal.load_asset(path)
        base = a
        while isinstance(base, unreal.MaterialInstance):
            base = base.get_editor_property("parent")
        if isinstance(base, unreal.Material):
            bases[base.get_path_name()] = base
    changed = 0
    for p, m in bases.items():
        need = False
        for flag in ("used_with_nanite", "used_with_instanced_static_meshes"):
            if not m.get_editor_property(flag):
                m.set_editor_property(flag, True)
                need = True
        if need:
            lib.recompile_material(m)
            eal.save_loaded_asset(m)
            changed += 1
            log(f"freigeschaltet: {p}")
    log(f"{len(bases)} Grundmaterialien geprüft, {changed} geändert. FERTIG")
except Exception as e:
    log(f"FEHLER: {e}")
    raise
finally:
    os.makedirs(os.path.dirname(log_path), exist_ok=True)
    with open(log_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
