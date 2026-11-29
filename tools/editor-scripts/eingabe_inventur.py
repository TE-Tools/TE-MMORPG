"""
Listet die Tastenbelegung (IMC_Sandbox) des Game Animation Sample und die Eingabe-Aktionen.
Protokoll: game/Saved/Rundgang/eingabe.log
"""
import os
import unreal

lines = []
imc = unreal.load_asset("/Game/Input/IMC_Sandbox")
for m in imc.get_editor_property("default_key_mappings").get_editor_property("mappings"):
    act = m.get_editor_property("action")
    key = m.get_editor_property("key")
    mods = [type(x).__name__ for x in (m.get_editor_property("modifiers") or [])]
    trig = [type(x).__name__ for x in (m.get_editor_property("triggers") or [])]
    lines.append(f"{act.get_name() if act else '-'}\t{key.get_editor_property('key_name')}\t{mods}\t{trig}")
for name in ("IA_Move", "IA_Look", "IA_Jump", "IA_Interact", "IA_Sprint", "IA_Walk", "IA_Strafe"):
    a = unreal.load_asset("/Game/Input/" + name)
    lines.append(f"## {name}: value_type={a.get_editor_property('value_type')} consume={a.get_editor_property('consume_input')}")
path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "eingabe.log")
with open(path, "w", encoding="utf-8") as f:
    f.write("\n".join(lines) + "\n")
