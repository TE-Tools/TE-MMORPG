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
    s.material_path = MAT + "M_Portalis_Windboden.M_Portalis_Windboden"   # P2-23: Bergwiese statt Schnee
    for l in unreal.PortalisWorldBuilder.build_frostkamm_terrain(s).splitlines():
        log(l)
    log(unreal.PortalisWorldBuilder.build_frostkamm_ice(MAT + "M_Portalis_Frostfels.M_Portalis_Frostfels",   # P2-23: Fels statt Eis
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
        c.set_editor_property("intensity", 3500.0)
        c.set_editor_property("attenuation_radius", 4000.0)
        c.set_editor_property("light_color", unreal.Color(r=255, g=236, b=205, a=255))   # Windlicht (P2-23)
        c.set_editor_property("cast_shadows", False)

    # ---------------------------------------------------------------------------------
    # Velmhir (STARTGEBIETE.md): Halle des Stillen Frosts in der Eiswand, Gänge und Galerie bis 40 m,
    # Häuser aus Stein und Eisblöcken auf zwei Terrassen, Markt, Schmiede hinter Steinmauern
    # ---------------------------------------------------------------------------------
    import math
    import random
    rnd = random.Random(1207)
    CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")
    SPHERE = unreal.load_asset("/Engine/BasicShapes/Sphere")
    CYL = unreal.load_asset("/Engine/BasicShapes/Cylinder")
    CONE = unreal.load_asset("/Engine/BasicShapes/Cone")
    M_STONE = unreal.load_asset(MAT + "M_Portalis_Frostfels")
    M_SNOW = unreal.load_asset(MAT + "M_Portalis_Schneedach")
    M_ICE = unreal.load_asset(MAT + "M_Portalis_Eis")
    M_WIN = unreal.load_asset(MAT + "M_Portalis_Eisfenster")
    M_CLOTH = unreal.load_asset(MAT + "M_Portalis_Tuch")
    M_DARK = unreal.load_asset(MAT + "M_Portalis_Dunkel")
    M_EMBER = unreal.load_asset(MAT + "M_Portalis_Glutfenster")
    M_PORTAL = unreal.load_asset(MAT + "M_Portalis_Portal")
    EB = "/Game/ElderboomVillage/Meshes/"
    count = {"teile": 0}
    # Windkamm (P2-23, E51): kein Eis mehr in Velmhir – Holz statt Eisblöcke, warmes Windlicht statt Eislicht, Tuchdächer statt Schnee
    def _mat(name, fallback):
        return unreal.load_asset(MAT + name) or fallback
    M_WOOD = _mat("M_Portalis_Holz", M_STONE)
    M_ICE = M_WOOD
    M_WIN = _mat("M_Portalis_Windlicht", M_WIN)
    M_SNOW = _mat("M_Portalis_Tuchdach", M_CLOTH)
    M_FLAGS = [m for m in (_mat("M_Portalis_Fahne_Tuerkis", None), _mat("M_Portalis_Fahne_Weiss", None), _mat("M_Portalis_Fahne_Sand", None)) if m] or [M_CLOTH]
    M_BANNER = _mat("M_Portalis_Banner", M_CLOTH)
    WARM = (255, 236, 205)   # Lichtfarbe der Windlichter

    def part(mesh, mat, loc_m, rot=(0, 0, 0), scale=(1, 1, 1), label="Teil"):
        """Grundform an loc_m (Meter), rot = (pitch, yaw, roll), scale in Metern (Grundformen sind 1 m groß)."""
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

    def light(loc_m, color, intensity=9000.0, radius=2200.0, label="Licht"):
        pl = spawn(unreal.PointLight, (loc_m[0] * 100, loc_m[1] * 100, loc_m[2] * 100), label=label)
        c = pl.get_component_by_class(unreal.PointLightComponent)
        c.set_editor_property("intensity", intensity)
        c.set_editor_property("attenuation_radius", radius)
        c.set_editor_property("light_color", unreal.Color(r=color[0], g=color[1], b=color[2], a=255))
        c.set_editor_property("cast_shadows", False)

    def local(cx, cy, yaw_deg, fx, fy):
        """Punkt (fx vorwärts, fy rechts) relativ zu (cx, cy) bei Blickrichtung yaw → Welt (m)."""
        r = math.radians(yaw_deg)
        return cx + fx * math.cos(r) - fy * math.sin(r), cy + fx * math.sin(r) + fy * math.cos(r)

    def rotor_part(loc, roll, size, label):
        """Ein Flügelpaar eines Windrads: dreht sich im Spiel um die eigene X-Achse (Tag „Windrad“, PortalisWind.cpp)."""
        a = part(CUBE, M_WOOD, loc, (0, 0, roll), size, label)
        a.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        a.set_editor_property("tags", [unreal.Name("Windrad")])
        return a

    def windmill(x, y, z, label, r=3.2):
        """Windrad auf einem Mast: Nabe zeigt nach Westen in den Wind, vier Flügel (zwei gekreuzte Paare) mit Tuchbespannung."""
        part(CYL, M_WOOD, (x, y, z + 1.6), (0, 0, 0), (0.35, 0.35, 3.2), f"{label}_Mast")
        part(CUBE, M_WOOD, (x - 0.3, y, z + 3.3), (0, 0, 0), (1.4, 0.7, 0.7), f"{label}_Kopf")
        hub = (x - 1.1, y, z + 3.3)
        for k in range(2):
            rotor_part(hub, k * 90.0, (0.12, 0.18, r * 2), f"{label}_Fluegel{k}")
            rotor_part(hub, k * 90.0, (0.06, 0.75, r * 1.4), f"{label}_Tuch{k}")

    def flagpole(x, y, z, h, label, length=3.0, height=1.5, mat=None):
        """Mast mit Fahne, die nach Osten weht (Yaw 0, siehe M_Portalis_Fahne_*)."""
        part(CYL, M_WOOD, (x, y, z + h / 2), (0, 0, 0), (0.18, 0.18, h), f"{label}_Mast")
        part(CUBE, mat or rnd.choice(M_FLAGS), (x + length / 2 + 0.1, y, z + h - height / 2 - 0.15), (0, 0, 0), (length, 0.04, height), f"{label}_Fahne")

    def house(name, xm, ym, yaw, w, d, h):
        """Aeren-Haus (Windkamm): Steinwände, Holzbalken an den Ecken und als Band unter dem Dach, Tuchdach, warmes Licht;
        auf manchen Dächern ein Windrad, ein Windfänger oder eine Fahne."""
        z = H(xm, ym)
        part(CUBE, M_STONE, (xm, ym, z + h / 2 - 0.3), (0, yaw, 0), (d, w, h + 0.6), f"Velmhir_{name}_Wand")
        part(CUBE, M_ICE, (xm, ym, z + h + 0.3), (0, yaw, 0), (d + 0.4, w + 0.4, 1.2), f"Velmhir_{name}_Eisband")
        part(CUBE, M_SNOW, (xm, ym, z + h + 1.2), (0, yaw, 0), (d + 1.2, w + 1.2, 0.7), f"Velmhir_{name}_Dach")
        part(CUBE, M_SNOW, (xm, ym, z + h + 1.9), (0, yaw, 0), (d * 0.6, w * 0.75, 0.8), f"Velmhir_{name}_Dachkuppe")
        for sx in (-1, 1):
            for sy in (-1, 1):
                px, py = local(xm, ym, yaw, sx * d / 2, sy * w / 2)
                part(CUBE, M_ICE, (px, py, z + h / 2), (0, yaw, 0), (1.3, 1.3, h + 0.4), f"Velmhir_{name}_Ecke")
        dx, dy = local(xm, ym, yaw, d / 2 + 0.05, 0)
        part(CUBE, M_DARK, (dx, dy, z + 1.15), (0, yaw, 0), (0.12, 1.4, 2.3), f"Velmhir_{name}_Tuer")
        for side in (-1, 1):
            wx, wy = local(xm, ym, yaw, d / 2 + 0.05, side * w * 0.3)
            part(CUBE, M_WIN, (wx, wy, z + 2.6), (0, yaw, 0), (0.12, 0.9, 1.1), f"Velmhir_{name}_Fenster")
            sx2, sy2 = local(xm, ym, yaw, 0, side * (w / 2 + 0.05))
            part(CUBE, M_WIN, (sx2, sy2, z + 2.6), (0, yaw + 90, 0), (0.12, 0.9, 1.1), f"Velmhir_{name}_Fenster")
        roof = z + h + 2.3
        pick = rnd.random()
        if pick < 0.35:
            windmill(xm, ym, roof, f"Velmhir_{name}_Windrad", r=rnd.uniform(2.6, 3.6))
            count["windraeder"] = count.get("windraeder", 0) + 1
        elif pick < 0.55:
            # Windfänger: schräg gestelltes Segel auf zwei Stangen
            for s in (-1, 1):
                px, py = local(xm, ym, yaw, 0, s * w * 0.25)
                part(CYL, M_WOOD, (px, py, roof + 1.2), (0, 0, 0), (0.2, 0.2, 2.4), f"Velmhir_{name}_Segelstange")
            part(CUBE, M_SNOW, (xm, ym, roof + 2.0), (35, yaw, 0), (2.6, w * 0.55, 0.06), f"Velmhir_{name}_Windfaenger")
        elif pick < 0.8:
            flagpole(xm, ym, roof - 0.4, 4.5, f"Velmhir_{name}_Fahne", 2.4, 1.1)

    def lamp(xm, ym, label):
        z = H(xm, ym)
        part(CYL, M_STONE, (xm, ym, z + 1.5), (0, 0, 0), (0.45, 0.45, 3.0), f"{label}_Pfahl")
        part(SPHERE, M_WIN, (xm, ym, z + 3.3), (0, 0, 0), (0.75, 0.75, 0.75), f"{label}_Windlicht")

    # 1) Halle der Winde (früher Halle des Stillen Frosts): Fassade vor der Felswand, großes Tor, darüber eine offene Bogenreihe
    zh = H(-170, 0)
    part(CUBE, M_STONE, (-183, 0, zh + 12), (0, 0, 0), (7, 46, 24), "Halle_Fassade")
    part(CUBE, M_DARK, (-179.4, 0, zh + 7), (0, 0, 0), (0.3, 12, 14), "Halle_Tor")
    for s in (-1, 1):
        part(CUBE, M_STONE, (-178.6, s * 7.6, zh + 8), (0, 0, 0), (2.6, 2.6, 16), f"Halle_Pfeiler_{s}")
        part(CUBE, M_STONE, (-178.4, s * 15.5, zh + 9), (0, 0, 0), (1.8, 3.0, 18), f"Halle_Saeule_{s}")
        part(CUBE, M_BANNER, (-178.1, s * 19.5, zh + 14), (0, 0, 0), (0.08, 3.2, 12), f"Halle_Banner_{s}")
        for k, yy in enumerate((11.5, 19.5)):
            part(CUBE, M_WIN, (-179.4, s * yy, zh + 17), (0, 0, 0), (0.3, 1.4, 4.5), f"Halle_Fenster_{s}_{k}")
        # Eisfeuer-Schalen neben dem Tor (Velmhir kennt kein offenes Feuer)
        part(CYL, M_STONE, (-173, s * 11, zh + 0.6), (0, 0, 0), (1.6, 1.6, 1.2), f"Halle_Schale_{s}")
        part(SPHERE, M_WIN, (-173, s * 11, zh + 1.5), (0, 0, 0), (1.3, 1.3, 0.9), f"Halle_Eisfeuer_{s}")
    part(CUBE, M_STONE, (-178.4, 0, zh + 15.6), (0, 0, 0), (3.2, 18.5, 2.6), "Halle_Sturz")
    # Offene Bogenreihe auf der Fassade: sieben Öffnungen, durch die der Wind pfeift; Dach aus Stein, Windräder obenauf
    part(CUBE, M_STONE, (-183, 0, zh + 24.4), (0, 0, 0), (7, 46, 0.8), "Halle_Bogen_Boden")
    for k in range(8):
        yy = -21 + k * 6
        part(CUBE, M_STONE, (-180.5, yy, zh + 29), (0, 0, 0), (1.4, 1.4, 8.5), f"Halle_Bogen_Pfeiler_{k}")
        part(CUBE, M_STONE, (-185.5, yy, zh + 29), (0, 0, 0), (1.4, 1.4, 8.5), f"Halle_Bogen_Pfeiler_hinten_{k}")
    part(CUBE, M_STONE, (-183, 0, zh + 34.6), (0, 0, 0), (7.6, 47, 1.2), "Halle_Bogen_Dach")
    for k, yy in enumerate((-15, 0, 15)):
        windmill(-183, yy, zh + 35.2, f"Halle_Windrad_{k}", r=4.2)
    for i in range(3):
        part(CUBE, M_STONE, (-176.5 + i * 1.6, 0, zh + 0.15 - i * 0.3), (0, 0, 0), (1.6, 16 - i * 0.5, 0.6), f"Halle_Stufe_{i}")
    light((-170, 0, zh + 6), WARM, 6000.0, 2500.0, "Halle_Licht")

    # 2) Rampen in der Wand und Aussichtsgalerie auf 40 m (nördlich der Halle)
    def ramp(y0, y1, z0, z1, label):
        L = math.hypot(y1 - y0, z1 - z0)
        pitch = math.degrees(math.atan2(z1 - z0, y1 - y0))
        mid = ((y0 + y1) / 2, (z0 + z1) / 2)
        part(CUBE, M_STONE, (-183.2, mid[0], mid[1] - 0.3), (pitch, 90, 0), (L, 4.2, 0.6), f"{label}")
        part(CUBE, M_ICE, (-181.0, mid[0], mid[1] + 0.35), (pitch, 90, 0), (L, 0.25, 1.1), f"{label}_Gelaender")
    zr = H(-175, 30)
    levels = [(30, zr), (62, zr + 14), (70, zr + 14), (102, zr + 27), (110, zr + 27), (142, zr + 40)]
    ramp(levels[0][0], levels[1][0], levels[0][1], levels[1][1], "Galerie_Rampe_1")
    ramp(levels[2][0], levels[3][0], levels[2][1], levels[3][1], "Galerie_Rampe_2")
    ramp(levels[4][0], levels[5][0], levels[4][1], levels[5][1], "Galerie_Rampe_3")
    for k, (ya, yb, zz) in enumerate(((62, 70, zr + 14), (102, 110, zr + 27))):
        part(CUBE, M_STONE, (-183.2, (ya + yb) / 2, zz - 0.3), (0, 0, 0), (4.4, yb - ya + 0.6, 0.6), f"Galerie_Absatz_{k}")
        part(CUBE, M_WIN, (-185.8, (ya + yb) / 2, zz + 2.5), (0, 0, 0), (0.3, 3.0, 3.6), f"Galerie_Gang_{k}")   # Gang in die Wand
    part(CUBE, M_STONE, (-182.5, 180, zr + 39.7), (0, 0, 0), (6.0, 76, 0.7), "Galerie_Boden")
    part(CUBE, M_ICE, (-179.6, 180, zr + 40.6), (0, 0, 0), (0.3, 76, 1.2), "Galerie_Gelaender")
    for i in range(9):
        flagpole(-179.6, 146 + i * 8.5, zr + 40.0, 3.6, f"Galerie_Wimpel_{i}", 2.0, 0.6)   # Wimpel an der Galerie
    for i in range(6):
        part(CUBE, M_WIN, (-185.7, 150 + i * 12, zr + 43), (0, 0, 0), (0.3, 2.2, 3.2), f"Galerie_Fenster_{i}")
    for i in range(5):
        part(CUBE, M_WIN, (-185.7, -40 - i * 18, zh + 14 + (i % 2) * 12), (0, 0, 0), (0.3, 1.6, 2.8), f"Wand_Fenster_{i}")

    # 3) Stützmauer zwischen den Terrassen (x = −120) und niedrige Mauer am Rand der unteren Terrasse
    zl, zu = H(-80, 40), H(-150, 40)
    for s in (-1, 1):
        part(CUBE, M_STONE, (-120, s * 76, (zl + zu) / 2 - 0.2), (0, 0, 0), (1.6, 136, zu - zl + 1.0), f"Stuetzmauer_{s}")
        part(CUBE, M_SNOW, (-120, s * 76, zu + 0.35), (0, 0, 0), (1.9, 136, 0.3), f"Stuetzmauer_Schnee_{s}")
    for k, (ya, yb) in enumerate(((-145, -50), (-20, -12), (12, 45), (75, 145))):
        part(CUBE, M_STONE, (-38, (ya + yb) / 2, H(-38, (ya + yb) / 2) + 0.5), (0, 0, 0), (1.2, yb - ya, 1.6), f"Randmauer_{k}")

    # 4) Häuser: obere Terrasse zwei Reihen (Tür nach Osten), untere Terrasse an den Rändern
    houses = 0
    for row_x in (-162.0, -138.0):
        for s in (-1, 1):
            for k, yy in enumerate((34, 56, 78, 100, 122)):
                if row_x < -150 and s > 0 and yy < 40:
                    continue
                if row_x < -150 and s > 0:
                    continue   # nördlich der Halle laufen die Rampen
                w = rnd.uniform(11, 15)
                house(f"Oben_{int(row_x)}_{s}_{k}", row_x, s * yy + rnd.uniform(-1.5, 1.5), 0.0, w, rnd.uniform(10, 13), rnd.uniform(5.5, 7.5))
                houses += 1
    for s in (-1, 1):
        for k, yy in enumerate((48, 72, 96, 120)):
            for row_x in (-104.0, -62.0):
                if s < 0 and row_x > -80 and yy > 90:
                    continue   # dort steht die Schmiede
                yaw = -90.0 * s   # Tür zur Hauptstraße
                house(f"Unten_{int(row_x)}_{s}_{k}", row_x, s * yy, yaw, rnd.uniform(11, 14), rnd.uniform(9, 12), rnd.uniform(5, 6.5))
                houses += 1
    log(f"Velmhir: Halle der Winde, Galerie mit 3 Rampen, {houses} Häuser, {count.get('windraeder', 0)} Windräder auf Dächern")

    # 5) Markt vor der Halle (untere Terrasse, um (−80, 0))
    stalls = 0
    for i in range(7):
        ang = math.radians(100 + i * 26)
        sx, sy = -80 + math.cos(ang) * 20, math.sin(ang) * 20
        if abs(sy) < 7:
            continue
        yaw = math.degrees(math.atan2(-sy, -80 - sx))
        z = H(sx, sy)
        for fx in (-1.6, 1.6):
            for fy in (-2.2, 2.2):
                px, py = local(sx, sy, yaw, fx, fy)
                part(CYL, M_STONE, (px, py, z + 1.3), (0, 0, 0), (0.25, 0.25, 2.6), f"Markt_{i}_Pfosten")
        part(CUBE, M_CLOTH, (sx, sy, z + 2.75), (8, yaw, 0), (4.2, 5.6, 0.12), f"Markt_{i}_Dach")
        part(CUBE, M_STONE, (*local(sx, sy, yaw, 1.0, 0), z + 0.5), (0, yaw, 0), (1.0, 4.0, 1.0), f"Markt_{i}_Tisch")
        prop("SM_Wooden_Barrel_uc2ichvqx_lod3", (*local(sx, sy, yaw, -1.0, 2.8), z), rnd.uniform(0, 360), 1.0, f"Markt_{i}_Fass")
        stalls += 1
    for i in range(4):
        prop("SM_Old_Wooden_Bench_uchpfjefa_lod3", (-80 + (i - 1.5) * 9, 9.5 if i % 2 else -9.5, H(-80, 9.5)), 0.0, 1.0, f"Markt_Bank_{i}")
    log(f"Markt: {stalls} Stände")

    # 6) Schmiede hinter dicken Steinmauern (nur dort brennt Feuer), Brann Kaltschmied
    fx0, fy0 = -62.0, -112.0
    zf = H(fx0, fy0)
    part(CUBE, M_STONE, (fx0 - 9, fy0, zf + 2.5), (0, 0, 0), (1.6, 20, 5), "Schmiede_Mauer_W")
    part(CUBE, M_STONE, (fx0 + 9, fy0, zf + 2.5), (0, 0, 0), (1.6, 20, 5), "Schmiede_Mauer_O")
    part(CUBE, M_STONE, (fx0, fy0 - 10, zf + 2.5), (0, 0, 0), (19.6, 1.6, 5), "Schmiede_Mauer_S")
    part(CUBE, M_STONE, (fx0 - 5.5, fy0 + 10, zf + 2.5), (0, 0, 0), (8.6, 1.6, 5), "Schmiede_Mauer_N1")
    part(CUBE, M_STONE, (fx0 + 5.5, fy0 + 10, zf + 2.5), (0, 0, 0), (8.6, 1.6, 5), "Schmiede_Mauer_N2")
    part(CUBE, M_STONE, (fx0, fy0 - 5, zf + 2.0), (0, 0, 0), (5, 3, 4), "Schmiede_Esse")
    part(CUBE, M_EMBER, (fx0, fy0 - 3.45, zf + 1.6), (0, 0, 0), (2.6, 0.12, 1.4), "Schmiede_Glut")
    part(CYL, M_STONE, (fx0, fy0 - 5, zf + 6), (0, 0, 0), (1.4, 1.4, 4), "Schmiede_Schlot")
    prop("SM_Blacksmith_Anvil_uckmegpfa_lod3", (fx0 + 2.5, fy0 + 1, zf), 30.0, 1.0, "Schmiede_Amboss")
    prop("SM_Chopped_Wood_Pile_rlCaz_lod3_Var1", (fx0 - 6, fy0 + 6, zf), 0.0, 1.0, "Schmiede_Holz")
    prop("SM_Old_Wooden_Trough_ugrxdbsfa_lod3_Var1", (fx0 + 6, fy0 - 6, zf), 90.0, 1.0, "Schmiede_Trog")
    light((fx0, fy0 - 2, zf + 2.5), (255, 120, 40), 30000.0, 1800.0, "Schmiede_Feuer")

    # 7) Eislicht-Laternen an der Hauptstraße und auf den Terrassen
    lamps = 0
    for xx in (-110, -95, -66, -50):
        for s in (-1, 1):
            lamp(xx, s * 9, f"Laterne_{lamps}")
            lamps += 1
    for yy in (-120, -60, 60, 120):
        lamp(-128, yy, f"Laterne_{lamps}")
        lamps += 1
    for i, (xx, yy) in enumerate(((-100, 0), (-60, 0), (-140, 60), (-140, -60), (-100, 85), (-100, -85))):
        light((xx, yy, H(xx, yy) + 5), WARM, 7000.0, 2200.0, f"Velmhir_Licht_{i}")
    # Fahnenmasten an der Hauptstraße und am Markt (wehen alle nach Osten – mit dem Wind)
    flags = 0
    for xx in (-115, -88, -72, -45):
        for s in (-1, 1):
            flagpole(xx, s * 13, H(xx, s * 13), 9.0, f"Strasse_Fahne_{flags}", 3.4, 1.7)
            flags += 1
    log(f"{lamps} Windlicht-Laternen, {flags} Fahnenmasten")

    # Adlerhorste an den Talwänden: Reisignester auf Felsvorsprüngen
    for i, (nx, ny) in enumerate(((-505, -300), (520, 160), (-520, 540), (505, -620), (-470, 60))):
        nz = H(nx, ny)
        part(CUBE, M_STONE, (nx, ny, nz - 0.5), (rnd.uniform(-5, 5), rnd.uniform(0, 360), 0), (7, 7, 2.2), f"Horst_{i}_Sims")
        part(CYL, M_WOOD, (nx, ny, nz + 0.9), (0, 0, 0), (4.2, 4.2, 1.0), f"Horst_{i}_Nest")
        for k in range(10):
            a = 2 * math.pi * k / 10
            part(CUBE, M_WOOD, (nx + math.cos(a) * 2.0, ny + math.sin(a) * 2.0, nz + 1.4), (rnd.uniform(-20, 20), math.degrees(a) + 90, rnd.uniform(-15, 15)),
                 (2.4, 0.25, 0.25), f"Horst_{i}_Ast{k}")
        for k in range(2):
            part(SPHERE, M_SNOW, (nx + k * 0.5 - 0.25, ny, nz + 1.55), (0, 0, 0), (0.35, 0.3, 0.42), f"Horst_{i}_Ei{k}")
    log("5 Adlerhorste an den Talwänden")

    # ---------------------------------------------------------------------------------
    # Questorte im Tal (STARTGEBIETE.md, Tabelle „Questorte“)
    # ---------------------------------------------------------------------------------
    # Seetor (Joren Eisbruch): Bogen aus Eis am Weg zum See
    for s in (-1, 1):
        part(CUBE, M_ICE, (300, 46 + s * 6, H(300, 46 + s * 6) + 4), (0, 10, 0), (2.4, 2.4, 9), f"Seetor_Pfeiler_{s}")
    part(CUBE, M_ICE, (300, 46, H(300, 46) + 9), (0, 10, 0), (2.8, 15, 2), "Seetor_Sturz")
    lamp(296, 36, "Seetor_Laterne")

    # Lager der Fremden an den heißen Quellen (Oswin Haller, Bund der Brücke)
    cx, cy = 405.0, -415.0
    for i, (dx, dy) in enumerate(((0, 0), (12, 6), (-10, 9))):
        z = H(cx + dx, cy + dy)
        part(CONE, M_CLOTH, (cx + dx, cy + dy, z + 1.6), (0, rnd.uniform(0, 90), 0), (5.5, 5.5, 3.4), f"Lager_Zelt_{i}")
    prop("SM_Campfire_uenpfeifa_lod3_Var1", (cx + 2, cy - 9, H(cx + 2, cy - 9)), 0.0, 1.0, "Lager_Feuer")
    light((cx + 2, cy - 9, H(cx + 2, cy - 9) + 1.5), (255, 140, 60), 12000.0, 1500.0, "Lager_Feuerlicht")
    for i in range(3):
        prop("SM_Wooden_Barrel_uc2ichvqx_lod3", (cx - 6 + i * 1.3, cy - 4, H(cx - 6, cy - 4)), rnd.uniform(0, 360), 1.0, f"Lager_Fass_{i}")
    prop("SM_Old_Wooden_Bench_uchpfjefa_lod3", (cx + 6, cy - 12, H(cx + 6, cy - 12)), 20.0, 1.0, "Lager_Bank")

    # Expedition auf der Gletscherzunge (Torvik Spaltengänger)
    gx, gy = -40.0, 540.0
    for i, (dx, dy) in enumerate(((0, 0), (9, -5))):
        z = H(gx + dx, gy + dy)
        part(CONE, M_CLOTH, (gx + dx, gy + dy, z + 1.4), (0, 0, 0), (4.5, 4.5, 3.0), f"Expedition_Zelt_{i}")
    for i in range(4):
        part(CUBE, M_STONE, (gx - 5 + i * 1.2, gy + 6, H(gx - 5, gy + 6) + 0.4), (0, rnd.uniform(0, 40), 0), (1.0, 0.8, 0.8), f"Expedition_Kiste_{i}")
    lamp(gx + 4, gy + 4, "Expedition_Laterne")

    # Steinmänner am Pass im Süden
    for i, yy in enumerate((-760, -820, -880, -930)):
        for s in (-1, 1):
            xx = 15 * math.sin(yy / 50) + s * 9
            z = H(xx, yy)
            for k in range(3):
                r = 1.0 - k * 0.25
                part(SPHERE, M_STONE, (xx, yy, z + 0.4 + k * 0.8), (rnd.uniform(-10, 10), rnd.uniform(0, 360), 0), (r * 1.4, r * 1.2, r * 0.9), f"Steinmann_{i}_{s}_{k}")

    # Die Eingeschlossene Pforte im Gletscher (Eingang zur Kalten Kammer): Pfortenbauer-Ring halb im Eis
    px0, py0 = 250.0, 800.0
    zp = H(px0, py0)
    for i in range(14):
        ang = math.pi * i / 13.0
        rx, rz = math.cos(ang) * 9.0, math.sin(ang) * 9.0
        part(CUBE, M_STONE, (px0 + rx, py0, zp + rz), (0, 0, math.degrees(ang) - 90), (2.2, 2.0, 3.2), f"Pforte_Stein_{i}")
    part(CYL, M_PORTAL if M_PORTAL else M_WIN, (px0, py0 + 0.6, zp + 0.5), (0, 0, 90), (16.0, 16.0, 0.25), "Pforte_Schimmer")
    for i in range(10):
        a = rnd.uniform(0, 2 * math.pi)
        rr = rnd.uniform(11, 20)
        xx, yy = px0 + math.cos(a) * rr, py0 + math.sin(a) * rr
        h = rnd.uniform(4, 10)
        part(CUBE, M_STONE, (xx, yy, H(xx, yy) + h * 0.3), (rnd.uniform(-10, 10), rnd.uniform(0, 360), rnd.uniform(-10, 10)), (rnd.uniform(3, 6), rnd.uniform(3, 6), h), f"Pforte_Fels_{i}")
    light((px0, py0 - 3, zp + 4), (120, 170, 255), 20000.0, 2500.0, "Pforte_Licht")
    log(f"Questorte: Seetor, Lager der Fremden, Expedition, Steinmänner, Eingeschlossene Pforte; insgesamt {count['teile']} Teile")
    M_PINE = unreal.load_asset(MAT + "M_Portalis_Kiefer")
    M_BARK = unreal.load_asset(MAT + "M_Portalis_Rinde")
    M_MEADOW = unreal.load_asset(MAT + "M_Portalis_Bergwiese") or M_PINE

    # ---------------------------------------------------------------------------------
    # Luft sichtbar machen (P2-23, E51): schwebende Felsen – einzelne Brocken bis Inselchen 5–40 m über dem Boden,
    # manche mit Gras und kleinen Kiefern, Ketten nach unten; drei Inseln über Hängebrücken mit der Galerie verbunden
    # ---------------------------------------------------------------------------------
    def beam(p0, p1, width, thick, mat, label):
        """Quader von p0 nach p1 (Meter), z. B. Brückenbrett oder Seil."""
        dx, dy, dz = p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]
        L = math.sqrt(dx * dx + dy * dy + dz * dz)
        yaw = math.degrees(math.atan2(dy, dx))
        pitch = math.degrees(math.atan2(dz, math.hypot(dx, dy)))
        return part(CUBE, mat, ((p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2, (p0[2] + p1[2]) / 2), (pitch, yaw, 0), (L, width, thick), label)

    def floating_rock(x, y, ztop, r, label, trees=0, chains=True):
        """Felsinsel: Grasdecke oben (begehbar), umgedrehter Felskegel darunter, Felsbrocken am Rand, Ketten zum Boden."""
        part(CYL, M_MEADOW if trees else M_STONE, (x, y, ztop - 0.3), (0, 0, 0), (r * 2, r * 2, 0.6), f"{label}_Decke")
        part(CYL, M_STONE, (x, y, ztop - 1.6), (0, rnd.uniform(0, 360), 0), (r * 2.05, r * 1.9, 2.2), f"{label}_Rand")
        part(CONE, M_STONE, (x, y, ztop - 2.6 - r * 0.75), (0, rnd.uniform(0, 360), 180), (r * 1.9, r * 1.7, r * 1.5), f"{label}_Kegel")
        for k in range(rnd.randint(3, 6)):
            a = rnd.uniform(0, 2 * math.pi)
            s = r * rnd.uniform(0.3, 0.6)
            part(CUBE, M_STONE, (x + math.cos(a) * r * 0.55, y + math.sin(a) * r * 0.55, ztop - 1.5 - s * 0.5),
                 (rnd.uniform(-25, 25), rnd.uniform(0, 360), rnd.uniform(-25, 25)), (s, s * 0.8, s * 0.9), f"{label}_Brocken{k}")
        for k in range(trees):
            a, d = rnd.uniform(0, 2 * math.pi), rnd.uniform(0, r * 0.65)
            tx, ty, h = x + math.cos(a) * d, y + math.sin(a) * d, rnd.uniform(3, 6)
            part(CYL, M_BARK, (tx, ty, ztop + h * 0.2), (0, 0, 0), (h * 0.06, h * 0.06, h * 0.4), f"{label}_Baum{k}_Stamm")
            for j, (zf, rf, hf) in enumerate(((0.25, 0.4, 0.45), (0.5, 0.3, 0.38), (0.72, 0.2, 0.32))):
                part(CONE, M_PINE, (tx, ty, ztop + h * zf + h * hf * 0.5), (0, rnd.uniform(0, 360), 0), (h * rf * 2, h * rf * 2, h * hf), f"{label}_Baum{k}_Krone{j}")
        ground = H(x, y)
        if chains and ztop - ground < 32:
            # Ketten (dunkle Stangen) halten die Insel – als ob der Wind sie sonst davontrüge
            for k in range(rnd.randint(2, 3)):
                a = rnd.uniform(0, 2 * math.pi)
                bx, by = x + math.cos(a) * r * 0.4, y + math.sin(a) * r * 0.4
                gx, gy = bx + math.cos(a) * rnd.uniform(4, 9), by + math.sin(a) * rnd.uniform(4, 9)
                beam((bx, by, ztop - 2.5 - r * 0.5), (gx, gy, H(gx, gy) - 0.3), 0.22, 0.22, M_DARK, f"{label}_Kette{k}")
                part(CUBE, M_STONE, (gx, gy, H(gx, gy) + 0.4), (0, rnd.uniform(0, 90), 0), (1.4, 1.4, 1.2), f"{label}_Anker{k}")

    def bridge(p0, p1, label, sag=2.5, segs=10):
        """Hängebrücke von p0 nach p1 (Meter): Bretter, Seile als Geländer, Pfosten."""
        dx, dy = p1[0] - p0[0], p1[1] - p0[1]
        L = math.hypot(dx, dy)
        ux, uy = dx / L, dy / L
        pts = []
        for k in range(segs + 1):
            t = k / segs
            pts.append((p0[0] + dx * t, p0[1] + dy * t, p0[2] + (p1[2] - p0[2]) * t - sag * 4 * t * (1 - t)))
        for k in range(segs):
            beam(pts[k], pts[k + 1], 2.4, 0.25, M_BARK, f"{label}_Brett{k}")
            for side in (-1, 1):
                ox, oy = -uy * side * 1.25, ux * side * 1.25
                beam((pts[k][0] + ox, pts[k][1] + oy, pts[k][2] + 1.1), (pts[k + 1][0] + ox, pts[k + 1][1] + oy, pts[k + 1][2] + 1.1), 0.12, 0.12,
                     M_BARK, f"{label}_Seil{k}_{side}")
                part(CYL, M_BARK, (pts[k][0] + ox, pts[k][1] + oy, pts[k][2] + 0.55), (0, 0, 0), (0.12, 0.12, 1.1), f"{label}_Pfosten{k}_{side}")

    zg = zr + 40   # Höhe der Galerie
    islands = [(-150.0, 246.0, zg, 9.0, 3), (-98.0, 274.0, zg + 6, 12.0, 5), (-40.0, 252.0, zg - 2, 7.0, 2)]
    for i, (x, y, z, r, t) in enumerate(islands):
        floating_rock(x, y, z, r, f"Schwebefels_Galerie{i}", trees=t, chains=False)
    # Brückenkette: Galerie-Nordende → Insel 0 → Insel 1 → Insel 2
    stops = [(-181.0, 216.0, zg)] + [(x, y, z) for (x, y, z, r, t) in islands]
    for i in range(len(stops) - 1):
        (ax, ay, az), (bx, by, bz) = stops[i], stops[i + 1]
        ra = 1.0 if i == 0 else islands[i - 1][3] - 0.8
        rb = islands[i][3] - 0.8
        L = math.hypot(bx - ax, by - ay)
        ux, uy = (bx - ax) / L, (by - ay) / L
        bridge((ax + ux * ra, ay + uy * ra, az - 0.1), (bx - ux * rb, by - uy * rb, bz - 0.1), f"Haengebruecke_{i}")
    # Weitere Felsen über dem Tal (x, y, Höhe über Boden, Radius, Bäume)
    loose = [(60, 130, 24, 6, 0), (150, -110, 16, 4, 0), (-300, -160, 30, 10, 4), (250, 320, 35, 14, 6), (-80, -260, 9, 3, 0),
             (380, 210, 22, 5, 0), (-20, 470, 28, 8, 2), (-420, 120, 38, 11, 3), (200, -520, 14, 4, 0), (-560, 420, 26, 7, 2)]
    for i, (x, y, hh, r, t) in enumerate(loose):
        floating_rock(x, y, H(x, y) + hh, r, f"Schwebefels_{i}", trees=t)
    log(f"Luft: {len(islands)} Felsinseln mit {len(islands)} Hängebrücken an der Galerie, {len(loose)} weitere schwebende Felsen")

    # ---------------------------------------------------------------------------------
    # Bewuchs (ca. 10 %): Zwergkiefern in windgeschützten Mulden, Eisblumen (Sammelpflanze), Gras an den warmen Quellen
    # ---------------------------------------------------------------------------------
    M_FLOWER = unreal.load_asset(MAT + "M_Portalis_Eisblume")

    def slope_ok(x, y, max_step=1.6):
        return abs(H(x + 2, y) - H(x - 2, y)) < max_step and abs(H(x, y + 2) - H(x, y - 2)) < max_step

    def near_road_or_town(x, y):
        if -200 < x < -30 and abs(y) < 160:
            return True
        for (ax, ay, bx, by) in ((-60, 0, 318, 48), (-60, -30, 0, -950), (-40, -200, -450, -450), (-10, -380, 415, -440),
                                 (-80, 120, -545, 292), (-40, 60, 10, 600)):
            dx, dy = bx - ax, by - ay
            t = max(0.0, min(1.0, ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy)))
            if math.hypot(x - (ax + dx * t), y - (ay + dy * t)) < 7:
                return True
        return False

    # Echte Fichten aus dem Fab-Paket (fichte_umwandeln.py), sonst Kegel-Kiefern als Ersatz.
    # Vorerst AUS: Die Megaplants-Fichte hängt ihre Nadelzweige erst über Nanite-Baugruppen an – umgewandelt
    # bleibt nur das kahle Gerüst, und die volle Fassung ist zu schwer für schwache Rechner (Thomas, 01.12.: Grafik sparen).
    # Einschalten mit Umgebungsvariable PORTALIS_FICHTEN=1, sobald ein leichteres Nadelbaum-Modell da ist.
    FICHTEN = [(m, m.get_bounds().box_extent.z * 2 / 100) for m in
               (unreal.load_asset(f"/Game/Portalis/Pflanzen/SM_Fichte_{v}") for v in "ABCD") if m] \
        if os.environ.get("PORTALIS_FICHTEN") == "1" else []
    log(f"{len(FICHTEN)} Fichten-Modelle gefunden" if FICHTEN else "WARNUNG: keine Fichten-Modelle – Kegel-Kiefern als Ersatz")

    def kiefer(x, y, h, label):
        z = H(x, y) - 0.3
        if FICHTEN:
            # Modell mit passender Größe wählen (große Bäume nicht auf winzig stauchen), Stamm als unsichtbare Kollision
            fits = [f for f in FICHTEN if 0.45 <= h / f[1] <= 1.3] or FICHTEN
            mesh, mh = rnd.choice(fits)
            s = h / mh
            part(mesh, None, (x, y, z), (rnd.uniform(-2, 2), rnd.uniform(0, 360), rnd.uniform(-2, 2)), (s, s, s), f"{label}_Fichte")
            st = part(CYL, None, (x, y, z + 1.5), (0, 0, 0), (h * 0.03 + 0.25, h * 0.03 + 0.25, 3), f"{label}_Stamm")
            st.set_actor_hidden_in_game(True)
            st.static_mesh_component.set_visibility(False)
            return
        part(CYL, M_BARK, (x, y, z + h * 0.2), (0, 0, 0), (h * 0.06, h * 0.06, h * 0.4), f"{label}_Stamm")
        for k, (zf, rf, hf) in enumerate(((0.22, 0.42, 0.42), (0.45, 0.32, 0.36), (0.66, 0.22, 0.32))):
            r = h * rf * rnd.uniform(0.9, 1.1)
            part(CONE, M_PINE, (x + rnd.uniform(-0.2, 0.2), y + rnd.uniform(-0.2, 0.2), z + h * zf + h * hf * 0.5),
                 (rnd.uniform(-3, 3), rnd.uniform(0, 360), rnd.uniform(-3, 3)), (r * 2, r * 2, h * hf), f"{label}_Krone{k}")

    trees = 0
    tries = 0
    # Frostwald: dichter Bestand um (−450, −450)
    while trees < 230 and tries < 4000:
        tries += 1
        a, d = rnd.uniform(0, 2 * math.pi), 170 * math.sqrt(rnd.random())
        x, y = -450 + math.cos(a) * d, -450 + math.sin(a) * d * 0.85
        if near_road_or_town(x, y) or not slope_ok(x, y):
            continue
        kiefer(x, y, (rnd.uniform(9, 20) if FICHTEN else rnd.uniform(4.5, 9.5)) * (1.15 - d / 340), f"Frostwald_{trees}")
        trees += 1
    # Kleine Gruppen in Mulden am Talrand
    groups = 0
    for gx, gy in ((-330, 520), (380, -250), (-250, -700), (220, -650), (500, 300), (-560, 60), (330, 480)):
        for i in range(rnd.randint(6, 12)):
            x, y = gx + rnd.uniform(-35, 35), gy + rnd.uniform(-35, 35)
            if near_road_or_town(x, y) or not slope_ok(x, y) or H(x, y) < 2.6:
                continue
            kiefer(x, y, rnd.uniform(5, 13) if FICHTEN else rnd.uniform(3.5, 7.0), f"Kiefern_{groups}_{i}")
            trees += 1
        groups += 1
    log(f"{trees} Zwergkiefern (Frostwald und {groups} Gruppen)")

    # Eisblumen: leuchtende Kristallpflanzen in Büscheln am Eisfall, am Gletscherrand und am Seeufer
    flowers = 0
    for cx0, cy0, n in ((-600, 300, 14), (-150, 480, 10), (160, 520, 10), (470, 150, 8), (-480, -330, 6), (300, 760, 8)):
        for i in range(n):
            x, y = cx0 + rnd.uniform(-45, 45), cy0 + rnd.uniform(-45, 45)
            if near_road_or_town(x, y) or not slope_ok(x, y, 2.5) or H(x, y) < 2.6:
                continue
            z = H(x, y)
            for k in range(rnd.randint(3, 5)):
                hh = rnd.uniform(0.35, 0.9)
                part(CONE, M_FLOWER, (x + rnd.uniform(-0.4, 0.4), y + rnd.uniform(-0.4, 0.4), z + hh * 0.45),
                     (rnd.uniform(-25, 25), rnd.uniform(0, 360), rnd.uniform(-25, 25)), (0.18, 0.18, hh), f"Eisblume_{flowers}_{k}")
            flowers += 1
    log(f"{flowers} Windblumen-Büschel")

    # Grünes Gras und Moos an den heißen Quellen (Gegensatz zum Eis)
    grass = 0
    for (sx, sy, sr) in ((440, -430, 15), (484, -462, 11), (450, -500, 9)):
        for i in range(22):
            a = rnd.uniform(0, 2 * math.pi)
            d = sr + rnd.uniform(2, 11)
            x, y = sx + math.cos(a) * d, sy + math.sin(a) * d
            prop(rnd.choice(("SM_Grass_Clumps_rbojr_Var1_lod1", "SM_Grass_Clumps_rbojr_Var2_lod1", "SM_Grass_Clumps_rbojr_Var3_lod1")),
                 (x, y, H(x, y) - 0.05), rnd.uniform(0, 360), rnd.uniform(1.0, 1.6), f"Quellgras_{grass}")
            grass += 1
    log(f"{grass} Grasbüschel an den Quellen")

    # Bergwiesen beleben (Thomas 01.12.: „Gegenden weiter machen“): Felsbrocken und Blumenbüschel im Tal unterhalb der Schneegrenze
    def foliage_mesh(path):
        """Pflanzentyp (FoliageType) oder Modell → Modell."""
        a = unreal.load_asset(path)
        if a is None or isinstance(a, unreal.StaticMesh):
            return a
        try:
            return a.get_editor_property("mesh")
        except Exception:
            return None
    FLOWERS = [m for m in (foliage_mesh("/Game/ElderboomVillage/Foliages/SMF_flower_02_04"),
                           foliage_mesh("/Game/ElderboomVillage/Foliages/SMF_flower_05_05")) if m]
    log(f"{len(FLOWERS)} Blumenmodelle")
    boulders = blooms = 0
    for i in range(900):
        if boulders >= 160 and blooms >= 260:
            break
        x, y = rnd.uniform(-560, 560), rnd.uniform(-900, 720)
        z = H(x, y)
        if z > 200 or near_road_or_town(x, y) or not slope_ok(x, y, 3.0) or z < 2.6:
            continue
        if boulders < 160 and rnd.random() < 0.4:
            s = rnd.uniform(0.6, 2.6)
            part(CUBE, M_STONE, (x, y, z + s * 0.25), (rnd.uniform(-20, 20), rnd.uniform(0, 360), rnd.uniform(-20, 20)),
                 (s * rnd.uniform(0.9, 1.5), s, s * rnd.uniform(0.6, 0.9)), f"Wiese_Fels_{boulders}")
            boulders += 1
        elif FLOWERS and blooms < 260:
            for k in range(rnd.randint(2, 5)):
                fx, fy = x + rnd.uniform(-1.5, 1.5), y + rnd.uniform(-1.5, 1.5)
                part(rnd.choice(FLOWERS), None, (fx, fy, H(fx, fy) - 0.05), (0, rnd.uniform(0, 360), 0), (rnd.uniform(0.8, 1.3),) * 3, f"Wiese_Blume_{blooms}_{k}")
            blooms += 1
    log(f"Bergwiesen: {boulders} Felsbrocken, {blooms} Blumenbüschel")

    log("Höhen (m): " + ", ".join(f"({x}, {y}) {H(x, y):.1f}" for x, y in ((250, 800), (250, 740), (30, 600), (-585, 300), (460, 50), (-450, -450), (60, -440))))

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
