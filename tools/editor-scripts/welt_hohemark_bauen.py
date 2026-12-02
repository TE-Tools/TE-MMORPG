"""
Baut die Karte „HoheMark“ (Akt I, Stufe 10–14; content-data/zones/hohe-mark.json, docs/design/STORY.md Kapitel 1):
Hügelland mit dem Fluss Varn, in der Mitte der Brückenmarkt des Bundes der Brücke an der einzigen Brücke
(Fachwerkhäuser beidseits der Marktstraße, Marktplatz, Gasthaus „Zur Halben Brücke“, Rhimen-Lager mit Schmiede,
Zelt der Ezhari-Händlerin, Wachposten der aldrischen Grenzwacht, Fährsteg), dazu die Questorte: Weidenufer mit Riss,
Falkenwehr-Ruine, Nord- und Südwachturm der Pfortenbauer, Zollfeste (Dungeon-Eingang). PC 2, 02.12.2026.
Vorher: material_boden_bauen.py (Set „erde“, M_Portalis_Boden), material_lethwyn_bauen.py (Holz, Wasser), material_hohemark_bauen.py.
Protokoll: game/Saved/Rundgang/hohemark_bauen.log
"""
import math
import os
import random
import unreal

DST_MAP = "/Game/Portalis/Maps/HoheMark"
GAME_MODE = "/Game/Blueprints/GM_Sandbox.GM_Sandbox_C"
MAT = "/Game/Portalis/Materialien/"
EB = "/Game/ElderboomVillage/Meshes/"
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "hohemark_bauen.log")


def log(m):
    unreal.log("[HoheMark] " + m)
    lines.append(m)


