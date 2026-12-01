"""
Materialien für den Grünschleier und Lethwyn (Aufgabe P2-15, PC 2):
  M_Portalis_Weidenrinde – Rinde der Kronenbäume (Poly Haven bark_willow, CC0, weltbezogen)
  M_Portalis_Moosholz    – Plattformen, Brücken, Häuser aus lebendem Holz (Poly Haven moss_wood, CC0, weltbezogen)
  M_Portalis_Laub        – Kronen und Blätterdächer (zwei Grüntöne, Flecken)
  M_Portalis_Pilzlicht   – Laternen mit Glühpilzen (warm, leuchtet)
  M_Portalis_Pilzhut     – leuchtende Pilze im Pilzhain (blau statt grün, wie im Prolog)
  M_Portalis_Pilzstiel   – helle Pilzstiele
  M_Portalis_Bluete      – Blüten der Lichtung, M_Portalis_Welk – welkes Laub
  M_Portalis_Irrlicht    – Irrlichter über dem Moor
  M_Portalis_Wasserfall  – herabstürzendes Wasser und Gischt (fließt nach unten)
  M_Portalis_Flusswasser – dunkles, grünliches Waldwasser
Die Rinden-/Holztexturen lädt tools/assets/polyhaven_laden.py; Import hier.
Protokoll: game/Saved/Rundgang/material_lethwyn.log
"""
import os
import unreal

_repo = os.path.abspath(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), ".."))
SRC = next((p for p in (os.environ.get("PORTALIS_POLYHAVEN"), os.path.join(_repo, "downloads", "polyhaven"), "D:/MMORPG/Downloads/polyhaven")
            if p and os.path.exists(os.path.join(p, "T_bark_willow_diff.png"))), os.path.join(_repo, "downloads", "polyhaven"))
MAT_DIR = "/Game/Portalis/Materialien"
TEX = "/Game/Portalis/Texturen/Boden"
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "material_lethwyn.log")


def log(m):
    unreal.log("[Lethwyn] " + m)
    lines.append(m)


tools = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary


def import_tex(name, kind):
    dest = f"T_{name}_{kind}"
    task = unreal.AssetImportTask()
    task.filename = f"{SRC}/T_{name}_{kind}.png"
    task.destination_path = TEX
    task.destination_name = dest
    task.automated = True
    task.save = False
    task.replace_existing = True
    tools.import_asset_tasks([task])
    tex = unreal.load_asset(f"{TEX}/{dest}")
    if kind == "diff":
        tex.set_editor_property("srgb", True)
    elif kind == "nor":
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property("srgb", False)
    else:
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
        tex.set_editor_property("srgb", False)
    eal.save_loaded_asset(tex)
    return tex


def new_mat(name):
    path = f"{MAT_DIR}/{name}"
    if eal.does_asset_exist(path):
        m = unreal.load_asset(path)
        lib.delete_all_material_expressions(m)
        return m
    return tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())


def helpers(mat, name):
    def expr(cls, x, y, **props):
        e = lib.create_material_expression(mat, cls, x, y)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(a, out, b, inp):
        if not lib.connect_material_expressions(a, out, b, inp):
            log(f"WARNUNG: {name}: {a.get_name()}.{out} -> {b.get_name()}.{inp}")
    return expr, link


def world_aligned(name, tex_name, tint, size_cm):
    mat = new_mat(name)
    expr, link = helpers(mat, name)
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
    link(outs["diff"], "XYZ Texture", col, "A"); link(t, "", col, "B")
    lib.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = expr(unreal.MaterialExpressionComponentMask, -300, 200, r=False, g=True, b=False, a=False)
    link(outs["arm"], "XYZ Texture", rough, "")
    lib.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log(f"{name} gebaut ({tex_name})")


def two_tone(name, c1, c2, scale, rough=0.8, emissive=None):
    """Zwei Farben, mit Weltrauschen gemischt (Laub, Blüten, welkes Laub)."""
    mat = new_mat(name)
    expr, link = helpers(mat, name)
    wp = expr(unreal.MaterialExpressionWorldPosition, -1100, 0)
    n = expr(unreal.MaterialExpressionNoise, -850, 0, scale=scale, levels=4, output_min=0.0, output_max=1.0, quality=1)
    link(wp, "", n, "")
    a = expr(unreal.MaterialExpressionConstant3Vector, -650, -250, constant=unreal.LinearColor(*c1, 1.0))
    b = expr(unreal.MaterialExpressionConstant3Vector, -650, -100, constant=unreal.LinearColor(*c2, 1.0))
    col = expr(unreal.MaterialExpressionLinearInterpolate, -400, -150)
    link(a, "", col, "A"); link(b, "", col, "B"); link(n, "", col, "Alpha")
    lib.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    if emissive:
        em = expr(unreal.MaterialExpressionMultiply, -250, 100, const_b=emissive)
        link(col, "", em, "A")
        lib.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    r = expr(unreal.MaterialExpressionConstant, -250, 250, r=rough)
    lib.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log(f"{name} gebaut")


