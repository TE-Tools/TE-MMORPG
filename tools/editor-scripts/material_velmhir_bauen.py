"""
Materialien für Velmhir und die Questorte im Frostkamm (Aufgabe P2-14, PC 2):
  M_Portalis_Frostfels   – kalter grauer Stein, Textur weltbezogen (Poly Haven rock_face_04, CC0), leicht bläulich
  M_Portalis_Schneedach  – Schnee auf Dächern und Simsen (Poly Haven snow_02, weltbezogen)
  M_Portalis_Eisfenster  – Fenster und Laternen mit blauem Eislicht (leuchtet)
  M_Portalis_Tuch        – Zeltplanen und Marktdächer (graublaues Tuch)
Braucht vorher material_boden_bauen.py mit PORTALIS_BODEN_SET=frost (importiert T_rock_face_04_*, T_snow_02_*).
Protokoll: game/Saved/Rundgang/material_velmhir.log
"""
import os
import unreal

MAT_DIR = "/Game/Portalis/Materialien"
TEX = "/Game/Portalis/Texturen/Boden"
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "material_velmhir.log")


def log(m):
    unreal.log("[Velmhir] " + m)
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


def world_aligned(name, tex_name, tint, size_cm, rough_mul=1.0):
    """Material mit weltbezogener Textur (Würfel-Projektion) – passt auf beliebig skalierte Grundformen."""
    mat = new_mat(name)

    def expr(cls, x, y, **props):
        e = lib.create_material_expression(mat, cls, x, y)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(a, out, b, inp):
        if not lib.connect_material_expressions(a, out, b, inp):
            log(f"WARNUNG: {name}: {a.get_name()}.{out} -> {b.get_name()}.{inp}")

    func = unreal.load_asset("/Engine/Functions/Engine_MaterialFunctions01/Texturing/WorldAlignedTexture")
    size = expr(unreal.MaterialExpressionConstant3Vector, -900, 300, constant=unreal.LinearColor(size_cm, size_cm, size_cm, 1.0))
    outs = {}
    for i, kind in enumerate(("diff", "arm")):
        tobj = expr(unreal.MaterialExpressionTextureObject, -900, -300 + 250 * i, texture=unreal.load_asset(f"{TEX}/T_{tex_name}_{kind}"))
        call = expr(unreal.MaterialExpressionMaterialFunctionCall, -600, -300 + 250 * i)
        call.set_editor_property("material_function", func)
        link(tobj, "", call, "TextureObject")
        link(size, "", call, "TextureSize")
        outs[kind] = call
    t = expr(unreal.MaterialExpressionConstant3Vector, -500, -450, constant=unreal.LinearColor(*tint, 1.0))
    col = expr(unreal.MaterialExpressionMultiply, -300, -300)
    link(outs["diff"], "XYZ Texture", col, "A")
    link(t, "", col, "B")
    lib.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = expr(unreal.MaterialExpressionComponentMask, -300, 200, r=False, g=True, b=False, a=False)
    link(outs["arm"], "XYZ Texture", rough, "")
    rm = expr(unreal.MaterialExpressionMultiply, -150, 200, const_b=rough_mul)
    link(rough, "", rm, "A")
    lib.connect_material_property(rm, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log(f"{name} gebaut ({tex_name})")


def flat(name, base, emissive=None, rough=0.8):
    mat = new_mat(name)
    b = lib.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -400, -200)
    b.set_editor_property("constant", unreal.LinearColor(*base, 1.0))
    lib.connect_material_property(b, "", unreal.MaterialProperty.MP_BASE_COLOR)
    if emissive:
        e = lib.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -400, 0)
        e.set_editor_property("constant", unreal.LinearColor(*emissive, 1.0))
        lib.connect_material_property(e, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    r = lib.create_material_expression(mat, unreal.MaterialExpressionConstant, -400, 200)
    r.set_editor_property("r", rough)
    lib.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log(f"{name} gebaut")


try:
    world_aligned("M_Portalis_Frostfels", "rock_face_04", (0.62, 0.67, 0.74), 320.0)
    world_aligned("M_Portalis_Schneedach", "snow_02", (0.95, 0.97, 1.0), 260.0)
    flat("M_Portalis_Eisfenster", (0.15, 0.32, 0.45), emissive=(1.1, 3.0, 6.5), rough=0.2)
    flat("M_Portalis_Tuch", (0.16, 0.22, 0.30), rough=0.9)
    log("FERTIG")
except Exception as e:
    log(f"FEHLER: {e}")
    raise
finally:
    os.makedirs(os.path.dirname(log_path), exist_ok=True)
    with open(log_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
