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

    # --- Feuer (Niagara aus ElderboomVillage): Herdstein brennt groß, die Feuerschalen klein ---
    def fire(loc_cm, system, scale, label):
        sys_asset = unreal.load_asset(system)
        if not sys_asset:
            log(f"WARNUNG: {system} fehlt")
            return
        a = actor_sub.spawn_actor_from_class(unreal.NiagaraActor, unreal.Vector(*loc_cm), unreal.Rotator(pitch=0, yaw=0, roll=0))
        a.set_actor_label(label)
        a.niagara_component.set_asset(sys_asset)
        a.set_actor_scale3d(unreal.Vector(scale, scale, scale))

    def light(loc_m, color, intensity, radius, label):
        pl = spawn(unreal.PointLight, (loc_m[0] * 100, loc_m[1] * 100, loc_m[2] * 100), label=label)
        c = pl.get_component_by_class(unreal.PointLightComponent)
        c.set_editor_property("intensity", intensity)
        c.set_editor_property("attenuation_radius", radius)
        c.set_editor_property("light_color", unreal.Color(r=color[0], g=color[1], b=color[2], a=255))
        c.set_editor_property("cast_shadows", False)

    FIRE_M = "/Game/ElderboomVillage/Particles/NS_Fire_Medium_Smoke"
    FIRE_S = "/Game/ElderboomVillage/Particles/NS_Fire_Small_Simple"
    for i, (fx, fy, fs) in enumerate(((0, 0, 3.2), (250, 150, 2.0), (-250, 120, 2.0), (120, -260, 2.0), (-160, -220, 2.0))):
        fire((fx, fy, z0 + 85), FIRE_M, fs, f"Asharra_Herdfeuer{i}")
    for i, (xm, ym) in enumerate(((12, -50), (-12, -50), (12, -100), (-12, -100), (12, -150), (-12, -150),
                                    (50, 12), (50, -12), (100, 12), (100, -12), (150, 12), (150, -12))):
        fire((xm * 100, ym * 100, H(xm, ym) * 100 + 132), FIRE_S, 1.3, f"Asharra_Schale{i}_Feuer")
    log("Feuer auf Herdstein und 12 Schalen")

    CONE = unreal.load_asset("/Engine/BasicShapes/Cone")
    EB = "/Game/ElderboomVillage/Meshes/"

    def prop(name, loc_m, yaw=0.0, s=1.0, label="Ding"):
        mesh = unreal.load_asset(EB + name)
        if not mesh:
            log(f"WARNUNG: {name} fehlt")
            return None
        return part(mesh, None, (loc_m[0] * 100, loc_m[1] * 100, loc_m[2] * 100), (0, yaw, 0), (s, s, s), label)

    # --- Glutblumen: dünne, glühende Kelche in Büscheln am Lavaufer (Sammelpflanze) ---
    flowers = 0
    tries = 0
    while flowers < 90 and tries < 20000:
        tries += 1
        xm, ym = rnd.uniform(-800, 800), rnd.uniform(-800, 800)
        h = H(xm, ym)
        if not (0.7 < h < 2.6) or math.hypot(xm, ym) < 180 or road(xm, ym) < 5:
            continue
        # nur nah an der Lava: in 6 m Umkreis liegt ein Punkt unter 0,3 m
        if min(H(xm + dx, ym + dy) for dx, dy in ((6, 0), (-6, 0), (0, 6), (0, -6))) > 0.3:
            continue
        for k in range(rnd.randint(3, 6)):
            hh = rnd.uniform(0.35, 0.8)
            fx, fy = xm + rnd.uniform(-0.8, 0.8), ym + rnd.uniform(-0.8, 0.8)
            part(CONE, M_GLOW, (fx * 100, fy * 100, H(fx, fy) * 100 + hh * 45),
                 (rnd.uniform(-20, 20), rnd.uniform(0, 360), rnd.uniform(-20, 20)), (0.12, 0.12, hh), f"Glutblume_{flowers}_{k}")
        flowers += 1
    log(f"{flowers} Glutblumen-Büschel am Lavaufer")

    # --- Obsidianhain (-550, 200): schwarze, glänzende Glasnadeln, schräg aus dem Boden ---
    M_OBS = unreal.load_asset("/Game/Portalis/Materialien/M_Portalis_Obsidian")
    shards = 0
    tries = 0
    while shards < 70 and tries < 3000:
        tries += 1
        xm, ym = -550 + rnd.gauss(0, 45), 200 + rnd.gauss(0, 45)
        if road(xm, ym) < 6 or H(xm, ym) < 1.0:
            continue
        hh = rnd.uniform(4, 16)
        w = hh * rnd.uniform(0.12, 0.22)
        part(CONE, M_OBS or M_BASALT, (xm * 100, ym * 100, H(xm, ym) * 100 + hh * 40),
             (rnd.uniform(-22, 22), rnd.uniform(0, 360), rnd.uniform(-22, 22)), (w, w * rnd.uniform(0.6, 1.0), hh), f"Obsidian_{shards}")
        shards += 1
    log(f"Obsidianhain: {shards} Glasnadeln")

    # --- Dampfquellen (-200, -550) mit dem Lager der Fremden ---
    M_SPRING = unreal.load_asset("/Game/Portalis/Materialien/M_Portalis_Quellwasser")
    for i, (sx, sy, r) in enumerate(((-215, -560, 5.5), (-190, -575, 3.8), (-228, -538, 3.2))):
        zs = H(sx, sy) * 100
        part(CYL, M_SPRING or M_GLOW, (sx * 100, sy * 100, zs + 8), (0, 0, 0), (r * 2, r * 2, 0.1), f"Dampfquelle{i}_Wasser")
        for k in range(10):
            a = 2 * math.pi * k / 10
            part(SPHERE, M_BASALT, ((sx + math.cos(a) * r) * 100, (sy + math.sin(a) * r) * 100, zs + 10), (0, math.degrees(a), 0),
                 (1.4, 0.9, 0.55), f"Dampfquelle{i}_Rand{k}")
        light((sx, sy, H(sx, sy) + 1.5), (255, 170, 110), 4000.0, 1500.0, f"Dampfquelle{i}_Licht")
    cx, cy = -200, -540
    prop("SM_Campfire_uenpfeifa_lod3_Var1", (cx + 4, cy + 6, H(cx + 4, cy + 6)), 0.0, 1.0, "Fremde_Feuer")
    fire(((cx + 4) * 100, (cy + 6) * 100, H(cx + 4, cy + 6) * 100 + 20), FIRE_S, 1.0, "Fremde_Feuer_Flamme")
    for i in range(3):
        prop("SM_Wooden_Barrel_uc2ichvqx_lod3", (cx - 5 + i * 1.3, cy + 10, H(cx - 5, cy + 10)), rnd.uniform(0, 360), 1.0, f"Fremde_Fass_{i}")
    prop("SM_Old_Wooden_Bench_uchpfjefa_lod3", (cx + 8, cy + 3, H(cx + 8, cy + 3)), 20.0, 1.0, "Fremde_Bank")
    log("Dampfquellen und Lager der Fremden")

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
