"""
Baut die Karte „Gruenschleier“ (Natur-Startgebiet der Velthari, docs/design/STARTGEBIETE.md, Aufgabe P2-15):
Hügelland mit Riesenwald, Fluss mit Wasserfall, Moor, Lichtung, Pilzhain; Lethwyn mit sieben Kronenbäumen,
Plattformen auf 12/25/40 m, runden Baumhäusern, begehbaren Wendeltreppen, Kletterranken und Hängebrücken mit Netz; Questorte. Grünes, gefiltertes Licht.
Vorher: material_boden_bauen.py mit PORTALIS_BODEN_SET=natur und material_lethwyn_bauen.py (macht gruenschleier_bauen.ps1).
Protokoll: game/Saved/Rundgang/gruenschleier_bauen.log
"""
import math
import os
import random
import unreal

DST_MAP = "/Game/Portalis/Maps/Gruenschleier"
GAME_MODE = "/Game/Blueprints/GM_Sandbox.GM_Sandbox_C"
MAT = "/Game/Portalis/Materialien/"
EB = "/Game/ElderboomVillage/Meshes/"
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "gruenschleier_bauen.log")


def log(m):
    unreal.log("[Gruenschleier] " + m)
    lines.append(m)


assets = unreal.EditorAssetLibrary
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor_sub = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
WB = unreal.PortalisWorldBuilder
H = WB.gruenschleier_height
ROAD = WB.gruenschleier_road_distance
rnd = random.Random(1207)


def spawn(cls, loc=(0, 0, 0), pitch=0.0, yaw=0.0, label=None):
    a = actor_sub.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(roll=0.0, pitch=pitch, yaw=yaw))
    if label:
        a.set_actor_label(label)
    return a


