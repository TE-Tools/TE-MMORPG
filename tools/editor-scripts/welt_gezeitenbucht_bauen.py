"""
Baut die Karte „Gezeitenbucht“ – Wasser-Startgebiet der Nerai (Stufe 1–8, Aufgabe P2-24; content-data/zones/gezeitenbucht.json):
kompakte Bucht (alles innerhalb von rund 600 m) mit Steilküste im Westen, Sandstrand im Osten, Riffring und Felsinseln,
Gezeitentümpeln, Flussdelta mit Schilf, Grotte in der Westklippe und dem Steinkreis der Gezeiten auf dem Hügel.
In der Mitte die Nerai-Stadt Maelis auf Pfählen und Riff: Hauptplatz mit Muschelbrunnen auf dem Riffplateau, Ringsteg mit
Pfahlhäusern aus Muschelkalk und Treibholz, Brücke zum Strandviertel (Markt, Gasthaus „Zur Muschelschale“, vier Lehrer-Pavillons),
Hafensteg mit Booten (Portalmagierin), Brückenkette zum Leuchtturmfelsen. Das Meer ist eine große Fläche auf 0 m; ringsum eine
unsichtbare Grenze (r = 600 m). PC 2, 05.12.2026.
Koordinaten: x = Unreal-X (Osten), y = Unreal-Y (Norden), Meter; Mitte (0, 0) = Maelis.
Vorher: material_boden_bauen.py (Set „kueste“), material_lethwyn_bauen.py (Flusswasser, Pilzlicht), material_hohemark_bauen.py
(M_Portalis_Farbe), material_gezeitenbucht_bauen.py (Muschelkalk, Treibholz, Riffstein, Meer, Farben).
Protokoll: game/Saved/Rundgang/gezeitenbucht_bauen.log
"""
import math
import os
import random
import unreal

DST_MAP = "/Game/Portalis/Maps/Gezeitenbucht"
GAME_MODE = "/Game/Blueprints/GM_Sandbox.GM_Sandbox_C"
MAT = "/Game/Portalis/Materialien/"
EB = "/Game/ElderboomVillage/Meshes/"
SEED = 1505
UNSICHTBAR = "__unsichtbar__"   # Kennung für unsichtbare Kollisions-Teile (Sperren an den Stegen)
DECK = 2.2            # m – Oberkante aller Stege, Plattformen und des Hauptplatzes
PLAZA = (0.0, -20.0)  # Hauptplatz (Riffplateau)
RING_R = 62.0         # Ringsteg um den Hauptplatz
lines = []
log_path = os.path.join(unreal.Paths.project_saved_dir(), "Rundgang", "gezeitenbucht_bauen.log")


def log(m):
    unreal.log("[Gezeitenbucht] " + m)
    lines.append(m)


assets = unreal.EditorAssetLibrary
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor_sub = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
WB = unreal.PortalisWorldBuilder
rnd = random.Random(SEED)


def H(x, y):
    return WB.gezeitenbucht_height(x, y, SEED)


ROAD = WB.gezeitenbucht_road_distance
COAST = WB.gezeitenbucht_coast_y
RX = WB.gezeitenbucht_river_x


def spawn(cls, loc=(0, 0, 0), pitch=0.0, yaw=0.0, label=None):
    a = actor_sub.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(roll=0.0, pitch=pitch, yaw=yaw))
    if label:
        a.set_actor_label(label)
    return a


