/**
 * Inhaltliche Prüfungen über alle Dateien hinweg:
 * Verweise, Story-Regeln (STORY.md), Rollen je Volk (E11), Fraktionen, Streifradius (E15).
 */
import type { Content, Criterion, Kind, Role } from "./schema.js";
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

  /** Verweis auf eine normale Quest oder eine Gildenquest. */
  const anyQuestRef = (entry: object, id: string, what: string) => {
    if (!ids.quests.has(id) && !ids["guild-quests"].has(id)) err(entry, `${what}: "${id}" gibt es nicht (quests oder guild-quests)`);
  };

  /** Woher bekommt man einen Gegenstand? */
  const itemHasSource = (item: string) =>
    content.creatures.some((cr) => cr.loot.some((l) => l.item === item)) ||
    content.recipes.some((r) => r.result.item === item) ||
    content["gathering-nodes"].some((n) => n.yields.some((y) => y.item === item)) ||
    (content.items.find((i) => i.id === item)?.soldBy.length ?? 0) > 0 ||
    content.quests.some((q) => q.rewards.items.some((i) => i.item === item) || q.rewards.choice.some((i) => i.item === item)) ||
    content["guild-quests"].some((q) => q.rewards.items.some((i) => i.item === item)) ||
    content.dungeons.some((d) => d.bosses.some((b) =>
      (b.loot !== undefined && Object.values(b.loot).some((l) => l.includes(item))) || b.bonusLoot.some((l) => l.item === item)));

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
    for (const b of d.bosses)
      for (const l of b.bonusLoot) {
        ref(d, "items", l.item, `Zusatzbeute ${b.name}`);
        if (l.min > l.max) err(d, `Zusatzbeute ${b.name} ("${l.item}"): min > max`);
      }
    const extra = d.difficulties.filter((x) => x !== "normal");
    for (const diff of extra)
      if (!d.bosses.every((b) => b.mechanics.some((m) => m.from === diff)))
        warn(d, `Nicht jeder Boss hat eine eigene Mechanik für "${diff}" – Schwierigkeit soll nicht nur Zahlen ändern`);
  }

  // --- Quests und Gildenquests -----------------------------------------------------
  type AnyQuest = Content["quests"][number] | Content["guild-quests"][number];
  const checkQuest = (q: AnyQuest, pool: AnyQuest[], kind: "quests" | "guild-quests") => {
    ref(q, "npcs", q.giver, "Questgeber");
    ref(q, "npcs", q.turnIn, "Abgabe bei");
    q.prerequisites.forEach((p) => {
      if (!ids.quests.has(p) && !ids["guild-quests"].has(p)) err(q, `Voraussetzung: "${p}" gibt es nicht`);
    });
    q.prerequisitesAny.forEach((p) => {
      if (!ids.quests.has(p) && !ids["guild-quests"].has(p)) err(q, `Voraussetzung (eine von): "${p}" gibt es nicht`);
      if (p === q.id) err(q, "Quest setzt sich selbst voraus (prerequisitesAny)");
    });
    if (q.prerequisitesAny.length === 1)
      warn(q, "prerequisitesAny mit nur einer Quest – dann besser prerequisites");
    for (const x of q.exclusiveWith) {
      ref(q, kind, x, "Schließt aus");
      if (x === q.id) err(q, "Quest schließt sich selbst aus");
      const other = pool.find((o) => o.id === x);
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
      if (o.type === "sammeln" && !itemHasSource(o.item))
        warn(q, `Gegenstand "${o.item}" soll gesammelt werden, aber nichts liefert ihn (Gegner, Rezept, Vorkommen, Händler)`);
    }
  };
  for (const q of content.quests) {
    ref(q, "story", q.chapter, "Kapitel");
    checkQuest(q, content.quests, "quests");
  }
  for (const q of content["guild-quests"]) {
    checkQuest(q, content["guild-quests"], "guild-quests");
    if (q.levelRange[0] > q.levelRange[1]) err(q, "levelRange: erste Zahl größer als zweite");
    if (content["guild-levels"].length && !content["guild-levels"].some((l) => l.level === q.minGuildLevel))
      err(q, `Gildenstufe ${q.minGuildLevel} gibt es nicht`);
  }

  // --- Ausrüstung, Sets, Fähigkeiten ---------------------------------------------
  const ARMOR_ORDER = ["stoff", "leder", "kette", "platte"];
  for (const it of content.items) {
    ref(it, "items", it.heroicOf, "Heroisch-Fassung von");
    it.soldBy.forEach((n) => ref(it, "npcs", n, "Händler"));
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
  // --- Edelsteine (VERBESSERUNG.md) ----------------------------------------------
  for (const it of content.items) {
    const gem = it.gem;
    if (!gem) continue;
    if (gem.fusesInto === undefined) {
      if (gem.grade !== 0) warn(it, `Splitter Stufe ${gem.grade} hat kein fusesInto – woraus wird der nächste Stein?`);
      if (gem.fuseCount !== undefined) warn(it, "fuseCount ohne fusesInto");
      continue;
    }
    if (gem.fusesInto === it.id) { err(it, "Edelstein verschmilzt zu sich selbst"); continue; }
    ref(it, "items", gem.fusesInto, "Verschmilzt zu");
    if (gem.fuseCount === undefined) warn(it, "fusesInto ohne fuseCount – wie viele Stück braucht man?");
    const target = content.items.find((x) => x.id === gem.fusesInto);
    if (!target) continue;
    if (!target.gem) { err(it, `Verschmilzt zu "${target.id}", das ist kein Edelstein (Feld gem fehlt)`); continue; }
    if (target.gem.family !== gem.family)
      err(it, `Verschmilzt zu "${target.id}" aus der Art "${target.gem.family}", erwartet "${gem.family}"`);
    if (target.gem.grade !== gem.grade - 1)
      err(it, `Verschmilzt zu Stufe ${target.gem.grade}, erwartet Stufe ${gem.grade - 1}`);
    if (target.gem.itemLevelRange.join("-") !== gem.itemLevelRange.join("-"))
      warn(it, `Verschmilzt zu "${target.id}" mit anderer Gegenstandsstufen-Spanne`);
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
      w.after?.forEach((q) => anyQuestRef(d, q, "Bedingung after"));
      w.before?.forEach((q) => anyQuestRef(d, q, "Bedingung before"));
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
  const checkCriterion = (owner: object, cr: Criterion) => {
    if (cr.type === "quest-abschliessen") anyQuestRef(owner, cr.quest, "Kriterium");
    if (cr.type === "kapitel-abschliessen") ref(owner, "story", cr.chapter, "Kriterium");
    if (cr.type === "kreaturen-toeten") ref(owner, "creatures", cr.creature, "Kriterium");
    if (cr.type === "gebiet-entdecken") ref(owner, "zones", cr.zone, "Kriterium");
    if (cr.type === "herstellen") ref(owner, "recipes", cr.recipe, "Kriterium");
    if (cr.type === "erfolge") cr.achievements.forEach((x) => ref(owner, "achievements", x, "Kriterium"));
    if (cr.type === "gildenstufe-erreichen" && content["guild-levels"].length && !content["guild-levels"].some((l) => l.level === cr.level))
      err(owner, `Gildenstufe ${cr.level} gibt es nicht`);
    if (cr.type === "gildenprojekt-schritt") {
      ref(owner, "guild-projects", cr.project, "Kriterium");
      const p = content["guild-projects"].find((x) => x.id === cr.project);
      if (p && !p.steps.some((s) => s.id === cr.step)) err(owner, `Schritt "${cr.step}" gibt es im Projekt "${cr.project}" nicht`);
    }
    if (cr.type === "boss-besiegen") {
      ref(owner, "dungeons", cr.dungeon, "Kriterium");
      const d = content.dungeons.find((x) => x.id === cr.dungeon);
      if (d && !d.bosses.some((b) => b.id === cr.boss)) err(owner, `Boss "${cr.boss}" gibt es in "${cr.dungeon}" nicht`);
      if (d && cr.difficulty && !d.difficulties.includes(cr.difficulty)) err(owner, `"${cr.dungeon}" hat keinen Schwierigkeitsgrad "${cr.difficulty}"`);
    }
  };
  for (const a of content.achievements) {
    ref(a, "items", a.reward?.item, "Belohnung");
    a.criteria.forEach((cr) => checkCriterion(a, cr));
  }

  // --- Gilde (GILDE.md) ------------------------------------------------------------
  const levels = [...content["guild-levels"]].sort((x, y) => x.level - y.level);
  levels.forEach((l, i) => {
    const prev = levels[i - 1];
    if (prev && prev.level === l.level) err(l, `Gildenstufe ${l.level} doppelt`);
    if (prev && prev.reputation >= l.reputation) err(l, `Gildenstufe ${l.level} braucht nicht mehr Ruf als Stufe ${prev.level}`);
  });
  const maxGuildLevel = levels.at(-1)?.level ?? Infinity;
  for (const ch of content["guild-challenges"]) {
    ch.criteria.forEach((cr) => checkCriterion(ch, cr));
    if (ch.minGuildLevel > maxGuildLevel) err(ch, `minGuildLevel ${ch.minGuildLevel} liegt über der höchsten Gildenstufe`);
  }
  const allScenes = new Set(content.story.flatMap((s) => s.cutscenes.map((x) => x.id)));
  for (const p of content["guild-projects"]) {
    ref(p, "items", p.reward?.item, "Belohnung");
    let last = 0;
    for (const s of p.steps) {
      s.requirements.items.forEach((i) => ref(p, "items", i.item, `Bedarf in "${s.id}"`));
      s.requirements.criteria.forEach((cr) => checkCriterion(p, cr));
      if (s.cutscene && !allScenes.has(s.cutscene)) err(p, `Zwischensequenz "${s.cutscene}" (Schritt ${s.id}) gibt es in keinem Kapitel`);
      if (s.minGuildLevel < last) err(p, `Schritt "${s.id}" verlangt eine niedrigere Gildenstufe als der vorige`);
      if (s.minGuildLevel > maxGuildLevel) err(p, `Schritt "${s.id}": Gildenstufe ${s.minGuildLevel} gibt es nicht`);
      last = s.minGuildLevel;
    }
  }

  // --- Berufe (BERUFE.md) -----------------------------------------------------------
  const tierOf = (prof: string | undefined, skill: number) =>
    prof === undefined ? -1 : content.professions.find((p) => p.id === prof)?.tiers.findIndex((t) => skill >= t.skillRange[0] && skill <= t.skillRange[1]) ?? -1;
  for (const p of content.professions) {
    let expect = 1;
    for (const t of p.tiers) {
      ref(p, "npcs", t.trainer, `Lehrer (${t.name})`);
      ref(p, "quests", t.unlockQuest, `Freischalt-Quest (${t.name})`);
      if (t.skillRange[0] !== expect) err(p, `Abschnitt "${t.name}" beginnt bei ${t.skillRange[0]}, erwartet ${expect}`);
      if (t.skillRange[0] > t.skillRange[1]) err(p, `Abschnitt "${t.name}": Bereich verkehrt herum`);
      expect = t.skillRange[1] + 1;
    }
  }
  for (const n of content["gathering-nodes"]) {
    ref(n, "professions", n.profession, "Beruf");
    ref(n, "zones", n.zone, "Gebiet");
    n.yields.forEach((y) => ref(n, "items", y.item, "Ertrag"));
    const prof = content.professions.find((p) => p.id === n.profession);
    if (prof && prof.kind !== "sammeln") warn(n, `Vorkommen gehört zu "${prof.name}", das ist kein Sammelberuf`);
  }
  for (const r of content.recipes) {
    if (content.professions.length) ref(r, "professions", r.profession, "Beruf");
    r.tools.forEach((t) => ref(r, "items", t, "Werkzeug"));
    const src = r.source;
    if (src?.type === "lehrer") ref(r, "npcs", src.npc, "Quelle");
    if (src?.type === "beute") ref(r, "creatures", src.creature, "Quelle");
    if (src?.type === "quest") ref(r, "quests", src.quest, "Quelle");
    const sc = r.skillColors;
    if (sc && !(sc.orange <= sc.gelb && sc.gelb <= sc.gruen && sc.gruen <= sc.grau)) err(r, "skillColors müssen aufsteigen: orange ≤ gelb ≤ grün ≤ grau");
    const myTier = tierOf(r.profession, r.skill);
    if (content.professions.length && myTier < 0) warn(r, `Fertigkeit ${r.skill} liegt in keinem Abschnitt von "${r.profession}"`);
    for (const ing of r.ingredients) {
      if (!itemHasSource(ing.item)) err(r, `Zutat "${ing.item}" hat keine Quelle (Gegner, Rezept, Vorkommen, Händler, Quest)`);
      // Abschnittsregel: Zutaten nicht erst aus einem späteren Abschnitt
      const fromRecipes = content.recipes.filter((x) => x.result.item === ing.item).map((x) => tierOf(x.profession, x.skill));
      const fromNodes = content["gathering-nodes"].filter((x) => x.yields.some((y) => y.item === ing.item)).map((x) => tierOf(x.profession, x.skill));
      const tiers = [...fromRecipes, ...fromNodes].filter((t) => t >= 0);
      if (myTier >= 0 && tiers.length && Math.min(...tiers) > myTier)
        warn(r, `Zutat "${ing.item}" gibt es erst in einem späteren Abschnitt als dieses Rezept`);
    }
  }

  // --- Einstellungen: Verbesserung (settings/verbesserung.json) -------------------
  const gemFamilies = new Set(content.items.flatMap((i) => (i.gem ? [i.gem.family] : [])));
  for (const s of content.settings) {
    const en = s.enhancement;
    if (!en) continue;
    const seen = new Set<number>();
    for (const st of en.steps) {
      const label = `Verbesserung +${st.from} → +${st.from + 1}`;
      if (st.from >= en.maxLevel) err(s, `${label}: liegt über der Höchststufe +${en.maxLevel}`);
      if (seen.has(st.from)) err(s, `${label}: Stufe doppelt`);
      seen.add(st.from);
      const sum = st.success + st.stay + st.fallback.reduce((a, f) => a + f.chance, 0);
      if (Math.abs(sum - 100) > 1e-6) err(s, `${label}: Chancen ergeben ${Math.round(sum * 1000) / 1000} %, nicht 100 %`);
      for (const f of st.fallback)
        if (f.to >= st.from) err(s, `${label}: Rückfall auf +${f.to} ist kein Rückfall`);
    }
    for (let lv = 0; lv < en.maxLevel; lv++)
      if (!seen.has(lv)) err(s, `Verbesserung: Chancen für +${lv} → +${lv + 1} fehlen`);
    if (en.bonusPercent) {
      if (en.bonusPercent.length !== en.maxLevel)
        err(s, `Verbesserung: bonusPercent hat ${en.bonusPercent.length} Werte, erwartet ${en.maxLevel} (je Stufe einer)`);
      en.bonusPercent.forEach((b, i, all) => {
        const prev = all[i - 1];
        if (prev !== undefined && b < prev) err(s, `Verbesserung: Bonus für +${i + 1} ist kleiner als für +${i}`);
      });
    }
    let lastMax = 0;
    for (const g of [...(en.gemFamilies ?? [])].sort((a, b) => a.itemLevelRange[0] - b.itemLevelRange[0])) {
      const [from, to] = g.itemLevelRange;
      if (from > to) err(s, `Edelsteinart "${g.family}": Spanne verkehrt herum`);
      if (from !== lastMax + 1) warn(s, `Edelsteinart "${g.family}" beginnt bei Stufe ${from}, erwartet ${lastMax + 1} (Lücke oder Überschneidung)`);
      lastMax = to;
      if (gemFamilies.size && !gemFamilies.has(g.family)) warn(s, `Edelsteinart "${g.family}": kein Gegenstand mit gem.family "${g.family}"`);
    }
  }

  // --- Ladebildschirm (LADEBILDSCHIRM.md) ---------------------------------------
  const tipTexts = new Map<string, string>();
  for (const t of content["loading-tips"]) {
    ref(t, "zones", t.zone, "Gebiet");
    const prev = tipTexts.get(t.text);
    if (prev) warn(t, `Gleicher Text wie "${prev}"`);
    tipTexts.set(t.text, t.id);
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
      // Fortsetzung: Vorgänger steht in prerequisites oder (eine von mehreren) in prerequisitesAny
      const prev = ch.mainQuests[i - 1];
      if (prev && !q.prerequisites.includes(prev) && !q.prerequisitesAny.includes(prev))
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
