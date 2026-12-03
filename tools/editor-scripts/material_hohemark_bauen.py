"""
Materialien für die Hohe Mark (Brückenmarkt, Ruinen, Wachtürme; PC 2, 02.12.):
M_Portalis_Farbe (Farbe als Parameter, leichte Flecken über die Weltposition, für Instanz-Gruppen und Nanite freigeschaltet)
und Instanzen Putz, Fachwerk, Ziegel, Mauerstein, Schiefer, Banner Blau/Gold, Zeltstoff Blau/Orange, Runenlicht.
Protokoll: game/Saved/Rundgang/material_hohemark.log
"""
import os
import unreal

MAT_DIR = "/Game/Portalis/Materialien"
lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "material_hohemark.log")


def log(m):
    unreal.log("[HoheMark] " + m)
    lines.append(m)


COLORS = {
    "Putz": ((0.80, 0.74, 0.62), 0.9, 0.0),
    "Fachwerk": ((0.10, 0.065, 0.04), 0.7, 0.0),
    "Ziegel": ((0.42, 0.14, 0.08), 0.75, 0.0),
    "Mauerstein": ((0.36, 0.35, 0.32), 0.95, 0.0),
    "Schiefer": ((0.16, 0.17, 0.19), 0.6, 0.0),
    "Banner_Blau": ((0.08, 0.18, 0.55), 0.8, 0.0),
    "Banner_Gold": ((0.85, 0.62, 0.15), 0.6, 0.0),
    "Zelt_Blau": ((0.35, 0.55, 0.75), 0.85, 0.0),
    "Zelt_Orange": ((0.85, 0.38, 0.1), 0.85, 0.0),
    "Runenlicht": ((0.6, 0.35, 1.0), 0.4, 6.0),
    "Warnkreis": ((1.0, 0.12, 0.04), 0.5, 5.0),
    "Runenstein": ((0.22, 0.14, 0.36), 0.5, 0.6),   # Zollplatten im Dungeon: dunkel, schwach leuchtend   # Bossmechaniken: hier schlägt gleich etwas ein
}

try:
    path = f"{MAT_DIR}/M_Portalis_Farbe"
    if eal.does_asset_exist(path):
        mat = unreal.load_asset(path)
        lib.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset("M_Portalis_Farbe", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    for flag in ("used_with_instanced_static_meshes", "used_with_nanite", "used_with_static_lighting"):
        try:
            mat.set_editor_property(flag, True)
        except Exception:
            pass

    def expr(cls, x, y):
        return lib.create_material_expression(mat, cls, x, y)

    col = expr(unreal.MaterialExpressionVectorParameter, -900, 0)
    col.set_editor_property("parameter_name", "Farbe")
    col.set_editor_property("default_value", unreal.LinearColor(0.8, 0.8, 0.8, 1))
    # Flecken: Rauschen über die Weltposition (1,5 m), Helligkeit 0,82–1,08
    wp = expr(unreal.MaterialExpressionWorldPosition, -1200, 200)
    sc = expr(unreal.MaterialExpressionMultiply, -1000, 200)
    sc.set_editor_property("const_b", 1.0 / 150.0)
    lib.connect_material_expressions(wp, "", sc, "A")
    noise = expr(unreal.MaterialExpressionNoise, -800, 200)
    lib.connect_material_expressions(sc, "", noise, "Position")
    lerp = expr(unreal.MaterialExpressionLinearInterpolate, -600, 200)
    lerp.set_editor_property("const_a", 0.82)
    lerp.set_editor_property("const_b", 1.08)
    lib.connect_material_expressions(noise, "", lerp, "Alpha")
    tint = expr(unreal.MaterialExpressionMultiply, -400, 50)
    lib.connect_material_expressions(col, "", tint, "A")
    lib.connect_material_expressions(lerp, "", tint, "B")
    lib.connect_material_property(tint, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = expr(unreal.MaterialExpressionScalarParameter, -400, 300)
    rough.set_editor_property("parameter_name", "Rauheit")
    rough.set_editor_property("default_value", 0.85)
    lib.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    glow = expr(unreal.MaterialExpressionScalarParameter, -600, 450)
    glow.set_editor_property("parameter_name", "Leuchten")
    glow.set_editor_property("default_value", 0.0)
    emi = expr(unreal.MaterialExpressionMultiply, -300, 450)
    lib.connect_material_expressions(col, "", emi, "A")
    lib.connect_material_expressions(glow, "", emi, "B")
    lib.connect_material_property(emi, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log("M_Portalis_Farbe gebaut")

    for name, (c, r, g) in COLORS.items():
        p = f"{MAT_DIR}/MI_Portalis_{name}"
        mi = unreal.load_asset(p) if eal.does_asset_exist(p) else tools.create_asset(f"MI_Portalis_{name}", MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mi.set_editor_property("parent", mat)
        lib.set_material_instance_vector_parameter_value(mi, "Farbe", unreal.LinearColor(c[0], c[1], c[2], 1))
        lib.set_material_instance_scalar_parameter_value(mi, "Rauheit", r)
        lib.set_material_instance_scalar_parameter_value(mi, "Leuchten", g)
        eal.save_loaded_asset(mi)
    # Steingestalt der Gegner (Felsling, Turmwächter) nutzt das Moosstein-Material des Elderboom-Dorfs auf der Figur:
    # dafür braucht dessen Grundmaterial die Freigabe für Skelett-Modelle (sonst graues Ersatzmaterial)
    stone = unreal.load_asset("/Game/ElderboomVillage/Materials/MI_Mossy_Stone_Wall_ukhgdfyga_2K")
    base = stone
    while isinstance(base, unreal.MaterialInstance):
        base = base.get_editor_property("parent")
    if isinstance(base, unreal.Material) and not base.get_editor_property("used_with_skeletal_mesh"):
        base.set_editor_property("used_with_skeletal_mesh", True)
        lib.recompile_material(base)
        eal.save_loaded_asset(base)
        log(f"Steingestalt: {base.get_name()} für Figuren freigeschaltet")
    log(f"{len(COLORS)} Material-Instanzen. FERTIG")
except Exception as e:
    log(f"FEHLER: {e}")
    raise
finally:
    os.makedirs(os.path.dirname(log_path), exist_ok=True)
    with open(log_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
