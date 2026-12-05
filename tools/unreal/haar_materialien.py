# Element-Haare je Volk (E71, Thomas 05.12.: „Feuer mit Feuerhaaren, Luft-Haare … dass man direkt erkennt, welches Volk wer ist“)
# Kopiert die Haar-Grundmaterialien der Figuren (Echo, Paragon/Twinblast) nach /Game/Portalis/Materialien/Haare und
# fügt ein wanderndes Element-Leuchten hinzu (Flammen nach oben, Wind seitlich, Wasser nach unten).
# Die Haarfarben selbst (RootColor, TipColor …) setzt das Spiel aus content-data/grafik/haare.json.
# Aufruf: UnrealEditor-Cmd.exe Portalis.uproject -run=pythonscript -script=tools/unreal/haar_materialien.py
import unreal

ZIEL = "/Game/Portalis/Materialien/Haare"
QUELLEN = {
    "M_Portalis_Haar_Echo": "/Game/Characters/Echo/Materials/M_Hair_Cards_Blonde",
    "M_Portalis_Haar_Paragon": "/Game/Characters/Paragon/Global/Hair/Materials/M_HairSheet_Master2",
}
mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary


def ausdruck(m, klasse, x, y, **werte):
    e = mel.create_material_expression(m, klasse, x, y)
    for k, v in werte.items():
        e.set_editor_property(k, v)
    return e


def zwei(m, klasse, a, b, x, y, a_out=""):
    e = ausdruck(m, klasse, x, y)
    mel.connect_material_expressions(a, a_out, e, "A")
    mel.connect_material_expressions(b, "", e, "B")
    return e


def rgb(m, quelle, x, y):
    mask = ausdruck(m, unreal.MaterialExpressionComponentMask, x, y, r=True, g=True, b=True, a=False)
    mel.connect_material_expressions(quelle, "", mask, "")
    return mask


def baue(name, quelle):
    voll = f"{ZIEL}/{name}"
    if eal.does_asset_exist(voll):
        eal.delete_asset(voll)
    m = eal.duplicate_asset(quelle, voll)
    if not m:
        unreal.log_error(f"[Haare] Kopie fehlgeschlagen: {quelle}")
        return
    x, y = -2600, 1800
    # Rauschen, das durch das Haar wandert (Position relativ zur Figur)
    welt = ausdruck(m, unreal.MaterialExpressionWorldPosition, x, y)
    obj = ausdruck(m, unreal.MaterialExpressionObjectPositionWS, x, y + 80)
    rel = zwei(m, unreal.MaterialExpressionSubtract, welt, obj, x + 200, y)
    dichte = ausdruck(m, unreal.MaterialExpressionScalarParameter, x + 200, y + 120,
                      parameter_name="ElementMusterdichte", default_value=6.0)
    skal = zwei(m, unreal.MaterialExpressionDivide, rel, dichte, x + 400, y)
    zeit = ausdruck(m, unreal.MaterialExpressionTime, x + 200, y + 220)
    tempo = rgb(m, ausdruck(m, unreal.MaterialExpressionVectorParameter, x + 200, y + 300,
                            parameter_name="ElementTempo", default_value=unreal.LinearColor(0, 0, 30, 0)), x + 400, y + 300)
    bew = zwei(m, unreal.MaterialExpressionMultiply, zeit, tempo, x + 600, y + 220)
    pos = zwei(m, unreal.MaterialExpressionAdd, skal, bew, x + 800, y)
    n = ausdruck(m, unreal.MaterialExpressionNoise, x + 1000, y, scale=1.0, quality=1, levels=3,
                 output_min=0.0, output_max=1.0, turbulence=True)
    mel.connect_material_expressions(pos, "", n, "Position")
    schaerfe = ausdruck(m, unreal.MaterialExpressionScalarParameter, x + 1000, y + 200,
                        parameter_name="ElementSchaerfe", default_value=2.0)
    form = zwei(m, unreal.MaterialExpressionPower, n, schaerfe, x + 1200, y)
    farbe = rgb(m, ausdruck(m, unreal.MaterialExpressionVectorParameter, x + 1200, y + 200,
                            parameter_name="ElementLeuchtfarbe", default_value=unreal.LinearColor(1, 0.4, 0.05, 1)), x + 1400, y + 200)
    staerke = ausdruck(m, unreal.MaterialExpressionScalarParameter, x + 1400, y + 320,
                       parameter_name="ElementLeuchten", default_value=0.0)
    a = zwei(m, unreal.MaterialExpressionMultiply, form, farbe, x + 1600, y)
    leuchten = zwei(m, unreal.MaterialExpressionMultiply, a, staerke, x + 1800, y)
    # Grundleuchten unabhängig vom Muster (damit das Haar auch im Schatten Farbe zeigt)
    grund = ausdruck(m, unreal.MaterialExpressionScalarParameter, x + 1600, y + 450,
                     parameter_name="ElementGrundleuchten", default_value=0.0)
    g = zwei(m, unreal.MaterialExpressionMultiply, farbe, grund, x + 1800, y + 450)
    neu = zwei(m, unreal.MaterialExpressionAdd, leuchten, g, x + 2000, y)
    alt = mel.get_material_property_input_node(m, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    if alt:
        f = getattr(mel, "get_material_property_input_node_output_name", None)
        alt_out = f(m, unreal.MaterialProperty.MP_EMISSIVE_COLOR) if f else ""
        summe = ausdruck(m, unreal.MaterialExpressionAdd, x + 2200, y)
        mel.connect_material_expressions(alt, alt_out or "", summe, "A")
        mel.connect_material_expressions(neu, "", summe, "B")
        mel.connect_material_property(summe, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    else:
        mel.connect_material_property(neu, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    unreal.log(f"[Haare] {name} aus {quelle} (vorheriges Leuchten: {'ja' if alt else 'nein'})")


for name, quelle in QUELLEN.items():
    baue(name, quelle)
