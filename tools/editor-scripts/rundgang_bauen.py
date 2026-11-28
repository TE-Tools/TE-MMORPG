"""
Baut die Karte für den „Ersten Rundgang“ (E20).

Läuft ohne Fenster im Editor:
  UnrealEditor-Cmd.exe <Portalis.uproject> -run=pythonscript -script="<dieses Skript>" -unattended -nosplash

Schritte:
 1. Kopiert die Dorf-Karte aus ElderBoom Hollow nach /Game/Portalis/Maps/Rundgang_Falkenrast
    (das Original bleibt unverändert, so können wir die Fab-Pakete jederzeit neu einspielen).
 2. Setzt in der Kopie den Spielmodus des Game Animation Sample (Figur mit Motion Matching).
 3. Sorgt für genau einen Startpunkt (PlayerStart).
 4. Speichert und schreibt ein Protokoll nach game/Saved/Rundgang/rundgang_bauen.log.
"""
import os
import unreal

SRC_MAP = "/Game/ElderboomVillage/Maps/L_ElderboomVillage"
DST_MAP = "/Game/Portalis/Maps/Rundgang_Falkenrast"
GAME_MODE = "/Game/Blueprints/GM_Sandbox.GM_Sandbox_C"

log_dir = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang")
os.makedirs(log_dir, exist_ok=True)
log_lines = []


def log(msg):
    unreal.log("[Rundgang] " + msg)
    log_lines.append(msg)


assets = unreal.EditorAssetLibrary
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor_sub = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)

try:
    if not assets.does_asset_exist(SRC_MAP):
        raise RuntimeError(f"Quellkarte fehlt: {SRC_MAP} – erst tools/assets/fab-sync.ps1 ausführen")

    if assets.does_asset_exist(DST_MAP):
        log(f"Karte {DST_MAP} gibt es schon, sie wird weiterverwendet")
    else:
        if not assets.duplicate_asset(SRC_MAP, DST_MAP):
            raise RuntimeError("Kopieren der Karte fehlgeschlagen")
        log(f"Karte kopiert: {SRC_MAP} -> {DST_MAP}")

    if not level_sub.load_level(DST_MAP):
        raise RuntimeError("Karte ließ sich nicht öffnen")
    world = editor_sub.get_editor_world()

    gm_class = unreal.load_class(None, GAME_MODE)
    if gm_class is None:
        raise RuntimeError(f"Spielmodus nicht gefunden: {GAME_MODE}")
    world.get_world_settings().set_editor_property("default_game_mode", gm_class)
    log(f"Spielmodus gesetzt: {GAME_MODE}")

    actors = actor_sub.get_all_level_actors()
    starts = [a for a in actors if isinstance(a, unreal.PlayerStart)]
    log(f"Startpunkte gefunden: {len(starts)}")
    for a in starts:
        loc = a.get_actor_location()
        log(f"  {a.get_actor_label()} bei x={loc.x:.0f} y={loc.y:.0f} z={loc.z:.0f}")
    if not starts:
        # Notfall: über die Mitte aller Objekte stellen und nach unten auf den Boden loten
        locs = [a.get_actor_location() for a in actors if isinstance(a, unreal.StaticMeshActor)]
        cx = sum(l.x for l in locs) / max(len(locs), 1)
        cy = sum(l.y for l in locs) / max(len(locs), 1)
        hit = unreal.SystemLibrary.line_trace_single(
            world, unreal.Vector(cx, cy, 100000), unreal.Vector(cx, cy, -100000),
            unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], unreal.DrawDebugTrace.NONE, True)
        z = hit.to_tuple()[4].z + 120 if hit else 500
        ps = actor_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(cx, cy, z))
        ps.set_actor_label("PlayerStart_Rundgang")
        log(f"Startpunkt neu gesetzt bei x={cx:.0f} y={cy:.0f} z={z:.0f}")

    # Kleine Bestandsaufnahme für die Rückmeldung an Thomas
    kinds = {}
    for a in actor_sub.get_all_level_actors():
        n = a.get_class().get_name()
        kinds[n] = kinds.get(n, 0) + 1
    for n, c in sorted(kinds.items(), key=lambda x: -x[1])[:25]:
        log(f"  {c:5d} x {n}")

    if not level_sub.save_current_level():
        raise RuntimeError("Speichern fehlgeschlagen")
    log("Gespeichert. FERTIG")
except Exception as e:  # Fehler sichtbar ins Protokoll
    log(f"FEHLER: {e}")
    raise
finally:
    with open(os.path.join(log_dir, "rundgang_bauen.log"), "w", encoding="utf-8") as f:
        f.write("\n".join(log_lines) + "\n")
