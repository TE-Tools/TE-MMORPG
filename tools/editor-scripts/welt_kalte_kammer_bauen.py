"""
Baut die erste Instanz „Die Kalte Kammer“ (Prolog-Dungeon der Rhimen, St. 8–10; Aufgabe P2-18, PC 2):
eine Halle der Pfortenbauer tief im Gletscher. Räume (Meter, Boden-Höhe):
  Eingangshalle (0, 0, 0) mit Ausgangsportal → Rampe → Frosthalle (0, 48, −10, Kammerfrost)
  → Seitengang → Schmelzgrotte (−54, 48, −10, Boss Der Spaltenvater)
  → Rampe → Wachhalle (10, 86, −18, Die Erste Wache: vier Raureifwächter, Pfortenbauer-Säulen)
  → Rampe → Kammer der Pforte (10, 140, −26, Endgegner Der Eingefrorene, Pforte in der Nordwand).
Daten: content-data/dungeons/kalte-kammer.json. Decken ohne Kollision (Gegner werden per Strahl von oben aufgestellt).
Vorher: material_eis_bauen.py und material_velmhir_bauen.py (frostkamm_bauen.ps1). Protokoll: game/Saved/Rundgang/kalte_kammer_bauen.log
"""
import math
import os
import random
import unreal

DST_MAP = "/Game/Portalis/Maps/KalteKammer"
GAME_MODE = "/Game/Blueprints/GM_Sandbox.GM_Sandbox_C"
MAT = "/Game/Portalis/Materialien/"
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "kalte_kammer_bauen.log")
rnd = random.Random(1207)


