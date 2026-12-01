"""
Baut die Materialien für den Frostkamm (docs/design/STARTGEBIETE.md, Aufgabe P2-14) – ohne Fremdtexturen:
 - M_Portalis_Eis: blaues Gletschereis, oben (flache Seiten) weißlich bereift, an den Seiten tiefblau,
   Wolken aus eingeschlossener Luft und feine Risse, leichtes blaues Eigenleuchten (nachts sichtbar).
   Muster in Weltkoordinaten → passt auf beliebig skalierte Grundformen.
 - M_Portalis_Gletscherwasser: dunkles, klares Bergwasser mit spiegelnder Oberfläche und leichter Bewegung.
Protokoll: game/Saved/Rundgang/material_eis.log
"""
import os
import unreal

MAT_DIR = "/Game/Portalis/Materialien"
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "material_eis.log")


def log(m):
    unreal.log("[Eis] " + m)
    lines.append(m)


tools = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary


def new_material(name):
    path = f"{MAT_DIR}/{name}"
    if eal.does_asset_exist(path):
        mat = unreal.load_asset(path)
        lib.delete_all_material_expressions(mat)   # neu aufbauen, Verweise bleiben gültig
    else:
        mat = tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    return mat, path


def helpers(mat):
    def expr(cls, x, y, **props):
        e = lib.create_material_expression(mat, cls, x, y)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(a, out, b, inp):
        if not lib.connect_material_expressions(a, out, b, inp):
            log(f"WARNUNG: Verbindung {a.get_name()}.{out} -> {b.get_name()}.{inp} fehlgeschlagen")
    return expr, link


def vec(r, g, b):
    return unreal.LinearColor(r, g, b, 1.0)


