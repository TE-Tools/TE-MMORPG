"""
Vermisst das Gelände um den Startpunkt der Rundgang-Karte (Höhenraster per Lotlinie)
und listet die Landscape-Eigenschaften. Hilft, Orte für Wasser, Wege und Gebäude zu finden.
Protokoll: game/Saved/Rundgang/gelaende.log
"""
import os
import unreal

MAP = "/Game/Portalis/Maps/Rundgang_Falkenrast"
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "gelaende.log")


def log(m):
    lines.append(m)


unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(MAP)
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()

start = next(a for a in actors if isinstance(a, unreal.PlayerStart)).get_actor_location()
log(f"Start: {start.x:.0f} {start.y:.0f} {start.z:.0f}")

for a in actors:
    if isinstance(a, unreal.Landscape):
        o, e = a.get_actor_bounds(False)
        log(f"Landscape {a.get_name()} Mitte {o} Ausdehnung {e}")
        for prop in ["can_have_layers_content"]:
            try:
                log(f"  {prop} = {a.get_editor_property(prop)}")
            except Exception as ex:
                log(f"  {prop}: {ex}")

# Höhenraster 9 km x 9 km um den Start, 500 m Raster (Werte in Metern relativ zum Start)
STEP = 50000 / 100  # 500 m in cm
rows = []
for iy in range(-9, 10):
    row = []
    for ix in range(-9, 10):
        x, y = start.x + ix * 50000 / 10, start.y + iy * 50000 / 10
        hit = unreal.SystemLibrary.line_trace_single(
            world, unreal.Vector(x, y, 200000), unreal.Vector(x, y, -200000),
            unreal.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], unreal.DrawDebugTrace.NONE, True)
        if hit:
            t = hit.to_tuple()
            z = t[4].z
            name = t[9].get_name() if t[9] else "?"
            row.append(f"{(z - start.z) / 100:6.0f}{'L' if 'Landscape' in name else ' '}")
        else:
            row.append("     --")
    rows.append(" ".join(row))
log("Höhenraster (m relativ zum Start, Schritt 50 m, X nach rechts, Y nach unten, L = Gelände):")
lines.extend(rows)

with open(log_path, "w", encoding="utf-8") as f:
    f.write("\n".join(lines) + "\n")
