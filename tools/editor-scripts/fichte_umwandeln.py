"""
Wandelt die Fichten aus dem Fab-Paket „Megaplants: Norway Spruce“ (Skelett-Bäume mit Wind) in normale
Nanite-Modelle um, damit sie zu Hunderten im Gelände stehen können (Aufgabe P2-21, PC 2).
Ergebnis: /Game/Portalis/Pflanzen/SM_Fichte_A … _D (nicht im Repo – Fab-Lizenz, siehe docs/credits.md).
Voraussetzung: Ordner game/Content/Megaplant_Library aus dem Launcher (tools/assets/fab_pakete_kopieren.ps1).
Protokoll: game/Saved/Rundgang/fichte_umwandeln.log
"""
import os
import unreal

SRC = "/Game/Megaplant_Library/Tree_Norway_Spruce/Tree_Norway_Spruce_01/Tree_Norway_Spruce_01_"
DST = "/Game/Portalis/Pflanzen/SM_Fichte_"
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "fichte_umwandeln.log")


def log(m):
    unreal.log("[Fichte] " + m)
    lines.append(m)


def find_create():
    for name in dir(unreal):
        if name.startswith("GeometryScript"):
            lib = getattr(unreal, name)
            if hasattr(lib, "create_new_static_mesh_asset_from_mesh"):
                return lib.create_new_static_mesh_asset_from_mesh
    raise RuntimeError("create_new_static_mesh_asset_from_mesh nicht gefunden")


TEX = "/Game/Megaplant_Library/Tree_Norway_Spruce/Textures/T_Norway_Spruce_"
MAT_DIR = "/Game/Portalis/Pflanzen"
lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary


def make_mat(name, tex, masked):
    """Eigenes einfaches Material aus der Fichten-Textur. Die Original-Materialien hängen am experimentellen
    Zusatzmodul „Procedural Vegetation“ (nicht eingeschaltet) und bleiben deshalb unsichtbar."""
    path = f"{MAT_DIR}/{name}"
    if eal.does_asset_exist(path):
        mat = unreal.load_asset(path)
        lib.delete_all_material_expressions(mat)
    else:
        mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    t = lib.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -500, 0)
    t.set_editor_property("texture", unreal.load_asset(TEX + tex))
    lib.connect_material_property(t, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    r = lib.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 250)
    r.set_editor_property("r", 0.85)
    lib.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    if masked:
        mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        mat.set_editor_property("two_sided", True)
        mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
        lib.connect_material_property(t, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
        sub = lib.create_material_expression(mat, unreal.MaterialExpressionMultiply, -250, 100)
        lib.connect_material_expressions(t, "RGB", sub, "A")
        sub.set_editor_property("const_b", 0.5)
        lib.connect_material_property(sub, "", unreal.MaterialProperty.MP_SUBSURFACE_COLOR)
    for flag in ("used_with_nanite", "used_with_instanced_static_meshes"):
        try:
            mat.set_editor_property(flag, True)
        except Exception:
            pass
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log(f"{name} gebaut")
    return mat


try:
    U = unreal.GeometryScript_AssetUtils
    create = find_create()
    OWN = [make_mat("M_Portalis_Fichte_Rinde", "Bark_01_C", False),
           make_mat("M_Portalis_Fichte_Nadeln", "Foliage_01_CA", True),
           make_mat("M_Portalis_Fichte_Zapfen", "Decorations_01_C", True)]
    for v in "ABCD":
        sk = unreal.load_asset(SRC + v)
        if not sk:
            log(f"{v}: Quelle fehlt")
            continue
        if unreal.EditorAssetLibrary.does_asset_exist(DST + v):
            unreal.EditorAssetLibrary.delete_asset(DST + v)
        dm = unreal.DynamicMesh()
        read = unreal.GeometryScriptMeshReadLOD()
        read.lod_type = unreal.GeometryScriptLODType.SOURCE_MODEL
        read.lod_index = 0
        dm, outcome = U.copy_mesh_from_skeletal_mesh(sk, dm, unreal.GeometryScriptCopyMeshFromAssetOptions(), read)
        log(f"{v}: gelesen ({outcome}), {dm.get_triangle_count()} Dreiecke")
        opt = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
        opt.enable_nanite = True
        ns = sk.get_editor_property("nanite_settings")   # Blattwerk-Einstellungen (Voxel) vom Original übernehmen
        ns.enabled = True
        opt.nanite_settings = ns
        opt.enable_collision = False   # Stamm-Kollision setzt das Weltskript bei Bedarf selbst
        res = create(dm, DST + v, opt)
        sm = res[0] if isinstance(res, tuple) else res
        mats, slots = U.get_material_list_from_skeletal_mesh(sk)
        sms = []
        for i, m in enumerate(mats):
            s = unreal.StaticMaterial()
            s.material_interface = OWN[i] if i < len(OWN) else m
            s.material_slot_name = slots[i]
            sms.append(s)
        sm.set_editor_property("static_materials", sms)
        unreal.EditorAssetLibrary.save_loaded_asset(sm)
        b = sm.get_bounds()
        log(f"{v}: {DST + v} gespeichert, Höhe {b.box_extent.z * 2 / 100:.1f} m, {len(sms)} Materialien")
except Exception as e:
    import traceback
    log("FEHLER: " + str(e))
    log(traceback.format_exc())

os.makedirs(os.path.dirname(log_path), exist_ok=True)
with open(log_path, "w", encoding="utf-8") as f:
    f.write("\n".join(lines) + "\n")
