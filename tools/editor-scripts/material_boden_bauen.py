"""
Importiert die Poly-Haven-Bodentexturen (CC0) und baut daraus das Bodenmaterial M_Portalis_Boden:
 - 4 Schichten (Gras, Erde, Weg, Fels) passend zu den Layer-Infos aus ElderBoom
 - jede Schicht in zwei Kachelgrößen gemischt (gegen sichtbare Wiederholung)
 - automatisches 3D-Gras (LandscapeGrassType) auf der Grasschicht

Quellen: T_<name>_{diff,nor,arm}.png aus tools/assets/polyhaven_laden.py
  (Ordner: PORTALIS_POLYHAVEN, sonst <Repo>/downloads/polyhaven, sonst D:/MMORPG/Downloads/polyhaven auf PC 1)
Protokoll: game/Saved/Rundgang/material_boden.log
"""
import os
import unreal

_repo = os.path.abspath(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), ".."))
SRC = next((p for p in (os.environ.get("PORTALIS_POLYHAVEN"), os.path.join(_repo, "downloads", "polyhaven"), "D:/MMORPG/Downloads/polyhaven")
            if p and os.path.exists(os.path.join(p, "T_dark_rock_diff.png" if os.environ.get("PORTALIS_BODEN_SET") == "glut" else "T_leafy_grass_diff.png"))), os.path.join(_repo, "downloads", "polyhaven"))
TEX_DIR = "/Game/Portalis/Texturen/Boden"
MAT_DIR = "/Game/Portalis/Materialien"
# Welches Gebiet? Umgebungsvariable PORTALIS_BODEN_SET: "erde" (Falkenrast, Standard) oder "glut" (Glutkessel)
SET = os.environ.get("PORTALIS_BODEN_SET", "erde").lower()
SETS = {
    "erde": ("M_Portalis_Boden", True, {  # Layer-Info → Poly-Haven-Name
        "/Game/ElderboomVillage/Landscape/LI_Grass": "leafy_grass",
        "/Game/ElderboomVillage/Landscape/LI_Dirt": "forest_ground_04",
        "/Game/ElderboomVillage/Landscape/LI_Path": "grass_path_2",
        "/Game/ElderboomVillage/Landscape/LI_Rock": "rock_face_03",
    }),
    # Glutkessel (docs/design/STARTGEBIETE.md): Asche, rote Erde, Weg, Basalt – gleiche Schichtnamen, kein Gras
    "glut": ("M_Portalis_Glutboden", False, {
        "/Game/ElderboomVillage/Landscape/LI_Grass": "burned_ground_01",
        "/Game/ElderboomVillage/Landscape/LI_Dirt": "cracked_red_ground",
        "/Game/ElderboomVillage/Landscape/LI_Path": "red_laterite_soil_stones",
        "/Game/ElderboomVillage/Landscape/LI_Rock": "dark_rock",
    }),
    # Frostkamm (P2-14, PC 2): Schnee, Geröll, festgetretener Schnee, Fels – kein Gras
    "frost": ("M_Portalis_Frostboden", False, {
        "/Game/ElderboomVillage/Landscape/LI_Grass": "snow_02",
        "/Game/ElderboomVillage/Landscape/LI_Dirt": "rocky_gravel",
        "/Game/ElderboomVillage/Landscape/LI_Path": "snow_floor",
        "/Game/ElderboomVillage/Landscape/LI_Rock": "rock_face_04",
    }),
    # Grünschleier (P2-15, PC 2): Laub und Moos, Walderde, Holzschnitzelweg, bemooster Fels – mit Gras
    "natur": ("M_Portalis_Naturboden", True, {
        "/Game/ElderboomVillage/Landscape/LI_Grass": "forest_leaves_03",
        "/Game/ElderboomVillage/Landscape/LI_Dirt": "mud_forest",
        "/Game/ElderboomVillage/Landscape/LI_Path": "wood_chip_path",
        "/Game/ElderboomVillage/Landscape/LI_Rock": "mossy_rock",
    }),
}
MAT_NAME, WITH_GRASS, LAYERS = SETS[SET]
# Helligkeit je Schicht (Asche soll dunkel sein, Basalt fast schwarz; Schnee nicht grell; Waldboden schattig)
TINT = {
    "glut": {"burned_ground_01": 0.5, "dark_rock": 0.7, "cracked_red_ground": 0.7, "red_laterite_soil_stones": 0.5},
    "frost": {"snow_02": 0.9, "snow_floor": 0.8, "rock_face_04": 0.75, "rocky_gravel": 0.8},
    "natur": {"forest_leaves_03": 0.42, "mud_forest": 0.5, "mossy_rock": 0.6, "wood_chip_path": 0.6},
}.get(SET, {})
NEAR_TILE_M, FAR_TILE_M = 4.0, 19.0
if os.environ.get("PORTALIS_BODEN_SET", "erde") != "erde":
    NEAR_TILE_M, FAR_TILE_M = 5.0, 31.0   # größere Kacheln, weniger Wiederholung
