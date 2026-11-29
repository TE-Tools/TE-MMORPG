"""
Bestandsaufnahme der Rundgang-Karte: welche Modelle wo stehen, wie groß sie sind,
welches Material das Gelände hat. Protokoll: game/Saved/Rundgang/inventur.log
"""
import os
import unreal

MAP = "/Game/Portalis/Maps/Rundgang_Falkenrast"
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "inventur.log")

unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(MAP)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
start = next(a for a in actors if isinstance(a, unreal.PlayerStart)).get_actor_location()
lines.append(f"Start {start}")

per_mesh = {}
minx = miny = 1e12
maxx = maxy = -1e12
for a in actors:
    if isinstance(a, unreal.Landscape):
        mat = a.get_editor_property("landscape_material")
        lines.append(f"Landscape-Material: {mat.get_path_name() if mat else None}")
        try:
            infos = a.get_editor_property("editor_layer_settings")
            lines.append(f"Landscape-Layer: {[i.layer_info_obj.get_name() for i in infos if i.layer_info_obj]}")
        except Exception as e:
            lines.append(f"Layer: {e}")
        continue
    if not isinstance(a, unreal.StaticMeshActor):
        o, e = a.get_actor_bounds(False)
        lines.append(f"Sonstiges: {a.get_class().get_name()} {a.get_actor_label()} bei {o.x:.0f},{o.y:.0f},{o.z:.0f} Größe {e.x:.0f},{e.y:.0f},{e.z:.0f}")
        continue
    comp = a.static_mesh_component
    mesh = comp.static_mesh
    name = mesh.get_name() if mesh else "?"
    o, e = a.get_actor_bounds(False)
    d = per_mesh.setdefault(name, {"n": 0, "maxext": 0, "far": 0})
    d["n"] += 1
    d["maxext"] = max(d["maxext"], e.x, e.y, e.z)
    dist = ((o.x - start.x) ** 2 + (o.y - start.y) ** 2) ** 0.5
    d["far"] = max(d["far"], dist)
    if e.x < 3000 and e.y < 3000:
        minx, miny = min(minx, o.x), min(miny, o.y)
        maxx, maxy = max(maxx, o.x), max(maxy, o.y)

lines.append(f"Ausdehnung der normalen Objekte: x {minx:.0f}..{maxx:.0f}, y {miny:.0f}..{maxy:.0f}")
lines.append("Modell | Anzahl | größte Ausdehnung (cm) | weiteste Entfernung vom Start (cm)")
for name, d in sorted(per_mesh.items(), key=lambda kv: -kv[1]["maxext"]):
    lines.append(f"{name} | {d['n']} | {d['maxext']:.0f} | {d['far']:.0f}")

for a in actors:
    if isinstance(a, unreal.InstancedFoliageActor):
        for comp in a.get_components_by_class(unreal.InstancedStaticMeshComponent):
            m = comp.static_mesh
            lines.append(f"Foliage: {m.get_name() if m else '?'} x {comp.get_instance_count()}")

with open(log_path, "w", encoding="utf-8") as f:
    f.write("\n".join(lines) + "\n")
