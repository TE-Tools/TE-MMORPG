"""
Element-Effekte der Völker, Teil 1 (Aufgabe P2-33; Thomas, 01.12.: „dann selber bauen bitte“):
  - importiert die selbst gemalten Bildchen aus tools/assets/effekt_bilder/ (effekt_bilder_malen.py) nach
    /Game/Portalis/Effekte/Bilder/T_Effekt_<name>
  - legt zwei Partikel-Materialien an (für Niagara-Sprites):
      M_Portalis_Effekt          durchscheinend (Blätter, Federn, Tropfen, Blasen, Schaum)
      M_Portalis_Effekt_Leuchten additiv, leuchtet (Glanz, Funke, Windschliere, Wirbel)
    beide: Farbe = Bild × Partikelfarbe × Parameter „Farbe“ (für Teile ohne Partikelsystem, z. B. die Heil-Effekte im Spiel),
    Deckkraft = Bild-Alpha × Partikel-Alpha, unbeleuchtet, beidseitig
  - und je Bild eine Instanz MI_Effekt_<name> (Parameter „Bild“)
Die Niagara-Systeme selbst (NS_Portalis_<Luft|Natur|Wasser>_Hand und _Aura) baut PC 2 im Editor aus Unreals
Vorlagen – Anleitung in docs/AUFGABEN-PC2.md, P2-33. Das Spiel hängt sie automatisch an (PortalisFireForm.cpp).
Protokoll: game/Saved/Rundgang/effekte.log
"""
import os
import unreal

_repo = os.path.abspath(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), ".."))
SRC = os.path.join(_repo, "tools", "assets", "effekt_bilder")
DIR = "/Game/Portalis/Effekte"
TEX = DIR + "/Bilder"
GLOW = {"glanz", "funke", "windschliere", "wirbel"}
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "effekte.log")


def log(m):
    unreal.log("[Effekte] " + m)
    lines.append(m)


tools = unreal.AssetToolsHelpers.get_asset_tools()
lib = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary


def import_tex(name):
    task = unreal.AssetImportTask()
    task.filename = os.path.join(SRC, name + ".png")
    task.destination_path = TEX
    task.destination_name = "T_Effekt_" + name
    task.automated = True
    task.save = False
    task.replace_existing = True
    tools.import_asset_tasks([task])
    tex = unreal.load_asset(f"{TEX}/T_Effekt_{name}")
    tex.set_editor_property("srgb", True)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_EFFECTS)
    eal.save_loaded_asset(tex)
    return tex


def base_material(name, blend, first_tex):
    path = f"{DIR}/{name}"
    if eal.does_asset_exist(path):
        mat = unreal.load_asset(path)
        lib.delete_all_material_expressions(mat)
    else:
        mat = tools.create_asset(name, DIR, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("blend_mode", blend)
    mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mat.set_editor_property("two_sided", True)
    mat.set_editor_property("used_with_niagara_sprites", True)
    mat.set_editor_property("used_with_static_lighting", True)

    def expr(cls, x, y, **props):
        e = lib.create_material_expression(mat, cls, x, y)
        for k, v in props.items():
            e.set_editor_property(k, v)
        return e

    def link(a, out, b, inp):
        if not lib.connect_material_expressions(a, out, b, inp):
            log(f"WARNUNG: {a.get_name()}.{out} -> {b.get_name()}.{inp}")

    tex = expr(unreal.MaterialExpressionTextureSampleParameter2D, -600, 0, parameter_name="Bild", texture=first_tex)
    pc = expr(unreal.MaterialExpressionParticleColor, -600, 300)
    tint = expr(unreal.MaterialExpressionVectorParameter, -600, 500, parameter_name="Farbe", default_value=unreal.LinearColor(1.0, 1.0, 1.0, 1.0))
    pcol = expr(unreal.MaterialExpressionMultiply, -450, 350)
    link(pc, "RGB", pcol, "A"); link(tint, "", pcol, "B")
    rgb = expr(unreal.MaterialExpressionMultiply, -300, 0)
    link(tex, "RGB", rgb, "A"); link(pcol, "", rgb, "B")
    strength = expr(unreal.MaterialExpressionScalarParameter, -300, 200, parameter_name="Leuchten",
                    default_value=3.0 if blend == unreal.BlendMode.BLEND_ADDITIVE else 1.0)
    emis = expr(unreal.MaterialExpressionMultiply, -100, 0)
    link(rgb, "", emis, "A"); link(strength, "", emis, "B")
    alpha = expr(unreal.MaterialExpressionMultiply, -300, 400)
    link(tex, "A", alpha, "A"); link(pc, "A", alpha, "B")
    lib.connect_material_property(emis, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.connect_material_property(alpha, "", unreal.MaterialProperty.MP_OPACITY)
    lib.recompile_material(mat)
    eal.save_loaded_asset(mat)
    log(f"Material gebaut: {path}")
    return mat


def instance(name, parent, tex):
    path = f"{DIR}/MI_Effekt_{name}"
    if eal.does_asset_exist(path):
        mi = unreal.load_asset(path)
    else:
        mi = tools.create_asset(f"MI_Effekt_{name}", DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    unreal.MaterialEditingLibrary.set_material_instance_parent(mi, parent)
    unreal.MaterialEditingLibrary.set_material_instance_texture_parameter_value(mi, "Bild", tex)
    eal.save_loaded_asset(mi)
    log(f"Instanz: {path}")


try:
    names = sorted(f[:-4] for f in os.listdir(SRC) if f.endswith(".png"))
    log(f"{len(names)} Bilder in {SRC}")
    texs = {n: import_tex(n) for n in names}
    soft = base_material("M_Portalis_Effekt", unreal.BlendMode.BLEND_TRANSLUCENT, texs[names[0]])
    glow = base_material("M_Portalis_Effekt_Leuchten", unreal.BlendMode.BLEND_ADDITIVE, texs["glanz"])
    for n in names:
        instance(n, glow if n in GLOW else soft, texs[n])
    log("FERTIG")
except Exception as e:
    log(f"FEHLER: {e}")
    raise
finally:
    os.makedirs(os.path.dirname(log_path), exist_ok=True)
    with open(log_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