def flow(name, c1, c2, speed, scale, glow, rough, stretch=None):
    """Fließendes Wasser: Rauschen in Weltkoordinaten, das sich mit 'speed' (cm/s, Vektor) bewegt."""
    mat = new_mat(name)
    expr, link = helpers(mat, name)
    wp = expr(unreal.MaterialExpressionWorldPosition, -1400, 0)
    time = expr(unreal.MaterialExpressionTime, -1400, 250)
    v = expr(unreal.MaterialExpressionConstant3Vector, -1400, 400, constant=unreal.LinearColor(*speed, 1.0))
    drift = expr(unreal.MaterialExpressionMultiply, -1150, 300)
    link(time, "", drift, "A"); link(v, "", drift, "B")
    p = expr(unreal.MaterialExpressionSubtract, -950, 100)
    link(wp, "", p, "A"); link(drift, "", p, "B")
    if stretch:
        # in einer Richtung gestrecktes Rauschen → Streifen (z. B. senkrecht für Wasserfälle)
        sv = expr(unreal.MaterialExpressionConstant3Vector, -950, 300, constant=unreal.LinearColor(*stretch, 1.0))
        ps = expr(unreal.MaterialExpressionMultiply, -850, 200)
        link(p, "", ps, "A"); link(sv, "", ps, "B")
        p = ps
    n = expr(unreal.MaterialExpressionNoise, -750, 100, scale=scale, levels=3, output_min=0.0, output_max=1.0, quality=1)
    link(p, "", n, "")
    a = expr(unreal.MaterialExpressionConstant3Vector, -550, -200, constant=unreal.LinearColor(*c1, 1.0))
    b = expr(unreal.MaterialExpressionConstant3Vector, -550, -50, constant=unreal.LinearColor(*c2, 1.0))
    col = expr(unreal.MaterialExpressionLinearInterpolate, -300, -100)
    link(a, "", col, "A"); link(b, "", col, "B"); link(n, "", col, "Alpha")
    lib.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    if glow > 0:
        em = expr(unreal.MaterialExpressionMultiply, -150, 150, const_b=glow)
        link(col, "", em, "A")
        lib.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    r = expr(unreal.MaterialExpressionConstant, -150, 300, r=rough)
    lib.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    sp = expr(unreal.MaterialExpressionConstant, -150, 400, r=0.8)
    lib.connect_material_property(sp, "", unreal.MaterialProperty.MP_SPECULAR)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log(f"{name} gebaut")


try:
    for name in ("bark_willow", "moss_wood"):
        for kind in ("diff", "nor", "arm"):
            import_tex(name, kind)
        log(f"Textur {name} importiert")
    world_aligned("M_Portalis_Weidenrinde", "bark_willow", (0.75, 0.72, 0.68), 420.0)
    world_aligned("M_Portalis_Moosholz", "moss_wood", (0.5, 0.48, 0.42), 260.0)
    two_tone("M_Portalis_Laub", (0.015, 0.04, 0.012), (0.045, 0.095, 0.022), 0.02, rough=0.8)
    two_tone("M_Portalis_Bluete", (0.75, 0.32, 0.5), (0.95, 0.85, 0.9), 0.05, rough=0.6, emissive=0.08)
    two_tone("M_Portalis_Welk", (0.16, 0.1, 0.04), (0.3, 0.22, 0.08), 0.05, rough=0.9)
    two_tone("M_Portalis_Pilzstiel", (0.55, 0.52, 0.45), (0.7, 0.68, 0.6), 0.1, rough=0.7)
    two_tone("M_Portalis_Pilzhut", (0.05, 0.25, 0.7), (0.2, 0.55, 1.0), 0.04, rough=0.4, emissive=2.2)
    two_tone("M_Portalis_Pilzlicht", (1.0, 0.8, 0.35), (0.7, 0.95, 0.4), 0.06, rough=0.4, emissive=4.0)
    two_tone("M_Portalis_Irrlicht", (0.4, 1.0, 0.75), (0.6, 0.9, 1.0), 0.1, rough=0.3, emissive=12.0)
    flow("M_Portalis_Wasserfall", (0.16, 0.28, 0.3), (0.9, 0.95, 0.97), (0.0, 0.0, 450.0), 0.012, 0.12, 0.15, stretch=(1.0, 1.0, 0.12))
    # Fluss und Moor (Thomas 01.12.: bessere Qualität): dunkles, grünliches Waldwasser, fließt nach Südosten
    import sys
    sys.path.insert(0, os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "..", "tools", "editor-scripts"))
    from wasser_material import build_water
    build_water(f"{MAT_DIR}/M_Portalis_Flusswasser", (0.05, 0.09, 0.05), (0.004, 0.018, 0.014), depth_cm=180.0, opacity=0.97,
                speed=(45.0, -45.0), log=log)
    log("FERTIG")
except Exception as e:
    log(f"FEHLER: {e}")
    raise
finally:
    os.makedirs(os.path.dirname(log_path), exist_ok=True)
    with open(log_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