assets = unreal.EditorAssetLibrary
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor_sub = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
WB = unreal.PortalisWorldBuilder
H = WB.hohe_mark_height
ROAD = WB.hohe_mark_road_distance
RX = WB.hohe_mark_river_x
rnd = random.Random(1410)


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
        log("vorhandene Karte geleert")
    elif not level_sub.new_level(DST_MAP, False):
        raise RuntimeError("Neue Karte konnte nicht angelegt werden")
    world = editor_sub.get_editor_world()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.load_class(None, GAME_MODE))

    s = unreal.PortalisTerrainSettings()
    s.material_path = MAT + "M_Portalis_Boden.M_Portalis_Boden"
    s.seed = 1410
    for l in WB.build_hohe_mark_terrain(s).splitlines():
        log(l)
    log(WB.build_hohe_mark_water(MAT + "M_Portalis_Flusswasser.M_Portalis_Flusswasser"))
    trees = [EB + n for n in ("SM_BlackAlder_Forest_01", "SM_BlackAlder_Forest_05_PP", "SM_BlackAlder_Field_02", "SM_BlackAlder_Field_04", "SM_BlackAlder_Field_04_PP")]
    log(WB.build_hohe_mark_forest(trees, 7000, 1410))

    # Licht: klarer Spätsommertag, leichter Dunst über dem Fluss
    sun = spawn(unreal.DirectionalLight, (0, 0, 50000), pitch=-42.0, yaw=-30.0, label="Sonne")
    sc = sun.get_component_by_class(unreal.DirectionalLightComponent)
    sc.set_editor_property("intensity", 7.0)
    sc.set_editor_property("light_color", unreal.Color(r=255, g=240, b=220, a=255))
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
    fc.set_editor_property("fog_height_falloff", 0.15)
    fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.42, 0.46, 0.5, 1.0))
    spawn(unreal.VolumetricCloud, (0, 0, 0), label="Wolken")
    pp = spawn(unreal.PostProcessVolume, (0, 0, 0), label="Nachbearbeitung")
    pp.set_editor_property("unbound", True)

    # ---------------------------------------------------------------------------------
    # Bauteile (Instanz-Gruppen wie in welt_gruenschleier_bauen.py)
    # ---------------------------------------------------------------------------------
    CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")
    SPHERE = unreal.load_asset("/Engine/BasicShapes/Sphere")
    CYL = unreal.load_asset("/Engine/BasicShapes/Cylinder")
    CONE = unreal.load_asset("/Engine/BasicShapes/Cone")
    M = {n: unreal.load_asset(MAT + "MI_Portalis_" + n) for n in (
        "Putz", "Fachwerk", "Ziegel", "Mauerstein", "Schiefer", "Banner_Blau", "Banner_Gold", "Zelt_Blau", "Zelt_Orange", "Runenlicht")}
    for n in ("Moosholz", "Weidenrinde", "Pilzlicht", "Dunkel", "Tuch", "Laub", "Portal"):
        M[n] = unreal.load_asset(MAT + "M_Portalis_" + n)
    groups = {}
    count = {"teile": 0}

    def part(mesh, mat, loc_m, rot=(0, 0, 0), scale=(1, 1, 1), label="Teil", collide=True, keep=False):
        if not keep and mesh:
            small = max(abs(v) for v in scale) < 2.0
            cull = (5000.0 if not collide else 9000.0) if small else 0.0
            key = (mesh.get_path_name(), mat.get_path_name() if mat else "", collide, cull)
            groups.setdefault(key, []).append(unreal.Transform(unreal.Vector(loc_m[0] * 100, loc_m[1] * 100, loc_m[2] * 100),
                                                               unreal.Rotator(pitch=rot[0], yaw=rot[1], roll=rot[2]), unreal.Vector(*scale)))
            count["teile"] += 1
            return None
        a = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(loc_m[0] * 100, loc_m[1] * 100, loc_m[2] * 100),
                                             unreal.Rotator(pitch=rot[0], yaw=rot[1], roll=rot[2]))
        a.set_actor_label(label)
        c = a.static_mesh_component
        c.set_static_mesh(mesh)
        if mat:
            c.set_material(0, mat)
        if not collide:
            c.set_collision_profile_name("NoCollision")
        a.set_actor_scale3d(unreal.Vector(*scale))
        count["teile"] += 1
        return a

    def prop(name, loc_m, yaw=0.0, s=1.0, label="Ding"):
        mesh = unreal.load_asset(EB + name)
        if not mesh:
            log(f"WARNUNG: {name} fehlt")
            return None
        return part(mesh, None, loc_m, (0, yaw, 0), (s, s, s), label)

    def light(loc_m, color, intensity=6000.0, radius=1500.0, label="Licht"):
        pl = spawn(unreal.PointLight, (loc_m[0] * 100, loc_m[1] * 100, loc_m[2] * 100), label=label)
        c = pl.get_component_by_class(unreal.PointLightComponent)
        c.set_editor_property("intensity", intensity)
        c.set_editor_property("attenuation_radius", radius)
        c.set_editor_property("light_color", unreal.Color(r=color[0], g=color[1], b=color[2], a=255))
        c.set_editor_property("cast_shadows", False)

    def beam(p0, p1, width, thick, mat, label, collide=True):
        dx, dy, dz = p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]
        L = math.sqrt(dx * dx + dy * dy + dz * dz)
        yaw = math.degrees(math.atan2(dy, dx))
        pitch = math.degrees(math.atan2(dz, math.hypot(dx, dy)))
        return part(CUBE, mat, ((p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2, (p0[2] + p1[2]) / 2), (pitch, yaw, 0), (L, width, thick), label, collide)

    def local(x, y, yaw_deg, lx, ly):
        a = math.radians(yaw_deg)
        return x + math.cos(a) * lx - math.sin(a) * ly, y + math.sin(a) * lx + math.cos(a) * ly

    def fhouse(x, y, yaw, w, d, floors, label, inn=False):
        """Fachwerkhaus: Breite w (entlang der Straße, lokales y), Tiefe d (lokales x, Tür bei −x zur Straße),
        Putz mit dunklem Fachwerk, Fenster, Tür, oberes Geschoss kragt vor, Satteldach in Ziegel, Schornstein."""
        z = min(H(*local(x, y, yaw, -d / 2, -w / 2)), H(*local(x, y, yaw, d / 2, w / 2)), H(x, y)) - 0.3
        fh = 3.0
        for f in range(floors):
            k = 0.25 * f   # Vorkragung
            zz = z + f * fh
            part(CUBE, M["Putz"], (x, y, zz + fh / 2), (0, yaw, 0), (d + k, w + k, fh), f"{label}_Geschoss{f}")
            # Fachwerk: Ecken, Mitte, Schwellen, Streben auf den Langseiten
            for sy in (-1, 1):
                for lx in (-d / 2, 0, d / 2):
                    px, py = local(x, y, yaw, lx * (1 + k / d), sy * (w + k) / 2 + sy * 0.03)
                    part(CUBE, M["Fachwerk"], (px, py, zz + fh / 2), (0, yaw, 0), (0.22, 0.12, fh), f"{label}_Pfosten")
                for hz in (0.12, fh - 0.12):
                    px, py = local(x, y, yaw, 0, sy * (w + k) / 2 + sy * 0.04)
                    part(CUBE, M["Fachwerk"], (px, py, zz + hz), (0, yaw, 0), (d + k + 0.1, 0.12, 0.2), f"{label}_Riegel")
                for lx0 in (-d / 4,):
                    p0 = local(x, y, yaw, -d / 2 + 0.2, sy * (w + k) / 2 + sy * 0.05)
                    p1 = local(x, y, yaw, -0.2, sy * (w + k) / 2 + sy * 0.05)
                    beam((p0[0], p0[1], zz + 0.2), (p1[0], p1[1], zz + fh - 0.2), 0.14, 0.1, M["Fachwerk"], f"{label}_Strebe", collide=False)
            for sx in (-1, 1):
                for ly in (-w / 2, -w / 6, w / 6, w / 2):
                    px, py = local(x, y, yaw, sx * (d + k) / 2 + sx * 0.03, ly * (1 + k / w))
                    part(CUBE, M["Fachwerk"], (px, py, zz + fh / 2), (0, yaw, 0), (0.12, 0.22, fh), f"{label}_Pfosten")
                px, py = local(x, y, yaw, sx * (d + k) / 2 + sx * 0.04, 0)
                part(CUBE, M["Fachwerk"], (px, py, zz + fh - 0.12), (0, yaw, 0), (0.12, w + k + 0.1, 0.2), f"{label}_Riegel")
                # Fenster (leuchtend) zwischen den Pfosten
                for ly in (-w / 3, w / 3) if f > 0 or sx > 0 else (-w / 3,):
                    px, py = local(x, y, yaw, sx * (d + k) / 2 + sx * 0.06, ly)
                    part(CUBE, M["Pilzlicht"], (px, py, zz + 1.6), (0, yaw, 0), (0.06, 0.8, 1.0), f"{label}_Fenster", collide=False)
                    part(CUBE, M["Fachwerk"], (px, py, zz + 1.6), (0, yaw, 0), (0.08, 0.06, 1.1), f"{label}_Sprosse", collide=False)
            # Tür zur Straße (−x), Blumenkasten
            if f == 0:
                px, py = local(x, y, yaw, -d / 2 - 0.06, w / 6)
                part(CUBE, M["Moosholz"], (px, py, zz + 1.1), (0, yaw, 0), (0.08, 1.2, 2.2), f"{label}_Tuer", collide=False)
                part(CUBE, M["Fachwerk"], (px, py, zz + 2.3), (0, yaw, 0), (0.12, 1.5, 0.18), f"{label}_Tuersturz", collide=False)
        top = z + floors * fh
        k = 0.25 * (floors - 1)
        # Satteldach: Prisma (Würfel um 45° gedreht) + Dachflächen, Firstbalken, Schornstein
        span = (w + k) / 2 + 0.6
        part(CUBE, M["Putz"], (x, y, top), (0, yaw, 45), (d + k, (w + k) / math.sqrt(2), (w + k) / math.sqrt(2)), f"{label}_Giebel")
        for sy in (-1, 1):
            cx, cy = local(x, y, yaw, 0, sy * span / 2 * 0.98)
            part(CUBE, M["Ziegel"], (cx, cy, top + span / 2 * 0.98 + 0.05), (0, yaw, sy * 45), (d + k + 0.9, span * math.sqrt(2) * 0.72, 0.22), f"{label}_Dach")
        part(CUBE, M["Fachwerk"], (x, y, top + (w + k) / 2 + 0.15), (0, yaw, 0), (d + k + 0.9, 0.25, 0.25), f"{label}_First")
        cx, cy = local(x, y, yaw, d / 4, w / 4)
        part(CUBE, M["Mauerstein"], (cx, cy, top + span * 0.75), (0, yaw, 0), (0.7, 0.7, span * 1.1), f"{label}_Schornstein")
        if inn:
            sx_, sy_ = local(x, y, yaw, -d / 2 - 0.9, -w / 4)
            part(CUBE, M["Fachwerk"], (sx_, sy_, z + 3.4), (0, yaw, 0), (1.4, 0.1, 0.1), f"{label}_Schildarm", collide=False)
            part(CUBE, M["Banner_Gold"], (sx_ - 0.0, sy_, z + 2.9), (0, yaw + 90, 0), (1.1, 0.06, 0.8), f"{label}_Schild", collide=False)
        return z

    # ---------------------------------------------------------------------------------
    # Brückenmarkt: Brücke über den Varn bei y = 0
    # ---------------------------------------------------------------------------------
    x0 = RX(0.0)
    BX0, BX1 = x0 - 34.0, x0 + 34.0
    deck = 9.4
    part(CUBE, M["Mauerstein"], ((BX0 + BX1) / 2, 0, deck - 0.4), (0, 0, 0), (BX1 - BX0, 8.0, 0.8), "Bruecke_Fahrbahn")
    for px in (x0 - 18, x0, x0 + 18):
        part(CUBE, M["Mauerstein"], (px, 0, (deck - 0.8) / 2 - 1.0), (0, 0, 0), (3.2, 8.6, deck + 1.2), "Bruecke_Pfeiler")
        part(CONE, M["Mauerstein"], (px, -5.4, 4.5), (0, 0, 90), (2.4, 3.2, 4.0), "Bruecke_Eisbrecher", collide=False)
        part(CONE, M["Mauerstein"], (px, 5.4, 4.5), (0, 0, -90), (2.4, 3.2, 4.0), "Bruecke_Eisbrecher", collide=False)
    for side in (-1, 1):
        part(CUBE, M["Mauerstein"], ((BX0 + BX1) / 2, side * 3.75, deck + 0.55), (0, 0, 0), (BX1 - BX0, 0.5, 1.1), "Bruecke_Bruestung")
        for k in range(6):
            lx = BX0 + 4 + k * (BX1 - BX0 - 8) / 5
            part(CYL, M["Fachwerk"], (lx, side * 3.75, deck + 2.3), (0, 0, 0), (0.18, 0.18, 2.4), "Bruecke_Laternenpfahl")
            part(SPHERE, M["Pilzlicht"], (lx, side * 3.75, deck + 3.6), (0, 0, 0), (0.45, 0.45, 0.55), "Bruecke_Laterne", collide=False)
            if k % 2 == 0:
                part(CUBE, M["Banner_Blau"] if side > 0 else M["Banner_Gold"], (lx + 1.0, side * 3.9, deck + 2.6), (0, 0, 0), (1.4, 0.05, 2.0), "Bruecke_Banner", collide=False)
    light(((BX0 + BX1) / 2, 0, deck + 4), (255, 210, 150), 5000.0, 2500.0, "Bruecke_Licht")
    log(f"Brücke über den Varn: {BX1 - BX0:.0f} m lang, Fahrbahn auf {deck} m, 3 Pfeiler")

    # Häuser beidseits der Marktstraße (y = 0), Tür zur Straße
    houses = 0
    for side in (-1, 1):
        for bank in (-1, 1):
            xs = [x0 + bank * (40 + 13 * k) for k in range(8)]
            for k, hx in enumerate(xs):
                if abs(hx) > 150:
                    continue
                hy = side * 13.0
                if bank < 0 and side > 0 and abs(hx - (-75)) < 32:
                    continue   # Marktplatz
                yaw = 90.0 if side > 0 else -90.0   # lokales −x zeigt zur Straße
                fhouse(hx, hy + side * rnd.uniform(-0.5, 1.5), yaw, rnd.uniform(8.0, 10.5), rnd.uniform(7.0, 8.5), 2 if k % 3 else 3,
                       f"Haus{houses}", inn=(bank < 0 and side < 0 and k == 4))
                houses += 1
    # zweite Reihe hinter den Häusern, quer gestellt
    for k in range(10):
        hx = x0 + (-1 if k < 5 else 1) * (46 + 18 * (k % 5))
        for side in (-1, 1):
            hy = side * rnd.uniform(30, 36)
            if abs(hx - (-75)) < 34 and side > 0:
                continue
            if abs(hx) > 150 or abs(hx - x0) < 38:
                continue
            fhouse(hx, hy, rnd.choice((0.0, 180.0)), rnd.uniform(7.0, 9.0), rnd.uniform(6.5, 8.0), 2, f"Haus{houses}")
            houses += 1
    log(f"{houses} Fachwerkhäuser am Brückenmarkt")

    # Gasthaus „Zur Halben Brücke“ (Grete Hallmann): großes Haus am Westufer, Südseite der Straße
    gx, gy = x0 - 62.0, -20.0
    gz = fhouse(gx, gy, -90.0, 16.0, 11.0, 3, "Gasthaus", inn=True)
    sign = spawn(unreal.TextRenderActor, (gx * 100, (gy + 6.1) * 100, (gz + 3.6) * 100), yaw=90.0, label="Gasthaus_Schrift")
    tc = sign.text_render
    tc.set_text("Zur Halben Brücke")
    tc.set_editor_property("world_size", 55.0)
    tc.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)
    tc.set_editor_property("text_render_color", unreal.Color(r=255, g=215, b=90, a=255))
    light((gx, gy + 7.5, gz + 3.0), (255, 190, 120), 3500.0, 1200.0, "Gasthaus_Licht")

    # Marktplatz (−75, 35): Brunnen, Stände mit Tuchdach, Fässer, Kisten, Fahnenmast des Bundes
    MX, MY = -75.0, 35.0
    mz = H(MX, MY)
    prop("SM_Old_Stone_Well_ufhoagrfa_lod0_Var1", (MX, MY, mz), 0.0, 1.3, "Markt_Brunnen")
    part(CYL, M["Fachwerk"], (MX + 8, MY + 8, mz + 6), (0, 0, 0), (0.3, 0.3, 12), "Markt_Fahnenmast")
    part(CUBE, M["Banner_Blau"], (MX + 9.2, MY + 8, mz + 10.6), (0, 0, 0), (2.2, 0.06, 1.4), "Markt_Fahne", collide=False)
    stall_cols = (M["Zelt_Blau"], M["Zelt_Orange"], M["Banner_Gold"], M["Tuch"])
    for k in range(10):
        a = 2 * math.pi * k / 10
        sx, sy = MX + math.cos(a) * 17, MY + math.sin(a) * 17
        if a > 4.2 and a < 5.3:
            continue   # Zugang von der Straße
        sz = H(sx, sy)
        yaw = math.degrees(a) + 180
        for dx, dy in ((1.2, 1.8), (1.2, -1.8), (-1.2, 1.8), (-1.2, -1.8)):
            px, py = local(sx, sy, yaw, dx, dy)
            part(CYL, M["Fachwerk"], (px, py, sz + 1.25), (0, 0, 0), (0.15, 0.15, 2.5), "Markt_Pfosten")
        part(CUBE, stall_cols[k % 4], (sx, sy, sz + 2.6), (10, yaw, 0), (3.0, 4.2, 0.08), "Markt_Dach", collide=False)
        px, py = local(sx, sy, yaw, -0.8, 0)
        part(CUBE, M["Moosholz"], (px, py, sz + 0.5), (0, yaw, 0), (0.9, 3.4, 1.0), "Markt_Theke")
        for q in range(3):
            gx2, gy2 = local(sx, sy, yaw, -0.8, (q - 1) * 1.0)
            part(CYL, M["Moosholz"], (gx2, gy2, sz + 1.12), (0, 0, 0), (0.5, 0.5, 0.25), "Markt_Korb", collide=False)
            part(SPHERE, rnd.choice((M["Ziegel"], M["Banner_Gold"], M["Laub"])), (gx2, gy2, sz + 1.27), (0, 0, 0), (0.42, 0.42, 0.18), "Markt_Ware", collide=False)
        bx, by = local(sx, sy, yaw, 0.5, 2.6)
        prop("SM_Wooden_Barrel_uc2ichvqx_lod3", (bx, by, H(bx, by)), rnd.uniform(0, 360), 1.0, "Markt_Fass")
    for k in range(4):
        a = math.radians(45 + 90 * k)
        lx, ly = MX + math.cos(a) * 25, MY + math.sin(a) * 25
        part(CYL, M["Fachwerk"], (lx, ly, H(lx, ly) + 1.6), (0, 0, 0), (0.18, 0.18, 3.2), "Markt_Laternenpfahl")
        part(SPHERE, M["Pilzlicht"], (lx, ly, H(lx, ly) + 3.4), (0, 0, 0), (0.45, 0.45, 0.55), "Markt_Laterne", collide=False)
    light((MX, MY, mz + 5), (255, 220, 160), 4000.0, 2600.0, "Markt_Licht")
    log("Marktplatz mit Brunnen, 9 Ständen, Fahnenmast des Bundes")

    # Rhimen-Lager (Hadrik, Bodmar) am Ostufer nördlich der Straße: Zelte, Schmiede mit Amboss und Esse
    RXc, RYc = x0 + 75.0, 52.0
    for k in range(4):
        a = 2 * math.pi * k / 4 + 0.4
        tx, ty = RXc + math.cos(a) * 9, RYc + math.sin(a) * 9
        part(CONE, M["Zelt_Blau"], (tx, ty, H(tx, ty) + 1.7), (0, rnd.uniform(0, 90), 0), (5.0, 5.0, 3.4), "Rhimen_Zelt")
    part(CUBE, M["Mauerstein"], (RXc, RYc, H(RXc, RYc) + 0.6), (0, 20, 0), (2.4, 1.6, 1.2), "Rhimen_Esse")
    light((RXc, RYc, H(RXc, RYc) + 1.6), (255, 140, 60), 6000.0, 1200.0, "Rhimen_Essenlicht")
    prop("SM_Blacksmith_Anvil_uckmegpfa_lod3", (RXc + 2.5, RYc - 1.5, H(RXc + 2.5, RYc - 1.5)), 30.0, 1.0, "Rhimen_Amboss")
    part(CYL, M["Fachwerk"], (RXc - 4, RYc + 5, H(RXc, RYc) + 4), (0, 0, 0), (0.2, 0.2, 8), "Rhimen_Fahnenmast")
    part(CUBE, M["Zelt_Blau"], (RXc - 3.2, RYc + 5, H(RXc, RYc) + 7.2), (0, 0, 0), (1.6, 0.05, 1.0), "Rhimen_Fahne", collide=False)
    # Zelt der Ezhari-Händlerin Temra am Ostufer südlich der Straße
    TX, TY = x0 + 70.0, -48.0
    part(CONE, M["Zelt_Orange"], (TX, TY, H(TX, TY) + 2.2), (0, 0, 0), (8.0, 8.0, 4.4), "Ezhari_Zelt")
    for k in range(3):
        prop("SM_Wooden_Barrel_uc2ichvqx_lod3", (TX - 5 + k * 1.2, TY + 4.5, H(TX, TY)), rnd.uniform(0, 360), 1.0, "Ezhari_Fass")
    prop("SM_Campfire_uenpfeifa_lod3_Var1", (TX + 6, TY + 2, H(TX + 6, TY + 2)), 0.0, 1.0, "Ezhari_Feuer")
    light((TX + 6, TY + 2, H(TX + 6, TY + 2) + 1.5), (255, 150, 70), 7000.0, 1300.0, "Ezhari_Feuerlicht")
    # Wachposten der aldrischen Grenzwacht (Adela) am Westtor: Palisade, Wachturm aus Holz, Banner
    WX, WY = -165.0, 0.0
    for side in (-1, 1):
        for k in range(8):
            py = side * (6 + k * 1.2)
            part(CYL, M["Weidenrinde"], (WX, py, H(WX, py) + 1.8), (0, 0, 0), (0.45, 0.45, 3.6), "Wache_Palisade")
        part(CONE, M["Weidenrinde"], (WX, side * 6.0, H(WX, side * 6) + 4.0), (0, 0, 0), (0.6, 0.6, 0.8), "Wache_Spitze", collide=False)
    tx, ty = WX + 6, -16.0
    tz = H(tx, ty)
    for dx, dy in ((-1.6, -1.6), (-1.6, 1.6), (1.6, -1.6), (1.6, 1.6)):
        part(CYL, M["Weidenrinde"], (tx + dx, ty + dy, tz + 4), (0, 0, 0), (0.35, 0.35, 8), "Wache_Turmbein")
    part(CUBE, M["Moosholz"], (tx, ty, tz + 7.9), (0, 0, 0), (4.0, 4.0, 0.25), "Wache_Turmboden")
    part(CONE, M["Ziegel"], (tx, ty, tz + 10.2), (0, 45, 0), (5.2, 5.2, 2.6), "Wache_Turmdach")
    part(CUBE, M["Banner_Gold"], (tx + 2.1, ty, tz + 6.4), (0, 0, 0), (0.05, 1.2, 2.0), "Wache_Banner", collide=False)
    # Fährsteg (Lutz Wellbrink) am Westufer nördlich der Brücke
    fx = RX(110.0) - 22.0
    for k in range(5):
        part(CUBE, M["Moosholz"], (fx + k * 2.0, 110.0, 4.6), (0, 0, 0), (2.0, 3.0, 0.2), "Faehre_Steg")
        part(CYL, M["Weidenrinde"], (fx + k * 2.0, 111.6, 3.6), (0, 0, 0), (0.25, 0.25, 3.0), "Faehre_Pfahl")
    part(CUBE, M["Moosholz"], (fx + 13.0, 110.0, 4.15), (0, 0, 0), (6.5, 2.6, 0.5), "Faehre_Boot")
    log("Rhimen-Lager mit Schmiede, Ezhari-Zelt, Wachposten am Westtor, Fährsteg")

    # ---------------------------------------------------------------------------------
    # Questorte
    # ---------------------------------------------------------------------------------
    # Falkenwehr-Ruine (−480, 600): verfallene Burgmauern, zwei Turmstümpfe, Schutt
    RUx, RUy = -480.0, 600.0
    rz = H(RUx, RUy)
    for side in range(4):
        a = math.radians(side * 90)
        for k in range(8):
            t = -17 + k * 4.9
            px, py = RUx + math.cos(a) * 18 - math.sin(a) * t, RUy + math.sin(a) * 18 + math.cos(a) * t
            hgt = rnd.uniform(1.0, 6.5) if rnd.random() > 0.2 else 0.0
            if hgt > 0:
                part(CUBE, M["Mauerstein"], (px, py, H(px, py) + hgt / 2 - 0.3), (rnd.uniform(-3, 3), side * 90 + 90, 0), (4.8, 1.6, hgt), "Ruine_Mauer")
    for cx_, cy_ in ((-18, -18), (18, 18)):
        px, py = RUx + cx_, RUy + cy_
        part(CYL, M["Mauerstein"], (px, py, H(px, py) + 4.5), (0, 0, 0), (7, 7, 9 + rnd.uniform(-2, 2)), "Ruine_Turm")
    for k in range(25):
        px, py = RUx + rnd.uniform(-22, 22), RUy + rnd.uniform(-22, 22)
        part(CUBE, M["Mauerstein"], (px, py, H(px, py) + 0.2), (rnd.uniform(0, 40), rnd.uniform(0, 360), rnd.uniform(0, 40)), (rnd.uniform(0.6, 1.6),) * 3, "Ruine_Schutt")
    part(CUBE, M["Banner_Blau"], (RUx + 18, RUy + 18 - 3.6, H(RUx + 18, RUy + 18) + 6), (0, 0, 0), (1.2, 0.05, 2.5), "Ruine_altes_Banner", collide=False)
    log(f"Falkenwehr-Ruine auf {rz:.0f} m")

    # Nord- und Südwachturm der Pfortenbauer: runde Türme mit leuchtendem Runenring, oben geborsten
    for name, (tx, ty) in (("Nordwachturm", (120.0, 760.0)), ("Suedwachturm", (200.0, -760.0))):
        tz = H(tx, ty)
        part(CYL, M["Schiefer"], (tx, ty, tz + 7), (0, 0, 0), (8, 8, 14), f"{name}_Schaft")
        part(CYL, M["Runenlicht"], (tx, ty, tz + 4), (0, 0, 0), (8.15, 8.15, 0.3), f"{name}_Runenring", collide=False)
        part(CYL, M["Runenlicht"], (tx, ty, tz + 9), (0, 0, 0), (8.15, 8.15, 0.3), f"{name}_Runenring2", collide=False)
        for k in range(7):
            a = 2 * math.pi * k / 7
            hh = rnd.uniform(0.6, 2.6)
            part(CUBE, M["Schiefer"], (tx + math.cos(a) * 3.4, ty + math.sin(a) * 3.4, tz + 14 + hh / 2), (0, math.degrees(a), 0), (1.4, 2.4, hh), f"{name}_Zinne")
        part(CUBE, M["Dunkel"], (tx - 4.0, ty, tz + 1.6), (0, 0, 0), (0.3, 2.2, 3.2), f"{name}_Tor", collide=False)
        part(CYL, M["Runenlicht"], (tx - 6, ty - 3, tz + 0.05), (0, 0, 0), (2.0, 2.0, 0.05), f"{name}_leere_Fassung", collide=False)
        light((tx - 6, ty, tz + 3), (170, 110, 255), 3000.0, 1600.0, f"{name}_Licht")
    log("Nord- und Südwachturm mit Runenringen")

    # Zollfeste (600, −640): Festungsfront im Hang, Tor, zwei Türme, Schmugglerkisten davor
    ZX, ZY = 600.0, -640.0
    zz = H(ZX, ZY)
    part(CUBE, M["Schiefer"], (ZX + 6, ZY, zz + 6), (0, 0, 0), (6, 30, 12), "Zollfeste_Mauer")
    for side in (-1, 1):
        part(CYL, M["Schiefer"], (ZX + 4, ZY + side * 16, zz + 8), (0, 0, 0), (8, 8, 16), "Zollfeste_Turm")
        part(CONE, M["Schiefer"], (ZX + 4, ZY + side * 16, zz + 18), (0, 0, 0), (9, 9, 4), "Zollfeste_Turmdach")
    part(CUBE, M["Dunkel"], (ZX + 2.9, ZY, zz + 2.6), (0, 0, 0), (0.3, 5.0, 5.2), "Zollfeste_Tor", collide=False)
    part(CUBE, M["Mauerstein"], (ZX + 2.8, ZY, zz + 5.6), (0, 0, 0), (0.6, 6.4, 0.9), "Zollfeste_Torsturz")
    for k in range(8):
        px, py = ZX - rnd.uniform(6, 18), ZY + rnd.uniform(-10, 10)
        part(CUBE, M["Moosholz"], (px, py, H(px, py) + 0.4), (0, rnd.uniform(0, 90), 0), (0.8, 0.8, 0.8), "Zollfeste_Kiste")
    prop("SM_Campfire_uenpfeifa_lod3_Var1", (ZX - 12, ZY + 3, H(ZX - 12, ZY + 3)), 0.0, 1.0, "Schmuggler_Feuer")
    light((ZX - 12, ZY + 3, H(ZX - 12, ZY + 3) + 1.5), (255, 150, 70), 6000.0, 1200.0, "Schmuggler_Feuerlicht")
    log(f"Zollfeste auf {zz:.0f} m")

    # Weidenufer (−62, −250): flaches Ufer, Schilf, violett leuchtender Riss im Boden
    WUx, WUy = -62.0, -250.0
    for k in range(40):
        px, py = WUx + rnd.uniform(-25, 25), WUy + rnd.uniform(-35, 35)
        prop(rnd.choice(("SM_Grass_Clumps_rbojr_Var1_lod1", "SM_Grass_Clumps_rbojr_Var2_lod1")), (px, py, H(px, py)), rnd.uniform(0, 360), rnd.uniform(1.2, 2.0), "Weidenufer_Schilf")
    for k in range(3):
        px, py = WUx + rnd.uniform(-12, 12), WUy + rnd.uniform(-20, 20)
        beam((px - 3, py - 1, H(px, py) + 0.05), (px + 3, py + 1.5, H(px, py) + 0.05), 0.5, 0.06, M["Runenlicht"], "Weidenufer_Riss", collide=False)
        light((px, py, H(px, py) + 1.0), (170, 90, 255), 2500.0, 1000.0, "Weidenufer_Risslicht")
    log("Weidenufer mit Schilf und drei Rissen")

    # Materialien freischalten und Instanz-Gruppen anlegen (wie Grünschleier)
    seen, n_mat = set(), 0
    for (mesh_path, mat_path, collide, cull) in groups:
        mats = [unreal.load_asset(mat_path)] if mat_path else [sm.get_editor_property("material_interface") for sm in unreal.load_asset(mesh_path).get_editor_property("static_materials")]
        for m in mats:
            base = m
            while isinstance(base, unreal.MaterialInstance):
                base = base.get_editor_property("parent")
            if isinstance(base, unreal.Material) and base.get_path_name() not in seen:
                seen.add(base.get_path_name())
                if not (base.get_editor_property("used_with_instanced_static_meshes") and base.get_editor_property("used_with_nanite")):
                    base.set_editor_property("used_with_instanced_static_meshes", True)
                    base.set_editor_property("used_with_nanite", True)
                    unreal.MaterialEditingLibrary.recompile_material(base)
                    assets.save_loaded_asset(base)
                    n_mat += 1
    n_inst = 0
    for gi, ((mesh_path, mat_path, collide, cull), tfs) in enumerate(sorted(groups.items(), key=lambda kv: -len(kv[1]))):
        name = mesh_path.split(".")[-1] + ("_" + mat_path.split(".")[-1] if mat_path else "")
        WB.spawn_instanced_parts(mesh_path, mat_path, tfs, collide, collide and cull == 0.0, f"Gruppe{gi}_{name}", cull)
        n_inst += len(tfs)
    log(f"{n_mat} Materialien freigeschaltet, {len(groups)} Instanz-Gruppen mit {n_inst} Teilen")
    groups.clear()

    # Startpunkt: Marktstraße am Westufer, Blick nach Osten zur Brücke
    spawn(unreal.PlayerStart, (-40 * 100, 6 * 100, (H(-40, 6) + 1.2) * 100), yaw=0.0, label="Start_Brueckenmarkt")
    log(f"Startpunkt auf {H(-40, 6):.1f} m, insgesamt {count['teile']} Teile")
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
