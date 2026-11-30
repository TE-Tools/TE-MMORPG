"""Listet die Figuren-Auswahl (VisualOverrides) aus GM_Sandbox mit Index für DDCvar.VisualOverride.
Protokoll: game/Saved/Rundgang/figuren.log"""
import os
import unreal

lines = []
gm = unreal.load_object(None, "/Game/Blueprints/GM_Sandbox.GM_Sandbox_C")
cdo = unreal.get_default_object(gm)
for prop in ("VisualOverrides", "VisualOverrides_Soft", "VisualOverridesList"):
    try:
        val = cdo.get_editor_property(prop)
        lines.append(f"{prop}: {len(val)} Einträge")
        for i, v in enumerate(val):
            lines.append(f"  [{i}] {v}")
    except Exception as e:
        lines.append(f"{prop}: {e}")
out = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "figuren.log")
os.makedirs(os.path.dirname(out), exist_ok=True)
with open(out, "w", encoding="utf-8") as f:
    f.write("\n".join(lines))
