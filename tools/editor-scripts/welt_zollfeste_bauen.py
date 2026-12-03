"""
Baut den Dungeon „Die Zollfeste“ (Hohe Mark, Akt I, St. 14; content-data/dungeons/zollfeste.json; Aufgabe P2-44, PC 2):
eine Grenzfeste der Pfortenbauer im Hang, von Schmugglern besetzt. Räume (Meter, Bodenhöhe):
  Eingangshalle (0, 0, 0) mit Ausgangsportal → Gang → Torhof (0, 42, 0, Schmuggler)
  → Ostgang → Lagerhalle (52, 42, 0, Boss 1 Marga Rußfinger, Fässer mit Rissstaub)
  → Rampe hinab → Staubgrube (0, 94, −10, Rissbrut, Boss 2 Die Brutmutter, Brutsäcke an den Wänden)
  → Rampe hinauf → Halle des Zollwächters (0, 150, −4, Boss 3, Zollplatten im Boden, Pforte nach draußen in der Nordwand).
Decken ohne Kollision (Gegner per Strahl von oben). Vorher: material_hohemark_bauen.py, material_lethwyn_bauen.py.
Protokoll: game/Saved/Rundgang/zollfeste_bauen.log
"""
import math
import os
import random
import unreal

DST_MAP = "/Game/Portalis/Maps/Zollfeste"
GAME_MODE = "/Game/Blueprints/GM_Sandbox.GM_Sandbox_C"
MAT = "/Game/Portalis/Materialien/"
EB = "/Game/ElderboomVillage/Meshes/"
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "zollfeste_bauen.log")
rnd = random.Random(1414)


def log(m):
    unreal.log("[Zollfeste] " + m)
    lines.append(m)


assets = unreal.EditorAssetLibrary
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor_sub = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)


def spawn(cls, loc=(0, 0, 0), pitch=0.0, yaw=0.0, label=None):
    a = actor_sub.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(roll=0.0, pitch=pitch, yaw=yaw))
    if label:
        a.set_actor_label(label)
    return a


