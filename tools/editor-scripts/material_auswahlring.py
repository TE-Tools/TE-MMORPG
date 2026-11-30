"""
Baut das Material für den Auswahlkreis unter dem Ziel: /Game/Portalis/Materialien/M_Portalis_Auswahlring
Unbeleuchtet, durchscheinend, leuchtender Ring mit weichem Schimmer nach innen.
Parameter: Farbe (Vektor), Helligkeit (Skalar).
Protokoll: game/Saved/Rundgang/auswahlring.log
"""
import os
import unreal

PATH = "/Game/Portalis/Materialien"
NAME = "M_Portalis_Auswahlring"
mel = unreal.MaterialEditingLibrary
lines = []

full = f"{PATH}/{NAME}"
if unreal.EditorAssetLibrary.does_asset_exist(full):
    mat = unreal.load_asset(full)
    mel.delete_all_material_expressions(mat)
else:
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(NAME, PATH, unreal.Material, unreal.MaterialFactoryNew())

mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property("two_sided", True)


def node(cls, x, y):
    return mel.create_material_expression(mat, cls, x, y)


uv = node(unreal.MaterialExpressionTextureCoordinate, -1200, 0)
center = node(unreal.MaterialExpressionConstant2Vector, -1200, 150)
center.set_editor_property("r", 0.5)
center.set_editor_property("g", 0.5)
dist = node(unreal.MaterialExpressionDistance, -1000, 50)
mel.connect_material_expressions(uv, "", dist, "A")
mel.connect_material_expressions(center, "", dist, "B")

# Ring: 1 - |d - 0.44| * 22, begrenzt auf 0..1
radius = node(unreal.MaterialExpressionConstant, -1000, 200)
radius.set_editor_property("r", 0.44)
sub = node(unreal.MaterialExpressionSubtract, -800, 50)
mel.connect_material_expressions(dist, "", sub, "A")
mel.connect_material_expressions(radius, "", sub, "B")
ab = node(unreal.MaterialExpressionAbs, -650, 50)
mel.connect_material_expressions(sub, "", ab, "")
sharp = node(unreal.MaterialExpressionMultiply, -500, 50)
sharp.set_editor_property("const_b", 22.0)
mel.connect_material_expressions(ab, "", sharp, "A")
one_minus = node(unreal.MaterialExpressionOneMinus, -350, 50)
mel.connect_material_expressions(sharp, "", one_minus, "")
ring = node(unreal.MaterialExpressionSaturate, -200, 50)
mel.connect_material_expressions(one_minus, "", ring, "")

# Schimmer nach innen: saturate((0.46 - d) * 2.2) * 0.25, außen 0
inner_r = node(unreal.MaterialExpressionConstant, -1000, 350)
inner_r.set_editor_property("r", 0.46)
sub2 = node(unreal.MaterialExpressionSubtract, -800, 300)
mel.connect_material_expressions(inner_r, "", sub2, "A")
mel.connect_material_expressions(dist, "", sub2, "B")
soft = node(unreal.MaterialExpressionMultiply, -650, 300)
soft.set_editor_property("const_b", 2.2)
mel.connect_material_expressions(sub2, "", soft, "A")
soft_sat = node(unreal.MaterialExpressionSaturate, -500, 300)
mel.connect_material_expressions(soft, "", soft_sat, "")
soft_scale = node(unreal.MaterialExpressionMultiply, -350, 300)
soft_scale.set_editor_property("const_b", 0.22)
mel.connect_material_expressions(soft_sat, "", soft_scale, "A")

opacity_add = node(unreal.MaterialExpressionAdd, -50, 150)
mel.connect_material_expressions(ring, "", opacity_add, "A")
mel.connect_material_expressions(soft_scale, "", opacity_add, "B")
opacity = node(unreal.MaterialExpressionSaturate, 100, 150)
mel.connect_material_expressions(opacity_add, "", opacity, "")

color = node(unreal.MaterialExpressionVectorParameter, -200, -250)
color.set_editor_property("parameter_name", "Farbe")
color.set_editor_property("default_value", unreal.LinearColor(1.0, 0.15, 0.08, 1.0))
bright = node(unreal.MaterialExpressionScalarParameter, -200, -100)
bright.set_editor_property("parameter_name", "Helligkeit")
bright.set_editor_property("default_value", 3.0)
emis = node(unreal.MaterialExpressionMultiply, 100, -200)
mel.connect_material_expressions(color, "", emis, "A")
mel.connect_material_expressions(bright, "", emis, "B")

mel.connect_material_property(emis, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
mel.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)
mel.recompile_material(mat)
unreal.EditorAssetLibrary.save_loaded_asset(mat, only_if_is_dirty=False)
lines.append(f"FERTIG: {full}")

path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "auswahlring.log")
with open(path, "w", encoding="utf-8") as f:
    f.write("\n".join(lines) + "\n")