def polar(r, deg, c=PLAZA):
    a = math.radians(deg)
    return c[0] + math.cos(a) * r, c[1] + math.sin(a) * r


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

    # ---------------------------------------------------------------------------------
    # Gelände, Meer, Fluss, Grenze, Haine
    # ---------------------------------------------------------------------------------
    s = unreal.PortalisTerrainSettings()
    s.material_path = MAT + "M_Portalis_Kuestenboden.M_Portalis_Kuestenboden"
    s.seed = SEED
    s.components_per_side = 5   # 5 × 254 m ≈ 1,27 km – kompakt (Thomas 05.12.: „nicht ganz so weitläufig“)
    for l in WB.build_gezeitenbucht_terrain(s).splitlines():
        log(l)
    log(WB.build_gezeitenbucht_water(MAT + "M_Portalis_Meer.M_Portalis_Meer", MAT + "M_Portalis_Flusswasser.M_Portalis_Flusswasser", SEED))
    trees = [EB + n for n in ("SM_BlackAlder_Forest_01", "SM_BlackAlder_Field_02", "SM_BlackAlder_Field_04", "SM_BlackAlder_Field_04_PP")]
    log(WB.build_gezeitenbucht_forest(trees, 1600, SEED))

    # Licht: heller, warmer Küstentag, klare Luft, wenig Dunst
    sun = spawn(unreal.DirectionalLight, (0, 0, 50000), pitch=-48.0, yaw=-20.0, label="Sonne")
    sc = sun.get_component_by_class(unreal.DirectionalLightComponent)
    sc.set_editor_property("intensity", 7.5)
    sc.set_editor_property("light_color", unreal.Color(r=255, g=244, b=228, a=255))
    sc.set_editor_property("atmosphere_sun_light", True)
    sc.set_mobility(unreal.ComponentMobility.MOVABLE)
    spawn(unreal.SkyAtmosphere, (0, 0, 0), label="Himmel")
    sky = spawn(unreal.SkyLight, (0, 0, 2000), label="Himmelslicht")
    skc = sky.get_component_by_class(unreal.SkyLightComponent)
    skc.set_editor_property("real_time_capture", True)
    skc.set_mobility(unreal.ComponentMobility.MOVABLE)
    fog = spawn(unreal.ExponentialHeightFog, (0, 0, 0), label="Dunst")
    fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fc.set_editor_property("fog_density", 0.006)
    fc.set_editor_property("fog_height_falloff", 0.2)
    fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.45, 0.6, 0.7, 1.0))
    spawn(unreal.VolumetricCloud, (0, 0, 0), label="Wolken")
    pp = spawn(unreal.PostProcessVolume, (0, 0, 0), label="Nachbearbeitung")
    pp.set_editor_property("unbound", True)

    # ---------------------------------------------------------------------------------
    # Bauteile (Instanz-Gruppen wie in welt_hohemark_bauen.py)
    # ---------------------------------------------------------------------------------
    CUBE = unreal.load_asset("/Engine/BasicShapes/Cube")
    SPHERE = unreal.load_asset("/Engine/BasicShapes/Sphere")
    CYL = unreal.load_asset("/Engine/BasicShapes/Cylinder")
    CONE = unreal.load_asset("/Engine/BasicShapes/Cone")
    M = {}
    for n in ("Dach_Tuerkis", "Koralle", "Sand", "Segeltuch", "Netz", "Korallenlicht", "Perlmutt", "Leuchtfeuer", "Seetang",
              "Boot_Blau", "Boot_Gelb", "Gezeitenrune", "Mauerstein", "Schiefer", "Banner_Gold"):
        M[n] = unreal.load_asset(MAT + "MI_Portalis_" + n)
    for n in ("Muschelkalk", "Treibholz", "Riffstein", "Pilzlicht", "Quellwasser", "Fahne_Tuerkis", "Dunkel", "Tuch"):
        M[n] = unreal.load_asset(MAT + "M_Portalis_" + n)
    missing = [k for k, v in M.items() if v is None]
    if missing:
        log("WARNUNG: Materialien fehlen: " + ", ".join(missing))
        for k in missing:
            M[k] = M.get("Mauerstein") or M.get("Riffstein")
    KB = [unreal.load_asset(f"/Game/Portalis/Blumen/SM_Kitschblume_{c}") for c in ("Rosa", "Blau", "Gelb", "Weiss", "Orange")
          if assets.does_asset_exist(f"/Game/Portalis/Blumen/SM_Kitschblume_{c}")]
    REED = [m for m in (unreal.load_asset(EB + "SM_Grass_Clumps_rbojr_Var1_lod1"), unreal.load_asset(EB + "SM_Grass_Clumps_rbojr_Var2_lod1")) if m]
    groups = {}
    count = {"teile": 0}

    def part(mesh, mat, loc_m, rot=(0, 0, 0), scale=(1, 1, 1), label="Teil", collide=True, far=False):
        small = max(abs(v) for v in scale) < 2.0 and not far   # far=True: Blickfang (Fahnen), nie ausblenden
        cull = (5000.0 if not collide else 9000.0) if small else 0.0
        if mat == UNSICHTBAR:
            key = (mesh.get_path_name(), UNSICHTBAR, True, 0.0)
        else:
            key = (mesh.get_path_name(), mat.get_path_name() if mat else "", collide, cull)
        groups.setdefault(key, []).append(unreal.Transform(unreal.Vector(loc_m[0] * 100, loc_m[1] * 100, loc_m[2] * 100),
                                                           unreal.Rotator(pitch=rot[0], yaw=rot[1], roll=rot[2]), unreal.Vector(*scale)))
        count["teile"] += 1

    def prop(name, loc_m, yaw=0.0, s=1.0, collide=True):
        mesh = unreal.load_asset(EB + name)
        if not mesh:
            log(f"WARNUNG: {name} fehlt")
            return
        part(mesh, None, loc_m, (0, yaw, 0), (s, s, s), name, collide)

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
        part(CUBE, mat, ((p0[0] + p1[0]) / 2, (p0[1] + p1[1]) / 2, (p0[2] + p1[2]) / 2), (pitch, yaw, 0), (L, width, thick), label, collide)

    def local(x, y, yaw_deg, lx, ly):
        a = math.radians(yaw_deg)
        return x + math.cos(a) * lx - math.sin(a) * ly, y + math.sin(a) * lx + math.cos(a) * ly

    def sign(text, loc_m, yaw, size=55.0, color=(255, 236, 190)):
        t = spawn(unreal.TextRenderActor, (loc_m[0] * 100, loc_m[1] * 100, loc_m[2] * 100), yaw=yaw, label="Schild_" + text[:20])
        tc = t.text_render
        tc.set_text(text)
        tc.set_editor_property("world_size", size)
        tc.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)
        tc.set_editor_property("vertical_alignment", unreal.VerticalTextAligment.EVRTA_TEXT_CENTER)
        tc.set_editor_property("text_render_color", unreal.Color(r=color[0], g=color[1], b=color[2], a=255))
        # Holztafel mit zwei Pfosten hinter der Schrift (Thomas 05.12.: „Hafen steht nur in der Luft statt auf einem Schild“)
        fx, fy = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        sx, sy = -fy, fx   # quer zur Blickrichtung
        w = max(1.2, len(text) * size * 0.62 / 100.0 + 0.5)
        h = size * 1.7 / 100.0
        bx, by, bz = loc_m[0] - fx * 0.07, loc_m[1] - fy * 0.07, loc_m[2]
        part(CUBE, M["Treibholz"], (bx, by, bz), (0, yaw, 0), (0.1, w, h), "Schild_Tafel")
        bottom = bz - h / 2
        for s in (-1, 1):
            px, py = bx + sx * s * (w / 2 - 0.12), by + sy * s * (w / 2 - 0.12)
            low = -1.0   # bis in den Grund (auf Stegen verschwindet der Rest unter dem Deck)
            part(CYL, M["Treibholz"], (px, py, (bottom + 0.3 + low) / 2), (0, 0, 0), (0.14, 0.14, bottom + 0.3 - low), "Schild_Pfosten")
        # Rückseite ebenfalls beschriftet
        t2 = spawn(unreal.TextRenderActor, ((bx - fx * 0.07) * 100, (by - fy * 0.07) * 100, bz * 100), yaw=yaw + 180.0, label="Schild_" + text[:20] + "_hinten")
        tc2 = t2.text_render
        tc2.set_text(text)
        tc2.set_editor_property("world_size", size)
        tc2.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_CENTER)
        tc2.set_editor_property("vertical_alignment", unreal.VerticalTextAligment.EVRTA_TEXT_CENTER)
        tc2.set_editor_property("text_render_color", unreal.Color(r=color[0], g=color[1], b=color[2], a=255))

    def spot(x, y, z, slot):
        """Platz für einen Bewohner (PortalisZoneSpawns.cpp stellt dort eine Nerai-Figur hin)."""
        t = spawn(unreal.TargetPoint, (x * 100, y * 100, z * 100 + 20), label=f"Bewohnerplatz_{slot}")
        t.set_editor_property("tags", [unreal.Name("Bewohnerplatz"), unreal.Name(slot)])

    def stilts(x, y, r, n, label, top=DECK):
        """Pfähle aus Treibholz unter einer runden Plattform: vom Meeresgrund bis unter das Deck."""
        for k in range(n):
            px, py = polar(r, 360.0 * k / n + 15, (x, y))
            g = min(H(px, py), 0.0) - 0.6
            part(CYL, M["Treibholz"], (px, py, (g + top - 0.3) / 2), (rnd.uniform(-3, 3), 0, rnd.uniform(-3, 3)), (0.38, 0.38, top - 0.3 - g), f"{label}_Pfahl")

    def walkway(p0, p1, width, label, posts=True, rails=True, gaps=(), gap_w=5.0):
        """Steg aus Treibholz auf Deckhöhe, mit Pfählen alle 6 m und Seilgeländer (ohne Kollision)."""
        z = DECK - 0.15
        beam((p0[0], p0[1], z), (p1[0], p1[1], z), width, 0.3, M["Treibholz"], f"{label}_Steg")
        L = math.hypot(p1[0] - p0[0], p1[1] - p0[1])
        if L < 0.1:
            return
        nx, ny = -(p1[1] - p0[1]) / L, (p1[0] - p0[0]) / L
        steps = max(1, int(L / 6.0))
        for k in range(steps + 1):
            t = k / steps
            cx, cy = p0[0] + (p1[0] - p0[0]) * t, p0[1] + (p1[1] - p0[1]) * t
            for sd in (-1, 1):
                px, py = cx + nx * sd * (width / 2 - 0.15), cy + ny * sd * (width / 2 - 0.15)
                if posts and H(px, py) < DECK - 0.4:
                    g = min(H(px, py), 0.0) - 0.6
                    part(CYL, M["Treibholz"], (px, py, (g + z) / 2), (0, 0, 0), (0.3, 0.3, z - g), f"{label}_Pfahl")
                if rails:
                    part(CYL, M["Treibholz"], (px, py, DECK + 0.5), (0, 0, 0), (0.14, 0.14, 1.0), f"{label}_Pfosten", collide=False)
        ux_, uy_ = (p1[0] - p0[0]) / L, (p1[1] - p0[1]) / L
        # Lücken für abzweigende Stege und Hauszugänge (Abstand entlang des Stegs, ± halbe Lückenbreite)
        # nur Abzweige, die wirklich an diesem Steg liegen (seitlich höchstens Stegbreite + 3 m entfernt)
        cuts = sorted(((gx - p0[0]) * ux_ + (gy - p0[1]) * uy_ for gx, gy in gaps
                       if abs((gx - p0[0]) * nx + (gy - p0[1]) * ny) <= width + 3.0))
        spans, s = [], 0.0
        for c in cuts:
            if c - gap_w / 2 > s:
                spans.append((s, min(c - gap_w / 2, L)))
            s = max(s, c + gap_w / 2)
        if s < L:
            spans.append((s, L))
        for sd in (-1, 1):
            ox, oy = nx * sd * (width / 2 - 0.15), ny * sd * (width / 2 - 0.15)
            # Unsichtbare Wand am Rand (Thomas 05.12.: man lief durch die Stege) – 1,4 m hoch, damit niemand vom Steg fällt.
            # Seil und Wand nur zwischen den Abzweigen: an Lücken endet auch das sichtbare Seil.
            for a_, b_ in spans:
                if b_ - a_ < 0.3:
                    continue
                if rails:
                    q0 = (p0[0] + ux_ * a_ + ox, p0[1] + uy_ * a_ + oy, DECK + 0.95)
                    q1 = (p0[0] + ux_ * b_ + ox, p0[1] + uy_ * b_ + oy, DECK + 0.95)
                    beam(q0, q1, 0.07, 0.07, M["Netz"], f"{label}_Seil", collide=False)
                w0 = (p0[0] + ux_ * a_ + ox, p0[1] + uy_ * a_ + oy, DECK + 0.7)
                w1 = (p0[0] + ux_ * b_ + ox, p0[1] + uy_ * b_ + oy, DECK + 0.7)
                beam(w0, w1, 0.2, 1.4, UNSICHTBAR, f"{label}_Sperre")

    def lantern(x, y, z, label, glow="Korallenlicht"):
        part(CYL, M["Treibholz"], (x, y, z + 1.4), (0, 0, 0), (0.16, 0.16, 2.8), f"{label}_Laternenpfahl")
        part(SPHERE, M[glow], (x, y, z + 2.95), (0, 0, 0), (0.42, 0.42, 0.5), f"{label}_Laterne", collide=False)
        part(CONE, M["Treibholz"], (x, y, z + 3.35), (0, 0, 0), (0.6, 0.6, 0.3), f"{label}_Laternenhut", collide=False)

    def hut(x, y, r, roof, label, door_to=None, floors=1, slot=None):
        """Rundes Pfahlhaus: Plattform auf Pfählen, Wand aus Muschelkalk, Kegeldach, Tür zur Stegseite, leuchtende Fenster."""
        part(CYL, M["Treibholz"], (x, y, DECK - 0.15), (0, 0, 0), (2 * r + 3.0, 2 * r + 3.0, 0.3), f"{label}_Plattform")
        stilts(x, y, r + 1.2, 7, label)
        h = 3.2 * floors
        part(CYL, M["Muschelkalk"], (x, y, DECK + h / 2), (0, 0, 0), (2 * r, 2 * r, h), f"{label}_Wand")
        part(CYL, M["Riffstein"], (x, y, DECK + 0.25), (0, 0, 0), (2 * r + 0.25, 2 * r + 0.25, 0.5), f"{label}_Sockel", collide=False)
        part(CONE, M[roof], (x, y, DECK + h + 1.5), (0, rnd.uniform(0, 90), 0), (2 * r + 2.0, 2 * r + 2.0, 3.0), f"{label}_Dach")
        part(SPHERE, M["Perlmutt"], (x, y, DECK + h + 3.1), (0, 0, 0), (0.5, 0.5, 0.5), f"{label}_Muschelknauf", collide=False)
        door = math.degrees(math.atan2(door_to[1] - y, door_to[0] - x)) if door_to else rnd.uniform(0, 360)
        dx, dy = polar(r + 0.05, door, (x, y))
        part(CUBE, M["Treibholz"], (dx, dy, DECK + 1.1), (0, door, 0), (0.12, 1.2, 2.2), f"{label}_Tuer", collide=False)
        part(CUBE, M["Koralle"], (dx, dy, DECK + 2.35), (0, door, 0), (0.16, 1.5, 0.2), f"{label}_Tuersturz", collide=False)
        for f in range(floors):
            for wa in (door + 70, door - 70, door + 160):
                wx, wy = polar(r + 0.05, wa, (x, y))
                part(CUBE, M["Pilzlicht"], (wx, wy, DECK + 1.7 + f * 3.2), (0, wa, 0), (0.08, 0.8, 0.9), f"{label}_Fenster", collide=False)
                part(CUBE, M["Treibholz"], (wx, wy, DECK + 1.7 + f * 3.2), (0, wa, 0), (0.1, 0.06, 1.0), f"{label}_Sprosse", collide=False)
        # vor der Tür: Fass, Netz an zwei Stangen oder Blumen
        bx, by = polar(r + 1.0, door + 35, (x, y))
        prop("SM_Wooden_Barrel_uc2ichvqx_lod3", (bx, by, DECK), rnd.uniform(0, 360), 0.9)
        if KB and rnd.random() < 0.7:
            fx, fy = polar(r + 0.9, door - 35, (x, y))
            part(CYL, M["Koralle"], (fx, fy, DECK + 0.25), (0, 0, 0), (0.6, 0.6, 0.5), f"{label}_Blumentopf", collide=False)
            part(rnd.choice(KB), None, (fx, fy, DECK + 0.5), (0, rnd.uniform(0, 360), 0), (0.9, 0.9, 0.9), f"{label}_Blumen", collide=False)
        if slot:
            sx, sy = polar(r + 1.2, door, (x, y))
            spot(sx, sy, DECK, slot)
        return door

    def boat(x, y, yaw, color, label, sail=True, z=0.05):
        """Kleines Fischerboot: Rumpf, Planke, Mast, Segel."""
        part(SPHERE, M[color], (x, y, z), (0, yaw, 0), (6.0, 1.9, 1.1), f"{label}_Rumpf", collide=False)
        part(CUBE, M["Treibholz"], (x, y, z + 0.5), (0, yaw, 0), (4.6, 1.4, 0.08), f"{label}_Deck", collide=False)
        if sail:
            part(CYL, M["Treibholz"], (x, y, z + 3.0), (0, 0, 0), (0.14, 0.14, 5.0), f"{label}_Mast", collide=False)
            sx, sy = local(x, y, yaw, -0.9, 0)
            part(CUBE, M["Segeltuch"], (sx, sy, z + 3.2), (0, yaw, 0), (1.7, 0.04, 3.4), f"{label}_Segel", collide=False)

    def net_rack(x, y, z, yaw, label):
        for sd in (-1.6, 1.6):
            px, py = local(x, y, yaw, 0, sd)
            part(CYL, M["Treibholz"], (px, py, z + 1.1), (0, 0, 0), (0.15, 0.15, 2.2), f"{label}_Stange", collide=False)
        part(CUBE, M["Netz"], (x, y, z + 1.4), (0, yaw, 4), (0.03, 3.2, 1.5), f"{label}_Netz", collide=False)
        part(CUBE, M["Treibholz"], (x, y, z + 2.2), (0, yaw, 0), (0.12, 3.6, 0.12), f"{label}_Querholz", collide=False)

    # ---------------------------------------------------------------------------------
    # Maelis: Hauptplatz auf dem Riffplateau
    # ---------------------------------------------------------------------------------
    PX, PY = PLAZA
    part(CYL, M["Riffstein"], (PX, PY, DECK - 0.35), (0, 0, 0), (60.0, 60.0, 0.7), "Platz_Boden")
    part(CYL, M["Dach_Tuerkis"], (PX, PY, DECK + 0.005), (0, 0, 0), (40.0, 40.0, 0.02), "Platz_Mosaikring", collide=False)
    part(CYL, M["Riffstein"], (PX, PY, DECK + 0.012), (0, 0, 0), (37.0, 37.0, 0.02), "Platz_Mosaikinnen", collide=False)
    part(CYL, M["Perlmutt"], (PX, PY, DECK + 0.02), (0, 0, 0), (22.0, 22.0, 0.02), "Platz_Perlmuttring", collide=False)
    part(CYL, M["Riffstein"], (PX, PY, DECK + 0.028), (0, 0, 0), (19.0, 19.0, 0.02), "Platz_Mitte", collide=False)
    for k in range(16):   # Strahlen aus Koralle im Mosaik
        a = 360.0 * k / 16
        p0 = polar(10.5, a)
        p1 = polar(19.5, a)
        beam((p0[0], p0[1], DECK + 0.035), (p1[0], p1[1], DECK + 0.035), 0.5, 0.02, M["Koralle"], "Platz_Strahl", collide=False)
    # Muschelbrunnen: Becken aus Riffstein, Wasser, Muschel in der Mitte mit leuchtender Perle, Wasserstrahl
    part(CYL, M["Riffstein"], (PX, PY, DECK + 0.4), (0, 0, 0), (9.0, 9.0, 0.8), "Brunnen_Becken")
    part(CYL, M["Quellwasser"], (PX, PY, DECK + 0.78), (0, 0, 0), (8.2, 8.2, 0.04), "Brunnen_Wasser", collide=False)
    part(CYL, M["Riffstein"], (PX, PY, DECK + 1.3), (0, 0, 0), (1.6, 1.6, 2.2), "Brunnen_Saeule")
    part(SPHERE, M["Perlmutt"], (PX, PY, DECK + 2.6), (0, 0, 0), (3.2, 3.2, 1.2), "Brunnen_Muschel")
    for k in range(7):   # Rippen der Muschel
        a = 360.0 * k / 7
        rx, ry = polar(0.9, a)
        part(SPHERE, M["Koralle"], (rx, ry, DECK + 2.9), (0, a, 25), (1.6, 0.22, 0.6), "Brunnen_Rippe", collide=False)
    part(SPHERE, M["Korallenlicht"], (PX, PY, DECK + 3.4), (0, 0, 0), (0.9, 0.9, 0.9), "Brunnen_Perle", collide=False)
    part(CYL, M["Quellwasser"], (PX, PY, DECK + 4.6), (0, 0, 0), (0.25, 0.25, 2.2), "Brunnen_Strahl", collide=False)
    light((PX, PY, DECK + 4.5), (140, 220, 255), 2500.0, 2200.0, "Brunnen_Licht")
    # Bänke, Fahnen, Blumen und Laternen um den Platz
    for k in range(8):
        a = 22.5 + 45.0 * k
        bx, by = polar(9.0, a)
        prop("SM_Old_Wooden_Bench_udlufetqx_lod3", (bx, by, DECK), a + 90, 1.0)
    for k in range(6):
        a = 15.0 + 60.0 * k   # nicht bei 90°: dort stünde ein Mast direkt hinter der Startkamera
        fx, fy = polar(26.5, a)
        part(CYL, M["Treibholz"], (fx, fy, DECK + 4.0), (0, 0, 0), (0.22, 0.22, 8.0), "Platz_Fahnenmast")
        # Bunte Fahnen (Thomas 05.12.: „Flaggen etwas bunter“): je Mast eine andere Farbe, darunter ein Wimpel in Gegenfarbe
        FLAG_COLS = ("Koralle", "Boot_Gelb", "Fahne_Tuerkis", "Boot_Blau", "Banner_Gold", "Gezeitenrune")
        PENNANT_COLS = ("Boot_Gelb", "Koralle", "Boot_Gelb", "Koralle", "Fahne_Tuerkis", "Boot_Gelb")
        part(CUBE, M[FLAG_COLS[k]], (fx + 0.9, fy, DECK + 7.0), (0, rnd.uniform(-20, 20), 0), (1.6, 0.06, 1.1), "Platz_Fahne", collide=False, far=True)
        part(CONE, M[PENNANT_COLS[k]], (fx + 0.6, fy, DECK + 5.7), (-90, 0, 0), (0.5, 0.05, 1.2), "Platz_Wimpel", collide=False, far=True)
        lantern(*polar(24.0, a + 30.0), DECK, "Platz")
        if KB:
            for q in range(3):
                gx, gy = polar(27.5, a + 8 + q * 3)
                part(CYL, M["Koralle"], (gx, gy, DECK + 0.3), (0, 0, 0), (0.8, 0.8, 0.6), "Platz_Blumentopf", collide=False)
                part(rnd.choice(KB), None, (gx, gy, DECK + 0.6), (0, rnd.uniform(0, 360), 0), (1.1, 1.1, 1.1), "Platz_Blumen", collide=False)
    # Ältestensitz im Süden: Muschellehne
    ex, ey = polar(15.0, -90)
    part(CUBE, M["Riffstein"], (ex, ey, DECK + 0.3), (0, 0, 0), (3.0, 1.2, 0.6), "Aeltestensitz_Stufe")
    part(SPHERE, M["Perlmutt"], (ex, ey - 0.6, DECK + 1.8), (0, 0, 0), (3.2, 0.5, 3.0), "Aeltestensitz_Muschel", collide=False)
    light((ex, ey + 1.5, DECK + 3.0), (255, 225, 180), 2500.0, 900.0, "Aeltestensitz_Licht")
    log("Hauptplatz mit Muschelbrunnen, Bänken, Fahnen und Ältestensitz")

    # ---------------------------------------------------------------------------------
    # Ringsteg, Stege zum Platz, Pfahlhäuser
    # ---------------------------------------------------------------------------------
    n_ring = 40
    # Speichen zum Platz: Norden (Brücke zum Strand), Osten, Westen, Hafen (−54°), Leuchtturm (−136°)
    SPOKES = (90.0, 0.0, 180.0, -54.0, -136.0)
    RING_JOINTS = [polar(RING_R, a) for a in SPOKES + (15, 50, 135, 165, 260, 340) + (5, 32, 122, 150, 180, 200, 250, 278, 325)]
    for k in range(n_ring):
        a0, a1 = 360.0 * k / n_ring, 360.0 * (k + 1) / n_ring
        walkway(polar(RING_R, a0), polar(RING_R, a1), 3.2, "Ringsteg", posts=True, rails=(k % 2 == 0), gaps=RING_JOINTS, gap_w=6.0)
    for a in SPOKES:
        walkway(polar(29.0, a), polar(RING_R, a), 4.0, f"Speiche_{int(a)}", gaps=[polar(RING_R, a)], gap_w=4.4)
    for k in range(8):
        lantern(*polar(RING_R + 1.9, 22.5 + 45 * k), DECK, "Ringsteg")
    for k in range(4):
        light((*polar(RING_R, 45 + 90 * k), DECK + 3.5), (150, 225, 255), 3000.0, 1600.0, f"Ringsteg_Licht{k}")

    houses = 0
    residents = ("Haus_Fischer", "Haus_Fischerin", "Haus_Netzflickerin", "Haus_Muschelsammler", "Haus_Grossmutter", "Haus_Bootsbauer")
    inner = (15, 50, 135, 165, 260, 340)
    outer = (5, 32, 122, 150, 180, 200, 250, 278, 325)
    roofs = ("Dach_Tuerkis", "Koralle", "Boot_Gelb", "Dach_Tuerkis", "Koralle")
    for k, a in enumerate(inner):
        x, y = polar(49.0, a)
        rx_, ry_ = polar(RING_R - 1.6, a)
        hut(x, y, 4.2, roofs[k % len(roofs)], f"Pfahlhaus{houses}", door_to=(rx_, ry_), floors=1 + (k % 3 == 0),
            slot=residents[k] if k < len(residents) else None)
        walkway(polar(54.6, a), polar(RING_R - 1.6, a), 2.2, f"Pfahlhaus{houses}_Zugang", rails=False)
        houses += 1
    for k, a in enumerate(outer):
        x, y = polar(76.0, a)
        rx_, ry_ = polar(RING_R + 1.6, a)
        hut(x, y, rnd.uniform(4.0, 5.0), roofs[(k + 2) % len(roofs)], f"Pfahlhaus{houses}", door_to=(rx_, ry_), floors=1 + (k % 4 == 1))
        walkway(polar(RING_R + 1.6, a), polar(69.8, a), 2.2, f"Pfahlhaus{houses}_Zugang", rails=False)
        houses += 1
    # Netze zum Trocknen auf den Plattformen der äußeren Häuser
    for k, a in enumerate(outer[::2]):
        x, y = polar(84.5, a + 4)
        part(CYL, M["Treibholz"], (x, y, DECK - 0.15), (0, 0, 0), (5.0, 5.0, 0.3), "Netzplattform")
        stilts(x, y, 2.2, 4, "Netzplattform")
        net_rack(x, y, DECK, a + 90, f"Netzgestell{k}")
    log(f"Ringsteg (r = {RING_R:.0f} m), 5 Speichen, {houses} Pfahlhäuser")

    # ---------------------------------------------------------------------------------
    # Brücke zum Strandviertel und Strandviertel (Markt, Gasthaus, Lehrer)
    # ---------------------------------------------------------------------------------
    walkway((0.0, RING_R + PY), (0.0, 66.0), 4.0, "Nordbruecke", gaps=[(0.0, RING_R + PY)], gap_w=4.4)
    # Tor am Strand: zwei Pfeiler aus Riffstein, Bogen, Schild „Maelis“
    for sd in (-1, 1):
        part(CYL, M["Riffstein"], (sd * 3.4, 64.0, H(sd * 3.4, 64.0) + 2.8), (0, 0, 0), (1.1, 1.1, 5.6), "Tor_Pfeiler")
        part(SPHERE, M["Korallenlicht"], (sd * 3.4, 64.0, H(sd * 3.4, 64.0) + 5.9), (0, 0, 0), (0.7, 0.7, 0.7), "Tor_Perle", collide=False)
    gz = H(0.0, 64.0)
    part(CUBE, M["Riffstein"], (0.0, 64.0, gz + 5.5), (0, 0, 0), (8.2, 0.9, 0.7), "Tor_Bogen", collide=False)
    part(CUBE, M["Dach_Tuerkis"], (0.0, 64.0, gz + 6.1), (0, 0, 0), (8.8, 1.3, 0.25), "Tor_Dach", collide=False)
    sign("Maelis", (0.0, 63.4, gz + 6.6), -90.0, 90.0, (255, 245, 215))
    light((0.0, 62.0, gz + 4.5), (255, 220, 170), 1000.0, 1200.0, "Tor_Licht")

    def house(x, y, yaw, w, d, label, roof="Dach_Tuerkis", floors=1):
        """Strandhaus aus Muschelkalk: Tür zur Straße (lokal −x), Satteldach, Fenster, Treibholz-Ecken."""
        z = min(H(*local(x, y, yaw, -d / 2, -w / 2)), H(*local(x, y, yaw, d / 2, w / 2)), H(x, y)) - 0.3
        fh = 3.2
        part(CUBE, M["Riffstein"], (x, y, z + 0.3), (0, yaw, 0), (d + 0.5, w + 0.5, 0.6), f"{label}_Sockel")
        part(CUBE, M["Muschelkalk"], (x, y, z + floors * fh / 2), (0, yaw, 0), (d, w, floors * fh), f"{label}_Wand")
        for sx in (-1, 1):
            for sy in (-1, 1):
                px, py = local(x, y, yaw, sx * d / 2, sy * w / 2)
                part(CUBE, M["Treibholz"], (px, py, z + floors * fh / 2), (0, yaw, 0), (0.3, 0.3, floors * fh), f"{label}_Ecke", collide=False)
        for f in range(floors):
            for sx in (-1, 1):
                for ly in (-w / 3, w / 3):
                    px, py = local(x, y, yaw, sx * (d / 2 + 0.04), ly)
                    part(CUBE, M["Pilzlicht"], (px, py, z + 1.7 + f * fh), (0, yaw, 0), (0.06, 0.9, 1.0), f"{label}_Fenster", collide=False)
                    part(CUBE, M["Boot_Blau"], (px, py, z + 1.7 + f * fh), (0, yaw, 0), (0.1, 1.3, 0.12), f"{label}_Laden", collide=False)
        px, py = local(x, y, yaw, -d / 2 - 0.06, 0)
        part(CUBE, M["Treibholz"], (px, py, z + 1.1), (0, yaw, 0), (0.08, 1.3, 2.2), f"{label}_Tuer", collide=False)
        part(CUBE, M["Koralle"], (px, py, z + 2.35), (0, yaw, 0), (0.14, 1.7, 0.22), f"{label}_Tuersturz", collide=False)
        top = z + floors * fh
        span = w / 2 + 0.6
        part(CUBE, M["Muschelkalk"], (x, y, top), (0, yaw, 45), (d, w / math.sqrt(2), w / math.sqrt(2)), f"{label}_Giebel")
        for sy in (-1, 1):
            cx, cy = local(x, y, yaw, 0, sy * span / 2 * 0.98)
            part(CUBE, M[roof], (cx, cy, top + span / 2 * 0.98 + 0.05), (0, yaw, sy * 45), (d + 0.9, span * math.sqrt(2) * 0.72, 0.22), f"{label}_Dach")
        part(CUBE, M["Treibholz"], (x, y, top + w / 2 + 0.15), (0, yaw, 0), (d + 0.9, 0.25, 0.25), f"{label}_First")
        return z

    # Gasthaus „Zur Muschelschale“ (Wirtin) im Westen des Strandviertels, Tür nach Osten zur Gasse
    gx, gy = -30.0, 88.0
    gzh = house(gx, gy, 180.0, 14.0, 10.0, "Gasthaus", roof="Koralle", floors=2)
    sign("Zur Muschelschale", (gx + 5.4, gy, gzh + 3.4), 0.0, 55.0, (255, 215, 120))
    light((gx + 7.0, gy, gzh + 3.0), (255, 200, 140), 3500.0, 1300.0, "Gasthaus_Licht")
    for k in range(3):
        prop("SM_Wooden_Barrel_uc2ichvqx_lod3", (gx + 6.2, gy - 5 + k * 1.1, H(gx + 6.2, gy - 5 + k * 1.1)), rnd.uniform(0, 360), 1.0)
    prop("SM_Old_Wooden_Bench_udlufetqx_lod3", (gx + 7.0, gy + 4.0, H(gx + 7.0, gy + 4.0)), 90.0, 1.0)
    # Markt im Osten des Strandviertels: Stände mit Segeltuch- und Korallendächern um eine Feuerstelle
    MX, MY = 26.0, 84.0
    mz = H(MX, MY)
    prop("SM_Campfire_uenpfeifa_lod3_Var1", (MX, MY, mz), 0.0, 1.0)
    light((MX, MY, mz + 1.5), (255, 160, 80), 2500.0, 1400.0, "Markt_Feuer")
    stall_cols = ("Segeltuch", "Koralle", "Dach_Tuerkis", "Boot_Gelb")
    for k in range(7):
        a = 360.0 * k / 7 + 10
        sx, sy = polar(11.0, a, (MX, MY))
        if 230 < (a % 360) < 290:
            continue   # Zugang von der Brücke
        sz = H(sx, sy)
        yaw = a + 180
        for dx, dy in ((1.2, 1.8), (1.2, -1.8), (-1.2, 1.8), (-1.2, -1.8)):
            px, py = local(sx, sy, yaw, dx, dy)
            part(CYL, M["Treibholz"], (px, py, sz + 1.25), (0, 0, 0), (0.15, 0.15, 2.5), "Markt_Pfosten")
        part(CUBE, M[stall_cols[k % 4]], (sx, sy, sz + 2.6), (10, yaw, 0), (3.0, 4.2, 0.08), "Markt_Dach", collide=False)
        px, py = local(sx, sy, yaw, -0.8, 0)
        part(CUBE, M["Treibholz"], (px, py, sz + 0.5), (0, yaw, 0), (0.9, 3.4, 1.0), "Markt_Theke")
        for q in range(3):
            gx2, gy2 = local(sx, sy, yaw, -0.8, (q - 1) * 1.0)
            part(CYL, M["Treibholz"], (gx2, gy2, sz + 1.12), (0, 0, 0), (0.5, 0.5, 0.25), "Markt_Korb", collide=False)
            part(SPHERE, M[rnd.choice(("Koralle", "Perlmutt", "Seetang", "Boot_Gelb"))], (gx2, gy2, sz + 1.27), (0, 0, 0), (0.42, 0.42, 0.18), "Markt_Ware", collide=False)
    # Weitere Strandhäuser entlang der Gasse nach Norden
    for k, (hx, hy, yaw) in enumerate(((-52.0, 76.0, 0.0), (-50.0, 104.0, 0.0), (52.0, 78.0, 180.0), (54.0, 104.0, 180.0), (-14.0, 118.0, -90.0), (16.0, 120.0, -90.0))):
        house(hx, hy, yaw, rnd.uniform(8.0, 10.0), rnd.uniform(7.0, 8.0), f"Strandhaus{k}", roof=roofs[k % len(roofs)], floors=1 + (k % 2))
    # Vier Lehrer-Pavillons (je Skillung): Säulen, Kuppeldach, Schild mit dem Namen der Nerai-Skillung
    TEACH = (("Gezeitenwächter", -40.0, 100.0, "Dach_Tuerkis"), ("Wellenklinge", -14.0, 100.0, "Koralle"),
             ("Flutrufer", 14.0, 100.0, "Boot_Blau"), ("Quellheiler", 40.0, 100.0, "Seetang"))
    for name, tx, ty, col in TEACH:
        tz = H(tx, ty)
        part(CYL, M["Riffstein"], (tx, ty, tz + 0.2), (0, 0, 0), (7.5, 7.5, 0.4), f"Lehrer_{name}_Boden")
        for k in range(6):
            cx, cy = polar(3.3, 60 * k, (tx, ty))
            part(CYL, M["Muschelkalk"], (cx, cy, tz + 2.0), (0, 0, 0), (0.45, 0.45, 3.6), f"Lehrer_{name}_Saeule")
        part(SPHERE, M[col], (tx, ty, tz + 3.8), (0, 0, 0), (8.0, 8.0, 3.2), f"Lehrer_{name}_Kuppel")
        part(SPHERE, M["Perlmutt"], (tx, ty, tz + 5.5), (0, 0, 0), (0.6, 0.6, 0.6), f"Lehrer_{name}_Knauf", collide=False)
        sign(name, (tx, ty - 4.0, tz + 2.7), 90.0, 40.0, (240, 250, 255))
    light((0.0, 100.0, H(0, 100) + 4.0), (220, 240, 255), 900.0, 2600.0, "Lehrer_Licht")
    # Wache am Nordweg: Wachturm aus Treibholz mit Türkisfahne
    tx, ty = 8.0, 135.0
    tz = H(tx, ty)
    for dx, dy in ((-1.6, -1.6), (-1.6, 1.6), (1.6, -1.6), (1.6, 1.6)):
        part(CYL, M["Treibholz"], (tx + dx, ty + dy, tz + 3.5), (0, 0, 0), (0.35, 0.35, 7.0), "Wache_Turmbein")
    part(CUBE, M["Treibholz"], (tx, ty, tz + 6.9), (0, 0, 0), (4.0, 4.0, 0.25), "Wache_Turmboden")
    part(CONE, M["Dach_Tuerkis"], (tx, ty, tz + 9.0), (0, 45, 0), (5.2, 5.2, 2.6), "Wache_Turmdach")
    part(CUBE, M["Fahne_Tuerkis"], (tx + 2.1, ty, tz + 5.6), (0, 0, 0), (0.05, 1.2, 2.0), "Wache_Banner", collide=False)
    # Boote am Oststrand, Netzgestelle, Schilf und Blumen in den Dünen
    for k in range(6):
        bx = 80.0 + k * 14.0
        by = COAST(bx) + rnd.uniform(3.0, 8.0)
        boat(bx, by, rnd.uniform(70, 110), "Boot_Blau" if k % 2 else "Boot_Gelb", f"Strandboot{k}", sail=False, z=H(bx, by) + 0.3)
    for k in range(5):
        nx_ = 95.0 + k * 17.0
        ny_ = COAST(nx_) + 16.0
        net_rack(nx_, ny_, H(nx_, ny_), rnd.uniform(0, 30), f"Strandnetz{k}")
    n_dune = 0
    for k in range(140):
        x = rnd.uniform(-180.0, 420.0)
        y = COAST(x) + rnd.uniform(10.0, 60.0)
        if ROAD(x, y) < 5.0 or (abs(x) < 62.0 and y < 125.0) or abs(x - RX(y)) < 18.0:
            continue
        z = H(x, y)
        if z < 0.4 or z > 14.0:
            continue
        if REED and rnd.random() < 0.6:
            part(rnd.choice(REED), None, (x, y, z), (0, rnd.uniform(0, 360), 0), (1.3, 1.3, 1.6), "Duenengras", collide=False)
        elif KB:
            part(rnd.choice(KB), None, (x, y, z), (0, rnd.uniform(0, 360), 0), (1.0, 1.0, 1.0), "Duenenblume", collide=False)
        n_dune += 1
    log(f"Nordbrücke mit Tor, Gasthaus „Zur Muschelschale“, Markt, 6 Strandhäuser, 4 Lehrer-Pavillons, Wachturm, {n_dune} Dünenpflanzen")

    # ---------------------------------------------------------------------------------
    # Hafen: Steg nach Südosten mit T-Kopf, Boote, Platz der Portalmagierin
    # ---------------------------------------------------------------------------------
    HA = -54.0
    walkway(polar(RING_R, HA), polar(114.0, HA), 4.5, "Hafensteg", gaps=[polar(RING_R, HA), polar(114.0, HA)], gap_w=6.0)
    hx0, hy0 = polar(114.0, HA)
    walkway(polar(16.0, HA + 90, (hx0, hy0)), polar(16.0, HA - 90, (hx0, hy0)), 5.0, "Hafenkopf", gaps=[(hx0, hy0)], gap_w=5.0)
    for k in range(4):
        d = 74.0 + k * 11.0
        for sd in (-1, 1):
            bx, by = polar(d, HA)
            bx, by = local(bx, by, HA, 0, sd * 5.8)
            boat(bx, by, HA + rnd.uniform(-6, 6), ("Boot_Blau", "Boot_Gelb", "Koralle")[(k + sd) % 3], f"Hafenboot{k}_{sd}")
    for k in range(6):
        bx, by = polar(88.0 + k * 6.0, HA)
        bx, by = local(bx, by, HA, 0, 2.6)
        part(CYL, M["Treibholz"], (bx, by, DECK + 0.35), (0, 0, 0), (0.35, 0.35, 0.7), "Hafen_Poller", collide=False)
    for k in range(6):
        prop("SM_Wooden_Barrel_uc2ichvqx_lod3", (*local(*polar(80.0 + k * 1.2, HA), HA, 0, -1.6), DECK), rnd.uniform(0, 360), 0.95)
    # Platz der Portalmagierin am Ende des Stegs: Muschelsockel mit Gezeitenrunen
    mx_, my_ = polar(110.0, HA)
    part(CYL, M["Riffstein"], (mx_, my_, DECK + 0.1), (0, 0, 0), (4.5, 4.5, 0.2), "Portalplatz_Sockel")
    part(CYL, M["Gezeitenrune"], (mx_, my_, DECK + 0.21), (0, 0, 0), (3.8, 3.8, 0.02), "Portalplatz_Runen", collide=False)
    for sd in (-1, 1):
        px, py = local(*polar(115.5, HA), HA, 0, sd * 3.0)
        part(CYL, M["Riffstein"], (px, py, DECK + 2.0), (0, 0, 0), (0.8, 0.8, 4.0), "Portalplatz_Pfeiler")
        part(SPHERE, M["Gezeitenrune"], (px, py, DECK + 4.3), (0, 0, 0), (0.7, 0.7, 0.7), "Portalplatz_Leuchtperle", collide=False)
    light((mx_, my_, DECK + 4.0), (120, 210, 255), 2000.0, 1600.0, "Portalplatz_Licht")
    lantern(*local(*polar(96.0, HA), HA, 0, -2.4), DECK, "Hafen")
    lantern(*local(*polar(96.0, HA), HA, 0, 2.4), DECK, "Hafen")
    sign("Hafen", (*local(*polar(RING_R + 3.0, HA), HA, 0, 2.6), DECK + 2.2), HA + 90.0, 45.0)
    # Bojen in der Lagune
    for k in range(14):
        bx, by = polar(rnd.uniform(95.0, 220.0), rnd.uniform(-160.0, -20.0))
        part(SPHERE, M["Koralle" if k % 2 else "Boot_Gelb"], (bx, by, 0.15), (0, 0, 0), (0.7, 0.7, 0.7), "Boje", collide=False)
    log(f"Hafensteg nach Südosten ({114 - RING_R:.0f} m) mit T-Kopf, 8 Booten, Platz der Portalmagierin bei ({mx_:.1f}, {my_:.1f})")

    # ---------------------------------------------------------------------------------
    # Brückenkette zum Leuchtturmfelsen und Leuchtturm
    # ---------------------------------------------------------------------------------
    LH = (-150.0, -140.0)
    LA = -136.0
    b0 = polar(RING_R, LA)
    dx, dy = LH[0] - b0[0], LH[1] - b0[1]
    dist = math.hypot(dx, dy)
    ux, uy = dx / dist, dy / dist
    end_d = dist - 22.0
    seg = 0
    d0 = 0.0
    while d0 < end_d - 0.5:   # Abschnitte zu 12 m, jeder mit eigenem Pfahljoch – sieht nach Brückenkette aus
        d1 = min(d0 + 12.0, end_d)
        walkway((b0[0] + ux * d0, b0[1] + uy * d0), (b0[0] + ux * d1, b0[1] + uy * d1), 3.4, f"Leuchtturmbruecke{seg}", rails=True, gaps=[b0] if seg == 0 else ())
        seg += 1
        d0 = d1
    be = (b0[0] + ux * end_d, b0[1] + uy * end_d)
    top_d = dist - 9.0
    tp = (b0[0] + ux * top_d, b0[1] + uy * top_d)
    tz = H(*tp) + 0.25
    beam((be[0], be[1], DECK - 0.15), (tp[0], tp[1], tz - 0.15), 3.0, 0.3, M["Treibholz"], "Leuchtturm_Rampe")
    for k in range(9):   # Trittleisten auf der Rampe
        t = (k + 0.5) / 9
        cx, cy = be[0] + (tp[0] - be[0]) * t, be[1] + (tp[1] - be[1]) * t
        cz = DECK + (tz - DECK) * t
        part(CUBE, M["Treibholz"], (cx, cy, cz + 0.02), (0, math.degrees(math.atan2(uy, ux)), 0), (0.2, 3.0, 0.1), "Leuchtturm_Leiste", collide=False)
    lz = H(*LH)
    part(CYL, M["Riffstein"], (LH[0], LH[1], lz + 1.0), (0, 0, 0), (9.0, 9.0, 2.6), "Leuchtturm_Sockel")
    for k, (dia, z0, h) in enumerate(((6.4, 2.2, 6.0), (5.6, 8.2, 6.0), (4.8, 14.2, 6.0))):
        part(CYL, M["Muschelkalk"], (LH[0], LH[1], lz + z0 + h / 2), (0, 0, 0), (dia, dia, h), f"Leuchtturm_Schaft{k}")
        part(CYL, M["Koralle"], (LH[0], LH[1], lz + z0 + h - 0.6), (0, 0, 0), (dia + 0.12, dia + 0.12, 1.0), f"Leuchtturm_Ring{k}", collide=False)
    part(CYL, M["Riffstein"], (LH[0], LH[1], lz + 20.35), (0, 0, 0), (7.0, 7.0, 0.3), "Leuchtturm_Galerie")
    for k in range(12):
        gx_, gy_ = polar(3.4, 30 * k, LH)
        part(CYL, M["Treibholz"], (gx_, gy_, lz + 21.0), (0, 0, 0), (0.12, 0.12, 1.0), "Leuchtturm_Gelaender", collide=False)
    part(CYL, M["Leuchtfeuer"], (LH[0], LH[1], lz + 22.0), (0, 0, 0), (3.4, 3.4, 3.0), "Leuchtturm_Laterne", collide=False)
    part(CONE, M["Dach_Tuerkis"], (LH[0], LH[1], lz + 24.6), (0, 0, 0), (4.6, 4.6, 2.4), "Leuchtturm_Dach")
    part(SPHERE, M["Perlmutt"], (LH[0], LH[1], lz + 26.0), (0, 0, 0), (0.6, 0.6, 0.6), "Leuchtturm_Knauf", collide=False)
    door = math.degrees(math.atan2(-uy, -ux))
    ddx, ddy = polar(3.25, door, LH)
    part(CUBE, M["Treibholz"], (ddx, ddy, lz + 3.3), (0, door, 0), (0.12, 1.4, 2.4), "Leuchtturm_Tuer", collide=False)
    light((LH[0], LH[1], lz + 22.0), (255, 215, 150), 60000.0, 9000.0, "Leuchtfeuer")
    light((ddx, ddy, lz + 4.8), (255, 220, 170), 2000.0, 800.0, "Leuchtturm_Tuerlicht")
    log(f"Leuchtturm auf dem Felsen ({lz:.1f} m, Feuer auf {lz + 22:.1f} m), Brückenkette {seg} Abschnitte, Rampe hinauf")

    # ---------------------------------------------------------------------------------
    # Lagune: Korallen, Seetang, Felsen; Strand- und Klippenfelsen
    # ---------------------------------------------------------------------------------
    n_cor = 0
    for k in range(700):
        r = rnd.uniform(70.0, 480.0)
        x, y = polar(r, rnd.uniform(0.0, 360.0), (0.0, 0.0))
        z = H(x, y)
        if z > -0.3 or z < -3.0 or y > COAST(x) - 2.0:
            continue
        kind = rnd.random()
        if kind < 0.35:
            part(CONE, M["Koralle"], (x, y, z + 0.3), (rnd.uniform(-15, 15), 0, rnd.uniform(-15, 15)), (0.5, 0.5, rnd.uniform(0.6, 1.2)), "Koralle_Kegel", collide=False)
        elif kind < 0.55:
            part(SPHERE, M["Korallenlicht"], (x, y, z + 0.15), (0, 0, 0), (rnd.uniform(0.4, 0.8),) * 2 + (0.4,), "Koralle_Leuchtknolle", collide=False)
        elif kind < 0.8:
            for q in range(3):
                part(CYL, M["Seetang"], (x + rnd.uniform(-0.6, 0.6), y + rnd.uniform(-0.6, 0.6), z + 0.6), (rnd.uniform(-12, 12), 0, rnd.uniform(-12, 12)), (0.12, 0.12, rnd.uniform(0.9, 1.8)), "Seetang", collide=False)
        else:
            sc_ = rnd.uniform(0.8, 2.2)
            part(SPHERE, M["Mauerstein"], (x, y, z + 0.2), (rnd.uniform(0, 30), rnd.uniform(0, 360), 0), (sc_ * 1.3, sc_, sc_ * 0.6), "Riff_Fels", collide=False)
        n_cor += 1
    n_rock = 0
    for k in range(260):
        x = rnd.uniform(-560.0, 560.0)
        y = COAST(x) + rnd.uniform(-6.0, 10.0)
        if abs(x) < 70.0 or ROAD(x, y) < 6.0:
            continue
        z = H(x, y)
        sc_ = rnd.uniform(1.0, 3.5) * (1.8 if x < -200.0 else 1.0)
        part(SPHERE, M["Mauerstein"], (x, y, z + sc_ * 0.15), (rnd.uniform(0, 30), rnd.uniform(0, 360), rnd.uniform(0, 30)), (sc_ * 1.2, sc_, sc_ * 0.7), "Kuestenfels")
        n_rock += 1
    log(f"Lagune: {n_cor} Korallen, Seetang und Riffsteine; {n_rock} Küstenfelsen")

    # ---------------------------------------------------------------------------------
    # Gezeitentümpel (−215, 75): Seesterne, Anemonen, flache Steine
    # ---------------------------------------------------------------------------------
    TP = (-215.0, 75.0)
    for k in range(90):
        x, y = polar(rnd.uniform(0.0, 38.0), rnd.uniform(0.0, 360.0), TP)
        z = H(x, y)
        kind = rnd.random()
        if kind < 0.3:
            for q in range(5):   # Seestern: fünf flache Kegel
                part(CONE, M["Koralle"], (*polar(0.25, 72 * q, (x, y)), z + 0.06), (90, 72 * q, 0), (0.16, 0.16, 0.5), "Seestern", collide=False)
        elif kind < 0.6:
            part(SPHERE, M["Korallenlicht" if rnd.random() < 0.5 else "Gezeitenrune"], (x, y, z + 0.1), (0, 0, 0), (0.45, 0.45, 0.35), "Anemone", collide=False)
        else:
            sc_ = rnd.uniform(0.6, 1.8)
            part(SPHERE, M["Mauerstein"], (x, y, z + 0.1), (0, rnd.uniform(0, 360), 0), (sc_ * 1.4, sc_, sc_ * 0.4), "Tuempel_Stein", collide=False)
    light((TP[0], TP[1], H(*TP) + 2.0), (120, 230, 255), 2500.0, 2000.0, "Tuempel_Licht")
    log(f"Gezeitentümpel auf {H(*TP):.1f} m")

    # ---------------------------------------------------------------------------------
    # Grotte der Gezeiten in der Westklippe (−380, 135 … 190): Felsdach, leuchtende Kristalle, Altar mit Rune
    # ---------------------------------------------------------------------------------
    GX, GY = -380.0, 135.0
    for k in range(6):
        y = GY + 14.0 + k * 7.5
        part(CUBE, M["Mauerstein"], (GX + rnd.uniform(-1, 1), y, 9.5 + k * 0.4 + rnd.uniform(-0.4, 0.4)), (rnd.uniform(-4, 4), rnd.uniform(-8, 8), rnd.uniform(-6, 6)), (26.0, 8.4, 3.0), "Grotte_Dach")
    for k in range(14):
        cx = GX + rnd.choice((-1, 1)) * rnd.uniform(5.5, 7.5)
        cy = GY + rnd.uniform(12.0, 52.0)
        cz = max(H(cx, cy), -0.5)
        part(CONE, M["Gezeitenrune"], (cx, cy, cz + 0.8), (rnd.uniform(-25, 25), rnd.uniform(0, 360), rnd.uniform(-25, 25)), (0.6, 0.6, rnd.uniform(1.2, 2.6)), "Grotte_Kristall", collide=False)
    az = H(GX, GY + 45.0)
    part(CUBE, M["Riffstein"], (GX, GY + 45.0, az + 0.5), (0, 0, 0), (2.4, 1.4, 1.0), "Grotte_Altar")
    part(CYL, M["Gezeitenrune"], (GX, GY + 45.0, az + 1.02), (0, 0, 0), (1.2, 1.2, 0.04), "Grotte_Runenscheibe", collide=False)
    light((GX, GY + 30.0, 4.0), (90, 180, 255), 6000.0, 2800.0, "Grotte_Licht")
    light((GX, GY + 45.0, az + 2.0), (120, 220, 255), 3000.0, 1000.0, "Grotte_Altarlicht")
    log(f"Grotte der Gezeiten: Boden am Eingang {H(GX, GY):.1f} m, Absatz {az:.1f} m, Felsdach auf 9,5–11,5 m")

    # ---------------------------------------------------------------------------------
    # Flussdelta im Osten: Schilf, Schilfhütte, Holzsteg
    # ---------------------------------------------------------------------------------
    n_reed = 0
    for k in range(900):
        x = rnd.uniform(230.0, 470.0)
        y = rnd.uniform(60.0, 330.0)
        z = H(x, y)
        if z < -0.4 or z > 1.6 or ROAD(x, y) < 3.0:
            continue
        if REED:
            part(rnd.choice(REED), None, (x, y, z - 0.1), (0, rnd.uniform(0, 360), 0), (1.6, 1.6, rnd.uniform(2.2, 3.2)), "Schilf", collide=False)
            n_reed += 1
    hx, hy = 302.0, 150.0
    hz = H(hx, hy)
    part(CUBE, M["Treibholz"], (hx, hy, hz + 1.0), (0, 20, 0), (6.0, 6.0, 0.3), "Schilfhuette_Boden")
    for dx_, dy_ in ((-2.6, -2.6), (-2.6, 2.6), (2.6, -2.6), (2.6, 2.6)):
        px, py = local(hx, hy, 20, dx_, dy_)
        part(CYL, M["Treibholz"], (px, py, hz + 0.3), (0, 0, 0), (0.3, 0.3, 1.6), "Schilfhuette_Pfahl")
    part(CYL, M["Muschelkalk"], (hx, hy, hz + 2.6), (0, 0, 0), (4.4, 4.4, 2.9), "Schilfhuette_Wand")
    part(CONE, M["Sand"], (hx, hy, hz + 5.3), (0, 0, 0), (6.4, 6.4, 2.6), "Schilfhuette_Reetdach")
    net_rack(hx - 5.0, hy + 4.0, H(hx - 5.0, hy + 4.0), 30.0, "Schilfhuette_Netz")
    light((hx - 3.5, hy, hz + 2.5), (255, 200, 140), 2500.0, 900.0, "Schilfhuette_Licht")
    log(f"Flussdelta: {n_reed} Schilfbüschel, Schilfhütte auf {hz:.1f} m, Fluss bei x = {RX(200.0):.0f} m")

    # ---------------------------------------------------------------------------------
    # Steinkreis der Gezeiten (−200, 330) – Golems
    # ---------------------------------------------------------------------------------
    SX, SY = -200.0, 330.0
    sz = H(SX, SY)
    for k in range(10):
        a = 36.0 * k
        px, py = polar(15.0, a, (SX, SY))
        h = rnd.uniform(4.5, 7.0)
        part(CUBE, M["Riffstein"], (px, py, H(px, py) + h / 2 - 0.4), (rnd.uniform(-4, 4), a, rnd.uniform(-4, 4)), (1.4, 2.4, h), "Steinkreis_Menhir")
        part(CUBE, M["Gezeitenrune"], (*polar(15.75, a, (SX, SY)), H(px, py) + h * 0.55), (0, a, 0), (0.04, 0.9, 1.6), "Steinkreis_Rune", collide=False)
    part(CYL, M["Riffstein"], (SX, SY, sz + 0.3), (0, 0, 0), (6.0, 6.0, 0.6), "Steinkreis_Altar")
    part(CYL, M["Gezeitenrune"], (SX, SY, sz + 0.62), (0, 0, 0), (5.0, 5.0, 0.03), "Steinkreis_Wellenrune", collide=False)
    light((SX, SY, sz + 3.0), (110, 200, 255), 2000.0, 2600.0, "Steinkreis_Licht")
    log(f"Steinkreis der Gezeiten auf {sz:.1f} m")

    # ---------------------------------------------------------------------------------
    # Wegweiser an den Abzweigen
    # ---------------------------------------------------------------------------------
    for (x, y, text, yaw) in ((-36.0, 70.0, "Gezeitentümpel · Grotte", 180.0), (44.0, 76.0, "Flussdelta", 0.0),
                              (-24.0, 92.0, "Steinkreis der Gezeiten", 120.0), (6.0, 150.0, "Hügelland", 90.0)):
        z = H(x, y)
        part(CYL, M["Treibholz"], (x, y, z + 1.3), (0, 0, 0), (0.18, 0.18, 2.6), "Wegweiser_Pfahl")
        part(CUBE, M["Treibholz"], (x, y, z + 2.3), (0, yaw, 0), (2.4, 0.1, 0.5), "Wegweiser_Brett", collide=False)
        sign(text, (*local(x, y, yaw, 0, -0.08), z + 2.18), yaw - 90.0, 22.0, (60, 40, 20))

    # Materialien freischalten und Instanz-Gruppen anlegen (wie Hohe Mark)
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
        if mat_path == UNSICHTBAR:
            # Unsichtbare Sperren (Geländer der Stege): nur Kollision, im Spiel ausgeblendet
            label = f"Gruppe{gi}_Unsichtbare_Sperre"
            WB.spawn_instanced_parts(mesh_path, "", tfs, True, False, label, 0.0)
            for a in actor_sub.get_all_level_actors():
                if a.get_actor_label() == label:
                    a.set_actor_hidden_in_game(True)
            n_inst += len(tfs)
            continue
        name = mesh_path.split(".")[-1] + ("_" + mat_path.split(".")[-1] if mat_path else "")
        WB.spawn_instanced_parts(mesh_path, mat_path, tfs, collide, collide and cull == 0.0, f"Gruppe{gi}_{name}", cull)
        n_inst += len(tfs)
    log(f"{n_mat} Materialien freigeschaltet, {len(groups)} Instanz-Gruppen mit {n_inst} Teilen")
    groups.clear()

    # Startpunkt: Nordrand des Hauptplatzes, Blick nach Süden über Brunnen, Ringsteg und Hafen zum Leuchtturm
    spawn(unreal.PlayerStart, (0.0, 2.0 * 100, (DECK + 1.0) * 100), yaw=-90.0, label="Start_Maelis")
    log(f"Startpunkt auf dem Hauptplatz ({DECK + 1.0:.1f} m), insgesamt {count['teile']} Teile")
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
