"""
Schaltet Nanite für Pflanzen (Bäume, Gras, Blumen, Büsche) wieder aus.
Grund: Ihre Wind-Animation (Pivot Painter / World Position Offset) verträgt sich nicht mit Nanite –
die Bäume „pumpten“ sichtbar (Rückmeldung Thomas, 29.11.2026). Gebäude behalten Nanite.
Protokoll: game/Saved/Rundgang/nanite_pflanzen.log
"""
import os
import unreal

PFLANZEN = ("BlackAlder", "Grass_Clumps", "SM_02_04", "SM_05_05")
lines = []
registry = unreal.AssetRegistryHelpers.get_asset_registry()
for data in registry.get_assets_by_path("/Game/ElderboomVillage", recursive=True):
    if str(data.asset_class_path.asset_name) != "StaticMesh":
        continue
    name = str(data.asset_name)
    if not any(p in name for p in PFLANZEN):
        continue
    mesh = data.get_asset()
    s = mesh.get_editor_property("nanite_settings")
    if s.enabled:
        s.enabled = False
        mesh.set_editor_property("nanite_settings", s)
        unreal.EditorAssetLibrary.save_loaded_asset(mesh, only_if_is_dirty=False)
        lines.append(f"Nanite aus: {name}")
lines.append(f"Fertig: {len(lines)} Pflanzenmodelle umgestellt")
path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "nanite_pflanzen.log")
with open(path, "w", encoding="utf-8") as f:
    f.write("\n".join(lines) + "\n")