try:
    if assets.does_asset_exist(DST_MAP):
        if not level_sub.load_level(DST_MAP):
            raise RuntimeError("Karte konnte nicht geöffnet werden")
        for a in actor_sub.get_all_level_actors():
            if not isinstance(a, (unreal.WorldSettings, unreal.Brush)):
                actor_sub.destroy_actor(a)
    elif not level_sub.new_level(DST_MAP, False):
        raise RuntimeError("Neue Karte konnte nicht angelegt werden")
    world = editor_sub.get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.load_class(None, GAME_MODE))

    CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")
    CYL = unreal.load_asset("/Engine/BasicShapes/Cylinder")
    CONE = unreal.load_asset("/Engine/BasicShapes/Cone")
    SPHERE = unreal.load_asset("/Engine/BasicShapes/Sphere")
    M_WALL = unreal.load_asset(MAT + "M_Portalis_Basalt") or unreal.load_asset(MAT + "MI_Portalis_Schiefer")   # echter dunkler Stein
    M_FLOOR = unreal.load_asset(MAT + "M_Portalis_Frostfels") or unreal.load_asset(MAT + "MI_Portalis_Mauerstein")
    M_PLATE = unreal.load_asset(MAT + "MI_Portalis_Runenstein")
    M_RUNE = unreal.load_asset(MAT + "MI_Portalis_Runenlicht")
    M_WOOD = unreal.load_asset(MAT + "M_Portalis_Moosholz")
    M_DARK = unreal.load_asset(MAT + "M_Portalis_Dunkel")
    M_PORTAL = unreal.load_asset(MAT + "M_Portalis_Portal") or M_RUNE
    M_CLOTH = unreal.load_asset(MAT + "MI_Portalis_Zelt_Orange")
    count = {"teile": 0}

    def part(mesh, mat, loc_m, rot=(0, 0, 0), scale=(1, 1, 1), label="Teil", collide=True):
        a = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(loc_m[0] * 100, loc_m[1] * 100, loc_m[2] * 100),
                                             unreal.Rotator(pitch=rot[0], yaw=rot[1], roll=rot[2]))
        a.set_actor_label(label)
        c = a.static_mesh_component
        c.set_static_mesh(mesh)
        if mat:
            c.set_material(0, mat)
        a.set_actor_scale3d(unreal.Vector(*scale))
        if not collide:
            c.set_collision_profile_name("NoCollision")
        count["teile"] += 1
        return a

    def prop(name, loc_m, yaw=0.0, s=1.0, label="Ding"):
        mesh = unreal.load_asset(EB + name)
        return part(mesh, None, loc_m, (0, yaw, 0), (s, s, s), label) if mesh else None

    def beam(p0, p1, width, thick, mat, label, collide=True):
        dx, dy, dz = p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]
        L = math.sqrt(dx * dx + dy * dy + dz * dz)
        yaw = math.degrees(math.atan2(dy, dx))
        pitch = math.degrees(math.atan2(dz, math.hypot(dx, dy)))
        return part(CUBE, mat, ((p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2, (p0[2] + p1[2]) / 2), (pitch, yaw, 0), (L, width, thick), label, collide)

    def light(loc_m, color, intensity=6000.0, radius=2500.0, label="Licht"):
        pl = spawn(unreal.PointLight, (loc_m[0] * 100, loc_m[1] * 100, loc_m[2] * 100), label=label)
        c = pl.get_component_by_class(unreal.PointLightComponent)
        c.set_editor_property("intensity", intensity)
        c.set_editor_property("attenuation_radius", radius)
        c.set_editor_property("light_color", unreal.Color(r=color[0], g=color[1], b=color[2], a=255))
        c.set_editor_property("cast_shadows", False)

    def torch(x, y, z, label):
        part(CYL, M_WOOD, (x, y, z + 2.2), (0, 0, 0), (0.15, 0.15, 0.8), f"{label}_Fackel", collide=False)
        part(SPHERE, unreal.load_asset(MAT + "M_Portalis_Pilzlicht"), (x, y, z + 2.7), (0, 0, 0), (0.3, 0.3, 0.4), f"{label}_Flamme", collide=False)
        light((x, y, z + 2.9), (255, 150, 70), 3500.0, 1300.0, f"{label}_Licht")

    T = 1.5

    def room(name, cx, cy, z, w, d, h, openings, floor=None):
        part(CUBE, floor or M_FLOOR, (cx, cy, z - 0.5), (0, 0, 0), (w + 2 * T, d + 2 * T, 1.0), f"{name}_Boden")
        part(CUBE, M_WALL, (cx, cy, z + h + 0.75), (0, 0, 0), (w + 2 * T, d + 2 * T, 1.5), f"{name}_Decke", collide=False)
        sides = {"N": ((cx, cy + d / 2 + T / 2), (1, 0), w), "S": ((cx, cy - d / 2 - T / 2), (1, 0), w),
                 "O": ((cx + w / 2 + T / 2, cy), (0, 1), d), "W": ((cx - w / 2 - T / 2, cy), (0, 1), d)}
        for s, ((sx, sy), (ax, ay), length) in sides.items():
            full = length + (2 * T if ax else 0)
            pieces = [(-full / 2, full / 2)]
            if s in openings:
                off, ow = openings[s]
                pieces = [(-full / 2, off - ow / 2), (off + ow / 2, full / 2)]
                part(CUBE, M_WALL, (sx + ax * off, sy + ay * off, z + 6 + (h - 6) / 2), (0, 0, 0),
                     (ow if ax else T, ow if ay else T, max(0.5, h - 6)), f"{name}_Sturz_{s}")
            for k, (a0, a1) in enumerate(pieces):
                if a1 - a0 < 0.2:
                    continue
                mid = (a0 + a1) / 2
                part(CUBE, M_WALL, (sx + ax * mid, sy + ay * mid, z + h / 2), (0, 0, 0),
                     ((a1 - a0) if ax else T, (a1 - a0) if ay else T, h), f"{name}_Wand_{s}{k}")
        # Fackeln in den Ecken
        for k, (fx, fy) in enumerate(((cx - w / 2 + 1, cy - d / 2 + 1), (cx + w / 2 - 1, cy - d / 2 + 1), (cx - w / 2 + 1, cy + d / 2 - 1), (cx + w / 2 - 1, cy + d / 2 - 1))):
            torch(fx, fy, z, f"{name}_{k}")

    def corridor(name, p0, p1, width=6.0, height=7.0):
        dx, dy = p1[0] - p0[0], p1[1] - p0[1]
        L = math.hypot(dx, dy)
        nx, ny = -dy / L, dx / L
        beam((p0[0], p0[1], p0[2] - 0.5), (p1[0], p1[1], p1[2] - 0.5), width + 2 * T, 1.0, M_FLOOR, f"{name}_Boden")
        for s in (-1, 1):
            ox, oy = nx * s * (width / 2 + T / 2), ny * s * (width / 2 + T / 2)
            beam((p0[0] + ox, p0[1] + oy, p0[2] + height / 2), (p1[0] + ox, p1[1] + oy, p1[2] + height / 2), T, height, M_WALL, f"{name}_Wand{s}")
        beam((p0[0], p0[1], p0[2] + height + 0.75), (p1[0], p1[1], p1[2] + height + 0.75), width + 2 * T, 1.5, M_WALL, f"{name}_Decke", collide=False)
        for k in range(1, int(L // 9) + 1):
            t = k * 9 / L
            px, py, pz = p0[0] + dx * t, p0[1] + dy * t, p0[2] + (p1[2] - p0[2]) * t
            torch(px + nx * (width / 2 - 0.3), py + ny * (width / 2 - 0.3), pz, f"{name}_{k}")

    # 1) Eingangshalle mit Ausgangsportal (zurück in die Hohe Mark)
    room("Eingang", 0, 0, 0, 22, 18, 9, {"N": (0, 6)})
    for i in range(12):
        ang = math.pi * i / 11.0
        part(CUBE, M_FLOOR, (math.cos(ang) * 4.2, -8.2, math.sin(ang) * 4.2 + 0.2), (0, 0, math.degrees(ang) - 90), (1.2, 1.0, 1.6), f"Ausgang_Stein{i}")
    part(CYL, M_PORTAL, (0, -8.4, 0.5), (0, 0, 90), (7.6, 7.6, 0.2), "Ausgang_Schimmer", collide=False)
    light((0, -4, 5), (150, 180, 255), 7000.0, 2000.0, "Eingang_Portallicht")

    # 2) Gang zum Torhof
    corridor("Gang1", (0, 9 + T, 0), (0, 28 - T, 0))
    # 3) Torhof der Schmuggler: Zelte, Kisten, Lagerfeuer
    room("Torhof", 0, 42, 0, 34, 28, 12, {"S": (0, 6), "O": (0, 6), "N": (0, 6)})
    for k, (x, y) in enumerate(((-11, 35), (-11, 49), (10, 51))):
        part(CONE, M_CLOTH, (x, y, 1.6), (0, rnd.uniform(0, 90), 0), (5.0, 5.0, 3.2), f"Torhof_Zelt{k}")
    for k in range(14):
        x, y = rnd.uniform(-15, 15), rnd.uniform(30, 54)
        if abs(x) < 4:
            continue
        part(CUBE, M_WOOD, (x, y, 0.4), (0, rnd.uniform(0, 90), 0), (0.8, 0.8, 0.8), f"Torhof_Kiste{k}")
    prop("SM_Campfire_uenpfeifa_lod3_Var1", (4, 40, 0), 0.0, 1.2, "Torhof_Feuer")
    light((4, 40, 1.5), (255, 150, 70), 8000.0, 1800.0, "Torhof_Feuerlicht")

    # 4) Ostgang zur Lagerhalle (Boss 1: Marga Rußfinger) – Fässer mit Rissstaub (violetter Schimmer)
    corridor("Gang_Ost", (17 + T, 42, 0), (38 - T, 42, 0))
    room("Lagerhalle", 52, 42, 0, 28, 26, 10, {"W": (0, 6)})
    for k in range(18):
        x, y = 52 + rnd.uniform(-12, 12), 42 + rnd.uniform(-11, 11)
        if math.hypot(x - 52, y - 42) < 6:
            continue
        prop("SM_Wooden_Barrel_uc2ichvqx_lod3", (x, y, 0), rnd.uniform(0, 360), 1.2, f"Lager_Fass{k}")
        if k % 3 == 0:
            part(CYL, M_RUNE, (x, y, 1.25), (0, 0, 0), (0.5, 0.5, 0.05), f"Lager_Rissstaub{k}", collide=False)
    for k in range(6):
        x, y = 40 + k * 4.5, 54
        part(CUBE, M_WOOD, (x, y, 1.0), (0, 0, 0), (1.6, 1.0, 2.0), f"Lager_Kistenstapel{k}")
    light((52, 42, 6), (255, 170, 100), 7000.0, 2400.0, "Lager_Licht")

    # 5) Rampe hinab in die Staubgrube (Boss 2: Die Brutmutter) – dunkler Boden, Brutsäcke an den Wänden
    corridor("Gang2", (0, 56 + T, 0), (0, 76 - T, -10))
    room("Staubgrube", 0, 94, -10, 34, 32, 14, {"S": (0, 6), "N": (0, 6)}, floor=M_DARK)
    for k in range(10):
        a = 2 * math.pi * k / 10
        x, y = math.cos(a) * 15.5, 94 + math.sin(a) * 14.5
        if abs(x) < 4 and abs(y - 94) > 12:
            continue
        part(SPHERE, M_RUNE, (x, y, -10 + rnd.uniform(1.5, 3.5)), (0, 0, 0), (1.6, 1.6, 2.2), f"Staubgrube_Brutsack{k}", collide=False)
    for k in range(20):
        x, y = rnd.uniform(-15, 15), 94 + rnd.uniform(-14, 14)
        part(CUBE, M_FLOOR, (x, y, -10 + 0.2), (rnd.uniform(0, 40), rnd.uniform(0, 360), rnd.uniform(0, 40)), (rnd.uniform(0.5, 1.4),) * 3, f"Staubgrube_Geroell{k}")
    for k, (x, y) in enumerate(((-8, 90), (8, 98))):
        light((x, y, -3), (170, 90, 255), 3500.0, 2000.0, f"Staubgrube_Licht{k}")

    # 6) Rampe hinauf in die Halle des Zollwächters (Boss 3) – Zollplatten im Boden (Raster 4 m), Pforte in der Nordwand
    corridor("Gang3", (0, 110 + T, -10), (0, 130 - T, -4))
    room("Zollhalle", 0, 150, -4, 40, 40, 18, {"S": (0, 6)})
    zh = -4
    for ix in range(-4, 5):
        for iy in range(-4, 5):
            x, y = ix * 4.0, 150 + iy * 4.0
            part(CUBE, M_PLATE if (ix + iy) % 2 else M_WALL, (x, y, zh + 0.02), (0, 0, 0), (3.7, 3.7, 0.04), f"Zollplatte_{ix}_{iy}", collide=False)
    for k, (x, y) in enumerate(((-14, 136), (14, 136), (-14, 164), (14, 164))):
        part(CUBE, M_WALL, (x, y, zh + 9), (0, 0, 0), (2.6, 2.6, 18), f"Zollhalle_Saeule{k}")
        part(CYL, M_RUNE, (x, y, zh + 5), (0, 0, 0), (3.4, 3.4, 0.35), f"Zollhalle_Runenring{k}", collide=False)
    # die leere Fassung des Siegelsteins und die Pforte nach draußen
    for i in range(16):
        ang = math.pi * i / 15.0
        part(CUBE, M_FLOOR, (math.cos(ang) * 6.5, 169.4, zh + math.sin(ang) * 6.5 + 0.4), (0, 0, math.degrees(ang) - 90), (1.8, 1.4, 2.6), f"Pforte_Stein{i}")
    part(CYL, M_PORTAL, (0, 169.6, zh + 0.5), (0, 0, 90), (11.6, 11.6, 0.2), "Pforte_Schimmer", collide=False)
    for k, (x, y) in enumerate(((-10, 142), (10, 142), (0, 158))):
        light((x, y, zh + 10), (200, 160, 255), 4000.0, 2600.0, f"Zollhalle_Licht{k}")
    log(f"Räume: Eingangshalle, Torhof, Lagerhalle, Staubgrube, Halle des Zollwächters; {count['teile']} Teile")

    # Licht und Stimmung: kein Himmel, warmer Fackelschein, etwas Staub
    sun = spawn(unreal.DirectionalLight, (0, 0, 50000), pitch=-60.0, yaw=0.0, label="Sonne")
    sun.get_component_by_class(unreal.DirectionalLightComponent).set_editor_property("intensity", 0.0)
    sky = spawn(unreal.SkyLight, (0, 0, 2000), label="Himmelslicht")
    skc = sky.get_component_by_class(unreal.SkyLightComponent)
    skc.set_editor_property("intensity", 0.15)
    skc.set_mobility(unreal.ComponentMobility.MOVABLE)
    fog = spawn(unreal.ExponentialHeightFog, (0, 0, -3000), label="Staub")
    fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fc.set_editor_property("fog_density", 0.02)
    fc.set_editor_property("fog_height_falloff", 0.05)
    fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.12, 0.09, 0.06, 1.0))
    pp = spawn(unreal.PostProcessVolume, (0, 0, 0), label="Nachbearbeitung")
    pp.set_editor_property("unbound", True)
    st = pp.get_editor_property("settings")
    st.set_editor_property("override_auto_exposure_bias", True)
    st.set_editor_property("auto_exposure_bias", 0.0)
    # keine automatische Aufhellung: dunkle Gänge bleiben dunkel, Fackeln geben das Licht
    st.set_editor_property("override_auto_exposure_min_brightness", True)
    st.set_editor_property("auto_exposure_min_brightness", 1.0)
    st.set_editor_property("override_auto_exposure_max_brightness", True)
    st.set_editor_property("auto_exposure_max_brightness", 1.0)
    pp.set_editor_property("settings", st)

    spawn(unreal.PlayerStart, (0, -300, 120), yaw=90.0, label="Start_Zollfeste")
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
