"""
Liest für die Gebietskarten (Aufgabe P2-16, PC 2) aus jeder Karte das echte Gelände aus:
  game/Saved/Karten/<gebiet>_hoehe.bin   – N × N Höhen in Metern (float32, little endian), Zeile für Zeile von y = −R bis +R, x = −R bis +R
  game/Saved/Karten/<gebiet>_baeume.json – Baumstandorte [x, y] in Metern (Wald-Instanzen und Kiefern)
Koordinaten in Bauplan-Metern relativ zur Gebietsmitte (Falkenrast: Dorfmitte). Danach zeichnet
tools/assets/gebietskarten_zeichnen.py die Karten. Aufruf über UnrealEditor-Cmd -run=pythonscript.
"""
import json
import os
import struct
import unreal

N = 400          # Rasterpunkte je Seite (≈ 5 m)
R = 1015.0       # halbe Kantenlänge in m
OUT = os.path.join(unreal.Paths.project_saved_dir(), "Karten")
GEBIETE = {
    "falkenrast": ("/Game/Portalis/Maps/Falkenrast", (2330.0, 2830.0)),
    "glutkessel": ("/Game/Portalis/Maps/Glutkessel", (0.0, 0.0)),
    "frostkamm": ("/Game/Portalis/Maps/Frostkamm", (0.0, 0.0)),
    "gruenschleier": ("/Game/Portalis/Maps/Gruenschleier", (0.0, 0.0)),
    "gezeitenbucht": ("/Game/Portalis/Maps/Gezeitenbucht", (0.0, 0.0)),
}
# Nur bestimmte Gebiete: Umgebungsvariable PORTALIS_KARTEN=gezeitenbucht,frostkamm
_nur = [g.strip() for g in os.environ.get("PORTALIS_KARTEN", "").split(",") if g.strip()]
if _nur:
    GEBIETE = {k: v for k, v in GEBIETE.items() if k in _nur}
os.makedirs(OUT, exist_ok=True)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
height = unreal.PortalisWorldBuilder.get_terrain_height
lines = []


def log(m):
    unreal.log("[Karten] " + m)
    lines.append(m)


for gid, (path, (cx, cy)) in GEBIETE.items():
    if not unreal.EditorAssetLibrary.does_asset_exist(path) or not level_sub.load_level(path):
        log(f"{gid}: Karte fehlt – übersprungen")
        continue
    vals = []
    lo, hi = 1e9, -1e9
    for j in range(N):
        y = -R + 2 * R * j / (N - 1)
        for i in range(N):
            x = -R + 2 * R * i / (N - 1)
            h = height(cx + x * 100.0, cy + y * 100.0)
            h = h / 100.0 if h > -1e8 else 0.0
            vals.append(h)
            lo, hi = min(lo, h), max(hi, h)
    with open(os.path.join(OUT, f"{gid}_hoehe.bin"), "wb") as f:
        f.write(struct.pack(f"<{len(vals)}f", *vals))
    trees = []
    for a in actor_sub.get_all_level_actors():
        label = a.get_actor_label()
        if label.startswith("Wald_"):
            for comp in a.get_components_by_class(unreal.InstancedStaticMeshComponent):
                for k in range(comp.get_instance_count()):
                    t = comp.get_instance_transform(k, True)
                    if isinstance(t, tuple):
                        t = t[-1]
                    loc = t.translation
                    trees.append([round((loc.x - cx) / 100.0, 1), round((loc.y - cy) / 100.0, 1)])
        elif label.endswith("_Krone0") and (label.startswith("Frostwald_") or label.startswith("Kiefern_")):
            loc = a.get_actor_location()
            trees.append([round((loc.x - cx) / 100.0, 1), round((loc.y - cy) / 100.0, 1)])
    with open(os.path.join(OUT, f"{gid}_baeume.json"), "w", encoding="utf-8") as f:
        json.dump(trees, f)
    log(f"{gid}: {N}×{N} Höhen {lo:.0f} bis {hi:.0f} m, {len(trees)} Bäume")
log("FERTIG")
with open(os.path.join(OUT, "export.log"), "w", encoding="utf-8") as f:
    f.write("\n".join(lines) + "\n")