REIMPORT = True   # Quellbilder sind 8-Bit (16-Bit-PNG führte zu weißem Boden)

lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", f"material_boden_{SET}.log")
def log(m):
    unreal.log("[Boden] " + m)
    lines.append(m)

tools = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary

try:
    # 1) Texturen importieren
    def import_tex(name, kind):
        dest_name = f"T_{name}_{kind}"
        path = f"{TEX_DIR}/{dest_name}"
        if REIMPORT or not eal.does_asset_exist(path):   # überschreibt vorhandene Fassung
            task = unreal.AssetImportTask()
            task.filename = f"{SRC}/T_{name}_{kind}.png"
            task.destination_path = TEX_DIR
            task.destination_name = dest_name
            task.automated = True
            task.save = False
            task.replace_existing = True
            tools.import_asset_tasks([task])
        tex = unreal.load_asset(path)
        if kind == "diff":
            # 16-Bit-PNG wird sonst als lineare Daten eingestuft → ausgewaschen hell
            tex.set_editor_property("srgb", True)
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
        if kind == "nor":
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            tex.set_editor_property("srgb", False)
        elif kind == "arm":
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
            tex.set_editor_property("srgb", False)
        eal.save_loaded_asset(tex)
        return tex

    layer_tex = {}
    LAYERS_BY_LAYER = {}
    for li_path, name in LAYERS.items():
        li = unreal.load_asset(li_path)
        layer_name = str(li.get_editor_property("layer_name"))
        layer_tex[layer_name] = {k: import_tex(name, k) for k in ("diff", "nor", "arm")}
        LAYERS_BY_LAYER[layer_name] = name
        log(f"Schicht {layer_name}: {name} importiert")

    grass_type = None
    if WITH_GRASS:
        # 2) Graswiese als LandscapeGrassType
        gt_path = f"{MAT_DIR}/LGT_Wiese"
        grass_type = (unreal.load_asset(gt_path) if eal.does_asset_exist(gt_path)
                      else tools.create_asset("LGT_Wiese", MAT_DIR, unreal.LandscapeGrassType, unreal.LandscapeGrassTypeFactory()))
        def variety(mesh_name, density, cull_start, cull_end, smin, smax):
            v = unreal.GrassVariety()
            v.set_editor_property("grass_mesh", unreal.load_asset(f"/Game/ElderboomVillage/Meshes/{mesh_name}"))
            v.set_editor_property("grass_density", unreal.PerPlatformFloat(default=density))
            v.set_editor_property("start_cull_distance", unreal.PerPlatformInt(default=cull_start))
            v.set_editor_property("end_cull_distance", unreal.PerPlatformInt(default=cull_end))
            v.set_editor_property("scale_x", unreal.FloatInterval(smin, smax))
            v.set_editor_property("random_rotation", True)
            v.set_editor_property("align_to_surface", True)
            v.set_editor_property("use_grid", True)
            v.set_editor_property("placement_jitter", 1.0)
            v.set_editor_property("cast_dynamic_shadow", False)
            return v
        grass_type.set_editor_property("grass_varieties", [
            variety("SM_Grass_Clumps_rbojr_Var1_lod1", 18.0, 4000, 7000, 0.7, 1.2),
            variety("SM_Grass_Clumps_rbojr_Var2_lod1", 14.0, 4000, 7000, 0.7, 1.2),
            variety("SM_Grass_Clumps_rbojr_Var3_lod1", 10.0, 4000, 7000, 0.7, 1.2),
            variety("SM_05_05", 2.5, 3000, 5000, 0.8, 1.1),
        ])
        eal.save_loaded_asset(grass_type)
        log("Graswiese angelegt (3 Grasarten, Gänseblümchen)")


    # 3) Material bauen
    mat_path = f"{MAT_DIR}/{MAT_NAME}"
    if eal.does_asset_exist(mat_path):
        mat = unreal.load_asset(mat_path)
        lib.delete_all_material_expressions(mat)   # neu aufbauen, Verweise bleiben gültig
    else:
        mat = tools.create_asset(MAT_NAME, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())

    def expr(cls, x, y):
        return lib.create_material_expression(mat, cls, x, y)

    near = expr(unreal.MaterialExpressionLandscapeLayerCoords, -1600, 0)
    near.set_editor_property("mapping_scale", NEAR_TILE_M)
    far = expr(unreal.MaterialExpressionLandscapeLayerCoords, -1600, 300)
    far.set_editor_property("mapping_scale", FAR_TILE_M)

    blend_color = expr(unreal.MaterialExpressionLandscapeLayerBlend, 200, -400)
    blend_normal = expr(unreal.MaterialExpressionLandscapeLayerBlend, 200, 200)
    blend_rough = expr(unreal.MaterialExpressionLandscapeLayerBlend, 200, 800)
    inputs = []
    for name in layer_tex:
        li = unreal.LayerBlendInput()
        li.set_editor_property("layer_name", name)
        li.set_editor_property("blend_type", unreal.LandscapeLayerBlendType.LB_WEIGHT_BLEND)
        li.set_editor_property("preview_weight", 1.0 if name == list(layer_tex)[0] else 0.0)
        inputs.append(li)
    for b in (blend_color, blend_normal, blend_rough):
        b.set_editor_property("layers", inputs)

    y = -600
    for name, t in layer_tex.items():
        d_near = expr(unreal.MaterialExpressionTextureSample, -1100, y)
        d_near.set_editor_property("texture", t["diff"])
        d_far = expr(unreal.MaterialExpressionTextureSample, -1100, y + 220)
        d_far.set_editor_property("texture", t["diff"])
        n_near = expr(unreal.MaterialExpressionTextureSample, -1100, y + 440)
        n_near.set_editor_property("texture", t["nor"])
        n_near.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        r_near = expr(unreal.MaterialExpressionTextureSample, -1100, y + 660)
        r_near.set_editor_property("texture", t["arm"])
        r_near.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        for s, c in ((d_near, near), (d_far, far), (n_near, near), (r_near, near)):
            lib.connect_material_expressions(c, "", s, "UVs")
        mix = expr(unreal.MaterialExpressionLinearInterpolate, -700, y + 100)
        mix.set_editor_property("const_alpha", 0.45)
        lib.connect_material_expressions(d_near, "RGB", mix, "A")
        lib.connect_material_expressions(d_far, "RGB", mix, "B")
        src_name = LAYERS_BY_LAYER[name]
        if src_name in TINT:
            tint = expr(unreal.MaterialExpressionMultiply, -500, y + 100)
            tint.set_editor_property("const_b", TINT[src_name])
            lib.connect_material_expressions(mix, "", tint, "A")
            mix = tint
        lib.connect_material_expressions(mix, "", blend_color, f"Layer {name}")
        lib.connect_material_expressions(n_near, "RGB", blend_normal, f"Layer {name}")
        lib.connect_material_expressions(r_near, "G", blend_rough, f"Layer {name}")
        y += 1000

    color_out = blend_color
    if SET != "erde":
        # Großflächige Hell-Dunkel-Flecken (40–150 m) gegen das sichtbare Kachelmuster
        wpos = expr(unreal.MaterialExpressionWorldPosition, -400, 1600)
        macro = expr(unreal.MaterialExpressionNoise, -200, 1600)
        macro.set_editor_property("scale", 0.00018)
        macro.set_editor_property("levels", 3)
        macro.set_editor_property("output_min", 0.62)
        macro.set_editor_property("output_max", 1.25)
        lib.connect_material_expressions(wpos, "", macro, "")
        mul = expr(unreal.MaterialExpressionMultiply, 450, -400)
        lib.connect_material_expressions(blend_color, "", mul, "A")
        lib.connect_material_expressions(macro, "", mul, "B")
        color_out = mul
    lib.connect_material_property(color_out, "", unreal.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(blend_normal, "", unreal.MaterialProperty.MP_NORMAL)
    lib.connect_material_property(blend_rough, "", unreal.MaterialProperty.MP_ROUGHNESS)

    if WITH_GRASS:
        # 3D-Gras auf der Grasschicht
        grass_layer = list(layer_tex)[0]
        sample = expr(unreal.MaterialExpressionLandscapeLayerSample, 200, 1400)
        sample.set_editor_property("parameter_name", grass_layer)
        gout = expr(unreal.MaterialExpressionLandscapeGrassOutput, 600, 1400)
        gi = unreal.GrassInput()
        gi.set_editor_property("name", "Wiese")
        gi.set_editor_property("grass_type", grass_type)
        gout.set_editor_property("grass_types", [gi])
        lib.connect_material_expressions(sample, "", gout, "Wiese")


    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log(f"Material gebaut: {mat_path} (Schichten: {', '.join(layer_tex)})")
    log("FERTIG")
except Exception as e:
    log(f"FEHLER: {e}")
    raise
finally:
    with open(log_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