try:
    # ---------- Eis ----------
    mat, path = new_material("M_Portalis_Eis")
    expr, link = helpers(mat)
    wp = expr(unreal.MaterialExpressionWorldPosition, -1800, 0)
    clouds = expr(unreal.MaterialExpressionNoise, -1500, -200, scale=0.0025, levels=5, output_min=0.0, output_max=1.0, quality=1)
    link(wp, "", clouds, "")
    bubbles = expr(unreal.MaterialExpressionNoise, -1500, 100, scale=0.03, levels=2, output_min=0.0, output_max=1.0, quality=1)
    link(wp, "", bubbles, "")
    cracks_n = expr(unreal.MaterialExpressionNoise, -1500, 400, scale=0.0025, levels=3, output_min=0.0, output_max=1.0, quality=1)
    link(wp, "", cracks_n, "")

    # Seiten tiefblau ↔ hellblau nach Luftwolken
    deep = expr(unreal.MaterialExpressionConstant3Vector, -1100, -400, constant=vec(0.03, 0.16, 0.34))
    light = expr(unreal.MaterialExpressionConstant3Vector, -1100, -250, constant=vec(0.36, 0.62, 0.80))
    side = expr(unreal.MaterialExpressionLinearInterpolate, -850, -300)
    link(deep, "", side, "A"); link(light, "", side, "B"); link(clouds, "", side, "Alpha")
    # Luftbläschen: kleine helle Flecken
    bub_s = expr(unreal.MaterialExpressionSubtract, -1150, 100, const_b=0.78)
    link(bubbles, "", bub_s, "A")
    bub_m = expr(unreal.MaterialExpressionMultiply, -1000, 100, const_b=6.0)
    link(bub_s, "", bub_m, "A")
    bub = expr(unreal.MaterialExpressionSaturate, -850, 100)
    link(bub_m, "", bub, "")
    white = expr(unreal.MaterialExpressionConstant3Vector, -850, -100, constant=vec(0.85, 0.92, 0.97))
    side_b = expr(unreal.MaterialExpressionLinearInterpolate, -650, -200)
    link(side, "", side_b, "A"); link(white, "", side_b, "B"); link(bub, "", side_b, "Alpha")

    # Oben: bereift, fast weiß (Normale zeigt nach oben)
    nrm = expr(unreal.MaterialExpressionVertexNormalWS, -1500, 700)
    nz = expr(unreal.MaterialExpressionComponentMask, -1300, 700, r=False, g=False, b=True, a=False)
    link(nrm, "", nz, "")
    nz_s = expr(unreal.MaterialExpressionSubtract, -1150, 700, const_b=0.55)
    link(nz, "", nz_s, "A")
    nz_m = expr(unreal.MaterialExpressionMultiply, -1000, 700, const_b=3.5)
    link(nz_s, "", nz_m, "A")
    top = expr(unreal.MaterialExpressionSaturate, -850, 700)
    link(nz_m, "", top, "")
    frost = expr(unreal.MaterialExpressionConstant3Vector, -650, 0, constant=vec(0.66, 0.80, 0.91))
    top_a = expr(unreal.MaterialExpressionMultiply, -650, 700, const_b=0.55)
    link(top, "", top_a, "A")
    col = expr(unreal.MaterialExpressionLinearInterpolate, -450, -100)
    link(side_b, "", col, "A"); link(frost, "", col, "B"); link(top_a, "", col, "Alpha")

    # Risse: dunkle feine Linien, wo das Rauschen genau 0,5 ist
    cr_s = expr(unreal.MaterialExpressionSubtract, -1150, 400, const_b=0.5)
    link(cracks_n, "", cr_s, "A")
    cr_abs = expr(unreal.MaterialExpressionAbs, -1000, 400)
    link(cr_s, "", cr_abs, "")
    cr_m = expr(unreal.MaterialExpressionMultiply, -850, 400, const_b=-110.0)
    link(cr_abs, "", cr_m, "A")
    cr_add = expr(unreal.MaterialExpressionAdd, -700, 400, const_b=1.0)
    link(cr_m, "", cr_add, "A")
    crack = expr(unreal.MaterialExpressionSaturate, -550, 400)
    link(cr_add, "", crack, "")
    cr_dark = expr(unreal.MaterialExpressionLinearInterpolate, -400, 400, const_a=1.0, const_b=0.7)
    link(crack, "", cr_dark, "Alpha")
    base = expr(unreal.MaterialExpressionMultiply, -250, -100)
    link(col, "", base, "A"); link(cr_dark, "", base, "B")

    rough = expr(unreal.MaterialExpressionLinearInterpolate, -250, 600, const_a=0.08, const_b=0.38)
    link(top, "", rough, "Alpha")
    spec = expr(unreal.MaterialExpressionConstant, -250, 750, r=0.75)
    # Eigenleuchten: schwaches Blau an den Seiten (nachts „blau leuchtendes Eis“)
    glow_c = expr(unreal.MaterialExpressionConstant3Vector, -450, 900, constant=vec(0.010, 0.045, 0.11))
    inv_top = expr(unreal.MaterialExpressionOneMinus, -450, 1050)
    link(top, "", inv_top, "")
    glow = expr(unreal.MaterialExpressionMultiply, -250, 950)
    link(glow_c, "", glow, "A"); link(inv_top, "", glow, "B")

    lib.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.connect_material_property(spec, "", unreal.MaterialProperty.MP_SPECULAR)
    lib.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log(f"Material gebaut: {path}")

    # ---------- Wasser (Thomas 01.12.: bessere Qualität) – gemeinsamer Baustein wasser_material.py ----------
    import sys
    sys.path.insert(0, os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "..", "tools", "editor-scripts"))
    from wasser_material import build_water
    # Bergsee und Gletscherbach: klares, kaltes Bergwasser – am Ufer grünlich klar, in der Tiefe dunkel blaugrün
    build_water(f"{MAT_DIR}/M_Portalis_Gletscherwasser", (0.06, 0.13, 0.12), (0.004, 0.022, 0.035), depth_cm=250.0, opacity=0.97, log=log)
    # Heiße Quellen: milchig türkis, ruhig, leuchtet leicht
    build_water(f"{MAT_DIR}/M_Portalis_Quellwasser", (0.20, 0.48, 0.45), (0.05, 0.24, 0.26), depth_cm=120.0, opacity=0.97,
                tile_cm=500.0, speed=(4.0, 3.0), emissive=0.05, log=log)
    log("FERTIG")
except Exception as e:
    log(f"FEHLER: {e}")
    raise
finally:
    os.makedirs(os.path.dirname(log_path), exist_ok=True)
    with open(log_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
