"""
Gemeinsamer Baustein für Wasserflächen (Thomas, 01.12.: „Wasser bessere Qualität“) – benutzt von material_eis_bauen.py
(Bergsee, Bach, heiße Quellen) und material_lethwyn_bauen.py (Fluss, Moor).

Aufbau (durchscheinend, beleuchtet, bewusst sparsam – kein Brechen des Lichts, keine Simulation):
 - Wellen: zwei kachelbare Normalmaps aus dem Unreal-Wasser-Modul (/Water/…/T_Water_TilingNormal_Waves_02),
   in Weltkoordinaten, gegeneinander verschoben → bewegte, nicht wiederholt wirkende Oberfläche
 - Farbe: flach = helle Uferfarbe, tief = dunkle Wasserfarbe (über die Tiefe unter der Fläche, DepthFade)
 - Durchsicht: am Ufer fast klar (man sieht den Grund), in der Tiefe dicht; flacher Blickwinkel = mehr Spiegelung
 - weiche Uferkante statt harter Linie (DepthFade)
"""
import unreal

lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
NORMAL = "/Water/Textures/Normals/T_Water_TilingNormal_Waves_02"


def build_water(path, shallow, deep, depth_cm=250.0, opacity=0.9, tile_cm=900.0, speed=(18.0, 9.0), emissive=0.0, log=print,
                foam_cm=0.0):
    """foam_cm > 0: weißer Gischtsaum dort, wo der Grund näher als foam_cm unter der Fläche liegt (Meeresküste)."""
    folder, name = path.rsplit("/", 1)
    if eal.does_asset_exist(path):
        mat = unreal.load_asset(path)
        lib.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    # Dunst je Bildpunkt statt je Eckpunkt: große Wasserflächen haben nur 4 Ecken weit draußen – sonst wird
    # das ganze Wasser so weiß wie der Horizont-Dunst (Gezeitenbucht, 05.12.)
    # beidseitig: auch von unten sichtbar – sonst verschwindet das ganze Wasser, sobald die Kamera unter die
    # Oberfläche rutscht (Kamera nach unten geneigt, schwimmende Figur; Thomas 06.12.)
    mat.set_editor_property("two_sided", True)
    for prop, val in (("used_with_nanite", False), ("compute_fog_per_pixel", True)):
        try:
            mat.set_editor_property(prop, val)
        except Exception:
            pass

    def expr(cls, x, y, **props):
        e = lib.create_material_expression(mat, cls, x, y)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(a, out, b, inp):
        if not lib.connect_material_expressions(a, out, b, inp):
            log(f"WARNUNG: {name}: {a.get_name()}.{out} -> {b.get_name()}.{inp}")

    def vec(c):
        return unreal.LinearColor(c[0], c[1], c[2], 1.0)

    # --- Wellen: Weltposition / Kachelgröße + Zeit × Richtung, zwei Lagen ---
    wp = expr(unreal.MaterialExpressionWorldPosition, -2000, 0)
    xy = expr(unreal.MaterialExpressionComponentMask, -1800, 0, r=True, g=True, b=False, a=False)
    link(wp, "", xy, "")
    time = expr(unreal.MaterialExpressionTime, -2000, 300)
    tex = unreal.load_asset(NORMAL)
    normals = []
    for i, (scale, dx, dy) in enumerate(((1.0, speed[0], speed[1]), (1.7, -speed[1] * 1.3, speed[0] * 0.8))):
        uv = expr(unreal.MaterialExpressionDivide, -1600, -150 + i * 300, const_b=tile_cm * scale)
        link(xy, "", uv, "A")
        d = expr(unreal.MaterialExpressionConstant2Vector, -1800, 400 + i * 150, r=dx / (tile_cm * scale), g=dy / (tile_cm * scale))
        mv = expr(unreal.MaterialExpressionMultiply, -1600, 400 + i * 150)
        link(time, "", mv, "A"); link(d, "", mv, "B")
        uv2 = expr(unreal.MaterialExpressionAdd, -1400, -150 + i * 300)
        link(uv, "", uv2, "A"); link(mv, "", uv2, "B")
        s = expr(unreal.MaterialExpressionTextureSample, -1200, -150 + i * 300, texture=tex, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        link(uv2, "", s, "UVs")
        normals.append(s)
    nsum = expr(unreal.MaterialExpressionAdd, -950, 0)
    link(normals[0], "RGB", nsum, "A"); link(normals[1], "RGB", nsum, "B")
    # etwas abflachen, damit es ruhiges Wasser bleibt: (x, y) × 0.5, z bleibt
    flat = expr(unreal.MaterialExpressionMultiply, -800, 0)
    link(nsum, "", flat, "A")
    k = expr(unreal.MaterialExpressionConstant3Vector, -950, 150, constant=unreal.LinearColor(0.45, 0.45, 1.0, 1.0))
    link(k, "", flat, "B")
    nrm = expr(unreal.MaterialExpressionNormalize, -650, 0)
    link(flat, "", nrm, "")
    lib.connect_material_property(nrm, "", unreal.MaterialProperty.MP_NORMAL)

    # --- Tiefe unter der Wasserfläche: 0 am Ufer … 1 ab depth_cm ---
    depth = expr(unreal.MaterialExpressionDepthFade, -950, 500)
    depth.set_editor_property("fade_distance_default", depth_cm)
    one = expr(unreal.MaterialExpressionConstant, -1150, 500, r=1.0)
    link(one, "", depth, "Opacity")
    col = expr(unreal.MaterialExpressionLinearInterpolate, -650, -400)
    link(expr(unreal.MaterialExpressionConstant3Vector, -900, -500, constant=vec(shallow)), "", col, "A")
    link(expr(unreal.MaterialExpressionConstant3Vector, -900, -380, constant=vec(deep)), "", col, "B")
    link(depth, "", col, "Alpha")
    foam = None
    if foam_cm > 0.0:
        # Gischt an der Küste (Gezeitenbucht): weißer Saum, wo das Wasser flach wird, mit wanderndem Rauschen aufgerissen
        fdepth = expr(unreal.MaterialExpressionDepthFade, -950, -800)
        fdepth.set_editor_property("fade_distance_default", foam_cm)
        link(expr(unreal.MaterialExpressionConstant, -1150, -800, r=1.0), "", fdepth, "Opacity")
        near = expr(unreal.MaterialExpressionOneMinus, -800, -800)
        link(fdepth, "", near, "")
        drift = expr(unreal.MaterialExpressionMultiply, -1600, -1000)
        link(time, "", drift, "A")
        link(expr(unreal.MaterialExpressionConstant3Vector, -1800, -1000, constant=unreal.LinearColor(speed[0] * 2.0, speed[1] * 2.0, 0.0, 1.0)), "", drift, "B")
        fpos = expr(unreal.MaterialExpressionAdd, -1400, -1000)
        link(wp, "", fpos, "A"); link(drift, "", fpos, "B")
        noise = expr(unreal.MaterialExpressionNoise, -1200, -1000)
        noise.set_editor_property("scale", 0.012)
        noise.set_editor_property("levels", 2)
        noise.set_editor_property("output_min", 0.0)
        noise.set_editor_property("output_max", 1.0)
        link(fpos, "", noise, "Position")
        amp = expr(unreal.MaterialExpressionMultiply, -650, -800, const_b=1.6)
        link(near, "", amp, "A")
        cut = expr(unreal.MaterialExpressionMultiply, -800, -1000, const_b=0.9)
        link(noise, "", cut, "A")
        sub = expr(unreal.MaterialExpressionSubtract, -500, -900)
        link(amp, "", sub, "A"); link(cut, "", sub, "B")
        foam = expr(unreal.MaterialExpressionSaturate, -350, -900)
        link(sub, "", foam, "")
        white = expr(unreal.MaterialExpressionLinearInterpolate, -250, -500)
        link(col, "", white, "A")
        link(expr(unreal.MaterialExpressionConstant3Vector, -450, -650, constant=unreal.LinearColor(0.92, 0.96, 0.97, 1.0)), "", white, "B")
        link(foam, "", white, "Alpha")
        col = white
    lib.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    if emissive > 0.0:
        em = expr(unreal.MaterialExpressionMultiply, -450, -300, const_b=emissive)
        link(col, "", em, "A")
        lib.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    # --- Durchsicht: am Ufer klar (0.45), in der Tiefe dicht (opacity); flacher Blick → dichter (Spiegelung) ---
    fres = expr(unreal.MaterialExpressionFresnel, -950, 750)
    fres.set_editor_property("exponent", 4.0)
    op1 = expr(unreal.MaterialExpressionLinearInterpolate, -650, 600, const_a=0.45, const_b=opacity)
    link(depth, "", op1, "Alpha")
    op2 = expr(unreal.MaterialExpressionLinearInterpolate, -450, 650, const_b=0.98)
    link(op1, "", op2, "A"); link(fres, "", op2, "Alpha")
    if foam is not None:
        op3 = expr(unreal.MaterialExpressionLinearInterpolate, -350, 750, const_b=0.95)   # Gischt ist undurchsichtig
        link(op2, "", op3, "A"); link(foam, "", op3, "Alpha")
        op2 = op3
    edge = expr(unreal.MaterialExpressionDepthFade, -250, 650)
    edge.set_editor_property("fade_distance_default", 25.0)   # weiche Uferkante
    link(op2, "", edge, "Opacity")
    lib.connect_material_property(edge, "", unreal.MaterialProperty.MP_OPACITY)

    lib.connect_material_property(expr(unreal.MaterialExpressionConstant, -450, 900, r=0.07), "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.connect_material_property(expr(unreal.MaterialExpressionConstant, -450, 1000, r=0.45), "", unreal.MaterialProperty.MP_SPECULAR)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log(f"Wasser gebaut: {path} (flach {shallow}, tief {deep}, Tiefe {depth_cm:.0f} cm)")
    return mat
