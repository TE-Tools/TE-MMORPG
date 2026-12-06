"""
P2-63: Das Spiel in mehrere Pakete aufteilen, damit der Launcher bei einer kleinen Änderung nicht alles neu lädt.

Große Fremd-Pakete, die sich kaum ändern, bekommen je ein eigenes Paket (pakchunk1 … pakchunk6). Unsere eigenen Inhalte
(Karten, Materialien, Blueprints), die sich oft ändern, bleiben im kleinen Hauptpaket pakchunk0.

Technik: In jeden Ordner kommt ein PrimaryAssetLabel „PAL_Paket“ (bLabelAssetsInMyDirectory, ChunkId, Vorrang 5).
Die Einteilung gilt nur für das, was ohnehin gepackt wird (CookRule bleibt „Unknown“ – nichts wird zusätzlich gepackt).
Abhängigkeiten außerhalb des Ordners bleiben, wo sie sind (bApplyRecursively = False), damit nichts doppelt gepackt wird.
Voraussetzung: bGenerateChunks=True in game/Config/DefaultGame.ini. Aufgerufen von tools/release/freigabe.ps1 vor dem Packen.
"""
import os
import unreal

PAKETE = {
    1: ["/Game/ElderboomVillage"],
    2: ["/Game/Characters", "/Game/MetaHumans"],
    3: ["/Game/Megascans", "/Game/MSPresets", "/Game/Custom", "/Game/Megaplant_Library"],
    4: ["/Game/QuadrapedCreatures", "/Game/AnimalVarietyPack", "/Game/Quaternius"],
    5: ["/Game/Free_Magic", "/Game/FreeMeleeWeaps", "/Game/SpearAnimationsV2", "/Game/Knife_light",
        "/Game/Demonslayer_Akaza", "/Game/DynamicFalling"],
    6: ["/Game/Portalis/Texturen"],
}
NAME = "PAL_Paket"
LOG = os.path.join(unreal.Paths.project_saved_dir(), "Logs", "pakete_einteilen.log")
lines = []


def log(msg):
    lines.append(msg)
    unreal.log(f"[Pakete] {msg}")


eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
for chunk, folders in PAKETE.items():
    for folder in folders:
        if not eal.does_directory_exist(folder):
            log(f"Ordner fehlt, übersprungen: {folder}")
            continue
        # Name muss eindeutig sein (Asset-Manager kennt Labels nur am Namen): PAL_Paket_<Ordner>
        name = f"{NAME}_{folder.rsplit('/', 1)[1]}"
        path = f"{folder}/{name}"
        if eal.does_asset_exist(f"{folder}/{NAME}"):
            eal.delete_asset(f"{folder}/{NAME}")   # alte Fassung ohne eindeutigen Namen (eigene Datei dieses Skripts)
        label = eal.load_asset(path) if eal.does_asset_exist(path) else None
        if label is None:
            factory = unreal.DataAssetFactory()
            factory.set_editor_property("data_asset_class", unreal.PrimaryAssetLabel)
            label = tools.create_asset(name, folder, unreal.PrimaryAssetLabel, factory)
        rules = label.get_editor_property("rules")
        rules.set_editor_property("chunk_id", chunk)
        rules.set_editor_property("priority", 5)
        rules.set_editor_property("apply_recursively", False)
        label.set_editor_property("rules", rules)
        label.set_editor_property("label_assets_in_my_directory", True)
        eal.save_loaded_asset(label, only_if_is_dirty=False)
        log(f"pakchunk{chunk}: {folder}")
log("FERTIG")
os.makedirs(os.path.dirname(LOG), exist_ok=True)
with open(LOG, "w", encoding="utf-8") as fh:
    fh.write("\n".join(lines) + "\n")
