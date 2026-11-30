"""
Baut das Lava-Material M_Portalis_Lava für den Glutkessel (docs/design/STARTGEBIETE.md):
dunkle, erkaltende Kruste mit glühenden Rissen, langsam fließend, leuchtet (Emissive) – ohne Fremdtexturen.
Protokoll: game/Saved/Rundgang/material_lava.log
"""
import os
import unreal

MAT_DIR = "/Game/Portalis/Materialien"
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "material_lava.log")


def log(m):
    unreal.log("[Lava] " + m)
    lines.append(m)


tools = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary

try:
    path = f"{MAT_DIR}/M_Portalis_Lava"
    if eal.does_asset_exist(path):
        mat = unreal.load_asset(path)
        lib.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset("M_Portalis_Lava", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())

    def expr(cls, x, y, **props):
        e = lib.create_material_expression(mat, cls, x, y)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(a, out, b, inp):
        if not lib.connect_material_expressions(a, out, b, inp):
            log(f"WARNUNG: Verbindung {a.get_name()}.{out} -> {b.get_name()}.{inp} fehlgeschlagen")

    def vec(r, g, b):
        return unreal.LinearColor(r, g, b, 1.0)

    wp = expr(unreal.MaterialExpressionWorldPosition, -1800, 0)
    time = expr(unreal.MaterialExpressionTime, -1800, 250)
    flow = expr(unreal.MaterialExpressionConstant3Vector, -1800, 400, constant=vec(22.0, 14.0, 3.0))  # cm/s
    drift = expr(unreal.MaterialExpressionMultiply, -1550, 300)
    link(time, "", drift, "A"); link(flow, "", drift, "B")
    p1 = expr(unreal.MaterialExpressionAdd, -1350, 50)
    link(wp, "", p1, "A"); link(drift, "", p1, "B")
    half = expr(unreal.MaterialExpressionMultiply, -1350, 350, const_b=-0.6)
    link(drift, "", half, "A")
    p2 = expr(unreal.MaterialExpressionAdd, -1150, 300)
    link(wp, "", p2, "A"); link(half, "", p2, "B")

    # Großes Fließmuster + feine Risse
    big = expr(unreal.MaterialExpressionNoise, -950, 0, scale=0.0012, levels=5, output_min=0.0, output_max=1.0, quality=1)
    fine = expr(unreal.MaterialExpressionNoise, -950, 300, scale=0.005, levels=3, output_min=0.0, output_max=1.0, quality=1)
    link(p1, "", big, ""); link(p2, "", fine, "")  # erster Eingang = Position
    mix = expr(unreal.MaterialExpressionLinearInterpolate, -700, 150, const_alpha=0.35)
    link(big, "", mix, "A"); link(fine, "", mix, "B")
    shifted = expr(unreal.MaterialExpressionSubtract, -500, 150, const_b=0.5)
    link(mix, "", shifted, "A")
    scaled = expr(unreal.MaterialExpressionMultiply, -350, 150, const_b=3.2)
    link(shifted, "", scaled, "A")
    sat = expr(unreal.MaterialExpressionSaturate, -200, 150)
    link(scaled, "", sat, "")
    glow = expr(unreal.MaterialExpressionPower, -50, 150, const_exponent=1.8)
    link(sat, "", glow, "Base")

    crust = expr(unreal.MaterialExpressionConstant3Vector, 150, -250, constant=vec(0.025, 0.018, 0.015))
    hot = expr(unreal.MaterialExpressionConstant3Vector, 150, -100, constant=vec(0.55, 0.12, 0.02))
    base = expr(unreal.MaterialExpressionLinearInterpolate, 400, -200)
    link(crust, "", base, "A"); link(hot, "", base, "B"); link(glow, "", base, "Alpha")

    ember = expr(unreal.MaterialExpressionConstant3Vector, 150, 250, constant=vec(0.35, 0.04, 0.0))
    bright = expr(unreal.MaterialExpressionConstant3Vector, 150, 400, constant=vec(6.0, 1.4, 0.15))
    emis = expr(unreal.MaterialExpressionLinearInterpolate, 400, 300)
    link(ember, "", emis, "A"); link(bright, "", emis, "B"); link(glow, "", emis, "Alpha")

    rough = expr(unreal.MaterialExpressionLinearInterpolate, 400, 600, const_a=0.85, const_b=0.35)
    link(glow, "", rough, "Alpha")

    lib.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(emis, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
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