def log(m):
    unreal.log("[KalteKammer] " + m)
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
    M_ICE = unreal.load_asset(MAT + "M_Portalis_Eis")
    M_STONE = unreal.load_asset(MAT + "M_Portalis_Frostfels")
    M_WIN = unreal.load_asset(MAT + "M_Portalis_Eisfenster")
    M_PORTAL = unreal.load_asset(MAT + "M_Portalis_Portal") or M_WIN
    M_DARK = unreal.load_asset(MAT + "M_Portalis_Dunkel")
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
            c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        count["teile"] += 1
        return a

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

    T = 1.5   # Wandstärke

    def room(name, cx, cy, z, w, d, h, openings, floor=None):
        """Raum (Mitte cx/cy, Bodenhöhe z, Breite w in x, Tiefe d in y, Höhe h). openings: {Seite: (Versatz, Breite)}."""
        part(CUBE, floor or M_STONE, (cx, cy, z - 0.5), (0, 0, 0), (w + 2 * T, d + 2 * T, 1.0), f"{name}_Boden")
        part(CUBE, M_ICE, (cx, cy, z + h + 0.75), (0, 0, 0), (w + 2 * T, d + 2 * T, 1.5), f"{name}_Decke", collide=False)
        sides = {"N": ((cx, cy + d / 2 + T / 2), (1, 0), w), "S": ((cx, cy - d / 2 - T / 2), (1, 0), w),
                 "O": ((cx + w / 2 + T / 2, cy), (0, 1), d), "W": ((cx - w / 2 - T / 2, cy), (0, 1), d)}
        for s, ((sx, sy), (ax, ay), length) in sides.items():
            full = length + (2 * T if ax else 0)
            pieces = [(-full / 2, full / 2)]
            if s in openings:
                off, ow = openings[s]
                pieces = [(-full / 2, off - ow / 2), (off + ow / 2, full / 2)]
                # Sturz über der Öffnung
                part(CUBE, M_ICE, (sx + ax * off, sy + ay * off, z + 7 + (h - 7) / 2), (0, 0, 0),
                     (ow if ax else T, ow if ay else T, max(0.5, h - 7)), f"{name}_Sturz_{s}")
            for k, (a0, a1) in enumerate(pieces):
                if a1 - a0 < 0.2:
                    continue
                mid = (a0 + a1) / 2
                part(CUBE, M_ICE, (sx + ax * mid, sy + ay * mid, z + h / 2), (0, 0, 0),
                     ((a1 - a0) if ax else T, (a1 - a0) if ay else T, h), f"{name}_Wand_{s}{k}")

    def corridor(name, p0, p1, width=6.0, height=7.0):
        """Gerader Gang von p0 nach p1 (x, y, Bodenhöhe), auch schräg nach unten."""
        dx, dy = p1[0] - p0[0], p1[1] - p0[1]
        L = math.hypot(dx, dy)
        nx, ny = -dy / L, dx / L
        beam((p0[0], p0[1], p0[2] - 0.5), (p1[0], p1[1], p1[2] - 0.5), width + 2 * T, 1.0, M_STONE, f"{name}_Boden")
        for s in (-1, 1):
            ox, oy = nx * s * (width / 2 + T / 2), ny * s * (width / 2 + T / 2)
            beam((p0[0] + ox, p0[1] + oy, p0[2] + height / 2), (p1[0] + ox, p1[1] + oy, p1[2] + height / 2), T, height, M_ICE, f"{name}_Wand{s}")
        beam((p0[0], p0[1], p0[2] + height + 0.75), (p1[0], p1[1], p1[2] + height + 0.75), width + 2 * T, 1.5, M_ICE, f"{name}_Decke", collide=False)
        for k in range(1, int(L // 8) + 1):
            t = k * 8 / L
            px, py, pz = p0[0] + dx * t, p0[1] + dy * t, p0[2] + (p1[2] - p0[2]) * t
            for s in (-1, 1):
                part(CUBE, M_WIN, (px + nx * s * (width / 2 - 0.05), py + ny * s * (width / 2 - 0.05), pz + 3.5), (0, math.degrees(math.atan2(dy, dx)), 0),
                     (0.8, 0.1, 1.6), f"{name}_Rune{k}_{s}")
            light((px, py, pz + 5), (110, 180, 255), 2500.0, 1400.0, f"{name}_Licht{k}")

    def crystals(cx, cy, z, n, spread, label):
        for i in range(n):
            a = rnd.uniform(0, 2 * math.pi)
            r = rnd.uniform(spread * 0.6, spread)
            x, y = cx + math.cos(a) * r, cy + math.sin(a) * r
            h = rnd.uniform(1.5, 5.0)
            part(CONE, M_ICE, (x, y, z + h * 0.4), (rnd.uniform(-20, 20), rnd.uniform(0, 360), rnd.uniform(-20, 20)), (h * 0.4, h * 0.4, h), f"{label}_Kristall{i}")

    # 1) Eingangshalle mit Ausgangsportal (zurück zur Eingeschlossenen Pforte)
    room("Eingang", 0, 0, 0, 24, 20, 10, {"N": (0, 6)})
    for i in range(12):
        ang = math.pi * i / 11.0
        part(CUBE, M_STONE, (math.cos(ang) * 4.2, -9.2, math.sin(ang) * 4.2 + 0.2), (0, 0, math.degrees(ang) - 90), (1.2, 1.0, 1.6), f"Ausgang_Stein{i}")
    part(CYL, M_PORTAL, (0, -9.4, 0.5), (0, 0, 90), (7.6, 7.6, 0.2), "Ausgang_Schimmer", collide=False)
    crystals(0, 0, 0, 10, 9, "Eingang")
    light((0, -4, 6), (140, 200, 255), 9000.0, 2200.0, "Eingang_Licht")

    # 2) Rampe hinab in die Frosthalle
    corridor("Gang1", (0, 10 + T, 0), (0, 34 - T, -10))
    room("Frosthalle", 0, 48, -10, 36, 28, 14, {"S": (0, 6), "W": (0, 6), "N": (0, 6)})
    for i, (x, y) in enumerate(((-12, 40), (12, 40), (-12, 56), (12, 56))):
        part(CYL, M_ICE, (x, y, -10 + 7), (0, 0, 0), (2.4, 2.4, 14), f"Frosthalle_Saeule{i}")
    crystals(0, 48, -10, 18, 15, "Frosthalle")
    for i, (x, y) in enumerate(((-10, 48), (10, 48), (0, 58))):
        light((x, y, -2), (120, 190, 255), 9000.0, 2400.0, f"Frosthalle_Licht{i}")

    # 3) Seitengang zur Schmelzgrotte (Boss 1: Der Spaltenvater) – der Boden ist hier nass und dunkel
    corridor("Gang_West", (-18 - T, 48, -10), (-54 + 13 + T, 48, -10))   # bis an die Außenseite der Grottenwand
    room("Schmelzgrotte", -54, 48, -10, 26, 26, 12, {"O": (0, 6)}, floor=M_DARK)
    for i in range(8):
        a = 2 * math.pi * i / 8
        part(CYL, M_ICE, (-54 + math.cos(a) * 11, 48 + math.sin(a) * 11, -10 + rnd.uniform(1, 4)), (rnd.uniform(-25, 25), 0, rnd.uniform(-25, 25)),
             (1.6, 1.6, rnd.uniform(4, 9)), f"Schmelzgrotte_Eiszapfen{i}")
    light((-54, 48, -2), (255, 170, 150), 7000.0, 2200.0, "Schmelzgrotte_Licht")

    # 4) Rampe zur Wachhalle (Boss 2: Die Erste Wache) mit vier Pfortenbauer-Säulen und Bannringen
    corridor("Gang2", (0, 62 + T, -10), (0, 74 - T, -18))
    room("Wachhalle", 10, 86, -18, 32, 24, 14, {"S": (-10, 6), "N": (0, 6)})
    for i, (x, y) in enumerate(((0, 80), (20, 80), (0, 92), (20, 92))):
        part(CUBE, M_STONE, (x, y, -18 + 7), (0, 0, 0), (2.4, 2.4, 14), f"Wachhalle_Saeule{i}")
        part(CYL, M_WIN, (x, y, -18 + 4), (0, 0, 0), (3.4, 3.4, 0.4), f"Wachhalle_Bannring{i}")
    part(CUBE, M_WIN, (10, 86, -18 + 0.03), (0, 0, 0), (9, 9, 0.06), "Wachhalle_Frostfeld", collide=False)
    for i, (x, y) in enumerate(((2, 86), (18, 86))):
        light((x, y, -8), (130, 200, 255), 9000.0, 2400.0, f"Wachhalle_Licht{i}")

    # 5) Rampe zur Kammer der Pforte (Endgegner: Der Eingefrorene)
    corridor("Gang3", (10, 98 + T, -18), (10, 114 - T, -26))
    room("Kammer", 10, 140, -26, 50, 52, 26, {"S": (0, 6)})
    zk = -26
    # die Eingeschlossene Pforte in der Nordwand
    for i in range(16):
        ang = math.pi * i / 15.0
        part(CUBE, M_STONE, (10 + math.cos(ang) * 9.5, 164.4, zk + math.sin(ang) * 9.5 + 0.5), (0, 0, math.degrees(ang) - 90), (2.4, 1.6, 3.4), f"Pforte_Stein{i}")
    part(CYL, M_PORTAL, (10, 164.6, zk + 0.5), (0, 0, 90), (17.0, 17.0, 0.25), "Pforte_Schimmer", collide=False)
    # das aufgebrochene Eis, in dem der Eingefrorene 800 Jahre steckte
    for i in range(9):
        x = 10 + rnd.uniform(-14, 14)
        part(CUBE, M_ICE, (x, 162 - rnd.uniform(0, 3), zk + rnd.uniform(3, 12)), (rnd.uniform(-25, 25), rnd.uniform(0, 360), rnd.uniform(-25, 25)),
             (rnd.uniform(3, 7), rnd.uniform(2, 4), rnd.uniform(5, 12)), f"Kammer_Eisbrocken{i}")
    crystals(10, 140, zk, 30, 23, "Kammer")
    for i, (x, y) in enumerate(((-8, 125), (28, 125), (-8, 155), (28, 155), (10, 140))):
        light((x, y, zk + 14), (120, 185, 255), 12000.0, 3500.0, f"Kammer_Licht{i}")
    light((10, 160, zk + 6), (170, 140, 255), 15000.0, 2500.0, "Pforte_Licht")
    log(f"Räume: Eingangshalle, Frosthalle, Schmelzgrotte, Wachhalle, Kammer der Pforte; {count['teile']} Teile")

    # Licht und Stimmung: kaltes Dämmerlicht, leichter blauer Dunst
    sun = spawn(unreal.DirectionalLight, (0, 0, 50000), pitch=-60.0, yaw=0.0, label="Sonne")
    sun.get_component_by_class(unreal.DirectionalLightComponent).set_editor_property("intensity", 0.0)
    sky = spawn(unreal.SkyLight, (0, 0, 2000), label="Himmelslicht")
    skc = sky.get_component_by_class(unreal.SkyLightComponent)
    skc.set_editor_property("intensity", 0.6)
    skc.set_mobility(unreal.ComponentMobility.MOVABLE)
    fog = spawn(unreal.ExponentialHeightFog, (0, 0, -3000), label="Dunst")
    fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fc.set_editor_property("fog_density", 0.02)
    fc.set_editor_property("fog_height_falloff", 0.05)
    fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.05, 0.1, 0.18, 1.0))
    fc.set_editor_property("enable_volumetric_fog", True)
    pp = spawn(unreal.PostProcessVolume, (0, 0, 0), label="Nachbearbeitung")
    pp.set_editor_property("unbound", True)
    st = pp.get_editor_property("settings")
    st.set_editor_property("override_auto_exposure_bias", True)
    st.set_editor_property("auto_exposure_bias", 1.0)
    pp.set_editor_property("settings", st)

    # Startpunkt: in der Eingangshalle, Blick nach Norden in die Kammer
    spawn(unreal.PlayerStart, (0, -300, 120), yaw=90.0, label="Start_KalteKammer")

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
