"""
Analyse der Karte Falkenrast: Wo stehen welche Modelle (Abstand zur Dorfmitte)?
Welche Parameter hat das Bodenmaterial? Protokoll: game/Saved/Rundgang/falkenrast_analyse.log
"""
import math
import os
import unreal

MAP = "/Game/Portalis/Maps/Falkenrast"
CENTER = (2330.0, 2830.0)
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "falkenrast_analyse.log")

unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(MAP)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()

ringe = {}
for a in actors:
    if not isinstance(a, unreal.StaticMeshActor):
        continue
    m = a.static_mesh_component.static_mesh
    name = m.get_name() if m else "?"
    l = a.get_actor_location()
    d = math.hypot(l.x - CENTER[0], l.y - CENTER[1]) / 100.0
    ringe.setdefault(name, []).append(d)
lines.append("Modell | Anzahl | Abstand zur Dorfmitte min/mittel/max (m)")
for name, ds in sorted(ringe.items(), key=lambda kv: -min(kv[1])):
    lines.append(f"{name} | {len(ds)} | {min(ds):.0f} / {sum(ds)/len(ds):.0f} / {max(ds):.0f}")

mat = unreal.load_asset("/Game/ElderboomVillage/Materials/M_LAndscapepaint")
lib = unreal.MaterialEditingLibrary
for kind, fn in [("Skalar", lib.get_scalar_parameter_names), ("Vektor", lib.get_vector_parameter_names),
                 ("Textur", lib.get_texture_parameter_names), ("Schalter", lib.get_static_switch_parameter_names)]:
    try:
        names = fn(mat)
        for n in names:
            if kind == "Skalar":
                v = lib.get_material_default_scalar_parameter_value(mat, n)
                lines.append(f"Material {kind}: {n} = {v}")
            else:
                lines.append(f"Material {kind}: {n}")
    except Exception as e:
        lines.append(f"Material {kind}: Fehler {e}")

with open(log_path, "w", encoding="utf-8") as f:
    f.write("\n".join(lines) + "\n")
