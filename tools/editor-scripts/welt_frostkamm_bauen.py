"""
Baut die Karte „Frostkamm“ (Frost-Startgebiet der Rhimen, docs/design/STARTGEBIETE.md, Aufgabe P2-14):
neue leere Karte, Gletschertal, Eis und Wasser, kaltes klares Licht, Startpunkt vor der Halle des Stillen Frosts in Velmhir.
Vorher: material_boden_bauen.py mit PORTALIS_BODEN_SET=frost und material_eis_bauen.py (macht frostkamm_bauen.ps1).
Wiederholbar: die Karte wird bei jedem Lauf neu angelegt.
Protokoll: game/Saved/Rundgang/frostkamm_bauen.log
"""
import os
import unreal

DST_MAP = "/Game/Portalis/Maps/Frostkamm"
GAME_MODE = "/Game/Blueprints/GM_Sandbox.GM_Sandbox_C"
MAT = "/Game/Portalis/Materialien/"
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "frostkamm_bauen.log")


def log(m):
    unreal.log("[Frostkamm] " + m)
    lines.append(m)


assets = unreal.EditorAssetLibrary
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor_sub = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
H = unreal.PortalisWorldBuilder.frostkamm_height


def spawn(cls, loc=(0, 0, 0), pitch=0.0, yaw=0.0, label=None):
    a = actor_sub.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(roll=0.0, pitch=pitch, yaw=yaw))
    if label:
        a.set_actor_label(label)
    return a


try:
    if assets.does_asset_exist(DST_MAP):
        # vorhandene Karte öffnen und leeren (Löschen + neu anlegen klappt im selben Lauf nicht)
        if not level_sub.load_level(DST_MAP):
            raise RuntimeError("Karte konnte nicht geöffnet werden")
        n = 0
        for a in actor_sub.get_all_level_actors():
            if not isinstance(a, (unreal.WorldSettings, unreal.Brush)):
                actor_sub.destroy_actor(a)
                n += 1
        log(f"vorhandene Karte geleert ({n} Objekte)")
    elif not level_sub.new_level(DST_MAP, False):
        raise RuntimeError("Neue Karte konnte nicht angelegt werden")
    world = editor_sub.get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.load_class(None, GAME_MODE))

    # Gelände, Eis, Wasser
    s = unreal.PortalisTerrainSettings()
    s.material_path = MAT + "M_Portalis_Frostboden.M_Portalis_Frostboden"
    for l in unreal.PortalisWorldBuilder.build_frostkamm_terrain(s).splitlines():
        log(l)
    log(unreal.PortalisWorldBuilder.build_frostkamm_ice(MAT + "M_Portalis_Eis.M_Portalis_Eis",
                                                        MAT + "M_Portalis_Gletscherwasser.M_Portalis_Gletscherwasser",
                                                        MAT + "M_Portalis_Quellwasser.M_Portalis_Quellwasser", 1207))

    # Licht: kalt und klar, Sonne niedrig im Süden (scheint nach Norden = +Y), lange Schatten
    sun = spawn(unreal.DirectionalLight, (0, 0, 50000), pitch=-22.0, yaw=95.0, label="Sonne")
    sc = sun.get_component_by_class(unreal.DirectionalLightComponent)
    sc.set_editor_property("intensity", 7.5)
    sc.set_editor_property("light_color", unreal.Color(r=236, g=243, b=255, a=255))
    sc.set_editor_property("atmosphere_sun_light", True)
    sc.set_mobility(unreal.ComponentMobility.MOVABLE)
    spawn(unreal.SkyAtmosphere, (0, 0, 0), label="Himmel")
    sky = spawn(unreal.SkyLight, (0, 0, 2000), label="Himmelslicht")
    skc = sky.get_component_by_class(unreal.SkyLightComponent)
    skc.set_editor_property("real_time_capture", True)
    skc.set_mobility(unreal.ComponentMobility.MOVABLE)
    fog = spawn(unreal.ExponentialHeightFog, (0, 0, 0), label="Dunst")
    fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fc.set_editor_property("fog_density", 0.008)
    fc.set_editor_property("fog_height_falloff", 0.12)
    fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.42, 0.50, 0.62, 1.0))
    fc.set_editor_property("enable_volumetric_fog", True)
    fc.set_editor_property("volumetric_fog_albedo", unreal.Color(r=225, g=235, b=255, a=255))
    spawn(unreal.VolumetricCloud, (0, 0, 0), label="Wolken")
    pp = spawn(unreal.PostProcessVolume, (0, 0, 0), label="Nachbearbeitung")
    pp.set_editor_property("unbound", True)

    # Blaues Licht an der Eiswand von Velmhir (nachts sichtbar)
    for i, y in enumerate((-180, -60, 60, 180)):
        pl = spawn(unreal.PointLight, (-18500, y * 100, (H(-180, y) + 12) * 100), label=f"Eislicht_{i}")
        c = pl.get_component_by_class(unreal.PointLightComponent)
        c.set_editor_property("intensity", 12000.0)
        c.set_editor_property("attenuation_radius", 5000.0)
        c.set_editor_property("light_color", unreal.Color(r=120, g=190, b=255, a=255))
        c.set_editor_property("cast_shadows", False)

    # Startpunkt: vor der Halle des Stillen Frosts (obere Terrasse von Velmhir), Blick nach Osten über das Tal
    z = H(-140, 0) * 100
    spawn(unreal.PlayerStart, (-14000, 0, z + 120), yaw=0.0, label="Start_Velmhir")
    log(f"Startpunkt auf {z / 100:.1f} m")

    if not level_sub.save_current_level():
        raise RuntimeError("Speichern fehlgeschlagen")
    log("Gespeichert. FERTIG")
except Exception as e:
    log(f"FEHLER: {e}")
    raise
finally:
    os.makedirs(os.path.dirname(log_path), exist_ok=True)
    with open(log_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
