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
    # Achtung: unreal.Rotator(a, b, c) heißt (roll, pitch, yaw) – deshalb immer mit Namen
    a = actor_sub.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(pitch=rot[0], yaw=rot[1], roll=rot[2]))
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

    # ---------------------------------------------------------------------------------
    # Asharra: Häuser aus Basaltblöcken mit gewölbten Dächern, Fenster mit Glutlicht (STARTGEBIETE.md)
    # ---------------------------------------------------------------------------------
    import math
    import random
    rnd = random.Random(1207)
    H = unreal.PortalisWorldBuilder.glutkessel_height
    road = unreal.PortalisWorldBuilder.glutkessel_road_distance
    CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")
    SPHERE = unreal.load_asset("/Engine/BasicShapes/Sphere")
    CYL = unreal.load_asset("/Engine/BasicShapes/Cylinder")
    M_BASALT = unreal.load_asset("/Game/Portalis/Materialien/M_Portalis_Basalt")
    M_GLOW = unreal.load_asset("/Game/Portalis/Materialien/M_Portalis_Glutfenster")
    M_DARK = unreal.load_asset("/Game/Portalis/Materialien/M_Portalis_Dunkel")
    count = {"teile": 0}

    def part(mesh, mat, loc_cm, rot, scale, label):
        a = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*loc_cm), unreal.Rotator(pitch=rot[0], yaw=rot[1], roll=rot[2]))
        a.set_actor_label(label)
        c = a.static_mesh_component
        c.set_static_mesh(mesh)
        if mat:
            c.set_material(0, mat)
        a.set_actor_scale3d(unreal.Vector(*scale))
        count["teile"] += 1
        return a

    def local(cx, cy, yaw_deg, fx, fy):
        """Punkt (fx vorwärts, fy rechts) im Haus → Welt (cm)."""
        r = math.radians(yaw_deg)
        return cx + fx * math.cos(r) - fy * math.sin(r), cy + fx * math.sin(r) + fy * math.cos(r)

    def house(name, xm, ym, yaw, w, d, h, glow=True):
        """Haus mit Mitte (xm, ym) in m, Tür in Richtung yaw. w = Breite, d = Tiefe, h = Wandhöhe (m)."""
        z = H(xm, ym) * 100
        cx, cy = xm * 100, ym * 100
        part(CUBE, M_BASALT, (cx, cy, z + h * 50 - 30), (0, yaw, 0), (d, w, h + 0.3), f"Asharra_{name}_Wand")
        # Gewölbtes Dach: Kuppel etwas schmaler als die Wände, deutlich über die Mauerkrone gewölbt
        part(SPHERE, M_BASALT, (cx, cy, z + h * 100 - 10), (0, yaw, 0), (d * 0.9, w * 0.9, h * 1.1), f"Asharra_{name}_Kuppel")
        part(CUBE, M_BASALT, (cx, cy, z + h * 100 - 5), (0, yaw, 0), (d + 0.5, w + 0.5, 0.35), f"Asharra_{name}_Sims")
        dx, dy = local(cx, cy, yaw, d * 50 + 2, 0)
        part(CUBE, M_DARK, (dx, dy, z + 110), (0, yaw, 0), (0.1, 1.3, 2.3), f"Asharra_{name}_Tuer")
        for side in (-1, 1):
            if not glow:
                break
            wx, wy = local(cx, cy, yaw, d * 50 + 2, side * w * 30)
            part(CUBE, M_GLOW, (wx, wy, z + 230), (0, yaw, 0), (0.1, 0.55, 0.6), f"Asharra_{name}_Fenster")
            sx, sy = local(cx, cy, yaw, 0, side * (w * 50 + 2))
            part(CUBE, M_GLOW, (sx, sy, z + 230), (0, yaw + 90, 0), (0.1, 0.6, 0.7), f"Asharra_{name}_Fenster")

    def ring(level_name, radius, step_m, wmin, wmax, hmin, hmax):
        n = int(2 * math.pi * radius / step_m)
        made = 0
        for i in range(n):
            ang = 2 * math.pi * i / n + rnd.uniform(-0.04, 0.04)
            xm, ym = math.cos(ang) * radius, math.sin(ang) * radius
            if (abs(xm) < 16 and ym < 0) or (abs(ym) < 16 and xm > 0):
                continue   # Rampen nach Süden und Osten frei lassen
            yaw = math.degrees(math.atan2(-ym, -xm))   # Tür zur Mitte
            w = rnd.uniform(wmin, wmax)
            house(f"{level_name}{i}", xm, ym, yaw, w, w * rnd.uniform(0.8, 1.05), rnd.uniform(hmin, hmax))
            made += 1
        return made

    n1 = ring("Unten", 132, 30, 11.0, 15.0, 5.5, 7.0)
    n1 += ring("Innen", 113, 34, 9.0, 12.0, 5.0, 6.0)
    n2 = ring("Mitte", 78, 30, 12.0, 15.0, 6.0, 7.5)
    # Halle der Herdmutter auf der obersten Terrasse, Tür nach Süden zum Herdstein
    house("Halle", 0, 30, -90, 17, 12, 6.5)
    log(f"Asharra: {n1} Häuser unten, {n2} in der Mitte, Halle der Herdmutter")

    # Herdstein: große offene Feuerstelle in der Mitte, die nie ausgeht
    z0 = H(0, 0) * 100
    part(CYL, M_BASALT, (0, 0, z0 + 35), (0, 0, 0), (12, 12, 0.9), "Asharra_Herdstein")
    part(CYL, M_GLOW, (0, 0, z0 + 82), (0, 0, 0), (9.5, 9.5, 0.08), "Asharra_Herdstein_Glut")
    for i in range(10):
        a = 2 * math.pi * i / 10
        part(CUBE, M_BASALT, (math.cos(a) * 1050, math.sin(a) * 1050, z0 + 25), (0, math.degrees(a), 0), (1.4, 0.5, 0.5), f"Asharra_Herdbank{i}")
    herd = spawn(unreal.PointLight, (0, 0, z0 + 450), label="Asharra_Herdfeuer_Licht")
    hc = herd.get_component_by_class(unreal.PointLightComponent)
    hc.set_editor_property("intensity", 50000.0)
    hc.set_editor_property("attenuation_radius", 6000.0)
    hc.set_editor_property("light_color", unreal.Color(r=255, g=120, b=40, a=255))
    hc.set_editor_property("cast_shadows", False)

    # Feuerschalen an den Rampen und Terrassenkanten
    for i, (xm, ym) in enumerate(((12, -50), (-12, -50), (12, -100), (-12, -100), (12, -150), (-12, -150),
                                    (50, 12), (50, -12), (100, 12), (100, -12), (150, 12), (150, -12))):
        z = H(xm, ym) * 100
        part(CYL, M_BASALT, (xm * 100, ym * 100, z + 60), (0, 0, 0), (0.5, 0.5, 1.2), f"Asharra_Schale{i}_Fuss")
        part(CYL, M_GLOW, (xm * 100, ym * 100, z + 125), (0, 0, 0), (0.8, 0.8, 0.12), f"Asharra_Schale{i}_Glut")
    log("Herdstein und 12 Feuerschalen")

    # Basaltblöcke und erstarrte Brocken auf der Ascheebene (nicht auf Wegen, nicht in der Lava, nicht in der Stadt)
    rocks = 0
    tries = 0
    while rocks < 320 and tries < 6000:
        tries += 1
        xm, ym = rnd.uniform(-820, 820), rnd.uniform(-820, 820)
        d = math.hypot(xm, ym)
        if d < 200 or d > 820 or road(xm, ym) < 9 or H(xm, ym) < 1.5:
            continue
        if abs(H(xm + 3, ym) - H(xm - 3, ym)) > 3 or abs(H(xm, ym + 3) - H(xm, ym - 3)) > 3:
            continue
        s = rnd.uniform(1.2, 5.5)
        part(SPHERE, M_BASALT, (xm * 100, ym * 100, H(xm, ym) * 100 + s * 15), (rnd.uniform(-15, 15), rnd.uniform(0, 360), rnd.uniform(-15, 15)),
             (s * rnd.uniform(0.8, 1.5), s * rnd.uniform(0.7, 1.2), s * rnd.uniform(0.35, 0.7)), f"Fels_{rocks}")
        rocks += 1
    log(f"{rocks} Basaltbrocken verteilt, insgesamt {count['teile']} Teile")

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
