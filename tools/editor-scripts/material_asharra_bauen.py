"""
Materialien für die Häuser von Asharra (Glutkessel):
  M_Portalis_Basalt      – dunkler Basalt, Textur weltbezogen (passt auf jede Würfel-/Kugelgröße), Poly Haven dark_rock (CC0)
  M_Portalis_Glutfenster – Fenster ohne Glas, aus denen Glutlicht fällt (leuchtet)
  M_Portalis_Dunkel      – Türöffnungen (Vorhänge aus Metallketten folgen später)
Braucht vorher material_boden_bauen.py mit PORTALIS_BODEN_SET=glut (importiert T_dark_rock_*).
Protokoll: game/Saved/Rundgang/material_asharra.log
"""
import os
import unreal

MAT_DIR = "/Game/Portalis/Materialien"
TEX = "/Game/Portalis/Texturen/Boden"
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "material_asharra.log")


def log(m):
    unreal.log("[Asharra] " + m)
    lines.append(m)


tools = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary


def new_mat(name):
    path = f"{MAT_DIR}/{name}"
    if eal.does_asset_exist(path):
        m = unreal.load_asset(path)
        lib.delete_all_material_expressions(m)
        return m
    return tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())


try:
    # --- Basalt: weltbezogene Textur (Würfel-Projektion) ---
    mat = new_mat("M_Portalis_Basalt")

    def expr(cls, x, y, **props):
        e = lib.create_material_expression(mat, cls, x, y)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(a, out, b, inp):
        if not lib.connect_material_expressions(a, out, b, inp):
            log(f"WARNUNG: {a.get_name()}.{out} -> {b.get_name()}.{inp}")

    func = unreal.load_asset("/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedTexture")
    size = expr(unreal.MaterialExpressionConstant3Vector, -900, 300, constant=unreal.LinearColor(260.0, 260.0, 260.0, 1.0))
    outs = {}
    for i, kind in enumerate(("diff", "nor", "arm")):
        tobj = expr(unreal.MaterialExpressionTextureObject, -900, -300 + 250 * i, texture=unreal.load_asset(f"{TEX}/T_dark_rock_{kind}"))
        call = expr(unreal.MaterialExpressionMaterialFunctionCall, -600, -300 + 250 * i)
        call.set_editor_property("material_function", func)
        link(tobj, "", call, "TextureObject")
        link(size, "", call, "TextureSize")
        outs[kind] = call
    dark = expr(unreal.MaterialExpressionMultiply, -300, -300, const_b=0.55)
    link(outs["diff"], "XYZ Texture", dark, "A")
    lib.connect_material_property(dark, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = expr(unreal.MaterialExpressionComponentMask, -300, 200, r=False, g=True, b=False, a=False)
    link(outs["arm"], "XYZ Texture", rough, "")
    lib.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log("M_Portalis_Basalt gebaut")

    # --- Glutfenster ---
    mat = new_mat("M_Portalis_Glutfenster")
    c = lib.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -400, 0)
    c.set_editor_property("constant", unreal.LinearColor(9.0, 2.6, 0.45, 1.0))
    base = lib.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -400, -200)
    base.set_editor_property("constant", unreal.LinearColor(0.3, 0.08, 0.02, 1.0))
    lib.connect_material_property(c, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log("M_Portalis_Glutfenster gebaut")

    # --- Dunkle Öffnung ---
    mat = new_mat("M_Portalis_Dunkel")
    c = lib.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -400, 0)
    c.set_editor_property("constant", unreal.LinearColor(0.012, 0.009, 0.008, 1.0))
    r = lib.create_material_expression(mat, unreal.MaterialExpressionConstant, -400, 200)
    r.set_editor_property("r", 1.0)
    lib.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log("M_Portalis_Dunkel gebaut")

    # --- Obsidian: schwarzes Vulkanglas, fast spiegelnd, mit schwachem Glutschimmer von unten ---
    mat = new_mat("M_Portalis_Obsidian")
    c = lib.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -400, 0)
    c.set_editor_property("constant", unreal.LinearColor(0.004, 0.0035, 0.005, 1.0))
    r = lib.create_material_expression(mat, unreal.MaterialExpressionConstant, -400, 150)
    r.set_editor_property("r", 0.32)
    s = lib.create_material_expression(mat, unreal.MaterialExpressionConstant, -400, 250)
    s.set_editor_property("r", 0.08)
    e = lib.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -400, 350)
    e.set_editor_property("constant", unreal.LinearColor(0.025, 0.006, 0.001, 1.0))
    lib.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.connect_material_property(s, "", unreal.MaterialProperty.MP_SPECULAR)
    lib.connect_material_property(e, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log("M_Portalis_Obsidian gebaut")
    log("FERTIG")
except Exception as e:
    log(f"FEHLER: {e}")
    raise
finally:
    os.makedirs(os.path.dirname(log_path), exist_ok=True)
    with open(log_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
