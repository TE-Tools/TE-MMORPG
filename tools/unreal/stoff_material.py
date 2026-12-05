# Einfärbbarer Stoff für NPC-Kleidung (Thomas 05.12.: „viele verschiedene NPC, verschiedenes Aussehen“).
# Echo (und Kellan) haben in der Kleidung keinen Farbregler. Das Spiel ersetzt deshalb die Kleidungs-Materialien
# durch dieses Material, übernimmt deren Bilder (Albedo/BaseColor, Normal, ORM) und färbt sie mit "Farbe" ein.
# Farben kommen aus content-data/grafik/npc-aussehen.json (PortalisNpcLook.cpp).
# Aufruf: UnrealEditor-Cmd.exe Portalis.uproject -run=pythonscript -script=tools/unreal/stoff_material.py
import unreal

ZIEL = "/Game/Portalis/Materialien/M_Portalis_Stoff"
mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
P = unreal.MaterialProperty


def ausdruck(m, klasse, x, y, **werte):
    e = mel.create_material_expression(m, klasse, x, y)
    for k, v in werte.items():
        e.set_editor_property(k, v)
    return e


def verbinde(a, a_out, b, b_in):
    if not mel.connect_material_expressions(a, a_out, b, b_in):
        raise RuntimeError(f"Verbindung fehlgeschlagen: {a_out} -> {b_in}")


def zwei(m, klasse, a, b, x, y, a_out="", b_out=""):
    e = ausdruck(m, klasse, x, y)
    verbinde(a, a_out, e, "A")
    verbinde(b, b_out, e, "B")
    return e


# Bildarten der Echo-Kleidung prüfen (Farbe = sRGB, ORM = Masken, Normal = Normal)
probe = unreal.load_asset("/Game/Characters/Echo/Materials/MI_Echo_Shirt") or None
if probe is None:
    for a in unreal.AssetRegistryHelpers.get_asset_registry().get_assets_by_class(unreal.TopLevelAssetPath("/Script/Engine", "MaterialInstanceConstant")):
        if str(a.asset_name) == "MI_Echo_Shirt":
            probe = a.get_asset()
            break
if probe:
    for t in ("Albedo", "ORM", "Normal"):
        tex = mel.get_material_instance_texture_parameter_value(probe, t)
        if tex:
            unreal.log(f"[Stoff] {t}: {tex.get_path_name()} sRGB={tex.get_editor_property('srgb')} {tex.get_editor_property('compression_settings')}")

if eal.does_asset_exist(ZIEL):
    eal.delete_asset(ZIEL)
pfad, name = ZIEL.rsplit("/", 1)
m = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, pfad, unreal.Material, unreal.MaterialFactoryNew())
m.set_editor_property("two_sided", True)
for flag in ("used_with_skeletal_mesh", "used_with_morph_targets", "used_with_clothing"):
    try:
        m.set_editor_property(flag, True)
    except Exception as e:
        unreal.log_warning(f"[Stoff] {flag}: {e}")

weiss = unreal.load_asset("/Engine/EngineResources/WhiteSquareTexture")
normal0 = unreal.load_asset("/Engine/EngineMaterials/DefaultNormal")
albedo = ausdruck(m, unreal.MaterialExpressionTextureSampleParameter2D, -1400, -200, parameter_name="Albedo", texture=weiss,
                  sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
orm = ausdruck(m, unreal.MaterialExpressionTextureSampleParameter2D, -1400, 200, parameter_name="ORM", texture=weiss,
               sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
nrm = ausdruck(m, unreal.MaterialExpressionTextureSampleParameter2D, -1400, 600, parameter_name="Normal", texture=normal0,
               sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
farbe = ausdruck(m, unreal.MaterialExpressionVectorParameter, -1000, -420, parameter_name="Farbe",
                 default_value=unreal.LinearColor(0.5, 0.5, 0.5, 1))
staerke = ausdruck(m, unreal.MaterialExpressionScalarParameter, -600, -420, parameter_name="Staerke", default_value=0.85)
hell = ausdruck(m, unreal.MaterialExpressionScalarParameter, -1000, -520, parameter_name="Helligkeit", default_value=2.2)
hat_orm = ausdruck(m, unreal.MaterialExpressionScalarParameter, -1000, 380, parameter_name="HatORM", default_value=1.0)

# Grundfarbe = Mischung aus Original und (graues Original × Farbe × Helligkeit)
grau = ausdruck(m, unreal.MaterialExpressionDesaturation, -1000, -200)
verbinde(albedo, "RGB", grau, "")
getoent = zwei(m, unreal.MaterialExpressionMultiply, grau, farbe, -800, -200, b_out="RGB")
heller = zwei(m, unreal.MaterialExpressionMultiply, getoent, hell, -600, -200)
misch = ausdruck(m, unreal.MaterialExpressionLinearInterpolate, -400, -200)
verbinde(albedo, "RGB", misch, "A")
verbinde(heller, "", misch, "B")
verbinde(staerke, "", misch, "Alpha")
mel.connect_material_property(misch, "", P.MP_BASE_COLOR)

# ORM nur, wenn die Kleidung eins hat (Kellan: nein) – sonst feste Werte (matt, kein Metall)
def orm_kanal(kanal, ohne, y):
    k = ausdruck(m, unreal.MaterialExpressionComponentMask, -1000, y, r=kanal == "R", g=kanal == "G", b=kanal == "B", a=False)
    verbinde(orm, "RGB", k, "")
    c = ausdruck(m, unreal.MaterialExpressionConstant, -1000, y + 80, r=ohne)
    l = ausdruck(m, unreal.MaterialExpressionLinearInterpolate, -700, y)
    verbinde(c, "", l, "A")
    verbinde(k, "", l, "B")
    verbinde(hat_orm, "", l, "Alpha")
    return l

mel.connect_material_property(orm_kanal("R", 1.0, 100), "", P.MP_AMBIENT_OCCLUSION)
mel.connect_material_property(orm_kanal("G", 0.85, 260), "", P.MP_ROUGHNESS)
mel.connect_material_property(orm_kanal("B", 0.0, 420), "", P.MP_METALLIC)
mel.connect_material_property(nrm, "RGB", P.MP_NORMAL)

mel.recompile_material(m)
eal.save_asset(ZIEL)
unreal.log(f"[Stoff] {ZIEL} gespeichert. FERTIG")
