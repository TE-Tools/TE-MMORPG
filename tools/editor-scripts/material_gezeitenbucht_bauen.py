"""
Materialien für die Gezeitenbucht und Maelis (Aufgabe P2-24, PC 2, 05.12.2026):
  M_Portalis_Muschelkalk – helle Hauswände aus Muschelkalk (Poly Haven white_plaster_rough_01, CC0, weltbezogen)
  M_Portalis_Treibholz   – Stege, Pfähle, Brücken aus ausgeblichenem Treibholz (Poly Haven weathered_planks, CC0)
  M_Portalis_Riffstein   – Sockel, Mauern, Leuchtturm aus hellem Riffstein (Poly Haven seaworn_sandstone_brick, CC0)
  M_Portalis_Meer        – türkises Meer mit Wellen und weißer Gischt an der Küste (wasser_material.build_water, foam_cm)
  MI_Portalis_<Name>     – Farbinstanzen von M_Portalis_Farbe (material_hohemark_bauen.py muss vorher laufen):
                           Dach_Tuerkis, Koralle, Sand, Segeltuch, Netz, Korallenlicht, Perlmutt, Leuchtfeuer, Seetang, Boot_Blau
Die Texturen lädt tools/assets/polyhaven_laden.py; Import hier.
Protokoll: game/Saved/Rundgang/material_gezeitenbucht.log
"""
import os
import sys
import unreal

_repo = os.path.abspath(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), ".."))
SRC = next((p for p in (os.environ.get("PORTALIS_POLYHAVEN"), os.path.join(_repo, "downloads", "polyhaven"), "D:/MMORPG/Downloads/polyhaven")
            if p and os.path.exists(os.path.join(p, "T_weathered_planks_diff.png"))), os.path.join(_repo, "downloads", "polyhaven"))
MAT_DIR = "/Game/Portalis/Materialien"
TEX = "/Game/Portalis/Texturen/Boden"
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "material_gezeitenbucht.log")


def log(m):
    unreal.log("[Gezeitenbucht] " + m)
    lines.append(m)


tools = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary

# Farbe (r, g, b), Rauheit, Leuchten – fröhlich und klar (Thomas: bunt, gemütlich)
COLORS = {
    "Dach_Tuerkis": ((0.05, 0.45, 0.48), 0.7, 0.0),
    "Koralle": ((0.95, 0.38, 0.30), 0.75, 0.0),
    "Sand": ((0.86, 0.76, 0.56), 0.95, 0.0),
    "Segeltuch": ((0.92, 0.88, 0.78), 0.85, 0.0),
    "Netz": ((0.30, 0.24, 0.16), 0.9, 0.0),
    "Korallenlicht": ((0.3, 0.85, 1.0), 0.4, 5.0),
    "Perlmutt": ((0.82, 0.86, 0.92), 0.25, 0.15),
    "Leuchtfeuer": ((1.0, 0.78, 0.38), 0.4, 14.0),
    "Seetang": ((0.12, 0.30, 0.12), 0.8, 0.0),
    "Boot_Blau": ((0.10, 0.25, 0.55), 0.7, 0.0),
    "Boot_Gelb": ((0.92, 0.70, 0.18), 0.7, 0.0),
    "Gezeitenrune": ((0.25, 0.75, 0.95), 0.4, 3.0),
}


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
    if tex is None:
        raise RuntimeError(f"Textur fehlt: {SRC}/T_{name}_{kind}.png – erst python tools/assets/polyhaven_laden.py")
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
    else:
        m = tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    # Instanz-Gruppen und Nanite (die Bauteile landen als Instanzen in der Karte)
    for flag in ("used_with_instanced_static_meshes", "used_with_nanite"):
        try:
            m.set_editor_property(flag, True)
        except Exception:
            pass
    return m


def world_aligned(name, tex_name, tint, size_cm):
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
    link(outs["diff"], "XYZ Texture", col, "A"); link(t, "", col, "B")
    lib.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = expr(unreal.MaterialExpressionComponentMask, -300, 200, r=False, g=True, b=False, a=False)
    link(outs["arm"], "XYZ Texture", rough, "")
    lib.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log(f"{name} gebaut ({tex_name}, Kachel {size_cm:.0f} cm)")


try:
    for name in ("white_plaster_rough_01", "weathered_planks", "seaworn_sandstone_brick"):
        for kind in ("diff", "nor", "arm"):
            import_tex(name, kind)
        log(f"Textur {name} importiert")
    world_aligned("M_Portalis_Muschelkalk", "white_plaster_rough_01", (1.0, 0.97, 0.9), 300.0)
    world_aligned("M_Portalis_Treibholz", "weathered_planks", (0.9, 0.85, 0.78), 220.0)
    world_aligned("M_Portalis_Riffstein", "seaworn_sandstone_brick", (0.95, 0.92, 0.85), 260.0)

    farbe = unreal.load_asset(f"{MAT_DIR}/M_Portalis_Farbe")
    if farbe is None:
        raise RuntimeError("M_Portalis_Farbe fehlt – erst material_hohemark_bauen.py ausführen")
    for name, (c, r, g) in COLORS.items():
        p = f"{MAT_DIR}/MI_Portalis_{name}"
        mi = unreal.load_asset(p) if eal.does_asset_exist(p) else tools.create_asset(f"MI_Portalis_{name}", MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mi.set_editor_property("parent", farbe)
        lib.set_material_instance_vector_parameter_value(mi, "Farbe", unreal.LinearColor(c[0], c[1], c[2], 1))
        lib.set_material_instance_scalar_parameter_value(mi, "Rauheit", r)
        lib.set_material_instance_scalar_parameter_value(mi, "Leuchten", g)
        eal.save_loaded_asset(mi)
    log(f"{len(COLORS)} Farbinstanzen")

    # Meer: helles Türkis über dem Sand, tiefes Blau draußen, Gischt dort, wo der Grund näher als 60 cm ist
    sys.path.insert(0, os.path.join(_repo, "tools", "editor-scripts"))
    from wasser_material import build_water
    build_water(f"{MAT_DIR}/M_Portalis_Meer", (0.05, 0.45, 0.42), (0.01, 0.10, 0.22), depth_cm=400.0, opacity=0.93,
                tile_cm=1400.0, speed=(22.0, 12.0), log=log, foam_cm=60.0)
    log("FERTIG")
except Exception as e:
    log(f"FEHLER: {e}")
    raise
finally:
    os.makedirs(os.path.dirname(log_path), exist_ok=True)
    with open(log_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
