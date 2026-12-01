"""
Kitschige Blumen-Sträußchen für den Blumenteppich im Grünschleier (Thomas 01.12.: „komplette Wiese mit ganz vielen
Blumen, richtig übertrieben“). Baut mit GeometryScript sehr sparsame Modelle (ca. 300 Dreiecke je Sträußchen):
je Farbe ein Strauß aus vier Blumen mit Stiel, Blatt, fünf Blütenblättern (flache Scheiben) und gelber Mitte.
Farben stecken in den Eckpunkten → ein Material für alle (M_Portalis_Eckfarbe). Das Bodenmaterial (Set „natur“)
streut sie als Gras-Arten automatisch um den Spieler.
Protokoll: game/Saved/Rundgang/blumen_meshes.log
"""
import math
import os
import random
import unreal

DIR = "/Game/Portalis/Blumen"
MAT_DIR = "/Game/Portalis/Materialien"
COLORS = {
    "Rosa": (1.0, 0.18, 0.55), "Pink": (0.95, 0.08, 0.85), "Lila": (0.55, 0.18, 1.0), "Blau": (0.18, 0.55, 1.0),
    "Gelb": (1.0, 0.82, 0.05), "Orange": (1.0, 0.42, 0.06), "Rot": (1.0, 0.07, 0.12), "Weiss": (1.0, 1.0, 1.0),
}
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "blumen_meshes.log")
lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
P = unreal.GeometryScript_Primitives
E = unreal.GeometryScript_MeshEdits
VC = unreal.GeometryScript_VertexColors
U = unreal.GeometryScript_NewAssetUtils
rnd = random.Random(77)


def log(m):
    unreal.log("[Blumen] " + m)
    lines.append(m)


def material():
    name = "M_Portalis_Eckfarbe"
    path = f"{MAT_DIR}/{name}"
    if eal.does_asset_exist(path):
        mat = unreal.load_asset(path)
        lib.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    vc = lib.create_material_expression(mat, unreal.MaterialExpressionVertexColor, -600, 0)
    lib.connect_material_property(vc, "", unreal.MaterialProperty.MP_BASE_COLOR)
    # Leuchten = Farbe × Alpha (Blüten leicht leuchtend, Stiele nicht)
    mul = lib.create_material_expression(mat, unreal.MaterialExpressionMultiply, -300, 150)
    lib.connect_material_expressions(vc, "", mul, "A")
    lib.connect_material_expressions(vc, "A", mul, "B")
    lib.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    r = lib.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 300)
    r.set_editor_property("r", 0.6)
    lib.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    return mat


def piece(target, build, color, alpha, xf):
    """Baut ein Teil in ein eigenes Gitter, färbt es ein und hängt es an."""
    tmp = unreal.DynamicMesh()
    build(tmp)
    VC.set_mesh_constant_vertex_color(tmp, unreal.LinearColor(color[0], color[1], color[2], alpha), unreal.GeometryScriptColorFlags())
    E.append_mesh(target, tmp, xf)


def T(loc=(0, 0, 0), rot=(0, 0, 0), scale=(1, 1, 1)):
    return unreal.Transform(unreal.Vector(*loc), unreal.Rotator(roll=rot[2], pitch=rot[0], yaw=rot[1]), unreal.Vector(*scale))


def flower(mesh, x, y, h, p, color):
    opt = unreal.GeometryScriptPrimitiveOptions()
    green = (0.10, 0.42, 0.06)
    piece(mesh, lambda m: P.append_cylinder(m, opt, T(), 0.8, h, 4, 0, False), green, 0.0, T((x, y, 0)))
    ly = rnd.uniform(0, 360)
    piece(mesh, lambda m: P.append_disc(m, opt, T(), 1.0, 6), (0.16, 0.55, 0.08), 0.0,
          T((x + math.cos(math.radians(ly)) * p * 0.5, y + math.sin(math.radians(ly)) * p * 0.5, h * 0.35), (30, ly, 0), (p * 0.9, p * 0.35, 1)))
    for k in range(5):
        a = k * 72 + rnd.uniform(-8, 8)
        ca, sa = math.cos(math.radians(a)), math.sin(math.radians(a))
        piece(mesh, lambda m: P.append_disc(m, opt, T(), 1.0, 6), color, 0.35,
              T((x + ca * p * 0.5, y + sa * p * 0.5, h + 0.5), (15, a, 0), (p * 0.55, p * 0.3, 1)))
    heart = (1.0, 1.0, 0.85) if color[0] < 0.5 else (1.0, 0.72, 0.05)
    piece(mesh, lambda m: P.append_sphere_lat_long(m, opt, T(), 1.0, 3, 4), heart, 0.5, T((x, y, h + 1.0), (0, 0, 0), (p * 0.28, p * 0.28, p * 0.16)))


try:
    mat = material()
    made = 0
    for name, col in COLORS.items():
        mesh = unreal.DynamicMesh()
        for k in range(4):
            a = rnd.uniform(0, 2 * math.pi)
            d = 0 if k == 0 else rnd.uniform(8, 22)
            flower(mesh, math.cos(a) * d, math.sin(a) * d, rnd.uniform(22, 45), rnd.uniform(9, 14), col)
        path = f"{DIR}/SM_Kitschblume_{name}"
        if eal.does_asset_exist(path):
            eal.delete_asset(path)
        o = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
        o.set_editor_property("enable_collision", False)
        o.set_editor_property("enable_nanite", False)
        o.set_editor_property("enable_recompute_normals", True)
        sm, outcome = U.create_new_static_mesh_asset_from_mesh(mesh, path, o)
        if not sm:
            raise RuntimeError(f"{path}: {outcome}")
        sm.set_material(0, mat)
        eal.save_loaded_asset(sm)
        made += 1
        log(f"{path}: {mesh.get_triangle_count() if hasattr(mesh, 'get_triangle_count') else '?'} Dreiecke")
    log(f"{made} Blumen-Sträußchen. FERTIG")
except Exception as e:
    log(f"FEHLER: {e}")
    raise
finally:
    os.makedirs(os.path.dirname(log_path), exist_ok=True)
    with open(log_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
