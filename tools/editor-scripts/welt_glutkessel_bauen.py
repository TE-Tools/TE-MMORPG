"""
Baut die Karte „Glutkessel“ (Feuer-Startgebiet der Ezhari, docs/design/STARTGEBIETE.md):
neue leere Karte, Kratergelände, Lava, rauchig-roter Himmel und Dunst, Startpunkt auf dem Plateau von Asharra.
Vorher: material_boden_bauen.py mit PORTALIS_BODEN_SET=glut und material_lava_bauen.py (macht glutkessel_bauen.ps1).
Wiederholbar: die Karte wird bei jedem Lauf neu angelegt.
Protokoll: game/Saved/Rundgang/glutkessel_bauen.log
"""
import os
import unreal

DST_MAP = "/Game/Portalis/Maps/Glutkessel"
GAME_MODE = "/Game/Blueprints/GM_Sandbox.GM_Sandbox_C"
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "glutkessel_bauen.log")


def log(m):
    unreal.log("[Glutkessel] " + m)
    lines.append(m)


assets = unreal.EditorAssetLibrary
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor_sub = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)


def spawn(cls, loc=(0, 0, 0), rot=(0, 0, 0), label=None):
    a = actor_sub.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(*rot))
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

    # Gelände und Lava
    s = unreal.PortalisTerrainSettings()
    s.material_path = "/Game/Portalis/Materialien/M_Portalis_Glutboden.M_Portalis_Glutboden"
    for l in unreal.PortalisWorldBuilder.build_glutkessel_terrain(s).splitlines():
        log(l)
    log(unreal.PortalisWorldBuilder.build_glutkessel_lava("/Game/Portalis/Materialien/M_Portalis_Lava.M_Portalis_Lava"))

    # Licht: gedämpfte Sonne, Himmel, rötlicher Dunst (Sicht 600–800 m)
    sun = spawn(unreal.DirectionalLight, (0, 0, 50000), (-35, 40, 0), "Sonne")
    sc = sun.get_component_by_class(unreal.DirectionalLightComponent)
    sc.set_editor_property("intensity", 6.0)
    sc.set_editor_property("light_color", unreal.Color(r=255, g=205, b=160, a=255))
    sc.set_editor_property("atmosphere_sun_light", True)
    sc.set_mobility(unreal.ComponentMobility.MOVABLE)
    spawn(unreal.SkyAtmosphere, (0, 0, 0), label="Himmel")
    sky = spawn(unreal.SkyLight, (0, 0, 2000), label="Himmelslicht")
    skc = sky.get_component_by_class(unreal.SkyLightComponent)
    skc.set_editor_property("real_time_capture", True)
    skc.set_mobility(unreal.ComponentMobility.MOVABLE)
    fog = spawn(unreal.ExponentialHeightFog, (0, 0, 0), label="Dunst")
    fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fc.set_editor_property("fog_density", 0.012)
    fc.set_editor_property("fog_height_falloff", 0.12)
    fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.32, 0.12, 0.05, 1.0))
    fc.set_editor_property("enable_volumetric_fog", True)
    fc.set_editor_property("volumetric_fog_albedo", unreal.Color(r=255, g=150, b=110, a=255))
    spawn(unreal.VolumetricCloud, (0, 0, 0), label="Rauchwolken")
    pp = spawn(unreal.PostProcessVolume, (0, 0, 0), label="Nachbearbeitung")
    pp.set_editor_property("unbound", True)

    # Glut über dem Lavasee (Licht von unten)
    for i, (x, y) in enumerate(((500, 450), (420, 380), (590, 520), (470, 120), (380, -300), (-150, 470), (-550, 370))):
        z = 600
        pl = spawn(unreal.PointLight, (x * 100, y * 100, z), label=f"Lavaglut_{i}")
        c = pl.get_component_by_class(unreal.PointLightComponent)
        c.set_editor_property("intensity", 40000.0)
        c.set_editor_property("attenuation_radius", 9000.0 if i < 3 else 5000.0)
        c.set_editor_property("light_color", unreal.Color(r=255, g=110, b=30, a=255))
        c.set_editor_property("cast_shadows", False)

    # Startpunkt: oberste Terrasse von Asharra, Blick nach Süden zur Rampe
    top = unreal.PortalisWorldBuilder.glutkessel_height(10, -20) * 100
    spawn(unreal.PlayerStart, (1000, -2000, top + 120), (0, -90, 0), "Start_Asharra")
    log(f"Startpunkt auf {top / 100:.1f} m")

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
