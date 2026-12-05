# Element-Waffen (E71, P2-62): legt zwei Materialien an
#   M_Portalis_Waffe_Element – die Klinge selbst: Originaltextur des Schwerts, eingefärbt, mit wanderndem Element-Leuchten
#   M_Portalis_Waffe_Aura    – dünne Hülle um die Klinge (additiv, unbeleuchtet): flackerndes/fließendes Element
# Farben, Tempo und Stärke kommen zur Spielzeit aus content-data/grafik/waffen.json.
# Aufruf: UnrealEditor-Cmd.exe Portalis.uproject -run=pythonscript -script=tools/unreal/waffen_materialien.py
import unreal

PFAD = "/Game/Portalis/Materialien/Waffen"
mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()


def neu(name):
    voll = f"{PFAD}/{name}"
    if eal.does_asset_exist(voll):
        eal.delete_asset(voll)
    return tools.create_asset(name, PFAD, unreal.Material, unreal.MaterialFactoryNew())


def ausdruck(m, klasse, x, y, **werte):
    e = mel.create_material_expression(m, klasse, x, y)
    for k, v in werte.items():
        e.set_editor_property(k, v)
    return e


def vparam(m, name, farbe, x, y):
    return ausdruck(m, unreal.MaterialExpressionVectorParameter, x, y, parameter_name=name,
                    default_value=unreal.LinearColor(*farbe))


def sparam(m, name, wert, x, y):
    return ausdruck(m, unreal.MaterialExpressionScalarParameter, x, y, parameter_name=name, default_value=wert)


def rgb(m, quelle, x, y):
    mask = ausdruck(m, unreal.MaterialExpressionComponentMask, x, y, r=True, g=True, b=True, a=False)
    mel.connect_material_expressions(quelle, "", mask, "")
    return mask


def zwei(m, klasse, a, b, x, y, a_out="", b_out=""):
    e = ausdruck(m, klasse, x, y)
    mel.connect_material_expressions(a, a_out, e, "A")
    mel.connect_material_expressions(b, b_out, e, "B")
    return e


def muster(m, x, y, dichte_name, dichte, tempo_name, tempo, rauschen_name="Rauschen"):
    """Rauschwert 0..1, der mit der Zeit durch die Waffe wandert (Position relativ zur Waffe)."""
    welt = ausdruck(m, unreal.MaterialExpressionWorldPosition, x, y)
    obj = ausdruck(m, unreal.MaterialExpressionObjectPositionWS, x, y + 80)
    rel = zwei(m, unreal.MaterialExpressionSubtract, welt, obj, x + 200, y)
    d = sparam(m, dichte_name, dichte, x + 200, y + 120)
    skal = zwei(m, unreal.MaterialExpressionDivide, rel, d, x + 400, y)
    zeit = ausdruck(m, unreal.MaterialExpressionTime, x + 200, y + 220)
    t = rgb(m, vparam(m, tempo_name, tempo, x + 200, y + 300), x + 400, y + 300)
    bew = zwei(m, unreal.MaterialExpressionMultiply, zeit, t, x + 600, y + 220)
    pos = zwei(m, unreal.MaterialExpressionAdd, skal, bew, x + 800, y)
    n = ausdruck(m, unreal.MaterialExpressionNoise, x + 1000, y, scale=1.0, quality=1, levels=4,
                 output_min=0.0, output_max=1.0, turbulence=True)
    mel.connect_material_expressions(pos, "", n, "Position")
    return n


def textur(m, pfad, x, y):
    tex = unreal.load_asset(pfad)
    s = ausdruck(m, unreal.MaterialExpressionTextureSample, x, y, texture=tex)
    ct = tex.get_editor_property("compression_settings")
    if ct == unreal.TextureCompressionSettings.TC_NORMALMAP:
        s.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    elif ct == unreal.TextureCompressionSettings.TC_MASKS:
        s.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    elif not tex.get_editor_property("srgb"):
        s.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    return s


