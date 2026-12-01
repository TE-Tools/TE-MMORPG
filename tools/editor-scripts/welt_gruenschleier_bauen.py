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

    def part(mesh, mat, loc_m, rot=(0, 0, 0), scale=(1, 1, 1), label="Teil"):
        a = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(loc_m[0] * 100, loc_m[1] * 100, loc_m[2] * 100),
                                             unreal.Rotator(pitch=rot[0], yaw=rot[1], roll=rot[2]))
        a.set_actor_label(label)
        c = a.static_mesh_component
        c.set_static_mesh(mesh)
        if mat:
            c.set_material(0, mat)
        a.set_actor_scale3d(unreal.Vector(*scale))
        count["teile"] += 1
        return a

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

    def house(x, y, z, face, two, label):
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
        # Innen: Dielen, Decke, Möbel, Lampe
        part(CYL, M["Moosholz"], (x, y, z + 0.02), (0, rnd.uniform(0, 360), 0), ((R - 0.15) * 2, (R - 0.15) * 2, 0.04), f"{label}_Dielen")
        part(CYL, M["Moosholz"], (x, y, z + WH - 0.05), (0, 0, 0), (R * 2, R * 2, 0.1), f"{label}_Decke")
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

    stats = {"stufen": 0, "haeuser": 0, "ranken": 0}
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

        # --- Plattformen wie Baumschwämme, Geländer mit Öffnungen, Häuser
        for lv, hz in enumerate(LEVELS):
            pz = zb + hz
            land = a_stair(hz)
            vine = land + math.pi
            gaps = [land, vine] + (bridge_dirs if lv == 1 else [])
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
                     (0.12, 0.12, ln), f"Kronenbaum{i}_Haengeranke{lv}_{k}")
            # Häuser: Winkel mit größtem Abstand zu allen Öffnungen (Treppe, Ranken-Steg, Brücken)
            n_houses = 1 if lv == 2 else 2
            placed = []
            for h in range(n_houses):
                best, best_d = None, -1.0
                for step in range(36):
                    ha = step * math.pi / 18
                    dmin = min([adiff(ha, g) for g in gaps] + [adiff(ha, q) * 0.8 for q in placed])
                    if dmin > best_d:
                        best, best_d = ha, dmin
                placed.append(best)
                hx, hy = cx + math.cos(best) * HOUSE_AT, cy + math.sin(best) * HOUSE_AT
                house(hx, hy, pz, best, lv == 2, f"Kronenbaum{i}_Haus{lv}_{h}")
                stats["haeuser"] += 1
            # Steg von der Treppe auf die Plattform
            beam((cx + math.cos(land) * (PLAT_R - 0.6), cy + math.sin(land) * (PLAT_R - 0.6), pz - 0.15), (cx + math.cos(land) * (STAIR_R - 0.8), cy + math.sin(land) * (STAIR_R - 0.8), pz - 0.15),
                 2.4, 0.3, M["Moosholz"], f"Kronenbaum{i}_Treppensteg{lv}")
            # Kletterranke vom Boden bis zu dieser Ebene, oben ein Steg über die Treppenbahn zur Plattform
            vx, vy = cx + math.cos(vine) * VINE_R, cy + math.sin(vine) * VINE_R
            vz = H(vx, vy) - 0.3
            ln = pz - vz
            rk = part(CYL, M["Laub"], (vx, vy, vz + ln / 2), (0, math.degrees(vine) + 180.0, 0), (0.4, 0.4, ln), f"Kronenbaum{i}_Kletterranke{lv}")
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
    bridges = 0
    for i in range(7):
        (ax, ay, _), (bx, by, _) = centers[i], centers[(i + 1) % 7]
        za, zb2 = H(ax, ay) - 0.5 + LEVELS[1], H(bx, by) - 0.5 + LEVELS[1]
        dx, dy = bx - ax, by - ay
        L = math.hypot(dx, dy)
        ux, uy = dx / L, dy / L
        p0 = (ax + ux * (PLAT_R - 0.5), ay + uy * (PLAT_R - 0.5), za)
        p1 = (bx - ux * (PLAT_R - 0.5), by - uy * (PLAT_R - 0.5), zb2)
        segs = 14
        pts = []
        for k in range(segs + 1):
            t = k / segs
            sag = 2.5 * 4 * t * (1 - t)
            pts.append((p0[0] + (p1[0] - p0[0]) * t, p0[1] + (p1[1] - p0[1]) * t, p0[2] + (p1[2] - p0[2]) * t - sag))
        for k in range(segs):
            beam(pts[k], pts[k + 1], 2.4, 0.25, M["Moosholz"], f"Bruecke{i}_Brett{k}")
            for side in (-1, 1):
                ox, oy = -uy * side * 1.25, ux * side * 1.25
                q0 = (pts[k][0] + ox, pts[k][1] + oy, pts[k][2])
                q1 = (pts[k + 1][0] + ox, pts[k + 1][1] + oy, pts[k + 1][2])
                beam((q0[0], q0[1], q0[2] + 1.15), (q1[0], q1[1], q1[2] + 1.15), 0.12, 0.12, M["Weidenrinde"], f"Bruecke{i}_Seil{k}_{side}")
                part(CYL, M["Weidenrinde"], (q0[0], q0[1], q0[2] + 0.6), (0, 0, 0), (0.16, 0.16, 1.2), f"Bruecke{i}_Pfosten{k}_{side}")
                # Netz: Kreuz zwischen den Pfosten
                beam((q0[0], q0[1], q0[2] + 0.15), (q1[0], q1[1], q1[2] + 1.1), 0.04, 0.04, M["Weidenrinde"], f"Bruecke{i}_Netz{k}_{side}a")
                beam((q0[0], q0[1], q0[2] + 1.1), (q1[0], q1[1], q1[2] + 0.15), 0.04, 0.04, M["Weidenrinde"], f"Bruecke{i}_Netz{k}_{side}b")
                beam((q0[0], q0[1], q0[2] + 0.6), (q1[0], q1[1], q1[2] + 0.6), 0.05, 0.05, M["Weidenrinde"], f"Bruecke{i}_Netz{k}_{side}c")
        bridges += 1
    log(f"{bridges} Hängebrücken auf 25 m mit Netz-Seiten")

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
        light((x, y, H(x, y) + 3), (255, 220, 140), 4000.0, 1800.0, f"Platz_Licht{i}")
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