try:
    if assets.does_asset_exist(DST_MAP):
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

    # Gelände, Wasser, Riesenwald
    s = unreal.PortalisTerrainSettings()
    s.material_path = MAT + "M_Portalis_Naturboden.M_Portalis_Naturboden"
    for l in WB.build_gruenschleier_terrain(s).splitlines():
        log(l)
    log(WB.build_gruenschleier_water(MAT + "M_Portalis_Flusswasser.M_Portalis_Flusswasser", MAT + "M_Portalis_Wasserfall.M_Portalis_Wasserfall", 1207))
    trees = [EB + n for n in ("SM_BlackAlder_Forest_01", "SM_BlackAlder_Forest_05_PP", "SM_BlackAlder_Field_02", "SM_BlackAlder_Field_04", "SM_BlackAlder_Field_04_PP")]
    log(WB.build_gruenschleier_forest(trees, 9000, 1207))

    # Licht: warm-grün gefiltert, Lichtstrahlen durch das Laub (Volumennebel), Morgennebel in Senken
    sun = spawn(unreal.DirectionalLight, (0, 0, 50000), pitch=-48.0, yaw=35.0, label="Sonne")
    sc = sun.get_component_by_class(unreal.DirectionalLightComponent)
    sc.set_editor_property("intensity", 6.5)
    sc.set_editor_property("light_color", unreal.Color(r=255, g=244, b=215, a=255))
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
    fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.30, 0.40, 0.30, 1.0))
    fc.set_editor_property("enable_volumetric_fog", True)
    fc.set_editor_property("volumetric_fog_albedo", unreal.Color(r=220, g=240, b=215, a=255))
    spawn(unreal.VolumetricCloud, (0, 0, 0), label="Wolken")
    pp = spawn(unreal.PostProcessVolume, (0, 0, 0), label="Nachbearbeitung")
    pp.set_editor_property("unbound", True)

    # ---------------------------------------------------------------------------------
    # Bauteile
    # ---------------------------------------------------------------------------------
    CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")
    SPHERE = unreal.load_asset("/Engine/BasicShapes/Sphere")
    CYL = unreal.load_asset("/Engine/BasicShapes/Cylinder")
    CONE = unreal.load_asset("/Engine/BasicShapes/Cone")
    M = {n: unreal.load_asset(MAT + "M_Portalis_" + n) for n in (
        "Weidenrinde", "Moosholz", "Laub", "Pilzlicht", "Pilzhut", "Pilzstiel", "Bluete", "Welk", "Irrlicht",
        "Dunkel", "Portal", "Quellwasser", "Tuch")}
    count = {"teile": 0}

    # Instanz-Gruppen (Bildrate: vorher ~19 000 Einzelteile → 42 FPS): gleiche Modelle + Material werden gesammelt und am Ende
    # als je EINE Gruppe angelegt (WB.spawn_instanced_parts). Nur Teile mit Markierung (Bett, Kletterranke) bleiben einzeln (keep=True).
    groups = {}

    def part(mesh, mat, loc_m, rot=(0, 0, 0), scale=(1, 1, 1), label="Teil", collide=True, keep=False):
        if not keep and mesh:
            small = max(abs(v) for v in scale) < 2.0
            cull = (4500.0 if not collide else 7000.0) if small else 0.0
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
            c.set_collision_profile_name("NoCollision")   # Deko: man läuft hindurch, kostet keine Kollision
            c.set_editor_property("cast_shadow", False)
        # Grafik sparen (Thomas: „soll überall laufen“): kleine Teile nur aus der Nähe zeichnen
        if max(abs(v) for v in scale) < 2.0:
            c.set_editor_property("ld_max_draw_distance", 4500.0 if not collide else 7000.0)
        a.set_actor_scale3d(unreal.Vector(*scale))
        count["teile"] += 1
        return a

    # Kitschblumen (blumen_meshes_bauen.py) als Deko: Blumenkästen, Beete, Ranken, Girlanden
    KB = [m for m in (unreal.load_asset(f"/Game/Portalis/Blumen/SM_Kitschblume_{c}") for c in
                      ("Rosa", "Pink", "Lila", "Blau", "Gelb", "Orange", "Rot", "Weiss")) if m]

    def blume(x, y, z, s=1.0, label="Blume"):
        if KB:
            part(rnd.choice(KB), None, (x, y, z), (0, rnd.uniform(0, 360), 0), (s, s, s), label, collide=False)

    def spot(x, y, z, slot):
        """Platz für einen Bewohner (PortalisZoneSpawns.cpp stellt dort eine Figur hin)."""
        t = spawn(unreal.TargetPoint, (x * 100, y * 100, z * 100 + 20), label=f"Bewohnerplatz_{slot}")
        t.set_editor_property("tags", [unreal.Name("Bewohnerplatz"), unreal.Name(slot)])

    def vine_strand(x, y, z0, z1, ang, label, flowers=True):
        """Ranke an einer Wand: Strang, Blätter abwechselnd, ab und zu eine Blüte."""
        ox, oy = math.cos(ang) * 0.12, math.sin(ang) * 0.12
        part(CYL, M["Laub"], (x + ox, y + oy, (z0 + z1) / 2), (rnd.uniform(-5, 5), 0, rnd.uniform(-5, 5)), (0.09, 0.09, z1 - z0), f"{label}_Strang", collide=False)
        k = 0
        zz = z0 + 0.4
        while zz < z1:
            side = 1 if k % 2 else -1
            px, py = x + ox * 2 - math.sin(ang) * 0.25 * side, y + oy * 2 + math.cos(ang) * 0.25 * side
            part(SPHERE, M["Laub"], (px, py, zz), (0, math.degrees(ang) + side * 35, 0), (0.55, 0.35, 0.22), f"{label}_Blatt", collide=False)
            if flowers and rnd.random() < 0.35:
                blume(px + ox, py + oy, zz - 0.15, rnd.uniform(0.35, 0.55), f"{label}_Bluete")
            zz += rnd.uniform(0.8, 1.1)
            k += 1

    def prop(name, loc_m, yaw=0.0, s=1.0, label="Ding"):
        mesh = unreal.load_asset(EB + name)
        if not mesh:
            log(f"WARNUNG: {name} fehlt")
            return None
        return part(mesh, None, loc_m, (0, yaw, 0), (s, s, s), label)

    def light(loc_m, color, intensity=8000.0, radius=2000.0, label="Licht"):
        pl = spawn(unreal.PointLight, (loc_m[0] * 100, loc_m[1] * 100, loc_m[2] * 100), label=label)
        c = pl.get_component_by_class(unreal.PointLightComponent)
        c.set_editor_property("intensity", intensity)
        c.set_editor_property("attenuation_radius", radius)
        c.set_editor_property("light_color", unreal.Color(r=color[0], g=color[1], b=color[2], a=255))
        c.set_editor_property("cast_shadows", False)

    def beam(p0, p1, width, thick, mat, label):
        """Quader von p0 nach p1 (Meter), z. B. Brückenbrett oder Seil."""
        dx, dy, dz = p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]
        L = math.sqrt(dx * dx + dy * dy + dz * dz)
        yaw = math.degrees(math.atan2(dy, dx))
        pitch = math.degrees(math.atan2(dz, math.hypot(dx, dy)))
        return part(CUBE, mat, ((p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2, (p0[2] + p1[2]) / 2), (pitch, yaw, 0), (L, width, thick), label)

    def mushroom_lamp(x, y, z, label, h=2.2):
        part(CYL, M["Pilzstiel"], (x, y, z + h / 2), (0, 0, 0), (0.25, 0.25, h), f"{label}_Stiel")
        part(SPHERE, M["Pilzlicht"], (x, y, z + h + 0.1), (0, 0, 0), (0.9, 0.9, 0.45), f"{label}_Hut")

    # ---------------------------------------------------------------------------------
    # Lethwyn: sieben Kronenbäume im Kreis (Ø 250 m) um den Platz mit Quelle
    # Neu (P2-34, PC 1; Thomas 01.12.: „Stufen nicht hochlaufbar, zu künstlich, Ranken zum Klettern, richtige Häuser“,
    # Vorbilder docs/bilder/vorbild-wald-1..3.jpg):
    #  - Wendeltreppe mit flachen, überlappenden Stufen (20 cm), Geländer innen und außen, Stützstreben zum Stamm,
    #    auf jeder Ebene ein Steg auf die Plattform (Öffnung im Geländer)
    #  - Plattformen wie Baumschwämme (mehrere Schichten), Streben, Geländer statt Mauer, Moos und hängende Ranken
    #  - runde Holzhäuser mit Fachwerk, leuchtenden Fenstern, Tür mit Rahmen, Schindeldach mit Spitze; manche zweistöckig
    #  - Kletterranken (Tag „Kletterranke“, PortalisClimb.cpp) vom Boden zu jeder Ebene, oben ein Steg zur Plattform
    #  - Hängebrücken mit Netz-Seiten
    # Winkel so gewählt, dass Treppe, Brücken, Ranken-Stege und Häuser einander nicht kreuzen.
    # ---------------------------------------------------------------------------------
    RING = 125.0
    LEVELS = (12.0, 25.0, 40.0)
    PLAT_R = 16.0                         # größer, damit begehbare Häuser (Ø 8 m) Platz haben
    STAIR_R, STAIR_W = 18.4, 2.6          # Mitte und Breite der Treppe (innen 17,1 m, außen 19,7 m)
    RISE = 0.2                            # Stufenhöhe
    TURN = 12.0                           # Höhengewinn je Umdrehung
    KK = TURN / (2 * math.pi)             # Meter je Bogenmaß
    VINE_R = 21.0                         # Kletterranken außerhalb der Treppe
    RAIL_R = 15.75
    HOUSE_AT = 10.6                       # Abstand Hausmitte – Stamm
    z0 = H(0, 0)
    centers = []

    def adiff(x, y):
        return abs((x - y + math.pi) % (2 * math.pi) - math.pi)

    def house(x, y, z, face, two, label, lamp=True):
        """Begehbares rundes Holzhaus (Vorbild 3; Thomas 01.12.: „größer, man soll rein können“):
        Wand aus 16 Bohlen mit Türöffnung und drei offenen Fenstern, Fachwerk, Schindeldach mit Spitze,
        innen Dielenboden, Tisch, Bett, Bank, Fass und eine Lampe. Ø 8 m, Wandhöhe 3,6 m."""
        R, WH, N = 4.0, 3.6, 16
        seg = 2 * math.pi * R / N + 0.1
        windows = {4, 8, 12}

        def at(ang, r):
            return x + math.cos(ang) * r, y + math.sin(ang) * r

        def wall(ang, z0, z1, tag):
            px, py = at(ang, R)
            part(CUBE, M["Moosholz"], (px, py, z + (z0 + z1) / 2), (0, math.degrees(ang), 0), (0.25, seg, z1 - z0), f"{label}_{tag}")

        for k in range(N):
            ang = face + k * 2 * math.pi / N
            if k == 0:
                wall(ang, 2.5, WH, "Tuer_Oben")                 # Türöffnung 1,6 m breit, 2,5 m hoch
            elif k in windows:
                wall(ang, 0.0, 1.1, f"Wand{k}_Unten")           # Fenster offen von 1,1 bis 2,3 m
                wall(ang, 2.3, WH, f"Wand{k}_Oben")
                fx, fy = at(ang, R + 0.14)
                yaw = math.degrees(ang)
                for dz in (1.1, 2.3):
                    part(CUBE, M["Weidenrinde"], (fx, fy, z + dz), (0, yaw, 0), (0.16, seg, 0.14), f"{label}_Fenster{k}_Rahmen")
                part(CUBE, M["Weidenrinde"], (fx, fy, z + 1.7), (0, yaw, 0), (0.1, 0.08, 1.2), f"{label}_Fenster{k}_Sprosse")
                part(CUBE, M["Weidenrinde"], (fx, fy, z + 1.7), (0, yaw, 0), (0.1, seg, 0.08), f"{label}_Fenster{k}_Sprosse2")
                bx, by = at(ang, R + 0.45)
                part(CUBE, M["Moosholz"], (bx, by, z + 1.02), (0, yaw, 0), (0.6, seg, 0.12), f"{label}_Fenster{k}_Bank")
                blume(bx, by, z + 1.08, 0.55, f"{label}_Fenster{k}_Blumen")       # Blumenkasten
            elif k in (2, 6, 10, 14):
                wall(ang, 0.0, WH, f"Wand{k}")
                px, py = at(ang, R + 0.2)
                vine_strand(px, py, z, z + WH, ang, f"{label}_Ranke{k}")     # Ranken an der Wand
            else:
                wall(ang, 0.0, WH, f"Wand{k}")
            # Fachwerk: Pfosten an jeder zweiten Fuge, Bänder unten (nicht vor der Tür) und oben
            fa = ang + math.pi / N
            if k % 2 == 0:
                px, py = at(fa, R + 0.1)
                part(CYL, M["Weidenrinde"], (px, py, z + WH / 2), (0, 0, 0), (0.3, 0.3, WH), f"{label}_Pfosten{k}")
            bx, by = at(ang, R + 0.16)
            if k != 0:
                part(CUBE, M["Weidenrinde"], (bx, by, z + 0.2), (0, math.degrees(ang), 0), (0.14, seg, 0.24), f"{label}_BandUnten{k}")
            part(CUBE, M["Weidenrinde"], (bx, by, z + WH - 0.15), (0, math.degrees(ang), 0), (0.14, seg, 0.24), f"{label}_BandOben{k}")
        # Türrahmen, Schwelle (flach), Laterne
        dyaw = math.degrees(face)
        for side in (-1, 1):
            ang = face + side * math.pi / N
            px, py = at(ang, R + 0.05)
            part(CUBE, M["Weidenrinde"], (px, py, z + 1.3), (0, dyaw, 0), (0.35, 0.22, 2.6), f"{label}_Tuer_Pfosten")
        tx, ty = at(face, R + 0.1)
        part(CUBE, M["Weidenrinde"], (tx, ty, z + 2.55), (0, dyaw, 0), (0.35, 2.0, 0.25), f"{label}_Tuer_Sturz")
        lx, ly = at(face + 0.42, R + 0.35)
        part(SPHERE, M["Pilzlicht"], (lx, ly, z + 2.3), (0, 0, 0), (0.4, 0.4, 0.5), f"{label}_Laterne")
        # Blumenbeete links und rechts der Tür, Topfpflanzen innen
        for side in (-1, 1):
            for q in range(3):
                fx, fy = at(face + side * (0.55 + q * 0.18), R + 0.7)
                blume(fx, fy, z, rnd.uniform(0.8, 1.1), f"{label}_Beet")
            px, py = at(face + side * 0.5, R - 0.6)
            part(CYL, M["Moosholz"], (px, py, z + 0.25), (0, 0, 0), (0.45, 0.45, 0.5), f"{label}_Topf", collide=False)
            blume(px, py, z + 0.5, 0.7, f"{label}_Topfblume")
        # Innen: Dielen, Decke, Möbel, Lampe
        part(CYL, M["Moosholz"], (x, y, z + 0.02), (0, rnd.uniform(0, 360), 0), ((R - 0.15) * 2, (R - 0.15) * 2, 0.04), f"{label}_Dielen")
        part(CYL, M["Moosholz"], (x, y, z + WH - 0.05), (0, 0, 0), (R * 2, R * 2, 0.1), f"{label}_Decke")
        part(CYL, M["Tuch"], (x, y, z + 0.06), (0, 0, 0), (3.2, 3.2, 0.02), f"{label}_Teppich", collide=False)
        back = face + math.pi
        tx, ty = at(back, 1.2)
        part(CYL, M["Moosholz"], (tx, ty, z + 0.85), (0, 0, 0), (1.5, 1.5, 0.08), f"{label}_Tisch")
        part(CYL, M["Weidenrinde"], (tx, ty, z + 0.42), (0, 0, 0), (0.25, 0.25, 0.84), f"{label}_Tischbein")
        ex, ey = at(back + 1.1, R - 1.3)
        part(CUBE, M["Moosholz"], (ex, ey, z + 0.25), (0, math.degrees(back + 1.1) + 90, 0), (2.1, 1.1, 0.5), f"{label}_Bett")
        part(CUBE, M["Tuch"], (ex, ey, z + 0.56), (0, math.degrees(back + 1.1) + 90, 0), (1.9, 0.95, 0.14), f"{label}_Decke_Bett")
        bx, by = at(back - 1.1, R - 1.0)
        prop("SM_Old_Wooden_Bench_udlufetqx_lod3", (bx, by, z), math.degrees(back - 1.1) + 90, 1.0, f"{label}_Bank")
        bx, by = at(face + 1.6, R - 0.9)
        prop("SM_Wooden_Barrel_uc2ichvqx_lod3", (bx, by, z), rnd.uniform(0, 360), 1.0, f"{label}_Fass")
        part(SPHERE, M["Pilzlicht"], (x, y, z + WH - 0.6), (0, 0, 0), (0.5, 0.5, 0.6), f"{label}_Lampe")
        if lamp:   # Stadthäuser: nur jedes zweite mit echtem Licht (Bildrate)
            light((x, y, z + WH - 0.9), (255, 205, 140), 2500.0, 700.0, f"{label}_Licht")
        top = z + WH
        if two:
            # Obergeschoss als Turm (von außen), unten ein breites Ringdach
            part(CONE, M["Weidenrinde"], (x, y, top + 0.75), (0, rnd.uniform(0, 360), 0), (R * 2 + 2.0, R * 2 + 2.0, 1.6), f"{label}_Ringdach")
            R2, H2 = 2.7, 3.0
            part(CYL, M["Moosholz"], (x, y, top + H2 / 2), (0, 0, 0), (R2 * 2, R2 * 2, H2), f"{label}_Turm")
            part(CYL, M["Weidenrinde"], (x, y, top + H2 - 0.1), (0, 0, 0), (R2 * 2 + 0.25, R2 * 2 + 0.25, 0.22), f"{label}_Turm_Band")
            for k in range(4):
                wa = face + math.pi / 4 + k * math.pi / 2
                wx, wy = at(wa, R2 + 0.04)
                part(CUBE, M["Pilzlicht"], (wx, wy, top + 1.6), (0, math.degrees(wa), 0), (0.08, 0.7, 0.9), f"{label}_Turmfenster")
                fx, fy = at(wa, R2 + 0.1)
                part(CUBE, M["Weidenrinde"], (fx, fy, top + 1.6), (0, math.degrees(wa), 0), (0.1, 0.9, 0.1), f"{label}_Turmfenster_Rahmen")
            top += H2
            R = R2
        # Schindeldach: steiler Kegel mit Überstand, kleiner Aufsatz und Spitze
        part(CONE, M["Weidenrinde"], (x, y, top + 1.9), (0, rnd.uniform(0, 360), 0), (R * 2 + 2.2, R * 2 + 2.2, 4.0), f"{label}_Dach")
        part(CYL, M["Moosholz"], (x, y, top + 3.8), (0, 0, 0), (0.9, 0.9, 0.6), f"{label}_Aufsatz")
        part(CONE, M["Weidenrinde"], (x, y, top + 4.6), (0, 0, 0), (1.5, 1.5, 1.2), f"{label}_Spitze")
        part(CYL, M["Weidenrinde"], (x, y, top + 5.5), (0, 0, 0), (0.1, 0.1, 1.0), f"{label}_Stab")

    def ringhouse(cx, cy, z, door_a, label, slot, lv):
        """Ringhaus um den Stamm (P2-39, Vorbild vorbild-wald-3.jpg): der Stamm ist die Innenwand, Außenwand bei 11 m,
        Türen bei door_a und gegenüber (dort kommen Treppe und Ranke an), offene Fenster mit Blumenkästen, Fachwerk,
        Kegeldach um den Stamm. Innen: Betten (Tag „Bett“), Tisch, Bänke, Regal, Teppich, Topfblumen, Lampe."""
        R, WH, N = 11.0, 4.0, 40
        seg = 2 * math.pi * R / N + 0.1
        doors = (door_a, door_a + math.pi)

        def at(ang, r):
            return cx + math.cos(ang) * r, cy + math.sin(ang) * r

        def wall(ang, z0, z1, tag):
            px, py = at(ang, R)
            part(CUBE, M["Moosholz"], (px, py, z + (z0 + z1) / 2), (0, math.degrees(ang), 0), (0.3, seg, z1 - z0), f"{label}_{tag}")

        for k in range(N):
            ang = k * 2 * math.pi / N
            yaw = math.degrees(ang)
            near_door = min(adiff(ang, d) for d in doors)
            if near_door < 0.16:
                wall(ang, 2.7, WH, f"Tuer{k}")
            elif k % 5 == 2 and near_door > 0.4:
                wall(ang, 0.0, 1.1, f"Wand{k}_Unten")
                wall(ang, 2.3, WH, f"Wand{k}_Oben")
                fx, fy = at(ang, R + 0.45)
                part(CUBE, M["Moosholz"], (fx, fy, z + 1.02), (0, yaw, 0), (0.6, seg, 0.12), f"{label}_Fenster{k}_Kasten")
                blume(fx, fy, z + 1.08, 0.55, f"{label}_Fenster{k}_Blumen")
            else:
                wall(ang, 0.0, WH, f"Wand{k}")
                if k % 5 == 4 and near_door > 0.3:
                    px, py = at(ang, R + 0.2)
                    vine_strand(px, py, z, z + WH + 0.6, ang, f"{label}_Ranke{k}")
            if k % 2 == 0:
                px, py = at(ang + math.pi / N, R + 0.15)
                part(CYL, M["Weidenrinde"], (px, py, z + WH / 2), (0, 0, 0), (0.3, 0.3, WH), f"{label}_Pfosten{k}")
            bx, by = at(ang, R + 0.18)
            part(CUBE, M["Weidenrinde"], (bx, by, z + WH - 0.15), (0, yaw, 0), (0.14, seg, 0.24), f"{label}_Band{k}")
        for d in doors:
            for side in (-1, 1):
                px, py = at(d + side * 0.17, R + 0.05)
                part(CUBE, M["Weidenrinde"], (px, py, z + 1.35), (0, math.degrees(d), 0), (0.4, 0.25, 2.7), f"{label}_Tuer_Pfosten")
                lx, ly = at(d + side * 0.3, R + 0.4)
                part(SPHERE, M["Pilzlicht"], (lx, ly, z + 2.4), (0, 0, 0), (0.35, 0.35, 0.45), f"{label}_Tuer_Laterne", collide=False)
                for q in range(2):
                    fx, fy = at(d + side * (0.4 + q * 0.12), R + 0.8)
                    blume(fx, fy, z, rnd.uniform(0.8, 1.1), f"{label}_Tuerbeet")
            tx, ty = at(d, R + 0.1)
            part(CUBE, M["Weidenrinde"], (tx, ty, z + 2.8), (0, math.degrees(d), 0), (0.4, 3.9, 0.3), f"{label}_Tuer_Sturz")
        # Decke und Kegeldach um den Stamm (Stamm geht hindurch), Moos und Blüten am Dachrand
        part(CYL, M["Moosholz"], (cx, cy, z + WH + 0.05), (0, 0, 0), (R * 2 + 0.4, R * 2 + 0.4, 0.12), f"{label}_Decke")
        part(CONE, M["Weidenrinde"], (cx, cy, z + WH + 1.7), (0, rnd.uniform(0, 360), 0), (R * 2 + 4.5, R * 2 + 4.5, 3.4), f"{label}_Dach")
        for k in range(14):
            a = rnd.uniform(0, 2 * math.pi)
            mx, my = at(a, R + 1.9)
            part(SPHERE, M["Laub"], (mx, my, z + WH + 0.3), (0, math.degrees(a), 0), (rnd.uniform(1.2, 2.2), 0.9, 0.5), f"{label}_Dachmoos", collide=False)
            if k % 2 == 0:
                blume(mx, my, z + WH + 0.45, 0.6, f"{label}_Dachblume")
        # Innen (Ring 5,5–11 m), Winkel relativ zur Tür
        def inner(da, r, h=0.0):
            return at(door_a + da, r) + (z + h,)
        for side in (-1, 1):
            bx, by, bz = inner(math.pi + side * 0.5, 9.3)
            byaw = math.degrees(door_a + math.pi + side * 0.5)
            bed = part(CUBE, M["Moosholz"], (bx, by, bz + 0.25), (0, byaw, 0), (1.1, 2.1, 0.5), f"{label}_Bett{side}", keep=True)
            bed.set_editor_property("tags", [unreal.Name("Bett")])
            part(CUBE, M["Tuch"], (bx, by, bz + 0.56), (0, byaw, 0), (0.95, 1.9, 0.14), f"{label}_Bettdecke{side}", collide=False)
            px, py, pz = inner(math.pi + side * 0.25, 10.4)
            part(CYL, M["Moosholz"], (px, py, pz + 0.25), (0, 0, 0), (0.45, 0.45, 0.5), f"{label}_Topf", collide=False)
            blume(px, py, pz + 0.5, 0.75, f"{label}_Topfblume")
            px, py, pz = inner(side * 0.4, 10.3)
            part(CYL, M["Moosholz"], (px, py, pz + 0.25), (0, 0, 0), (0.45, 0.45, 0.5), f"{label}_Topf", collide=False)
            blume(px, py, pz + 0.5, 0.75, f"{label}_Topfblume")
        tx, ty, tz = inner(math.pi / 2, 8.0)
        part(CYL, M["Moosholz"], (tx, ty, tz + 0.85), (0, 0, 0), (1.6, 1.6, 0.08), f"{label}_Tisch")
        part(CYL, M["Weidenrinde"], (tx, ty, tz + 0.42), (0, 0, 0), (0.25, 0.25, 0.84), f"{label}_Tischbein")
        blume(tx, ty, tz + 0.9, 0.5, f"{label}_Tischstrauss")
        for side in (-1, 1):
            bx, by, bz = inner(math.pi / 2 + side * 0.16, 8.0)
            prop("SM_Old_Wooden_Bench_udlufetqx_lod3", (bx, by, bz), math.degrees(door_a + math.pi / 2), 0.9, f"{label}_Bank")
        sx, sy, sz = inner(math.pi / 2 + 0.75, 10.5)
        part(CUBE, M["Weidenrinde"], (sx, sy, sz + 1.0), (0, math.degrees(door_a + math.pi / 2 + 0.75), 0), (0.4, 1.8, 2.0), f"{label}_Regal")
        for q in range(3):
            jx, jy, jz = inner(math.pi / 2 + 0.75 + (q - 1) * 0.05, 10.2)
            part(CYL, M["Bluete"] if q % 2 else M["Pilzlicht"], (jx, jy, jz + 2.15), (0, 0, 0), (0.18, 0.18, 0.25), f"{label}_Krug{q}", collide=False)
        rx, ry, rz = inner(-math.pi / 2, 8.0)
        part(CYL, M["Tuch"], (rx, ry, rz + 0.04), (0, 0, 0), (3.6, 3.6, 0.02), f"{label}_Teppich", collide=False)
        sx, sy, sz = inner(-math.pi / 2 - 0.3, 8.2)
        spot(sx, sy, sz, slot)
        lx, ly, lz = inner(math.pi / 2, 8.0, WH - 0.6)
        part(SPHERE, M["Pilzlicht"], (lx, ly, lz), (0, 0, 0), (0.5, 0.5, 0.6), f"{label}_Lampe", collide=False)
        light((lx, ly, lz - 0.3), (255, 205, 140), 2500.0, 900.0, f"{label}_Licht")

    stats = {"stufen": 0, "haeuser": 0, "ranken": 0}

    # Kleine Baumhäuser zwischen den Kronenbäumen (Thomas 01.12.: „Baumhäuser auch in der Mitte, alle miteinander verbunden“)
    SMALL_R, SMALL_PLAT, SMALL_H = 96.0, 7.5, 12.0
    small = []
    for i in range(7):
        a = math.radians(90 + (i + 0.5) * 360 / 7)
        small.append((math.cos(a) * SMALL_R, math.sin(a) * SMALL_R, a))
    links = []   # (Kronenbaum, kleines Baumhaus, Richtung vom Kronenbaum)
    for i in range(7):
        ang = math.radians(90 + i * 360 / 7)
        cx, cy = math.cos(ang) * RING, math.sin(ang) * RING
        centers.append((cx, cy, ang))
        zb = H(cx, cy) - 0.5
        # Stamm: drei sich verjüngende Abschnitte, Wurzeln am Fuß
        for k, (h0, h1, d) in enumerate(((0, 32, 11.0), (32, 58, 9.2), (58, 82, 7.0))):
            part(CYL, M["Weidenrinde"], (cx, cy, zb + (h0 + h1) / 2), (0, rnd.uniform(0, 360), 0), (d, d, h1 - h0 + 0.5), f"Kronenbaum{i}_Stamm{k}")
        for r in range(7):
            ra = rnd.uniform(0, 2 * math.pi)
            beam((cx + math.cos(ra) * 4.5, cy + math.sin(ra) * 4.5, zb + 5.5), (cx + math.cos(ra) * 11.5, cy + math.sin(ra) * 11.5, zb - 0.6),
                 2.4, 2.0, M["Weidenrinde"], f"Kronenbaum{i}_Wurzelbogen{r}")
        # Krone: große Laubkugeln ab 62 m
        for k in range(24):
            a = rnd.uniform(0, 2 * math.pi)
            d = rnd.uniform(3, 24)
            r = rnd.uniform(7, 13)
            part(SPHERE, M["Laub"], (cx + math.cos(a) * d, cy + math.sin(a) * d, zb + rnd.uniform(64, 90) - d * 0.35), (rnd.uniform(-20, 20), rnd.uniform(0, 360), rnd.uniform(-20, 20)),
                 (r * 2, r * rnd.uniform(1.5, 2.1), r * rnd.uniform(1.0, 1.5)), f"Kronenbaum{i}_Krone{k}")
        for k in range(5):
            a = rnd.uniform(0, 2 * math.pi)
            beam((cx, cy, zb + rnd.uniform(52, 64)), (cx + math.cos(a) * 18, cy + math.sin(a) * 18, zb + rnd.uniform(66, 74)),
                 1.6, 1.6, M["Weidenrinde"], f"Kronenbaum{i}_Ast{k}")

        # Winkel: Treppe erreicht Ebene h bei a_stair(h); 25 m liegt nach außen (weg von den Brücken zu den Nachbarn)
        def a_stair(h):
            return ang + (h - LEVELS[1]) / KK
        bridge_dirs = []
        for j in ((i + 1) % 7, (i + 6) % 7):
            nx, ny = math.cos(math.radians(90 + j * 360 / 7)) * RING, math.sin(math.radians(90 + j * 360 / 7)) * RING
            bridge_dirs.append(math.atan2(ny - cy, nx - cx))

        # Brücken auf 12 m zu den beiden kleinen Baumhäusern daneben – nur wo die Wendeltreppe mindestens 3 m Abstand hat
        def stair_gap(phi, hz):
            d = (phi - ang + math.pi) % (2 * math.pi) - math.pi
            h0 = LEVELS[1] + KK * d
            return abs(((h0 - hz + TURN / 2) % TURN) - TURN / 2)
        small_dirs = []
        for j in (i, (i + 6) % 7):
            sx, sy, _ = small[j]
            phi = math.atan2(sy - cy, sx - cx)
            land0 = a_stair(LEVELS[0])
            if stair_gap(phi, LEVELS[0]) > 3.0 and min(adiff(phi, land0), adiff(phi, land0 + math.pi)) > math.radians(25):
                small_dirs.append(phi)
                links.append((i, j, phi))

        # --- Plattformen wie Baumschwämme, Geländer mit Öffnungen, Häuser
        for lv, hz in enumerate(LEVELS):
            pz = zb + hz
            land = a_stair(hz)
            vine = land + math.pi
            gaps = [land, vine] + (bridge_dirs if lv == 1 else []) + (small_dirs if lv == 0 else [])
            part(CYL, M["Moosholz"], (cx, cy, pz - 0.35), (0, 0, 0), (PLAT_R * 2, PLAT_R * 2, 0.7), f"Kronenbaum{i}_Plattform{lv}")
            part(CYL, M["Weidenrinde"], (cx, cy, pz - 1.0), (0, rnd.uniform(0, 360), 0), (PLAT_R * 1.8, PLAT_R * 1.8, 0.7), f"Kronenbaum{i}_Schwamm{lv}a")
            part(CYL, M["Weidenrinde"], (cx, cy, pz - 1.6), (0, rnd.uniform(0, 360), 0), (PLAT_R * 1.4, PLAT_R * 1.4, 0.7), f"Kronenbaum{i}_Schwamm{lv}b")
            for k in range(5):   # unregelmäßiger Rand: flache Wülste unter der Kante
                la = rnd.uniform(0, 2 * math.pi)
                part(SPHERE, M["Weidenrinde"], (cx + math.cos(la) * 13.5, cy + math.sin(la) * 13.5, pz - 0.9), (0, math.degrees(la), 0),
                     (rnd.uniform(5, 7), rnd.uniform(4, 5.5), 1.4), f"Kronenbaum{i}_Wulst{lv}_{k}")
            for k in range(6):   # Streben vom Stamm unter die Kante
                sa = ang + k * math.pi / 3 + 0.3
                beam((cx + math.cos(sa) * 5.4, cy + math.sin(sa) * 5.4, pz - 6.5), (cx + math.cos(sa) * 14.0, cy + math.sin(sa) * 14.0, pz - 0.9),
                     0.45, 0.45, M["Weidenrinde"], f"Kronenbaum{i}_Strebe{lv}_{k}")
            # Geländer: Pfosten und zwei Handläufe, offen an Treppe, Ranken-Steg und Brücken
            posts = 28
            for k in range(posts):
                a0 = 2 * math.pi * k / posts
                a1 = 2 * math.pi * (k + 1) / posts
                mid = (a0 + a1) / 2
                if min(adiff(mid, g) for g in gaps) < math.radians(9):
                    continue
                p0 = (cx + math.cos(a0) * RAIL_R, cy + math.sin(a0) * RAIL_R)
                p1 = (cx + math.cos(a1) * RAIL_R, cy + math.sin(a1) * RAIL_R)
                part(CYL, M["Weidenrinde"], (p0[0], p0[1], pz + 0.5), (0, 0, 0), (0.16, 0.16, 1.0), f"Kronenbaum{i}_Gelaender{lv}_{k}")
                part(CYL, M["Weidenrinde"], (p1[0], p1[1], pz + 0.5), (0, 0, 0), (0.16, 0.16, 1.0), f"Kronenbaum{i}_Gelaender{lv}_{k}b")
                for hh in (0.5, 1.0):
                    beam((p0[0], p0[1], pz + hh), (p1[0], p1[1], pz + hh), 0.1, 0.1, M["Weidenrinde"], f"Kronenbaum{i}_Handlauf{lv}_{k}")
            # Moos an der Kante und hängende Ranken (innerhalb der Treppe, kürzer als bis zur Ebene darunter)
            for k in range(10):
                ma = rnd.uniform(0, 2 * math.pi)
                part(SPHERE, M["Laub"], (cx + math.cos(ma) * 16.0, cy + math.sin(ma) * 16.0, pz - 0.3), (0, math.degrees(ma), 0),
                     (rnd.uniform(1.4, 2.6), rnd.uniform(1.0, 1.6), 0.6), f"Kronenbaum{i}_Moos{lv}_{k}")
                ln = rnd.uniform(2.0, 5.0)
                part(CYL, M["Laub"], (cx + math.cos(ma) * 15.9, cy + math.sin(ma) * 15.9, pz - 0.6 - ln / 2), (rnd.uniform(-4, 4), 0, rnd.uniform(-4, 4)),
                     (0.12, 0.12, ln), f"Kronenbaum{i}_Haengeranke{lv}_{k}", collide=False)
                blume(cx + math.cos(ma) * 15.9, cy + math.sin(ma) * 15.9, pz - 0.6 - ln, 0.6, f"Kronenbaum{i}_Rankenbluete{lv}_{k}")
            # Ringhaus um den Stamm (P2-39): Türen genau dort, wo Treppen- und Rankensteg ankommen
            ringhouse(cx, cy, pz, land, f"Kronenbaum{i}_Ringhaus{lv}", f"Ringhaus_{i}_{lv}", lv)
            stats["haeuser"] += 1
            # Blüten auf dem Geländer
            for k in range(0, 28, 3):
                fa = 2 * math.pi * k / 28
                if min(adiff(fa, g) for g in gaps) > math.radians(9):
                    blume(cx + math.cos(fa) * RAIL_R, cy + math.sin(fa) * RAIL_R, pz + 1.05, 0.55, f"Kronenbaum{i}_Gelaenderblume{lv}_{k}")
            # Steg von der Treppe auf die Plattform
            beam((cx + math.cos(land) * (PLAT_R - 0.6), cy + math.sin(land) * (PLAT_R - 0.6), pz - 0.15), (cx + math.cos(land) * (STAIR_R - 0.8), cy + math.sin(land) * (STAIR_R - 0.8), pz - 0.15),
                 2.4, 0.3, M["Moosholz"], f"Kronenbaum{i}_Treppensteg{lv}")
            # Kletterranke vom Boden bis zu dieser Ebene, oben ein Steg über die Treppenbahn zur Plattform
            vx, vy = cx + math.cos(vine) * VINE_R, cy + math.sin(vine) * VINE_R
            vz = H(vx, vy) - 0.3
            ln = pz - vz
            rk = part(CYL, M["Laub"], (vx, vy, vz + ln / 2), (0, math.degrees(vine) + 180.0, 0), (0.4, 0.4, ln), f"Kronenbaum{i}_Kletterranke{lv}", keep=True)
            rk.set_editor_property("tags", [unreal.Name("Kletterranke")])
            for k in range(2):
                part(CYL, M["Weidenrinde"], (vx + (0.2 if k else -0.2) * math.sin(vine), vy - (0.2 if k else -0.2) * math.cos(vine), vz + ln / 2),
                     (6 if k else -6, math.degrees(vine), 0), (0.14, 0.14, ln), f"Kronenbaum{i}_Kletterranke{lv}_Strang{k}")
            for k in range(int(ln / 1.2)):
                side = 1 if k % 2 else -1
                part(SPHERE, M["Laub"], (vx + side * 0.35 * math.sin(vine), vy - side * 0.35 * math.cos(vine), vz + 0.8 + k * 1.2),
                     (0, math.degrees(vine) + side * 40, 0), (0.7, 0.45, 0.25), f"Kronenbaum{i}_Kletterranke{lv}_Blatt{k}")
            part(SPHERE, M["Weidenrinde"], (vx, vy, pz - 0.1), (0, 0, 0), (0.8, 0.8, 0.6), f"Kronenbaum{i}_Kletterranke{lv}_Knoten")
            beam((cx + math.cos(vine) * (PLAT_R - 0.6), cy + math.sin(vine) * (PLAT_R - 0.6), pz - 0.15), (cx + math.cos(vine) * (VINE_R + 0.4), cy + math.sin(vine) * (VINE_R + 0.4), pz - 0.15),
                 1.8, 0.3, M["Moosholz"], f"Kronenbaum{i}_Rankensteg{lv}")
            stats["ranken"] += 1

        # --- Wendeltreppe: flache, überlappende Stufen vom Boden bis 40 m
        steps = int(round(LEVELS[-1] / RISE))
        land_steps = [int(round(h / RISE)) - 1 for h in LEVELS]
        dth = RISE / KK
        for k in range(steps):
            h = RISE * (k + 1)
            a = a_stair(h)
            sx, sy = cx + math.cos(a) * STAIR_R, cy + math.sin(a) * STAIR_R
            part(CUBE, M["Moosholz"], (sx, sy, zb + h - 0.125), (0, math.degrees(a), 0), (STAIR_W, STAIR_R * dth + 0.35, 0.25), f"Kronenbaum{i}_Stufe{k}")
            stats["stufen"] += 1
            if k % 4 == 0:
                near_landing = min(abs(k - ls) for ls in land_steps) <= 6
                a2 = a_stair(h + 4 * RISE)
                for rr, inner in ((STAIR_R + STAIR_W / 2 - 0.1, False), (STAIR_R - STAIR_W / 2 + 0.1, True)):
                    if inner and near_landing:
                        continue
                    p0 = (cx + math.cos(a) * rr, cy + math.sin(a) * rr, zb + h)
                    p1 = (cx + math.cos(a2) * rr, cy + math.sin(a2) * rr, zb + h + 4 * RISE)
                    part(CYL, M["Weidenrinde"], (p0[0], p0[1], p0[2] + 0.5), (0, 0, 0), (0.14, 0.14, 1.0), f"Kronenbaum{i}_Treppenpfosten{k}_{int(inner)}")
                    beam((p0[0], p0[1], p0[2] + 1.0), (p1[0], p1[1], p1[2] + 1.0), 0.1, 0.1, M["Weidenrinde"], f"Kronenbaum{i}_Treppenlauf{k}_{int(inner)}")
            if k % 10 == 5 and not any(h - 9.0 < L < h + 0.6 for L in LEVELS):
                beam((cx + math.cos(a) * 5.6, cy + math.sin(a) * 5.6, zb + h - 3.5), (cx + math.cos(a) * (STAIR_R - 1.1), cy + math.sin(a) * (STAIR_R - 1.1), zb + h - 0.3),
                     0.35, 0.35, M["Weidenrinde"], f"Kronenbaum{i}_Treppenstrebe{k}")
        light((cx, cy, zb + 26), (255, 210, 130), 6000.0, 2600.0, f"Kronenbaum{i}_Licht")
    log(f"Lethwyn: 7 Kronenbäume mit je 3 Plattformen, {stats['haeuser']} Baumhäuser, {stats['stufen']} Stufen (20 cm), {stats['ranken']} Kletterranken")

    # Hängebrücken auf 25 m zwischen benachbarten Kronenbäumen: Bretter, Handläufe und Netz-Seiten (Vorbild 1)
    def rope_bridge(p0, p1, label, sag_m=2.5):
        """Hängebrücke mit Brettern, Handläufen, Netz-Seiten, Blumengirlanden und Laternen."""
        dx, dy = p1[0] - p0[0], p1[1] - p0[1]
        L = math.hypot(dx, dy)
        ux, uy = dx / L, dy / L
        segs = max(6, int(L / 3.2))
        pts = []
        for k in range(segs + 1):
            t = k / segs
            pts.append((p0[0] + dx * t, p0[1] + dy * t, p0[2] + (p1[2] - p0[2]) * t - sag_m * 4 * t * (1 - t)))
        for k in range(segs):
            beam(pts[k], pts[k + 1], 2.4, 0.25, M["Moosholz"], f"{label}_Brett{k}")
            for side in (-1, 1):
                ox, oy = -uy * side * 1.25, ux * side * 1.25
                q0 = (pts[k][0] + ox, pts[k][1] + oy, pts[k][2])
                q1 = (pts[k + 1][0] + ox, pts[k + 1][1] + oy, pts[k + 1][2])
                beam((q0[0], q0[1], q0[2] + 1.15), (q1[0], q1[1], q1[2] + 1.15), 0.12, 0.12, M["Weidenrinde"], f"{label}_Seil{k}_{side}")
                part(CYL, M["Weidenrinde"], (q0[0], q0[1], q0[2] + 0.6), (0, 0, 0), (0.16, 0.16, 1.2), f"{label}_Pfosten{k}_{side}")
                beam((q0[0], q0[1], q0[2] + 0.15), (q1[0], q1[1], q1[2] + 1.1), 0.04, 0.04, M["Weidenrinde"], f"{label}_Netz{k}_{side}a")
                beam((q0[0], q0[1], q0[2] + 1.1), (q1[0], q1[1], q1[2] + 0.15), 0.04, 0.04, M["Weidenrinde"], f"{label}_Netz{k}_{side}b")
                if k % 2 == 0:
                    blume(q0[0], q0[1], q0[2] + 1.2, 0.5, f"{label}_Girlande{k}_{side}")
                # Girlande: Blätter am Seil
                mx, my, mz = (q0[0] + q1[0]) / 2, (q0[1] + q1[1]) / 2, (q0[2] + q1[2]) / 2 + 0.95
                part(SPHERE, M["Laub"], (mx, my, mz), (0, math.degrees(math.atan2(uy, ux)), 0), (1.2, 0.3, 0.3), f"{label}_Laubgirlande{k}_{side}", collide=False)
            if k % 4 == 2:
                part(SPHERE, M["Pilzlicht"], (pts[k][0] - uy * 1.3, pts[k][1] + ux * 1.3, pts[k][2] + 1.5), (0, 0, 0), (0.3, 0.3, 0.4), f"{label}_Laterne{k}", collide=False)

    bridges = 0
    for i in range(7):
        (ax, ay, _), (bx, by, _) = centers[i], centers[(i + 1) % 7]
        za, zb2 = H(ax, ay) - 0.5 + LEVELS[1], H(bx, by) - 0.5 + LEVELS[1]
        dx, dy = bx - ax, by - ay
        L = math.hypot(dx, dy)
        ux, uy = dx / L, dy / L
        p0 = (ax + ux * (PLAT_R - 0.5), ay + uy * (PLAT_R - 0.5), za)
        p1 = (bx - ux * (PLAT_R - 0.5), by - uy * (PLAT_R - 0.5), zb2)
        rope_bridge(p0, p1, f"Bruecke{i}")
        bridges += 1
    log(f"{bridges} Hängebrücken auf 25 m mit Netz-Seiten")

    # ---------------------------------------------------------------------------------
    # Kleine Baumhäuser (Blütenbäume) zwischen den Kronenbäumen, über Brücken auf 12 m verbunden
    # ---------------------------------------------------------------------------------
    for j, (sx, sy, sa) in enumerate(small):
        zg = H(sx, sy)
        pz = zg + SMALL_H
        face = math.atan2(-sy, -sx)                     # Tür und Ranke zur Stadtmitte
        to_crown = [math.atan2(centers[i][1] - sy, centers[i][0] - sx) for (i, jj, _) in links if jj == j]
        lb = f"Baumhaus{j}"
        part(CYL, M["Weidenrinde"], (sx, sy, (zg - 0.5 + pz) / 2), (0, rnd.uniform(0, 360), 0), (3.4, 3.4, pz - zg + 0.5), f"{lb}_Stamm")
        for r in range(5):
            ra = rnd.uniform(0, 2 * math.pi)
            beam((sx + math.cos(ra) * 1.4, sy + math.sin(ra) * 1.4, zg + 2.2), (sx + math.cos(ra) * 4.2, sy + math.sin(ra) * 4.2, zg - 0.4),
                 1.0, 0.9, M["Weidenrinde"], f"{lb}_Wurzel{r}")
        part(CYL, M["Moosholz"], (sx, sy, pz - 0.35), (0, 0, 0), (SMALL_PLAT * 2, SMALL_PLAT * 2, 0.7), f"{lb}_Plattform")
        part(CYL, M["Weidenrinde"], (sx, sy, pz - 1.0), (0, 0, 0), (SMALL_PLAT * 1.7, SMALL_PLAT * 1.7, 0.7), f"{lb}_Schwamm")
        for k in range(4):
            sa2 = face + k * math.pi / 2 + 0.4
            beam((sx + math.cos(sa2) * 1.6, sy + math.sin(sa2) * 1.6, pz - 4.5), (sx + math.cos(sa2) * 6.5, sy + math.sin(sa2) * 6.5, pz - 0.8),
                 0.35, 0.35, M["Weidenrinde"], f"{lb}_Strebe{k}")
        gaps = [face] + to_crown
        posts = 20
        for k in range(posts):
            a0, a1 = 2 * math.pi * k / posts, 2 * math.pi * (k + 1) / posts
            if min(adiff((a0 + a1) / 2, g) for g in gaps) < math.radians(14):
                continue
            p0 = (sx + math.cos(a0) * (SMALL_PLAT - 0.25), sy + math.sin(a0) * (SMALL_PLAT - 0.25))
            p1 = (sx + math.cos(a1) * (SMALL_PLAT - 0.25), sy + math.sin(a1) * (SMALL_PLAT - 0.25))
            part(CYL, M["Weidenrinde"], (p0[0], p0[1], pz + 0.5), (0, 0, 0), (0.16, 0.16, 1.0), f"{lb}_Gelaender{k}")
            beam((p0[0], p0[1], pz + 1.0), (p1[0], p1[1], pz + 1.0), 0.1, 0.1, M["Weidenrinde"], f"{lb}_Handlauf{k}")
            if k % 2 == 0:
                blume(p0[0], p0[1], pz + 1.05, 0.5, f"{lb}_Gelaenderblume{k}")
        house(sx, sy, pz, face, j % 2 == 0, lb + "_Haus")
        spot(sx + math.cos(face + math.pi / 2) * 2.2, sy + math.sin(face + math.pi / 2) * 2.2, pz, f"Baumhaus_{j}")
        stats["haeuser"] += 1
        # Blütenkrone: Äste über das Dach, rosa und weiße Blütenballen mit Laub
        for k in range(5):
            ca = face + math.pi + (k - 2) * 0.75
            tip = (sx + math.cos(ca) * 6.5, sy + math.sin(ca) * 6.5, pz + rnd.uniform(10, 13))
            beam((sx + math.cos(ca) * 3.5, sy + math.sin(ca) * 3.5, pz), tip, 0.5, 0.5, M["Weidenrinde"], f"{lb}_Ast{k}")
            for q in range(3):
                part(SPHERE, M["Bluete"] if q != 1 else M["Laub"], (tip[0] + rnd.uniform(-2, 2), tip[1] + rnd.uniform(-2, 2), tip[2] + rnd.uniform(-0.5, 1.5)),
                     (0, rnd.uniform(0, 360), 0), (rnd.uniform(3.5, 5.5), rnd.uniform(3.5, 5.0), rnd.uniform(2.2, 3.2)), f"{lb}_Krone{k}_{q}", collide=False)
        # Kletterranke von unten an die Plattformkante (Tag „Kletterranke“)
        vx, vy = sx + math.cos(face) * (SMALL_PLAT + 0.7), sy + math.sin(face) * (SMALL_PLAT + 0.7)
        vz = H(vx, vy) - 0.3
        rk = part(CYL, M["Laub"], (vx, vy, (vz + pz) / 2), (0, math.degrees(face) + 180.0, 0), (0.4, 0.4, pz - vz), f"{lb}_Kletterranke", keep=True)
        rk.set_editor_property("tags", [unreal.Name("Kletterranke")])
        vine_strand(vx, vy, vz, pz, face, f"{lb}_Rankenblatt")
        beam((sx + math.cos(face) * (SMALL_PLAT - 0.6), sy + math.sin(face) * (SMALL_PLAT - 0.6), pz - 0.15),
             (vx + math.cos(face) * 0.3, vy + math.sin(face) * 0.3, pz - 0.15), 1.8, 0.3, M["Moosholz"], f"{lb}_Rankensteg")
        # Blumenteppich unter dem Baum
        for k in range(16):
            fa, fd = rnd.uniform(0, 2 * math.pi), rnd.uniform(3, 9)
            fx, fy = sx + math.cos(fa) * fd, sy + math.sin(fa) * fd
            blume(fx, fy, H(fx, fy), rnd.uniform(0.9, 1.4), f"{lb}_Beet{k}")
    nl = 0
    for (i, j, phi) in links:
        cx, cy, _ = centers[i]
        sx, sy, _ = small[j]
        back = math.atan2(cy - sy, cx - sx)
        p0 = (cx + math.cos(phi) * (PLAT_R - 0.5), cy + math.sin(phi) * (PLAT_R - 0.5), H(cx, cy) - 0.5 + LEVELS[0])
        p1 = (sx + math.cos(back) * (SMALL_PLAT - 0.5), sy + math.sin(back) * (SMALL_PLAT - 0.5), H(sx, sy) + SMALL_H)
        rope_bridge(p0, p1, f"Baumbruecke{i}_{j}", 1.5)
        nl += 1
    log(f"{len(small)} kleine Blüten-Baumhäuser auf 12 m, {nl} Brücken zu den Kronenbäumen")

    # ---------------------------------------------------------------------------------
    # Gasthaus „Zur Goldenen Blüte“ in der Stadtmitte (Thomas 01.12.: „großes Haus als Gasthaus mit Eingang und allem
    # drum und dran, ganz viele Ranken um das Haus“) bei (0, 62) m, Eingang zur Quelle
    # ---------------------------------------------------------------------------------
    def tavern(x, y):
        z = H(x, y) - 0.1
        face = math.atan2(-y, -x)            # zur Quelle
        R, WH, N = 13.0, 5.5, 48
        seg = 2 * math.pi * R / N + 0.1
        lb = "Gasthaus"

        def at(ang, r):
            return x + math.cos(ang) * r, y + math.sin(ang) * r

        part(CYL, M["Moosholz"], (x, y, z + 0.1), (0, 0, 0), (R * 2 + 1.0, R * 2 + 1.0, 0.4), f"{lb}_Sockel")
        windows = set()
        for k in range(N):
            ang = face + k * 2 * math.pi / N
            yaw = math.degrees(ang)
            px, py = at(ang, R)
            dd = adiff(ang, face)
            if dd < 0.13:
                part(CUBE, M["Moosholz"], (px, py, z + 0.3 + (3.4 + WH) / 2), (0, yaw, 0), (0.35, seg, WH - 3.4), f"{lb}_Tuer{k}")
            elif k % 4 == 2 and dd > 0.3:
                windows.add(k)
                for (z0, z1, tag) in ((0.0, 1.2, "Unten"), (2.8, WH, "Oben")):
                    part(CUBE, M["Moosholz"], (px, py, z + 0.3 + (z0 + z1) / 2), (0, yaw, 0), (0.35, seg, z1 - z0), f"{lb}_Wand{k}_{tag}")
                fx, fy = at(ang, R + 0.5)
                part(CUBE, M["Moosholz"], (fx, fy, z + 1.45), (0, yaw, 0), (0.7, seg, 0.15), f"{lb}_Blumenkasten{k}")
                blume(fx, fy, z + 1.5, 0.6, f"{lb}_Kastenblume{k}a")
                part(CUBE, M["Pilzlicht"], at(ang, R - 0.3) + (z + 2.0,), (0, yaw, 0), (0.05, seg * 0.8, 1.5), f"{lb}_Fensterlicht{k}", collide=False)
            else:
                part(CUBE, M["Moosholz"], (px, py, z + 0.3 + WH / 2), (0, yaw, 0), (0.35, seg, WH), f"{lb}_Wand{k}")
            if k % 2 == 0:
                qx, qy = at(ang + math.pi / N, R + 0.2)
                part(CYL, M["Weidenrinde"], (qx, qy, z + 0.3 + WH / 2), (0, 0, 0), (0.35, 0.35, WH), f"{lb}_Pfosten{k}")
            # sehr viele Ranken (nicht vor Tür und Fenstern)
            if dd > 0.25 and k not in windows and k % 2 == 1:
                vx, vy = at(ang, R + 0.3)
                vine_strand(vx, vy, z + 0.3, z + WH + 3.8, ang, f"{lb}_Ranke{k}")
        # Türrahmen, Vordach, Schild, Laternen, Stufe
        dyaw = math.degrees(face)
        for side in (-1, 1):
            px, py = at(face + side * 0.14, R + 0.1)
            part(CUBE, M["Weidenrinde"], (px, py, z + 2.0), (0, dyaw, 0), (0.45, 0.35, 3.6), f"{lb}_Tuerpfosten")
            ox, oy = at(face + side * 0.2, R + 4.0)
            part(CYL, M["Weidenrinde"], (ox, oy, z + 1.9), (0, 0, 0), (0.35, 0.35, 3.8), f"{lb}_Vordachpfosten")
            vine_strand(ox, oy, z, z + 3.8, face, f"{lb}_Pfostenranke{side}")
            part(SPHERE, M["Pilzlicht"], (ox, oy, z + 4.0), (0, 0, 0), (0.55, 0.55, 0.7), f"{lb}_Laterne", collide=False)
            for q in range(5):
                bx, by = at(face + side * (0.25 + q * 0.09), R + 1.2)
                blume(bx, by, z + 0.3, rnd.uniform(1.0, 1.5), f"{lb}_Eingangsbeet")
        tx, ty = at(face, R + 0.15)
        part(CUBE, M["Weidenrinde"], (tx, ty, z + 3.75), (0, dyaw, 0), (0.45, 3.6, 0.35), f"{lb}_Tuersturz")
        vx, vy = at(face, R + 2.1)
        part(CUBE, M["Weidenrinde"], (vx, vy, z + 4.1), (14, dyaw, 0), (4.4, 6.0, 0.25), f"{lb}_Vordach")
        for q in range(8):
            blume(vx + rnd.uniform(-1.5, 1.5) * math.sin(face), vy - rnd.uniform(-2.5, 2.5) * math.cos(face), z + 4.3, 0.6, f"{lb}_Vordachblume")
        sx, sy = at(face, R + 4.3)
        part(CUBE, M["Moosholz"], (sx, sy, z + 4.6), (0, dyaw, 0), (0.15, 4.2, 0.9), f"{lb}_Schild")
        sign = spawn(unreal.TextRenderActor, (at(face, R + 4.4)[0] * 100, at(face, R + 4.4)[1] * 100, (z + 4.42) * 100), yaw=dyaw, label=f"{lb}_Schrift")
        tc = sign.text_render
        tc.set_text("Zur Goldenen Blüte")
        tc.set_editor_property("world_size", 42.0)
        tc.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)
        tc.set_editor_property("text_render_color", unreal.Color(r=255, g=215, b=90, a=255))
        # Innen: Feuerstelle, Theke, Fässer, Tische, Bänke, Lampen
        part(CYL, unreal.load_asset(MAT + "M_Portalis_Basalt") or M["Weidenrinde"], (x, y, z + 0.5), (0, 0, 0), (3.2, 3.2, 0.4), f"{lb}_Feuerring")
        prop("SM_Campfire_uenpfeifa_lod3_Var1", (x, y, z + 0.7), 0.0, 1.0, f"{lb}_Feuer")
        light((x, y, z + 1.6), (255, 160, 80), 6000.0, 1400.0, f"{lb}_Feuerlicht")
        back = face + math.pi
        for k in range(7):
            ca = back + (k - 3) * 0.13
            px, py = at(ca, 8.5)
            part(CUBE, M["Moosholz"], (px, py, z + 0.85), (0, math.degrees(ca), 0), (0.8, 1.25, 1.1), f"{lb}_Theke{k}")
            if k % 2 == 0:
                fx, fy = at(ca, 11.6)
                prop("SM_Wooden_Barrel_uc2ichvqx_lod3", (fx, fy, z + 0.3), rnd.uniform(0, 360), 1.2, f"{lb}_Fass{k}")
        part(CUBE, M["Bluete"], at(back, 8.5) + (z + 1.5,), (0, math.degrees(back), 0), (0.25, 0.25, 0.2), f"{lb}_Krug", collide=False)
        for k, da in enumerate((-1.75, -1.0, 1.0, 1.75, 2.45, -2.45)):
            px, py = at(face + da, 7.2)
            part(CYL, M["Moosholz"], (px, py, z + 1.15), (0, 0, 0), (1.7, 1.7, 0.08), f"{lb}_Tisch{k}")
            part(CYL, M["Weidenrinde"], (px, py, z + 0.72), (0, 0, 0), (0.28, 0.28, 0.84), f"{lb}_Tischbein{k}")
            blume(px, py, z + 1.2, 0.5, f"{lb}_Tischstrauss{k}")
            for side in (-1, 1):
                bx, by = at(face + da + side * 0.2, 7.2)
                prop("SM_Old_Wooden_Bench_udlufetqx_lod3", (bx, by, z + 0.3), math.degrees(face + da), 0.95, f"{lb}_Bank{k}")
        for k in range(4):
            la = face + math.pi / 4 + k * math.pi / 2
            lx, ly = at(la, 6.5)
            part(SPHERE, M["Pilzlicht"], (lx, ly, z + WH - 0.4), (0, 0, 0), (0.6, 0.6, 0.7), f"{lb}_Lampe{k}", collide=False)
        light(at(face + math.pi / 2, 6.0) + (z + 4.0,), (255, 210, 150), 2500.0, 1300.0, f"{lb}_Licht1")
        light(at(face - math.pi / 2, 6.0) + (z + 4.0,), (255, 210, 150), 2500.0, 1300.0, f"{lb}_Licht2")
        # Bewohnerplätze
        spot(*at(back, 9.8), z + 0.3, "Gasthaus_Wirtin")
        spot(*at(face + 0.6, 3.5), z + 0.3, "Gasthaus_Bardin")
        spot(*at(face - 1.4, 6.0), z + 0.3, "Gasthaus_Gast")
        # Decke, Obergeschoss, Dächer
        top = z + 0.3 + WH
        part(CYL, M["Moosholz"], (x, y, top), (0, 0, 0), (R * 2 + 0.6, R * 2 + 0.6, 0.25), f"{lb}_Decke")
        part(CONE, M["Weidenrinde"], (x, y, top + 0.9), (0, 0, 0), (R * 2 + 3.0, R * 2 + 3.0, 2.0), f"{lb}_Ringdach")
        R2, H2 = 9.5, 4.5
        part(CYL, M["Moosholz"], (x, y, top + H2 / 2 + 0.3), (0, 0, 0), (R2 * 2, R2 * 2, H2), f"{lb}_Obergeschoss")
        for k in range(10):
            wa = face + k * 2 * math.pi / 10 + 0.31
            wx, wy = at(wa, R2 + 0.05)
            part(CUBE, M["Pilzlicht"], (wx, wy, top + 2.6), (0, math.degrees(wa), 0), (0.1, 1.2, 1.3), f"{lb}_Oberfenster{k}", collide=False)
            fx, fy = at(wa, R2 + 0.45)
            part(CUBE, M["Moosholz"], (fx, fy, top + 1.85), (0, math.degrees(wa), 0), (0.6, 1.6, 0.15), f"{lb}_Oberkasten{k}")
            blume(fx, fy, top + 1.9, 0.55, f"{lb}_Oberblume{k}")
        part(CONE, M["Weidenrinde"], (x, y, top + H2 + 3.3), (0, 0, 0), (R2 * 2 + 3.5, R2 * 2 + 3.5, 6.5), f"{lb}_Dach")
        part(CYL, M["Moosholz"], (x, y, top + H2 + 6.8), (0, 0, 0), (1.4, 1.4, 1.0), f"{lb}_Aufsatz")
        part(CONE, M["Weidenrinde"], (x, y, top + H2 + 8.0), (0, 0, 0), (2.0, 2.0, 1.6), f"{lb}_Spitze")
        part(CYL, M["Weidenrinde"], (x, y, top + H2 + 9.6), (0, 0, 0), (0.12, 0.12, 2.0), f"{lb}_Fahnenstab")
        part(CUBE, M["Bluete"], (x + 0.6, y, top + H2 + 10.1), (0, 0, 0), (1.2, 0.05, 0.7), f"{lb}_Fahne", collide=False)
        # Moos, Blüten und herabhängende Ranken an beiden Dachrändern
        for (rr, zz, n) in ((R + 1.3, top + 0.1, 26), (R2 + 1.5, top + H2 + 0.3, 18)):
            for k in range(n):
                a = face + k * 2 * math.pi / n + rnd.uniform(-0.05, 0.05)
                mx, my = at(a, rr)
                part(SPHERE, M["Laub"], (mx, my, zz), (0, math.degrees(a), 0), (1.8, 1.0, 0.55), f"{lb}_Dachmoos", collide=False)
                blume(mx, my, zz + 0.2, 0.65, f"{lb}_Dachblume")
                if adiff(a, face) > 0.3 and k % 2 == 0:
                    ln = rnd.uniform(1.2, 2.8)
                    part(CYL, M["Laub"], (mx, my, zz - ln / 2), (0, 0, 0), (0.09, 0.09, ln), f"{lb}_Haengeranke", collide=False)
                    blume(mx, my, zz - ln - 0.1, 0.45, f"{lb}_Haengebluete")
        # Blumenbeet rund ums Haus
        for k in range(70):
            a = face + rnd.uniform(0.35, 2 * math.pi - 0.35)
            bx, by = at(a, R + rnd.uniform(1.0, 3.2))
            blume(bx, by, H(bx, by), rnd.uniform(0.9, 1.5), f"{lb}_Beet")

    tavern(0.0, 62.0)
    log("Gasthaus „Zur Goldenen Blüte“: Ø 26 m, zwei Geschosse, Eingang mit Vordach und Schild, Feuerstelle, Theke, 6 Tische, viele Ranken und Blumen")

    # Häuser am Boden im Ring um die Mitte (P2-40), nicht vor Gasthaus, Kronenbäumen, Baumhäusern
    ground = 0
    homes = []
    for k in range(14):
        a = math.radians(7 + k * 360 / 14)
        hx, hy = math.cos(a) * 66, math.sin(a) * 66
        if math.hypot(hx - 0, hy - 62) < 22 or any(math.hypot(hx - c[0], hy - c[1]) < 29 for c in centers) \
                or any(math.hypot(hx - s[0], hy - s[1]) < 15 for s in small) or ROAD(hx, hy) < 8:
            continue
        face = math.atan2(-hy, -hx)
        house(hx, hy, H(hx, hy) - 0.05, face, ground % 3 == 1, f"Bodenhaus{ground}")
        spot(hx + math.cos(face + math.pi / 2) * 2.2, hy + math.sin(face + math.pi / 2) * 2.2, H(hx, hy), f"Haus_{ground}")
        # Gartenzaun-Blumen und ein Weg aus Moos zur Tür
        for q in range(12):
            fa = face + rnd.uniform(-2.4, 2.4)
            fx, fy = hx + math.cos(fa) * rnd.uniform(5, 7.5), hy + math.sin(fa) * rnd.uniform(5, 7.5)
            blume(fx, fy, H(fx, fy), rnd.uniform(0.9, 1.4), f"Bodenhaus{ground}_Garten")
        homes.append((hx, hy, face))
        ground += 1
        stats["haeuser"] += 1
    log(f"{ground} Häuser am Boden um die Mitte")

    # ---------------------------------------------------------------------------------
    # Voller (Thomas 02.12.: „mehr Häuser oder andere Gegenstände, damit es voller aussieht“):
    # zweiter und dritter Häuserring, Höfe mit Zaun, Kisten, Fässern, Holz und Wäscheleinen, Markt, Spielplatz, Bänke, Laternen
    # ---------------------------------------------------------------------------------
    occupied = [(0.0, 62.0, 18.0)] + [(c[0], c[1], 30.0) for c in centers] + [(s[0], s[1], 14.0) for s in small] \
        + [(h[0], h[1], 11.0) for h in homes]

    def free(x, y, r):
        return all(math.hypot(x - ox, y - oy) > r + orr for ox, oy, orr in occupied)

    def yard(hx, hy, face, lb):
        """Hof hinter dem Haus: halber Flechtzaun, Fass, Kiste, Holzstapel, Topfblumen."""
        zb = H(hx, hy)
        for k in range(9):
            a0 = face + math.pi * 0.35 + k * math.pi * 1.3 / 9
            a1 = a0 + math.pi * 1.3 / 9
            p0 = (hx + math.cos(a0) * 7.2, hy + math.sin(a0) * 7.2)
            p1 = (hx + math.cos(a1) * 7.2, hy + math.sin(a1) * 7.2)
            part(CYL, M["Weidenrinde"], (p0[0], p0[1], H(*p0) + 0.5), (0, 0, 0), (0.14, 0.14, 1.0), f"{lb}_Zaunpfahl{k}")
            for hh in (0.4, 0.8):
                beam((p0[0], p0[1], H(*p0) + hh), (p1[0], p1[1], H(*p1) + hh), 0.08, 0.08, M["Moosholz"], f"{lb}_Zaun{k}")
            if k % 3 == 1:
                blume(p0[0], p0[1], H(*p0) + 1.0, 0.5, f"{lb}_Zaunblume{k}")
        back = face + math.pi
        bx, by = hx + math.cos(back + 0.7) * 5.5, hy + math.sin(back + 0.7) * 5.5
        prop("SM_Wooden_Barrel_uc2ichvqx_lod3", (bx, by, H(bx, by)), rnd.uniform(0, 360), 1.0, f"{lb}_Fass")
        cx2, cy2 = hx + math.cos(back - 0.6) * 5.5, hy + math.sin(back - 0.6) * 5.5
        part(CUBE, M["Moosholz"], (cx2, cy2, H(cx2, cy2) + 0.35), (0, rnd.uniform(0, 90), 0), (0.7, 0.7, 0.7), f"{lb}_Kiste")
        part(CUBE, M["Weidenrinde"], (cx2 + 0.2, cy2 + 0.1, H(cx2, cy2) + 0.95), (0, rnd.uniform(0, 90), 0), (0.5, 0.5, 0.5), f"{lb}_Kiste2")
        wx, wy = hx + math.cos(back) * 5.8, hy + math.sin(back) * 5.8
        prop("SM_Chopped_Wood_Pile_rlCaz_lod3_Var1", (wx, wy, H(wx, wy)), math.degrees(back), 0.9, f"{lb}_Holz")

    def laundry(p, q, lb):
        """Wäscheleine zwischen zwei Häusern mit bunten Tüchern."""
        d = math.hypot(q[0] - p[0], q[1] - p[1])
        if d < 10 or d > 26:
            return
        z0, z1 = H(*p) + 2.6, H(*q) + 2.6
        for (x, y, z) in ((p[0], p[1], z0), (q[0], q[1], z1)):
            part(CYL, M["Weidenrinde"], (x, y, z - 1.3), (0, 0, 0), (0.14, 0.14, 2.6), f"{lb}_Leinenpfahl")
        beam((p[0], p[1], z0), (q[0], q[1], z1), 0.03, 0.03, M["Weidenrinde"], f"{lb}_Leine", )
        n = int(d / 1.6)
        for k in range(1, n):
            t = k / n
            x, y = p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t
            z = z0 + (z1 - z0) * t - 0.35 * math.sin(math.pi * t) - 0.35
            part(CUBE, rnd.choice((M["Tuch"], M["Bluete"], M["Laub"])), (x, y, z), (0, math.degrees(math.atan2(q[1] - p[1], q[0] - p[0])), 0),
                 (0.9, 0.04, 0.7), f"{lb}_Waesche{k}", collide=False)

    extra = 0
    rings = ((86.0, 14, 13.0), (150.0, 16, 4.0))
    for (rr, nn, off) in rings:
        prev = None
        for k in range(nn):
            a = math.radians(off + k * 360 / nn)
            hx, hy = math.cos(a) * rr, math.sin(a) * rr
            if not free(hx, hy, 9.0) or ROAD(hx, hy) < 9 or abs(H(hx + 3, hy) - H(hx - 3, hy)) > 1.5:
                prev = None
                continue
            face = math.atan2(-hy, -hx)
            idx = ground + extra
            house(hx, hy, H(hx, hy) - 0.05, face, idx % 3 == 2, f"Bodenhaus{idx}")
            spot(hx + math.cos(face + math.pi / 2) * 2.2, hy + math.sin(face + math.pi / 2) * 2.2, H(hx, hy), f"Haus_{idx}")
            yard(hx, hy, face, f"Bodenhaus{idx}_Hof")
            occupied.append((hx, hy, 11.0))
            if prev:
                laundry((prev[0] + math.cos(prev[2] + math.pi / 2) * 5.0, prev[1] + math.sin(prev[2] + math.pi / 2) * 5.0),
                        (hx + math.cos(face - math.pi / 2) * 5.0, hy + math.sin(face - math.pi / 2) * 5.0), f"Bodenhaus{idx}")
            prev = (hx, hy, face)
            extra += 1
            stats["haeuser"] += 1
    for i, (hx, hy, face) in enumerate(homes):
        yard(hx, hy, face, f"Bodenhaus{i}_Hof")
    log(f"{extra} weitere Häuser (Ringe bei 86 und 150 m), Höfe mit Zaun, Fässern, Kisten, Holz und Wäscheleinen")

    # ---------------------------------------------------------------------------------
    # Richtige Stadt (Thomas 02.12.: „mehr Häuser in der Stadt, wie eine richtige Stadt“): Häuser dicht an den Straßen.
    # Straßen wie im Gelände (PortalisGruenschleier.cpp): Ringe bei 47 und 76 m, 8 Gassen (alle 45°) von 8 bis 88 m, bei 90° nur bis 45 m.
    # ---------------------------------------------------------------------------------
    def street_dist(x, y):
        r0 = math.hypot(x, y)
        d = min(abs(r0 - 47.0), abs(r0 - 76.0))
        if 8.0 < r0 < 88.0:
            for k in range(8):
                a = math.radians(k * 45.0)
                if k == 2 and r0 > 45.0:
                    continue
                if x * math.cos(a) + y * math.sin(a) > 0:
                    d = min(d, abs(-x * math.sin(a) + y * math.cos(a)))
        return d

    # Werkstätten, Kräuterbeete, Quelle, Spielplatz und Markt freihalten
    occupied += [(math.cos(math.radians(30 + i * 60)) * 32, math.sin(math.radians(30 + i * 60)) * 32, 6.0) for i in range(6)]
    occupied += [(0.0, 0.0, 12.0), (9.2, 22.2, 10.0), (0.0, -30.0, 5.0), (14.0, -14.0, 5.0)]   # Quelle, Spielplatz, Start, Lisan
    occupied += [(math.cos(math.radians(a)) * 23, math.sin(math.radians(a)) * 23, 4.5) for a in (140, 175, 205, 235)]
    town = 0
    cands = []
    for k in range(8):
        a = math.radians(k * 45.0)
        ax, ay = math.cos(a), math.sin(a)
        px, py = -ay, ax
        dmax = 44.0 if k == 2 else 86.0
        d = 14.0
        while d <= dmax:
            for side in (-1, 1):
                cands.append((ax * d + px * side * 7.6, ay * d + py * side * 7.6, math.atan2(-py * side, -px * side)))
            d += 10.5
    for rr in (39.0, 55.0, 68.5, 84.5):   # beidseits der Ringstraßen, Tür zur Straße
        ring_street = 47.0 if rr < 60 else 76.0
        n = int(2 * math.pi * rr / 10.5)
        for k in range(n):
            a = 2 * math.pi * k / n + 0.13
            x, y = math.cos(a) * rr, math.sin(a) * rr
            face = a if rr < ring_street else a + math.pi
            cands.append((x, y, face))
    for (hx, hy, face) in cands:
        r0 = math.hypot(hx, hy)
        if r0 > 92 or street_dist(hx, hy) < 5.2 or not free(hx, hy, 4.6) or abs(H(hx + 3, hy) - H(hx - 3, hy)) > 1.5:
            continue
        idx = ground + extra + town
        house(hx, hy, H(hx, hy) - 0.05, face, town % 4 == 1, f"Stadthaus{idx}", lamp=(town % 2 == 0))
        if town % 3 == 0:
            spot(hx + math.cos(face + math.pi / 2) * 2.2, hy + math.sin(face + math.pi / 2) * 2.2, H(hx, hy), f"Haus_{idx}")
        # vor der Tür: Bank oder Fass, Blumenkübel
        dx, dy = hx + math.cos(face) * 5.6, hy + math.sin(face) * 5.6
        if town % 2:
            prop("SM_Wooden_Barrel_uc2ichvqx_lod3", (dx + math.cos(face + 1.2) * 1.6, dy + math.sin(face + 1.2) * 1.6, H(dx, dy)), rnd.uniform(0, 360), 0.9, f"Stadthaus{idx}_Fass")
        part(CYL, M["Moosholz"], (dx + math.cos(face - 1.2) * 1.6, dy + math.sin(face - 1.2) * 1.6, H(dx, dy) + 0.3), (0, 0, 0), (0.6, 0.6, 0.6), f"Stadthaus{idx}_Kuebel")
        blume(dx + math.cos(face - 1.2) * 1.6, dy + math.sin(face - 1.2) * 1.6, H(dx, dy) + 0.6, 0.8, f"Stadthaus{idx}_Kuebelblume")
        occupied.append((hx, hy, 4.8))
        town += 1
        stats["haeuser"] += 1
    # Straßenlaternen an den Ringstraßen
    for rr in (47.0, 76.0):
        n = int(2 * math.pi * rr / 14.0)
        for k in range(n):
            a = 2 * math.pi * k / n
            x, y = math.cos(a) * (rr + 2.6), math.sin(a) * (rr + 2.6)
            if not free(x, y, 1.0) or street_dist(x, y) < 2.0:
                continue
            part(CYL, M["Weidenrinde"], (x, y, H(x, y) + 1.4), (0, 0, 0), (0.12, 0.12, 2.8), "Strasse_Laternenpfahl")
            part(SPHERE, M["Pilzlicht"], (x, y, H(x, y) + 2.95), (0, 0, 0), (0.4, 0.4, 0.5), "Strasse_Laterne", collide=False)
    log(f"Stadt: {town} Stadthäuser an den Straßen (Ringe 47/76 m, 8 Gassen), Straßenlaternen")

    # Markt auf dem Platz: vier Stände mit Tuchdach und Waren
    for k, adeg in enumerate((140, 175, 205, 235)):   # Westseite des Platzes (Osten: Lisan und Spielplatz)
        a = math.radians(adeg)
        mx, my = math.cos(a) * 23, math.sin(a) * 23
        mz = H(mx, my)
        yaw = math.degrees(a) + 180
        fw = (math.cos(a + math.pi), math.sin(a + math.pi))
        sd = (-fw[1], fw[0])
        for sx_, sy_ in ((1, 1), (1, -1), (-1, 1), (-1, -1)):
            px, py = mx + fw[0] * sx_ * 1.2 + sd[0] * sy_ * 1.8, my + fw[1] * sx_ * 1.2 + sd[1] * sy_ * 1.8
            part(CYL, M["Weidenrinde"], (px, py, mz + 1.25), (0, 0, 0), (0.15, 0.15, 2.5), f"Markt{k}_Pfosten")
        part(CUBE, M["Tuch"] if k % 2 else M["Bluete"], (mx, my, mz + 2.6), (12, yaw, 0), (3.0, 4.2, 0.08), f"Markt{k}_Dach", collide=False)
        part(CUBE, M["Moosholz"], (mx + fw[0] * 0.8, my + fw[1] * 0.8, mz + 0.5), (0, yaw, 0), (0.9, 3.4, 1.0), f"Markt{k}_Theke")
        for q in range(5):
            gx, gy = mx + fw[0] * 0.8 + sd[0] * (q - 2) * 0.65, my + fw[1] * 0.8 + sd[1] * (q - 2) * 0.65
            if q % 2:
                blume(gx, gy, mz + 1.0, 0.6, f"Markt{k}_Ware")
            else:
                part(CYL, M["Moosholz"], (gx, gy, mz + 1.12), (0, 0, 0), (0.45, 0.45, 0.25), f"Markt{k}_Korb", collide=False)
                part(SPHERE, rnd.choice((M["Pilzhut"], M["Bluete"], M["Laub"])), (gx, gy, mz + 1.27), (0, 0, 0), (0.38, 0.38, 0.18), f"Markt{k}_Obst", collide=False)
        prop("SM_Wooden_Barrel_uc2ichvqx_lod3", (mx + sd[0] * 2.6, my + sd[1] * 2.6, mz), 0.0, 1.0, f"Markt{k}_Fass")
    # Spielplatz (Thomas 02.12.: „Spielplatz, dass man die Sachen nutzen kann, schaukeln und im Sand spielende Kinder“)
    # bei (9, 22) m zwischen den Gassen 45° und 90°. Schaukeln entstehen zur Spielzeit (PortalisPlayground.cpp) an den TargetPoints „Schaukel“.
    PX, PY = 9.2, 22.2
    pz0 = H(PX, PY)
    sand_path = MAT + "MI_Portalis_Sand"
    if assets.does_asset_exist(sand_path):
        sand = unreal.load_asset(sand_path)
    else:
        sand = unreal.AssetToolsHelpers.get_asset_tools().create_asset("MI_Portalis_Sand", MAT.rstrip("/"), unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        sand.set_editor_property("parent", unreal.load_asset("/Engine/BasicShapes/BasicShapeMaterial"))
        unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(sand, "Color", unreal.LinearColor(0.72, 0.58, 0.36, 1.0))
        assets.save_loaded_asset(sand)
    # Zaun rundherum, offen zur Quelle
    open_a = math.atan2(-PY, -PX)
    for k in range(24):
        a0, a1 = 2 * math.pi * k / 24, 2 * math.pi * (k + 1) / 24
        if adiff((a0 + a1) / 2, open_a) < 0.35:
            continue
        p0 = (PX + math.cos(a0) * 9.0, PY + math.sin(a0) * 9.0)
        p1 = (PX + math.cos(a1) * 9.0, PY + math.sin(a1) * 9.0)
        part(CYL, M["Weidenrinde"], (p0[0], p0[1], H(*p0) + 0.45), (0, 0, 0), (0.12, 0.12, 0.9), "Spielplatz_Zaunpfahl")
        beam((p0[0], p0[1], H(*p0) + 0.75), (p1[0], p1[1], H(*p1) + 0.75), 0.07, 0.07, M["Moosholz"], "Spielplatz_Zaun")
        if k % 3 == 0:
            blume(p0[0], p0[1], H(*p0) + 0.9, 0.5, "Spielplatz_Zaunblume")
    # Sandkiste 5 × 5 m mit Holzrand, Sandhügeln, Eimern und Schaufeln
    SX, SY = PX, PY - 2.0
    part(CUBE, sand, (SX, SY, pz0 + 0.06), (0, 0, 0), (4.8, 4.8, 0.14), "Sandkiste_Sand", keep=True)
    for (dx, dy, sx_, sy_) in ((0, 2.45, 5.0, 0.2), (0, -2.45, 5.0, 0.2), (2.45, 0, 0.2, 5.0), (-2.45, 0, 0.2, 5.0)):
        part(CUBE, M["Moosholz"], (SX + dx, SY + dy, pz0 + 0.15), (0, 0, 0), (sx_, sy_, 0.3), "Sandkiste_Rand")
    for k in range(5):
        mx, my = SX + rnd.uniform(-1.7, 1.7), SY + rnd.uniform(-1.7, 1.7)
        part(SPHERE, sand, (mx, my, pz0 + 0.12), (0, 0, 0), (rnd.uniform(0.6, 1.2), rnd.uniform(0.6, 1.2), 0.35), "Sandkiste_Huegel", collide=False, keep=True)
    for k, col in enumerate((M["Bluete"], M["Pilzhut"], M["Laub"])):
        bx, by = SX + rnd.uniform(-1.8, 1.8), SY + rnd.uniform(-1.8, 1.8)
        part(CYL, col, (bx, by, pz0 + 0.3), (0, 0, 0), (0.22, 0.22, 0.24), "Sandkiste_Eimer", collide=False)
        part(CUBE, M["Moosholz"], (bx + 0.35, by, pz0 + 0.22), (40, rnd.uniform(0, 360), 0), (0.08, 0.04, 0.4), "Sandkiste_Schaufel", collide=False)
    # Doppelschaukel: Gestell mit Querbalken, die Schaukeln selbst kommen zur Spielzeit
    WX, WY = PX, PY + 5.2
    TOP = 2.75
    for side in (-1, 1):
        for fb in (-1, 1):
            beam((WX + side * 2.3, WY + fb * 1.1, pz0), (WX + side * 2.3, WY, pz0 + TOP), 0.15, 0.15, M["Weidenrinde"], "Schaukel_Bein")
    beam((WX - 2.4, WY, pz0 + TOP), (WX + 2.4, WY, pz0 + TOP), 0.18, 0.18, M["Weidenrinde"], "Schaukel_Balken")
    for side in (-1, 1):
        t = spawn(unreal.TargetPoint, ((WX + side * 1.1) * 100, WY * 100, (pz0 + TOP - 0.1) * 100), yaw=90.0, label="Schaukel")
        t.set_editor_property("tags", [unreal.Name("Schaukel")])
    # Wippe
    wx, wy = PX + 5.5, PY - 2.0
    part(CYL, M["Weidenrinde"], (wx, wy, H(wx, wy) + 0.3), (0, 0, 90), (0.4, 0.4, 0.5), "Wippe_Bock")
    part(CUBE, M["Moosholz"], (wx, wy, H(wx, wy) + 0.62), (8, 90, 0), (4.0, 0.35, 0.08), "Wippe_Brett")
    for side in (-1, 1):
        part(CYL, M["Weidenrinde"], (wx, wy + side * 1.6, H(wx, wy) + 0.85 - side * 0.27), (0, 0, 90), (0.05, 0.05, 0.4), "Wippe_Griff", collide=False)
    # Rutsche: Leiter, Plattform, schräge Bahn
    rx, ry = PX - 5.5, PY - 1.0
    rz = H(rx, ry)
    for sx_ in (-0.45, 0.45):
        part(CYL, M["Weidenrinde"], (rx + sx_, ry + 1.0, rz + 0.9), (0, 0, 0), (0.12, 0.12, 1.8), "Rutsche_Pfosten")
        part(CYL, M["Weidenrinde"], (rx + sx_, ry + 2.0, rz + 0.9), (0, 0, 0), (0.12, 0.12, 1.8), "Rutsche_Pfosten")
    part(CUBE, M["Moosholz"], (rx, ry + 1.5, rz + 1.75), (0, 0, 0), (1.1, 1.2, 0.1), "Rutsche_Plattform")
    for k in range(5):
        part(CUBE, M["Moosholz"], (rx, ry + 2.15, rz + 0.3 + k * 0.33), (0, 0, 0), (0.9, 0.08, 0.06), "Rutsche_Sprosse")
    beam((rx, ry + 0.95, rz + 1.75), (rx, ry - 2.4, rz + 0.25), 0.9, 0.06, M["Bluete"], "Rutsche_Bahn")
    for sx_ in (-0.48, 0.48):
        beam((rx + sx_, ry + 0.95, rz + 1.95), (rx + sx_, ry - 2.4, rz + 0.45), 0.06, 0.2, M["Moosholz"], "Rutsche_Rand")
    # zwei Bänke für die Eltern
    for side in (-1, 1):
        bx, by = PX + side * 6.2, PY + 5.5
        prop("SM_Old_Wooden_Bench_udlufetqx_lod3", (bx, by, H(bx, by)), 180.0 if side > 0 else 0.0, 1.0, "Spielplatz_Bank")
    occupied.append((PX, PY, 10.0))
    log("Spielplatz bei (9, 22) m: Sandkiste mit Hügeln und Eimern, Doppelschaukel (benutzbar mit F), Wippe, Rutsche, Zaun, Bänke")

    # Bänke, Laternen und Pilzlampen an den vier Wegen zum Platz
    for adeg in (0, 90, 180, 270):
        a = math.radians(adeg)
        for d in (14, 26, 47, 58):
            for side in (-1, 1):
                px = math.cos(a) * d - math.sin(a) * 3.2 * side
                py = math.sin(a) * d + math.cos(a) * 3.2 * side
                if not free(px, py, 2.0):
                    continue
                if d in (26, 58):
                    prop("SM_Old_Wooden_Bench_udlufetqx_lod3", (px, py, H(px, py)), adeg + (90 if side > 0 else -90), 1.0, "Weg_Bank")
                else:
                    part(CYL, M["Weidenrinde"], (px, py, H(px, py) + 1.1), (0, 0, 0), (0.12, 0.12, 2.2), "Weg_Laternenpfahl")
                    part(SPHERE, M["Pilzlicht"], (px, py, H(px, py) + 2.35), (0, 0, 0), (0.35, 0.35, 0.45), "Weg_Laterne", collide=False)
                    blume(px, py, H(px, py), 1.1, "Weg_Laternenblume")
    log("Markt mit 4 Ständen, Spielplatz (Schaukel, Wippe), Bänke und Laternen an den Wegen")

    # Blütenbögen über den Wegen zum Platz und ein Blumenkranz um die Quelle
    for k, a in enumerate((0, 90, 180, 270)):
        ar = math.radians(a)
        ax, ay = math.cos(ar) * 40, math.sin(ar) * 40
        za = H(ax, ay)
        tx, ty = -math.sin(ar), math.cos(ar)
        for q in range(11):
            t = math.pi * q / 10
            px, py = ax + tx * math.cos(t) * 2.6, ay + ty * math.cos(t) * 2.6
            pzz = za + 0.3 + math.sin(t) * 4.2
            part(SPHERE, M["Laub"], (px, py, pzz), (0, 0, 0), (0.9, 0.9, 0.9), f"Bluetenbogen{k}_Laub{q}", collide=q in (0, 10))
            blume(px, py, pzz + 0.2, 0.7, f"Bluetenbogen{k}_Bluete{q}")
        for side in (-1, 1):
            part(CYL, M["Weidenrinde"], (ax + tx * 2.6 * side, ay + ty * 2.6 * side, za + 1.5), (0, 0, 0), (0.25, 0.25, 3.0), f"Bluetenbogen{k}_Pfosten")
    for q in range(28):
        a = 2 * math.pi * q / 28
        blume(math.cos(a) * 6.0, math.sin(a) * 6.0, z0, 1.1, f"Quelle_Blumenkranz{q}")
    # Plätze für Bewohner auf dem Platz
    spot(-8.0, 18.0, H(-8, 18), "Platz_Erzaehlerin")
    spot(18.0, 6.0, H(18, 6), "Platz_Feenhueterin")

    # Aufzüge (Schmuck): Körbe an Seilen außerhalb der Treppe
    for i in (0, 3):
        cx, cy, ang = centers[i]
        aa = ang + math.radians(40)
        bx, by = cx + math.cos(aa) * 24.0, cy + math.sin(aa) * 24.0
        zb = H(bx, by)
        part(CYL, M["Weidenrinde"], (bx, by, zb + 13), (0, 0, 0), (0.12, 0.12, 26), f"Aufzug{i}_Seil")
        part(CYL, M["Moosholz"], (bx, by, zb + 0.6), (0, 0, 0), (2.2, 2.2, 1.2), f"Aufzug{i}_Korb")
        part(CYL, M["Moosholz"], (bx + 0.8, by, zb + 20), (0, 0, 0), (1.0, 1.0, 1.4), f"Aufzug{i}_Gegengewicht")

    # Platz in der Mitte: Quelle, Kräutergärten, Gerberei, Schreinerei, Pilzlaternen
    part(CYL, M["Moosholz"], (0, 0, z0 + 0.3), (0, 0, 0), (9, 9, 0.6), "Quelle_Rand")
    part(CYL, M["Quellwasser"], (0, 0, z0 + 0.58), (0, 0, 0), (7.6, 7.6, 0.06), "Quelle_Wasser")
    part(CYL, M["Weidenrinde"], (0, 0, z0 + 1.5), (0, 0, 0), (1.2, 1.2, 3.0), "Quelle_Wurzel")
    for i in range(6):
        a = math.radians(30 + i * 60)
        gx, gy = math.cos(a) * 32, math.sin(a) * 32
        if i % 2 == 0:
            part(CUBE, M["Moosholz"], (gx, gy, H(gx, gy) + 0.2), (0, math.degrees(a), 0), (8, 4, 0.4), f"Kraeuterbeet{i}")
            for k in range(6):
                prop(rnd.choice(("SM_Grass_Clumps_rbojr_Var1_lod1", "SM_Grass_Clumps_rbojr_Var2_lod1")),
                     (gx + rnd.uniform(-3, 3), gy + rnd.uniform(-1.5, 1.5), H(gx, gy) + 0.4), rnd.uniform(0, 360), 0.9, f"Kraeuter{i}_{k}")
        else:
            prop("SM_Chopped_Wood_Pile_rlCaz_lod3_Var1", (gx, gy, H(gx, gy)), math.degrees(a), 1.0, f"Werkstatt{i}_Holz")
            prop("SM_Old_Wooden_Bench_udlufetqx_lod3", (gx + 3, gy, H(gx + 3, gy)), math.degrees(a), 1.0, f"Werkstatt{i}_Bank")
            prop("SM_Wooden_Barrel_uc2ichvqx_lod3", (gx - 3, gy + 2, H(gx - 3, gy + 2)), 0.0, 1.0, f"Werkstatt{i}_Fass")
    for i in range(12):
        a = math.radians(i * 30 + 15)
        x, y = math.cos(a) * 55, math.sin(a) * 55
        mushroom_lamp(x, y, H(x, y), f"Pilzlaterne{i}")
    for i, a in enumerate(range(0, 360, 60)):
        x, y = math.cos(math.radians(a)) * 50, math.sin(math.radians(a)) * 50
        light((x, y, H(x, y) + 3), (255, 220, 140), 1500.0, 1400.0, f"Platz_Licht{i}")
    log("Platz: Quelle, Kräutergärten, Werkstätten, 12 Pilzlaternen")

    # ---------------------------------------------------------------------------------
    # Questorte
    # ---------------------------------------------------------------------------------
    # Lichtung der Blüten (−500, 0): Blütenbüsche, ein Teil welkt; Steinkreis
    blooms = 0
    for i in range(70):
        a, d = rnd.uniform(0, 2 * math.pi), 55 * math.sqrt(rnd.random())
        x, y = -500 + math.cos(a) * d, math.sin(a) * d
        wilted = (x + 500) > 10 + rnd.uniform(-10, 10)     # die östliche Hälfte welkt (Asche-Geruch)
        r = rnd.uniform(0.7, 1.6)
        part(SPHERE, M["Welk"] if wilted else M["Bluete"], (x, y, H(x, y) + r * 0.35), (0, rnd.uniform(0, 360), 0), (r * 2, r * 2, r * 1.2), f"Bluete{i}")
        blooms += 1
    for i in range(9):
        a = 2 * math.pi * i / 9
        x, y = -500 + math.cos(a) * 18, 70 + math.sin(a) * 12
        part(CUBE, unreal.load_asset(MAT + "M_Portalis_Basalt") or M["Weidenrinde"], (x, y, H(x, y) + 1.6), (rnd.uniform(-4, 4), math.degrees(a), 0),
             (1.2, 0.8, 3.6), f"Steinkreis{i}")
    log(f"Lichtung: {blooms} Blütenbüsche (östliche Hälfte welk), Steinkreis")

    # Wasserfall: vergessener Pfortenbauer-Gang hinter dem Wasser
    part(CUBE, M["Dunkel"], (300, 404.5, 9.0), (0, -14, 0), (5, 2, 7), "Wasserfall_Gang")

    # Moor (550, −500): tote Bäume, Irrlichter, Bohlenweg
    for i in range(18):
        x, y = 550 + rnd.uniform(-120, 120), -500 + rnd.uniform(-110, 110)
        h = rnd.uniform(5, 12)
        part(CYL, M["Weidenrinde"], (x, y, H(x, y) + h / 2 - 0.5), (rnd.uniform(-12, 12), 0, rnd.uniform(-12, 12)), (0.7, 0.7, h), f"Moor_Totbaum{i}")
    for i in range(14):
        x, y = 550 + rnd.uniform(-100, 100), -500 + rnd.uniform(-100, 100)
        z = H(x, y) + rnd.uniform(1.2, 2.5)
        part(SPHERE, M["Irrlicht"], (x, y, z), (0, 0, 0), (0.35, 0.35, 0.35), f"Irrlicht{i}")
        if i % 3 == 0:
            light((x, y, z), (120, 255, 190), 1500.0, 900.0, f"Irrlicht_Licht{i}")
    pts = [(490, -455), (515, -475), (540, -500), (570, -510), (600, -530)]
    for k in range(len(pts) - 1):
        (x0, y0), (x1, y1) = pts[k], pts[k + 1]
        beam((x0, y0, 4.9), (x1, y1, 4.9), 2.0, 0.25, M["Moosholz"], f"Bohlenweg{k}")
    log("Moor: 18 tote Bäume, 14 Irrlichter, Bohlenweg")

    # Pilzhain (−400, −600): mannshohe bis riesige Pilze, die blau statt grün leuchten
    shrooms = 0
    for i in range(55):
        a, d = rnd.uniform(0, 2 * math.pi), 75 * math.sqrt(rnd.random())
        x, y = -400 + math.cos(a) * d, -600 + math.sin(a) * d
        if ROAD(x, y) < 4:
            continue
        h = rnd.uniform(1.6, 7.0)
        r = h * rnd.uniform(0.45, 0.75)
        z = H(x, y)
        part(CYL, M["Pilzstiel"], (x, y, z + h / 2), (rnd.uniform(-6, 6), 0, rnd.uniform(-6, 6)), (h * 0.14, h * 0.14, h), f"Pilz{i}_Stiel")
        part(SPHERE, M["Pilzhut"], (x, y, z + h), (0, 0, 0), (r * 2, r * 2, r * 0.7), f"Pilz{i}_Hut")
        shrooms += 1
    for i in range(5):
        light((-400 + rnd.uniform(-50, 50), -600 + rnd.uniform(-50, 50), H(-400, -600) + 4), (90, 150, 255), 6000.0, 2200.0, f"Pilzhain_Licht{i}")
    log(f"Pilzhain: {shrooms} leuchtende Pilze")

    # Händlerlichtung am Pass (800, 100): Lager des Bundes der Brücke
    for i, (dx, dy) in enumerate(((0, 0), (12, 8), (-8, 12))):
        x, y = 800 + dx, 100 + dy
        part(CONE, M["Tuch"], (x, y, H(x, y) + 1.6), (0, rnd.uniform(0, 90), 0), (5.5, 5.5, 3.4), f"Haendler_Zelt{i}")
    prop("SM_Campfire_uenpfeifa_lod3_Var1", (795, 85, H(795, 85)), 0.0, 1.0, "Haendler_Feuer")
    light((795, 85, H(795, 85) + 1.5), (255, 150, 70), 10000.0, 1500.0, "Haendler_Feuerlicht")
    prop("SM_Wooden_Wheel_ugciag2ga_lod3_Var1", (810, 90, H(810, 90)), 30.0, 1.0, "Haendler_Rad")
    for i in range(3):
        prop("SM_Wooden_Barrel_uc2ichvqx_lod3", (790 + i * 1.3, 95, H(790, 95)), rnd.uniform(0, 360), 1.0, f"Haendler_Fass{i}")

    # Die Verwurzelte Pforte (−600, +600): Pfortenbauer-Ring in der Südseite des Hügels, von Wurzeln umschlungen
    gx, gy = -600.0, 575.0
    zg = H(gx, gy)
    for i in range(14):
        ang = math.pi * i / 13.0
        part(CUBE, unreal.load_asset(MAT + "M_Portalis_Basalt") or M["Moosholz"], (gx + math.cos(ang) * 8.5, gy, zg + math.sin(ang) * 8.5), (0, 0, math.degrees(ang) - 90),
             (2.0, 2.0, 3.0), f"Pforte_Stein{i}")
    part(CYL, M["Portal"], (gx, gy + 0.6, zg + 0.5), (0, 0, 90), (15.0, 15.0, 0.25), "Pforte_Schimmer")
    for i in range(8):
        a = rnd.uniform(0, math.pi)
        beam((gx + math.cos(a) * 12, gy - 2, zg + math.sin(a) * 10 + 1), (gx - math.cos(a) * 3, gy + 6, zg + rnd.uniform(9, 15)),
             1.2, 1.2, M["Weidenrinde"], f"Pforte_Wurzel{i}")
    light((gx, gy - 4, zg + 4), (140, 255, 150), 2500.0, 1800.0, "Pforte_Licht")
    log(f"Questorte: Lichtung, Wasserfall-Gang, Moor, Pilzhain, Händlerlichtung, Verwurzelte Pforte; insgesamt {count['teile']} Teile")
    log("Höhen (m): " + ", ".join(f"({x}, {y}) {H(x, y):.1f}" for x, y in ((0, 0), (0, -30), (-500, 0), (300, 380), (550, -500), (-400, -600), (-600, 575), (800, 100))))

    # Materialien für Instanz-Gruppen freischalten (sonst zeigt Unreal graues Ersatzmaterial)
    def allow_instancing(mi):
        base = mi
        while isinstance(base, unreal.MaterialInstance):
            base = base.get_editor_property("parent")
        if isinstance(base, unreal.Material) and not (base.get_editor_property("used_with_instanced_static_meshes") and base.get_editor_property("used_with_nanite")):
            base.set_editor_property("used_with_instanced_static_meshes", True)
            base.set_editor_property("used_with_nanite", True)   # Elderboom-Modelle sind Nanite (sonst Ersatzmaterial)
            unreal.MaterialEditingLibrary.recompile_material(base)
            assets.save_loaded_asset(base)
            return 1
        return 0
    n_mat = 0
    seen = set()
    for (mesh_path, mat_path, collide, cull) in groups:
        mats = [unreal.load_asset(mat_path)] if mat_path else list(unreal.load_asset(mesh_path).get_editor_property("static_materials"))
        for m in mats:
            m = m.get_editor_property("material_interface") if isinstance(m, unreal.StaticMaterial) else m
            if m and m.get_path_name() not in seen:
                seen.add(m.get_path_name())
                n_mat += allow_instancing(m)
    log(f"{n_mat} Materialien für Instanz-Gruppen freigeschaltet ({len(seen)} geprüft)")

    # Instanz-Gruppen anlegen
    n_inst = 0
    for gi, ((mesh_path, mat_path, collide, cull), tfs) in enumerate(sorted(groups.items(), key=lambda kv: -len(kv[1]))):
        name = mesh_path.split(".")[-1] + ("_" + mat_path.split(".")[-1] if mat_path else "")
        WB.spawn_instanced_parts(mesh_path, mat_path, tfs, collide, collide and cull == 0.0, f"Gruppe{gi}_{name}", cull)
        n_inst += len(tfs)
    log(f"Instanz-Gruppen: {len(groups)} Gruppen mit {n_inst} Teilen (statt einzelner Objekte)")
    groups.clear()   # die vielen Transform-Objekte nicht bis zum Beenden halten (Python stürzte sonst beim Aufräumen ab)

    # Startpunkt: auf dem Platz von Lethwyn an der Quelle, Blick nach Norden zu den Kronenbäumen
    z = H(0, -30) * 100
    spawn(unreal.PlayerStart, (0, -3000, z + 120), yaw=90.0, label="Start_Lethwyn")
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