def klinge():
    m = neu("M_Portalis_Waffe_Element")
    T = "/Game/FreeMeleeWeaps/Textures/"
    bc = textur(m, T + "T_SWOR01_BaseColor", -1400, -600)
    nm = textur(m, T + "T_SWOR01_Normal_", -1400, -300)
    orm = textur(m, T + "T_SWOR01_OcclusionRoughnessMetallic_", -1400, 0)
    grund = rgb(m, vparam(m, "Grundfarbe", (1, 1, 1, 1), -1400, -800), -1200, -800)
    # Einfärben: Helligkeit der Originaltextur x Grundfarbe (behält Kratzer und Gravuren)
    hell = ausdruck(m, unreal.MaterialExpressionDesaturation, -1100, -600)
    mel.connect_material_expressions(bc, "RGB", hell, "")
    misch = sparam(m, "Einfaerben", 0.0, -1100, -450)
    farbig = zwei(m, unreal.MaterialExpressionMultiply, hell, grund, -900, -650)
    basis = ausdruck(m, unreal.MaterialExpressionLinearInterpolate, -700, -600)
    mel.connect_material_expressions(bc, "RGB", basis, "A")
    mel.connect_material_expressions(farbig, "", basis, "B")
    mel.connect_material_expressions(misch, "", basis, "Alpha")
    mel.connect_material_property(basis, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(nm, "RGB", unreal.MaterialProperty.MP_NORMAL)
    mel.connect_material_property(orm, "G", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(orm, "B", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(orm, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
    # Element-Leuchten: Rauschen hoch Schärfe → feine leuchtende Adern, die durch die Klinge wandern
    n = muster(m, -1400, 400, "Musterdichte", 6.0, "Tempo", (0, 0, 8, 0))
    schaerfe = sparam(m, "Schaerfe", 4.0, -200, 600)
    adern = zwei(m, unreal.MaterialExpressionPower, n, schaerfe, 0, 400)
    glutf = rgb(m, vparam(m, "Glutfarbe", (1.0, 0.35, 0.05, 1), -200, 750), 0, 750)
    glut = sparam(m, "Glut", 0.0, 0, 850)
    a = zwei(m, unreal.MaterialExpressionMultiply, adern, glutf, 200, 400)
    b = zwei(m, unreal.MaterialExpressionMultiply, a, glut, 400, 400)
    mel.connect_material_property(b, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    return m


def aura():
    m = neu("M_Portalis_Waffe_Aura")
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    n = muster(m, -1400, 0, "Musterdichte", 5.0, "Tempo", (0, 0, 20, 0))
    schaerfe = sparam(m, "Schaerfe", 2.0, -200, 200)
    form = zwei(m, unreal.MaterialExpressionPower, n, schaerfe, 0, 0)
    farbe = rgb(m, vparam(m, "Farbe", (1.0, 0.4, 0.05, 1), -200, 350), 0, 350)
    staerke = sparam(m, "Staerke", 3.0, 0, 450)
    # Rand der Hülle heller, Mitte durchsichtig – sieht aus wie ein Schleier um die Klinge
    fres = ausdruck(m, unreal.MaterialExpressionFresnel, -200, 550, exponent=1.5)
    randanteil = sparam(m, "Rand", 0.6, -200, 700)
    rand = ausdruck(m, unreal.MaterialExpressionLinearInterpolate, 0, 550)
    eins = ausdruck(m, unreal.MaterialExpressionConstant, -200, 800, r=1.0)
    mel.connect_material_expressions(eins, "", rand, "A")
    mel.connect_material_expressions(fres, "", rand, "B")
    mel.connect_material_expressions(randanteil, "", rand, "Alpha")
    a = zwei(m, unreal.MaterialExpressionMultiply, form, farbe, 200, 0)
    b = zwei(m, unreal.MaterialExpressionMultiply, a, staerke, 400, 0)
    c = zwei(m, unreal.MaterialExpressionMultiply, b, rand, 600, 0)
    mel.connect_material_property(c, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    # Hülle züngelt: Ecken entlang der Normale verschieben (Flackern in cm)
    nrm = ausdruck(m, unreal.MaterialExpressionVertexNormalWS, 0, 1000)
    flacker = sparam(m, "Flackern", 0.6, 0, 1100)
    w1 = zwei(m, unreal.MaterialExpressionMultiply, nrm, n, 200, 1000)
    w2 = zwei(m, unreal.MaterialExpressionMultiply, w1, flacker, 400, 1000)
    mel.connect_material_property(w2, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    return m


klinge()
aura()
unreal.log("[Waffen] Materialien angelegt")
