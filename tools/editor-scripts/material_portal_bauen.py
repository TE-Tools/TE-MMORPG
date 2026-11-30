"""
Baut das Portal-Material M_Portalis_Portal: rundes Fenster, in dem die Zielwelt schimmert (Bild als Parameter „Ziel“),
leicht wabernd, mit leuchtendem Rand (Parameter „Rand“). Ohne Fremdtexturen.
Protokoll: game/Saved/Rundgang/material_portal.log
"""
import os
import unreal

MAT_DIR = "/Game/Portalis/Materialien"
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "material_portal.log")


def log(m):
    unreal.log("[Portal] " + m)
    lines.append(m)


tools = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary

try:
    path = f"{MAT_DIR}/M_Portalis_Portal"
    if eal.does_asset_exist(path):
        mat = unreal.load_asset(path)
        lib.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset("M_Portalis_Portal", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)

    def expr(cls, x, y, **props):
        e = lib.create_material_expression(mat, cls, x, y)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(a, out, b, inp):
        if not lib.connect_material_expressions(a, out, b, inp):
            log(f"WARNUNG: {a.get_name()}.{out} -> {b.get_name()}.{inp}")

    uv = expr(unreal.MaterialExpressionTextureCoordinate, -2000, 0)
    time = expr(unreal.MaterialExpressionTime, -2000, 300)
    u = expr(unreal.MaterialExpressionComponentMask, -1800, -100, r=True, g=False, b=False, a=False)
    v = expr(unreal.MaterialExpressionComponentMask, -1800, 100, r=False, g=True, b=False, a=False)
    link(uv, "", u, ""); link(uv, "", v, "")

    # Wabern: u += sin(t*1.7 + v*13)*0.012, v += sin(t*1.3 + u*11)*0.012
    def wave(src, other, speed, freq, x, y):
        a = expr(unreal.MaterialExpressionMultiply, x, y, const_b=speed)
        link(time, "", a, "A")
        b = expr(unreal.MaterialExpressionMultiply, x, y + 120, const_b=freq)
        link(other, "", b, "A")
        c = expr(unreal.MaterialExpressionAdd, x + 150, y + 60)
        link(a, "", c, "A"); link(b, "", c, "B")
        s = expr(unreal.MaterialExpressionSine, x + 300, y + 60)
        link(c, "", s, "")
        m = expr(unreal.MaterialExpressionMultiply, x + 450, y + 60, const_b=0.012)
        link(s, "", m, "A")
        r = expr(unreal.MaterialExpressionAdd, x + 600, y + 60)
        link(src, "", r, "A"); link(m, "", r, "B")
        return r
    u2 = wave(u, v, 1.7, 13.0, -1600, -300)
    v2 = wave(v, u, 1.3, 11.0, -1600, 300)
    uv2 = expr(unreal.MaterialExpressionAppendVector, -800, 0)
    # Die Fläche steht hochkant (gedreht): Bild-Achsen tauschen, damit oben oben ist
    flip = expr(unreal.MaterialExpressionOneMinus, -900, -200)
    link(u2, "", flip, "")
    link(v2, "", uv2, "A"); link(flip, "", uv2, "B")

    tex = expr(unreal.MaterialExpressionTextureSampleParameter2D, -600, 0, parameter_name="Ziel",
               texture=unreal.load_asset("/Engine/EngineResources/DefaultTexture"))
    link(uv2, "", tex, "UVs")
    bright = expr(unreal.MaterialExpressionMultiply, -300, 0, const_b=1.6)
    link(tex, "RGB", bright, "A")

    # Abstand zur Mitte → runde Maske und Rand
    center = expr(unreal.MaterialExpressionConstant2Vector, -1800, 600, r=0.5, g=0.5)
    dist = expr(unreal.MaterialExpressionDistance, -1600, 600)
    link(uv, "", dist, "A"); link(center, "", dist, "B")
    mask = expr(unreal.MaterialExpressionOneMinus, -1400, 700)
    sub = expr(unreal.MaterialExpressionMultiply, -1500, 750, const_b=2.0)   # 0 in der Mitte … 1 am Rand
    link(dist, "", sub, "A")
    link(sub, "", mask, "")
    rim_a = expr(unreal.MaterialExpressionSubtract, -1300, 600, const_b=0.80)
    link(sub, "", rim_a, "A")
    rim_b = expr(unreal.MaterialExpressionMultiply, -1150, 600, const_b=5.0)
    link(rim_a, "", rim_b, "A")
    rim = expr(unreal.MaterialExpressionSaturate, -1000, 600)
    link(rim_b, "", rim, "")
    rim_pow = expr(unreal.MaterialExpressionPower, -850, 600, const_exponent=1.5)
    link(rim, "", rim_pow, "Base")
    # Pulsieren des Randes
    ps = expr(unreal.MaterialExpressionMultiply, -1150, 900, const_b=3.0)
    link(time, "", ps, "A")
    pss = expr(unreal.MaterialExpressionSine, -1000, 900)
    link(ps, "", pss, "")
    psm = expr(unreal.MaterialExpressionMultiply, -850, 900, const_b=0.25)
    link(pss, "", psm, "A")
    psa = expr(unreal.MaterialExpressionAdd, -700, 900, const_b=1.0)
    link(psm, "", psa, "A")

    rim_col = expr(unreal.MaterialExpressionVectorParameter, -700, 450, parameter_name="Rand",
                   default_value=unreal.LinearColor(1.0, 0.45, 0.1, 1.0))
    rim_e = expr(unreal.MaterialExpressionMultiply, -450, 500, const_b=2.5)
    link(rim_col, "", rim_e, "A")
    rim_e2 = expr(unreal.MaterialExpressionMultiply, -300, 600)
    link(rim_e, "", rim_e2, "A"); link(psa, "", rim_e2, "B")
    emis = expr(unreal.MaterialExpressionLinearInterpolate, 0, 200)
    link(bright, "", emis, "A"); link(rim_e2, "", emis, "B"); link(rim_pow, "", emis, "Alpha")

    # Öffnen/Schließen: Parameter „Offen“ 0…1 skaliert die Maske
    open_p = expr(unreal.MaterialExpressionScalarParameter, -1400, 1000, parameter_name="Offen", default_value=1.0)
    opa = expr(unreal.MaterialExpressionSubtract, -1150, 1050)
    link(open_p, "", opa, "A"); link(sub, "", opa, "B")

    lib.connect_material_property(emis, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.connect_material_property(opa, "", unreal.MaterialProperty.MP_OPACITY_MASK)
    mat.set_editor_property("opacity_mask_clip_value", 0.001)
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
