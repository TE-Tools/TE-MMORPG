"""
Baut die Haut des Feuervolks M_Portalis_Ezhari_Haut (docs/design/VOELKER-AUSSEHEN.md):
„Glut unter einer Haut aus dunkler, rissiger Asche. Durch die Risse scheint Licht.“
Risse hängen am Körper (Position vor der Verformung), pulsieren langsam. Ohne Fremdtexturen.
Parameter für später (Charaktererstellung): RissFarbe, Glut (Helligkeit), HautFarbe.
Protokoll: game/Saved/Rundgang/material_ezhari.log
"""
import os
import unreal

MAT_DIR = "/Game/Portalis/Materialien"
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "material_ezhari.log")


def log(m):
    unreal.log("[Ezhari] " + m)
    lines.append(m)


tools = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary

try:
    path = f"{MAT_DIR}/M_Portalis_Ezhari_Haut"
    if eal.does_asset_exist(path):
        mat = unreal.load_asset(path)
        lib.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset("M_Portalis_Ezhari_Haut", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("used_with_skeletal_mesh", True)
    mat.set_editor_property("used_with_morph_targets", True)   # Figuren mit Morph-Zielen (MetaHuman/Echo): sonst weißes Ersatzmaterial (PC 2, 02.12.)

    def expr(cls, x, y, **props):
        e = lib.create_material_expression(mat, cls, x, y)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(a, out, b, inp):
        if not lib.connect_material_expressions(a, out, b, inp):
            log(f"WARNUNG: {a.get_name()}.{out} -> {b.get_name()}.{inp}")

    pos = expr(unreal.MaterialExpressionPreSkinnedPosition, -1800, 0)
    # Rissnetz: Betrag von Rauschen nahe 0 = feine Linie (zwei Größen übereinander)
    n1 = expr(unreal.MaterialExpressionNoise, -1500, -100, scale=0.06, levels=3, output_min=-1.0, output_max=1.0, quality=1)
    n2 = expr(unreal.MaterialExpressionNoise, -1500, 200, scale=0.17, levels=2, output_min=-1.0, output_max=1.0, quality=1)
    # Körperposition gibt es nur im Vertex-Shader: über einen Interpolator an die Pixel weiterreichen
    interp = expr(unreal.MaterialExpressionVertexInterpolator, -1650, 0)
    link(pos, "", interp, "")
    link(interp, "", n1, ""); link(interp, "", n2, "")
    cracks = []
    for i, (n, width) in enumerate(((n1, 9.0), (n2, 14.0))):
        a = expr(unreal.MaterialExpressionAbs, -1250, -100 + 300 * i)
        link(n, "", a, "")
        m = expr(unreal.MaterialExpressionMultiply, -1100, -100 + 300 * i, const_b=width)
        link(a, "", m, "A")
        inv = expr(unreal.MaterialExpressionOneMinus, -950, -100 + 300 * i)
        link(m, "", inv, "")
        sat = expr(unreal.MaterialExpressionSaturate, -800, -100 + 300 * i)
        link(inv, "", sat, "")
        cracks.append(sat)
    both = expr(unreal.MaterialExpressionMax, -650, 50)
    link(cracks[0], "", both, "A"); link(cracks[1], "", both, "B")
    sharp = expr(unreal.MaterialExpressionPower, -500, 50, const_exponent=2.2)
    link(both, "", sharp, "Base")

    # langsames Pulsieren (Atem der Glut)
    time = expr(unreal.MaterialExpressionTime, -800, 450)
    speed = expr(unreal.MaterialExpressionMultiply, -650, 450, const_b=1.6)
    link(time, "", speed, "A")
    sine = expr(unreal.MaterialExpressionSine, -500, 450)
    link(speed, "", sine, "")
    pulse = expr(unreal.MaterialExpressionMultiply, -350, 450, const_b=0.18)
    link(sine, "", pulse, "A")
    pulse1 = expr(unreal.MaterialExpressionAdd, -200, 450, const_b=1.0)
    link(pulse, "", pulse1, "A")

    crack_col = expr(unreal.MaterialExpressionVectorParameter, -350, 150, parameter_name="RissFarbe",
                     default_value=unreal.LinearColor(1.0, 0.32, 0.04, 1.0))
    glow = expr(unreal.MaterialExpressionScalarParameter, -350, 300, parameter_name="Glut", default_value=9.0)
    e1 = expr(unreal.MaterialExpressionMultiply, -100, 100)
    link(crack_col, "", e1, "A"); link(sharp, "", e1, "B")
    e2 = expr(unreal.MaterialExpressionMultiply, 50, 150)
    link(e1, "", e2, "A"); link(glow, "", e2, "B")
    e3 = expr(unreal.MaterialExpressionMultiply, 200, 200)
    link(e2, "", e3, "A"); link(pulse1, "", e3, "B")

    skin = expr(unreal.MaterialExpressionVectorParameter, -350, -300, parameter_name="HautFarbe",
                default_value=unreal.LinearColor(0.035, 0.03, 0.028, 1.0))
    ember = expr(unreal.MaterialExpressionConstant3Vector, -350, -150, constant=unreal.LinearColor(0.5, 0.12, 0.02, 1.0))
    base = expr(unreal.MaterialExpressionLinearInterpolate, 0, -250)
    link(skin, "", base, "A"); link(ember, "", base, "B"); link(sharp, "", base, "Alpha")
    rough = expr(unreal.MaterialExpressionLinearInterpolate, 0, 450, const_a=0.9, const_b=0.5)
    link(sharp, "", rough, "Alpha")

    lib.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(e3, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log(f"Material gebaut: {path}")
    log("FERTIG")
except Exception as e:
    log(f"FEHLER: {e}")
    raise
finally:
    os.makedirs(os.path.dirname(log_path), exist_ok=True)
    with open(log_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
