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


def flag(name, base, amp_cm=35.0, speed=4.0):
    """Fahne/Wimpel, die im Wind flattert (P2-23): zweiseitig, Welle entlang der Fahne über World Position Offset.
    Die Fahne muss mit Yaw 0 stehen (weht nach +X = Osten, mit dem Wind); das Ende am Mast liegt bei lokal −X."""
    mat = new_mat(name)
    mat.set_editor_property("two_sided", True)

    def expr(cls, x, y, **props):
        e = lib.create_material_expression(mat, cls, x, y)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(a, out, b, inp):
        if not lib.connect_material_expressions(a, out, b, inp):
            log(f"WARNUNG: {name}: {a.get_name()}.{out} -> {b.get_name()}.{inp}")

    col = expr(unreal.MaterialExpressionConstant3Vector, -400, -300, constant=unreal.LinearColor(*base, 1.0))
    lib.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    r = expr(unreal.MaterialExpressionConstant, -400, -150, r=0.9)
    lib.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    # Abstand vom Mast: lokale X-Position (Würfel −50 … +50) → 0 … 1
    lp = expr(unreal.MaterialExpressionLocalPosition, -1300, 200)
    lx = expr(unreal.MaterialExpressionComponentMask, -1100, 200, r=True, g=False, b=False, a=False)
    link(lp, "", lx, "")
    w0 = expr(unreal.MaterialExpressionAdd, -950, 200, const_b=50.0)
    link(lx, "", w0, "A")
    w = expr(unreal.MaterialExpressionMultiply, -800, 200, const_b=0.01)
    link(w0, "", w, "A")
    # Welle: sin(Zeit × speed − Abstand × 6 + Ort)
    t = expr(unreal.MaterialExpressionTime, -1300, 450)
    ts = expr(unreal.MaterialExpressionMultiply, -1100, 450, const_b=speed)
    link(t, "", ts, "A")
    ph = expr(unreal.MaterialExpressionMultiply, -950, 350, const_b=-6.0)
    link(w, "", ph, "A")
    wp = expr(unreal.MaterialExpressionWorldPosition, -1300, 600)
    wpx = expr(unreal.MaterialExpressionComponentMask, -1100, 600, r=True, g=False, b=False, a=False)
    link(wp, "", wpx, "")
    wpo = expr(unreal.MaterialExpressionMultiply, -950, 600, const_b=0.002)
    link(wpx, "", wpo, "A")
    s1 = expr(unreal.MaterialExpressionAdd, -800, 450)
    link(ts, "", s1, "A"); link(ph, "", s1, "B")
    s2 = expr(unreal.MaterialExpressionAdd, -650, 500)
    link(s1, "", s2, "A"); link(wpo, "", s2, "B")
    sn = expr(unreal.MaterialExpressionSine, -500, 500, period=6.2832)
    link(s2, "", sn, "")
    amp = expr(unreal.MaterialExpressionMultiply, -350, 350)
    link(sn, "", amp, "A"); link(w, "", amp, "B")
    amp2 = expr(unreal.MaterialExpressionMultiply, -200, 350, const_b=amp_cm)
    link(amp, "", amp2, "A")
    # Ausschlag quer zur Fahne (Welt-Y) und etwas nach unten (Fahne hängt am Ende leicht durch)
    vec = expr(unreal.MaterialExpressionAppendVector, -50, 400)
    zero = expr(unreal.MaterialExpressionConstant, -200, 500, r=0.0)
    xy = expr(unreal.MaterialExpressionAppendVector, -100, 450)
    link(zero, "", xy, "A"); link(amp2, "", xy, "B")
    droop = expr(unreal.MaterialExpressionMultiply, -200, 600, const_b=-12.0)
    link(w, "", droop, "A")
    link(xy, "", vec, "A"); link(droop, "", vec, "B")
    lib.connect_material_property(vec, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log(f"{name} gebaut (flattert)")


def pine():
    """M_Portalis_Kiefer: dunkelgrüne Nadeln mit Farbflecken, auf nach oben zeigenden Flächen liegt Schnee."""
    mat = new_mat("M_Portalis_Kiefer")

    def expr(cls, x, y, **props):
        e = lib.create_material_expression(mat, cls, x, y)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(a, out, b, inp):
        if not lib.connect_material_expressions(a, out, b, inp):
            log(f"WARNUNG: Kiefer: {a.get_name()}.{out} -> {b.get_name()}.{inp}")

    wp = expr(unreal.MaterialExpressionWorldPosition, -1400, 0)
    n1 = expr(unreal.MaterialExpressionNoise, -1150, -150, scale=0.02, levels=3, output_min=0.0, output_max=1.0, quality=1)
    link(wp, "", n1, "")
    n2 = expr(unreal.MaterialExpressionNoise, -1150, 150, scale=0.09, levels=2, output_min=0.0, output_max=1.0, quality=1)
    link(wp, "", n2, "")
    g1 = expr(unreal.MaterialExpressionConstant3Vector, -900, -350, constant=unreal.LinearColor(0.018, 0.045, 0.025, 1.0))
    g2 = expr(unreal.MaterialExpressionConstant3Vector, -900, -200, constant=unreal.LinearColor(0.045, 0.085, 0.045, 1.0))
    green = expr(unreal.MaterialExpressionLinearInterpolate, -650, -250)
    link(g1, "", green, "A"); link(g2, "", green, "B"); link(n1, "", green, "Alpha")
    nrm = expr(unreal.MaterialExpressionVertexNormalWS, -1150, 450)
    nz = expr(unreal.MaterialExpressionComponentMask, -950, 450, r=False, g=False, b=True, a=False)
    link(nrm, "", nz, "")
    patch = expr(unreal.MaterialExpressionMultiply, -800, 350, const_b=0.5)
    link(n2, "", patch, "A")
    nzp = expr(unreal.MaterialExpressionAdd, -650, 450)
    link(nz, "", nzp, "A"); link(patch, "", nzp, "B")
    s1 = expr(unreal.MaterialExpressionSubtract, -500, 450, const_b=0.72)
    link(nzp, "", s1, "A")
    s2 = expr(unreal.MaterialExpressionMultiply, -350, 450, const_b=5.0)
    link(s1, "", s2, "A")
    snow_a = expr(unreal.MaterialExpressionSaturate, -200, 450)
    link(s2, "", snow_a, "")
    if os.environ.get("PORTALIS_BODEN_SET") == "wind":
        # Windkamm (P2-23): Schnee auf den Zweigen nur oberhalb von ca. 250 m (wie der Boden)
        wz = expr(unreal.MaterialExpressionComponentMask, -1150, 700, r=False, g=False, b=True, a=False)
        link(wp, "", wz, "")
        hz = expr(unreal.MaterialExpressionSubtract, -950, 700, const_b=24000.0)
        link(wz, "", hz, "A")
        hm = expr(unreal.MaterialExpressionMultiply, -800, 700, const_b=1.0 / 4000.0)
        link(hz, "", hm, "A")
        hs = expr(unreal.MaterialExpressionSaturate, -650, 700)
        link(hm, "", hs, "")
        snow_h = expr(unreal.MaterialExpressionMultiply, -150, 600)
        link(snow_a, "", snow_h, "A"); link(hs, "", snow_h, "B")
        snow_a = snow_h
    snow = expr(unreal.MaterialExpressionConstant3Vector, -450, 0, constant=unreal.LinearColor(0.82, 0.86, 0.92, 1.0))
    col = expr(unreal.MaterialExpressionLinearInterpolate, -100, -100)
    link(green, "", col, "A"); link(snow, "", col, "B"); link(snow_a, "", col, "Alpha")
    lib.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    r = expr(unreal.MaterialExpressionConstant, -100, 200, r=0.85)
    lib.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log("M_Portalis_Kiefer gebaut")


try:
    pine()
    flat("M_Portalis_Rinde", (0.07, 0.045, 0.03), rough=0.95)
    flat("M_Portalis_Bergwiese", (0.07, 0.11, 0.035), rough=0.95)   # Grasdecken der schwebenden Felsen (P2-23)
    # Windkamm (P2-23): Holz, warmes Windlicht statt Eislicht, Tuchdächer, Fahnen in Türkis/Weiß/Sand
    flat("M_Portalis_Holz", (0.17, 0.10, 0.05), rough=0.85)
    flat("M_Portalis_Windlicht", (0.5, 0.48, 0.42), emissive=(4.5, 4.2, 3.2), rough=0.4)
    flat("M_Portalis_Tuchdach", (0.19, 0.10, 0.06), rough=0.95)   # rotbraunes Tuch, hebt sich vom hellen Boden ab
    flat("M_Portalis_Banner", (0.04, 0.36, 0.40), rough=0.9)
    flag("M_Portalis_Fahne_Tuerkis", (0.05, 0.42, 0.45))
    flag("M_Portalis_Fahne_Weiss", (0.75, 0.78, 0.76), amp_cm=28.0, speed=5.0)
    flag("M_Portalis_Fahne_Sand", (0.55, 0.42, 0.22), amp_cm=30.0, speed=4.5)
    if os.environ.get("PORTALIS_BODEN_SET") == "wind":
        # Windblumen (P2-23): helle, zarte Blüten, leuchten schwach weiß-türkis (Name bleibt, Skripte verweisen darauf)
        flat("M_Portalis_Eisblume", (0.85, 0.95, 0.93), emissive=(0.9, 1.9, 1.8), rough=0.6)
    else:
        flat("M_Portalis_Eisblume", (0.4, 0.7, 0.9), emissive=(0.6, 2.2, 4.0), rough=0.1)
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
