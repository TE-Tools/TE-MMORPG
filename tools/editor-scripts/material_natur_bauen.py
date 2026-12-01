"""
Legt M_Portalis_Instanzfarbe an: ein einfaches, beidseitiges Material, dessen Farbe und Leuchten je Instanz
gesetzt werden (Werte 0–2: Rot, Grün, Blau; Wert 3: Leuchten). Genutzt von PortalisNature.cpp für Blumenwiesen,
Riesenblumen, Schmetterlinge und Feen im Grünschleier (Thomas 01.12.: „Blumen richtig kitschig, Feen, Schmetterlinge“).
Aufruf über gruenschleier_bauen.ps1 oder einzeln:
  UnrealEditor-Cmd Portalis.uproject -run=pythonscript -script=tools/editor-scripts/material_natur_bauen.py
"""
import os
import unreal

MAT_DIR = "/Game/Portalis/Materialien"
NAME = "M_Portalis_Instanzfarbe"
lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "material_natur.log")


def log(m):
    unreal.log("[Natur] " + m)
    lines.append(m)


try:
    path = f"{MAT_DIR}/{NAME}"
    if eal.does_asset_exist(path):
        mat = unreal.load_asset(path)
        lib.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset(NAME, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("used_with_instanced_static_meshes", True)

    def expr(cls, x, y):
        return lib.create_material_expression(mat, cls, x, y)

    rgb = expr(unreal.MaterialExpressionPerInstanceCustomData3Vector, -600, 0)
    rgb.set_editor_property("data_index", 0)
    glow = expr(unreal.MaterialExpressionPerInstanceCustomData, -600, 200)
    glow.set_editor_property("data_index", 3)
    lib.connect_material_property(rgb, "", unreal.MaterialProperty.MP_BASE_COLOR)
    emi = expr(unreal.MaterialExpressionMultiply, -300, 150)
    lib.connect_material_expressions(rgb, "", emi, "A")
    lib.connect_material_expressions(glow, "", emi, "B")
    lib.connect_material_property(emi, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    rough = expr(unreal.MaterialExpressionConstant, -300, 300)
    rough.set_editor_property("r", 0.55)
    lib.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log(f"{NAME} angelegt. FERTIG")
except Exception as e:
    log(f"FEHLER: {e}")
    raise
finally:
    os.makedirs(os.path.dirname(log_path), exist_ok=True)
    with open(log_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
