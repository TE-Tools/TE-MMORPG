/**
 * Inhaltliche Prüfungen über alle Dateien hinweg:
 * Verweise, Story-Regeln (STORY.md), Rollen je Volk (E11), Fraktionen, Streifradius (E15).
 */
import type { Content, Kind, Role } from "./schema.js";
import type { LoadResult, Problem } from "./load.js";

const ALL_ROLES: Role[] = ["tank", "healer", "melee", "ranged"];

export function checkContent({ content, fileOf }: Pick<LoadResult, "content" | "fileOf">): Problem[] {
  const problems: Problem[] = [];
  const err = (entry: object | undefined, message: string) =>
    problems.push({ level: "fehler", ...(entry && fileOf.get(entry) ? { file: fileOf.get(entry)! } : {}), message });
  const warn = (entry: object | undefined, message: string) =>
    problems.push({ level: "warnung", ...(entry && fileOf.get(entry) ? { file: fileOf.get(entry)! } : {}), message });

  // --- eindeutige IDs je Art -------------------------------------------------
  const ids = {} as Record<Kind, Map<string, object>>;
  for (const kind of Object.keys(content) as Kind[]) {
    ids[kind] = new Map();
    for (const e of content[kind] as { id: string }[]) {
      if (ids[kind].has(e.id)) err(e, `ID "${e.id}" gibt es doppelt (${kind})`);
      ids[kind].set(e.id, e);
    }
  }
  const ref = (entry: object, kind: Kind, id: string | undefined, what: string) => {
    if (id !== undefined && !ids[kind].has(id)) err(entry, `${what}: "${id}" gibt es nicht (${kind})`);
  };

  // --- Völker und Klassen ----------------------------------------------------
  for (const race of content.races) {
    ref(race, "factions", race.faction, "Fraktion");
    ref(race, "zones", race.startZone, "Startgebiet");
    const roles = new Set<Role>();
    for (const c of race.classes) {
      ref(race, "classes", c, "Klasse");
      content.classes.find((k) => k.id === c)?.specs.forEach((s) => roles.add(s.role));
    }
    const missing = ALL_ROLES.filter((r) => !roles.has(r));
    if (missing.length) err(race, `Volk "${race.name}" deckt nicht alle Rollen ab, es fehlt: ${missing.join(", ")} (E11)`);
  }

  // --- Fraktionen: jedes Paar muss eine Beziehung haben ----------------------
  const pairs = new Set<string>();
  for (const rel of content["faction-relations"]) {
    for (const r of rel.relations) {
      ref(rel, "factions", r.a, "Fraktion");
      ref(rel, "factions", r.b, "Fraktion");
      pairs.add([r.a, r.b].sort().join("|"));
    }
  }
  const fs = content.factions.map((f) => f.id);
  for (let i = 0; i < fs.length; i++)
    for (let j = i + 1; j < fs.length; j++)
      if (!pairs.has([fs[i], fs[j]].sort().join("|")))
        err(undefined, `Keine Beziehung zwischen den Fraktionen "${fs[i]}" und "${fs[j]}" festgelegt`);

  // --- Orte, NPCs, Gegner ----------------------------------------------------
  for (const npc of content.npcs) ref(npc, "zones", npc.zone, "Gebiet");
  for (const cr of content.creatures) for (const l of cr.loot) {
    ref(cr, "items", l.item, "Beute");
    ref(cr, "quests", l.quest, "Quest der Beute");
  }
  for (const sp of content.spawns) {
    ref(sp, "zones", sp.zone, "Gebiet");
    ref(sp, "creatures", sp.creature, "Kreatur");
    const zone = content.zones.find((z) => z.id === sp.zone);
    if (zone?.kind === "offen" && (sp.wanderRadius < 100 || sp.wanderRadius > 150))
      warn(sp, `Streifradius ${sp.wanderRadius} m liegt außerhalb der Vorgabe 100–150 m für die offene Welt (E15)`);
    if ((zone?.kind === "dungeon" || zone?.kind === "raid") && sp.wanderRadius > 40)
      warn(sp, `Streifradius ${sp.wanderRadius} m ist für einen Dungeon groß; Gruppen müssen planen können (KREATUREN.md)`);
  }
  for (const r of content.recipes) {
    r.ingredients.forEach((i) => ref(r, "items", i.item, "Zutat"));
    ref(r, "items", r.result.item, "Ergebnis");
  }
  for (const t of content.teleports) {
    ref(t, "npcs", t.npc, "Teleport-NPC");
    ref(t, "zones", t.from, "Start");
    ref(t, "zones", t.to, "Ziel");
    const npc = content.npcs.find((n) => n.id === t.npc);
    if (npc && !npc.roles.includes("teleporter")) err(t, `NPC "${npc.name}" ist kein Teleporter`);
  }
  for (const d of content.dungeons) {
    ref(d, "zones", d.zone, "Gebiet");
    ref(d, "story", d.chapter, "Kapitel");
    if (d.groupSize.min > d.groupSize.max) err(d, "Gruppengröße: min > max");
    for (const b of d.bosses) for (const m of b.mechanics)
      if (!d.difficulties.includes(m.from))
        err(d, `Mechanik "${m.name}" (${b.name}) gilt ab "${m.from}", den Schwierigkeitsgrad hat der Dungeon nicht`);
    for (const b of d.bosses) {
      if (!b.loot) continue;
      for (const diff of ["normal", "heroisch", "mythisch"] as const) {
        b.loot[diff].forEach((i) => ref(d, "items", i, `Beute ${b.name} (${diff})`));
        if (b.loot[diff].length && !d.difficulties.includes(diff))
          err(d, `${b.name} hat Beute für "${diff}", den Schwierigkeitsgrad hat der Dungeon nicht`);
      }
      for (const diff of d.difficulties)
        if (b.loot[diff].length && b.loot[diff].length < b.lootCount)
          warn(d, `${b.name} (${diff}): Beuteliste hat weniger Einträge (${b.loot[diff].length}) als lootCount (${b.lootCount})`);
    }
    const extra = d.difficulties.filter((x) => x !== "normal");
    for (const diff of extra)
      if (!d.bosses.every((b) => b.mechanics.some((m) => m.from === diff)))
        warn(d, `Nicht jeder Boss hat eine eigene Mechanik für "${diff}" – Schwierigkeit soll nicht nur Zahlen ändern`);
  }

  // --- Quests ----------------------------------------------------------------
  for (const q of content.quests) {
    ref(q, "story", q.chapter, "Kapitel");
    ref(q, "npcs", q.giver, "Questgeber");
    ref(q, "npcs", q.turnIn, "Abgabe bei");
    q.prerequisites.forEach((p) => ref(q, "quests", p, "Voraussetzung"));
    for (const x of q.exclusiveWith) {
      ref(q, "quests", x, "Schließt aus");
      if (x === q.id) err(q, "Quest schließt sich selbst aus");
      const other = content.quests.find((o) => o.id === x);
      if (other && !other.exclusiveWith.includes(q.id)) err(q, `"${x}" muss "${q.id}" ebenfalls in exclusiveWith haben`);
      if (q.prerequisites.includes(x)) err(q, `"${x}" ist zugleich Voraussetzung und ausgeschlossen`);
    }
    q.rewards.items.forEach((i) => ref(q, "items", i.item, "Belohnung"));
    q.rewards.choice.forEach((i) => ref(q, "items", i.item, "Auswahlbelohnung"));
    if (q.rewards.choice.length === 1) warn(q, "Auswahlbelohnung mit nur einem Gegenstand – dann besser rewards.items");
    for (const o of q.objectives) {
      if (o.type === "toeten") ref(q, "creatures", o.creature, "Ziel");
      if (o.type === "sammeln") ref(q, "items", o.item, "Ziel");
      if (o.type === "herstellen") ref(q, "recipes", o.recipe, "Ziel");
      if (o.type === "abgeben") { ref(q, "items", o.item, "Ziel"); ref(q, "npcs", o.npc, "Ziel"); }
      if (o.type === "sprechen") ref(q, "npcs", o.npc, "Ziel");
      if (o.type === "erreichen") ref(q, "zones", o.zone, "Ziel");
      if (o.type === "teleportieren") ref(q, "teleports", o.teleport, "Ziel");
      if (o.type === "dungeon-betreten") ref(q, "dungeons", o.dungeon, "Ziel");
      if (o.type === "sammeln" && !content.creatures.some((c) => c.loot.some((l) => l.item === o.item))
        && !content.recipes.some((r) => r.result.item === o.item))
        warn(q, `Gegenstand "${o.item}" soll gesammelt werden, aber kein Gegner und kein Rezept liefert ihn`);
    }
  }

  // --- Ausrüstung, Sets, Fähigkeiten ---------------------------------------------
  const ARMOR_ORDER = ["stoff", "leder", "kette", "platte"];
  for (const it of content.items) {
    ref(it, "items", it.heroicOf, "Heroisch-Fassung von");
    const eq = it.equipment;
    if (it.kind === "ausruestung" && !eq) err(it, "Ausrüstung ohne Feld equipment");
    if (!eq) continue;
    if (it.kind !== "ausruestung") warn(it, `Hat equipment, ist aber vom Typ "${it.kind}"`);
    eq.classes.forEach((c) => ref(it, "classes", c, "Klasse"));
    ref(it, "sets", eq.set, "Set");
    if (eq.weapon && eq.weapon.min > eq.weapon.max) err(it, "Waffenschaden: min > max");
    if (eq.armorType) {
      for (const cid of eq.classes) {
        const cls = content.classes.find((c) => c.id === cid);
        if (cls && ARMOR_ORDER.indexOf(eq.armorType) > ARMOR_ORDER.indexOf(cls.armor))
          err(it, `${cls.name} kann keine ${eq.armorType}-Rüstung tragen (nur bis ${cls.armor})`);
      }
    }
    if (eq.stats.standfestigkeit && eq.classes.length && !eq.classes.some((cid) =>
      content.classes.find((c) => c.id === cid)?.specs.some((s) => s.role === "tank")))
      warn(it, "Standfestigkeit auf einem Gegenstand für Klassen ohne Tank-Spezialisierung");
  }
  for (const s of content.sets) {
    s.pieces.forEach((p) => {
      ref(s, "items", p, "Set-Teil");
      const it = content.items.find((i) => i.id === p);
      if (it && it.equipment?.set !== s.id) err(s, `Set-Teil "${p}" verweist nicht auf das Set "${s.id}"`);
    });
    for (const b of s.bonuses) {
      if (b.count > s.pieces.length) err(s, `Bonus für ${b.count} Teile, das Set hat nur ${s.pieces.length}`);
      if (b.spec && !content.classes.some((c) => c.specs.some((x) => x.id === b.spec)))
        err(s, `Spezialisierung "${b.spec}" gibt es nicht`);
    }
  }
  for (const it of content.items) {
    const setId = it.equipment?.set;
    const set = setId ? content.sets.find((s) => s.id === setId) : undefined;
    const base = it.heroicOf ?? it.id;
    if (set && !set.pieces.includes(it.id) && !set.pieces.includes(base))
      err(it, `Gehört laut equipment.set zu "${set.id}", steht dort aber nicht in pieces`);
  }
  for (const ab of content.abilities) {
    ref(ab, "classes", ab.class, "Klasse");
    const cls = content.classes.find((c) => c.id === ab.class);
    if (cls && ab.spec !== "beide" && !cls.specs.some((s) => s.id === ab.spec))
      err(ab, `Spezialisierung "${ab.spec}" gibt es bei ${cls.name} nicht`);
    if (ab.castTime > 0 && ab.movable) warn(ab, "Zauber mit Zauberzeit ist als im Laufen wirkbar markiert – Absicht?");
  }

  // --- Dialoge (DIALOGE.md) ---------------------------------------------------
  for (const d of content.dialogs) {
    ref(d, "npcs", d.npc, "NPC");
    if (d.id !== d.npc) err(d, `Dialog-ID "${d.id}" muss gleich der NPC-ID "${d.npc}" sein`);
    if (!d.greetings.some((g) => !g.when)) err(d, "Mindestens eine Begrüßung ohne Bedingung nötig");
    for (const line of [...d.greetings, ...d.rumors]) {
      const w = line.when;
      if (!w) continue;
      w.after?.forEach((q) => ref(d, "quests", q, "Bedingung after"));
      w.before?.forEach((q) => ref(d, "quests", q, "Bedingung before"));
      w.race?.forEach((r) => ref(d, "races", r, "Bedingung race"));
      w.faction?.forEach((f) => ref(d, "factions", f, "Bedingung faction"));
      const both = (w.after ?? []).filter((q) => w.before?.includes(q));
      if (both.length) err(d, `Quest "${both[0]}" steht in after und before desselben Eintrags`);
    }
  }
  for (const npc of content.npcs)
    if (npc.roles.some((r) => r === "questgeber" || r === "wirt" || r === "haendler") && !ids.dialogs.has(npc.id))
      warn(npc, `NPC "${npc.name}" hat keine Dialogdatei`);

  // --- Erfolge ------------------------------------------------------------------
  for (const a of content.achievements) {
    ref(a, "items", a.reward?.item, "Belohnung");
    for (const c of a.criteria) {
      if (c.type === "quest-abschliessen") ref(a, "quests", c.quest, "Kriterium");
      if (c.type === "kapitel-abschliessen") ref(a, "story", c.chapter, "Kriterium");
      if (c.type === "kreaturen-toeten") ref(a, "creatures", c.creature, "Kriterium");
      if (c.type === "gebiet-entdecken") ref(a, "zones", c.zone, "Kriterium");
      if (c.type === "herstellen") ref(a, "recipes", c.recipe, "Kriterium");
      if (c.type === "erfolge") c.achievements.forEach((x) => ref(a, "achievements", x, "Kriterium"));
      if (c.type === "boss-besiegen") {
        ref(a, "dungeons", c.dungeon, "Kriterium");
        const d = content.dungeons.find((x) => x.id === c.dungeon);
        if (d && !d.bosses.some((b) => b.id === c.boss)) err(a, `Boss "${c.boss}" gibt es in "${c.dungeon}" nicht`);
        if (d && c.difficulty && !d.difficulties.includes(c.difficulty)) err(a, `"${c.dungeon}" hat keinen Schwierigkeitsgrad "${c.difficulty}"`);
      }
    }
  }

  // --- Story: Kapitel und Hauptquestreihe ------------------------------------
  const xp = content.progression[0]?.xpToNext;
  const sceneIds = new Set<string>();
  for (const ch of content.story) {
    for (const sc of ch.cutscenes) {
      if (sceneIds.has(sc.id)) err(ch, `Zwischensequenz "${sc.id}" gibt es doppelt`);
      sceneIds.add(sc.id);
      const t = sc.trigger;
      if (t.type === "quest-angenommen" || t.type === "quest-abgeschlossen") {
        ref(ch, "quests", t.quest, `Auslöser von ${sc.id}`);
        const q = content.quests.find((x) => x.id === t.quest);
        if (q && q.chapter !== ch.id) warn(ch, `Zwischensequenz "${sc.id}" hängt an Quest "${q.id}" aus Kapitel "${q.chapter}"`);
      }
      if (t.type === "ort-erreicht") ref(ch, "zones", t.zone, `Auslöser von ${sc.id}`);
      if (t.type === "boss-besiegt") {
        ref(ch, "dungeons", t.dungeon, `Auslöser von ${sc.id}`);
        const d = content.dungeons.find((x) => x.id === t.dungeon);
        if (d && !d.bosses.some((b) => b.id === t.boss)) err(ch, `Boss "${t.boss}" gibt es in "${t.dungeon}" nicht`);
      }
    }
    ref(ch, "races", ch.race, "Volk");
    ch.zones.forEach((z) => ref(ch, "zones", z, "Gebiet"));
    ref(ch, "dungeons", ch.climaxDungeon, "Höhepunkt-Dungeon");
    ch.mainQuests.forEach((id, i) => {
      const q = content.quests.find((x) => x.id === id);
      if (!q) return ref(ch, "quests", id, "Hauptquest");
      if (q.chapter !== ch.id) err(ch, `Hauptquest "${id}" gehört zu Kapitel "${q.chapter}", nicht zu "${ch.id}"`);
      if (q.kind !== "haupt") warn(ch, `Quest "${id}" steht in der Hauptquestreihe, ist aber vom Typ "${q.kind}"`);
      const prev = ch.mainQuests[i - 1];
      if (prev && !q.prerequisites.includes(prev))
        err(ch, `Hauptquestreihe unterbrochen: "${id}" setzt "${prev}" nicht voraus`);
    });
    if (xp) {
      const [from, to] = ch.levelRange;
      const needed = xp.slice(from - 1, to - 1).reduce((a, b) => a + b, 0);
      const fromQuests = content.quests.filter((q) => q.chapter === ch.id).reduce((a, q) => a + q.rewards.xp, 0);
      if (needed > 0 && fromQuests < needed * 0.6)
        warn(ch, `Quests im Kapitel bringen ${fromQuests} EP, für Stufe ${from}–${to} braucht man ${needed}. ` +
          `Ziel: mindestens 60 % aus Quests (Rest aus Gegnern), es fehlen noch ${Math.ceil(needed * 0.6 - fromQuests)} EP`);
    }
  }
  return problems;
}
