"""Untersucht BP_Kellan (MetaHuman aus dem Game Animation Sample). Protokoll: game/Saved/Rundgang/kellan.log"""
import os
import unreal

lines = []
gen = unreal.load_object(None, "/Game/MetaHumans/Kellan/BP_Kellan.BP_Kellan_C")
lines.append(f"Klasse: {gen}")
cdo = unreal.get_default_object(gen)
lines.append(f"CDO: {cdo}")
# Komponenten über das Blueprint-Subsystem auslesen
bp = unreal.load_asset("/Game/MetaHumans/Kellan/BP_Kellan")
sub = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
handles = sub.k2_gather_subobject_data_for_blueprint(bp)
for h in handles:
    data = unreal.SubobjectDataBlueprintFunctionLibrary.get_data(h)
    obj = unreal.SubobjectDataBlueprintFunctionLibrary.get_object(data)
    name = unreal.SubobjectDataBlueprintFunctionLibrary.get_variable_name(data)
    info = f"{name}: {type(obj).__name__}"
    if isinstance(obj, unreal.SkeletalMeshComponent):
        try:
            mesh = obj.get_editor_property("skeletal_mesh_asset")
        except Exception:
            mesh = None
        info += f" mesh={mesh.get_path_name() if mesh else None}"
        info += f" animmode={obj.get_editor_property('animation_mode')}"
        ac = obj.get_editor_property("anim_class")
        info += f" animclass={ac.get_path_name() if ac else None}"
        try:
            pp = obj.get_editor_property("post_process_anim_blueprint") if False else None
        except Exception:
            pass
    lines.append(info)

path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "kellan.log")
with open(path, "w", encoding="utf-8") as f:
    f.write("\n".join(lines) + "\n")
