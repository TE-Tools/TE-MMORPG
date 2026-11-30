/**
 * Tests für die Schema-Erweiterungen aus Aufgabe P2-1 (docs/AUFGABEN-PC2.md):
 * abilities.variants, items.gem, items.bagSlots, settings.enhancement,
 * dungeons.bosses[].bonusLoot, quests.prerequisitesAny, gathering-nodes.profession optional.
 */
import { readdirSync, readFileSync } from "node:fs";
import { join } from "node:path";
import { describe, expect, it } from "vitest";
import { SCHEMAS, type Content, type Kind } from "../src/schema.js";
import { checkContent } from "../src/check.js";

/** Leerer Inhalt, in den die Tests nur das Nötige legen. */
function emptyContent(): Content {
  return Object.fromEntries(Object.keys(SCHEMAS).map((k) => [k, []])) as unknown as Content;
}

/** Datei durch das Schema schicken (wie beim Laden) und in den Inhalt legen. */
function add<K extends Kind>(content: Content, kind: K, raw: unknown) {
  const entry = SCHEMAS[kind].parse(raw);
  (content[kind] as unknown[]).push(entry);
  return entry;
}

function run(content: Content) {
  return checkContent({ content, fileOf: new Map() });
}
const errors = (content: Content) => run(content).filter((p) => p.level === "fehler").map((p) => p.message);
const warnings = (content: Content) => run(content).filter((p) => p.level === "warnung").map((p) => p.message);

const item = (id: string, extra: object = {}) => ({
  id, contentVersion: 1, name: id, kind: "material", description: "Test", ...extra,
});
const gem = (id: string, grade: number, fusesInto?: string, family = "amethyst") =>
  item(id, { gem: { family, grade, itemLevelRange: [1, 15], ...(fusesInto ? { fusesInto, fuseCount: 5 } : {}) } });

describe("items.gem", () => {
  it("gültige Kette Splitter 3 → 2 → 1 → perfekt", () => {
    const c = emptyContent();
    add(c, "items", gem("amethyst-splitter-3", 3, "amethyst-splitter-2"));
    add(c, "items", gem("amethyst-splitter-2", 2, "amethyst-splitter-1"));
    add(c, "items", gem("amethyst-splitter-1", 1, "amethyst-perfekt"));
    add(c, "items", gem("amethyst-perfekt", 0));
    expect(errors(c)).toEqual([]);
    expect(warnings(c)).toEqual([]);
  });

  it("fusesInto muss existieren", () => {
    const c = emptyContent();
    add(c, "items", gem("amethyst-splitter-1", 1, "gibt-es-nicht"));
    expect(errors(c).join()).toContain('"gibt-es-nicht" gibt es nicht');
  });

  it("fusesInto muss dieselbe Art und genau eine Stufe höher sein", () => {
    const c = emptyContent();
    add(c, "items", gem("amethyst-splitter-3", 3, "rissquarz-splitter-1"));
    add(c, "items", gem("rissquarz-splitter-1", 1, undefined, "rissquarz"));
    const e = errors(c).join("\n");
    expect(e).toContain('erwartet "amethyst"');
    expect(e).toContain("erwartet Stufe 2");
  });

  it("fusesInto auf einen Gegenstand ohne gem ist ein Fehler", () => {
    const c = emptyContent();
    add(c, "items", gem("amethyst-splitter-1", 1, "brot"));
    add(c, "items", item("brot"));
    expect(errors(c).join()).toContain("kein Edelstein");
  });

  it("Stufe 4 und Spanne verkehrt herum lehnt das Schema ab", () => {
    expect(SCHEMAS.items.safeParse(gem("x", 4)).success).toBe(false);
    expect(SCHEMAS.items.safeParse(item("x", { gem: { family: "a", grade: 1, itemLevelRange: [15, 1] } })).success).toBe(false);
  });
});

describe("items.bagSlots", () => {
  it("ganze Zahl > 0", () => {
    expect(SCHEMAS.items.safeParse(item("tasche", { bagSlots: 8 })).success).toBe(true);
    expect(SCHEMAS.items.safeParse(item("tasche", { bagSlots: 0 })).success).toBe(false);
    expect(SCHEMAS.items.safeParse(item("tasche", { bagSlots: 2.5 })).success).toBe(false);
  });
});

describe("abilities.variants", () => {
  const ability = (variants: unknown) => ({
    id: "felsenhieb", contentVersion: 1, name: "Felsenhieb", class: "krieger", spec: "beide", level: 1,
    effects: "Schaden", variants,
  });
  it("erlaubt Erde/Feuer/Frost/Natur", () => {
    const r = SCHEMAS.abilities.safeParse(ability({
      erde: { name: "Felsenhieb", environment: "Steinsplitter" },
      feuer: { name: "Glutschlag", description: "Brennt nach" },
    }));
    expect(r.success).toBe(true);
  });
  it("lehnt unbekannte Elemente und fehlende Namen ab", () => {
    expect(SCHEMAS.abilities.safeParse(ability({ wasser: { name: "x" } })).success).toBe(false);
    expect(SCHEMAS.abilities.safeParse(ability({ erde: { description: "ohne Namen" } })).success).toBe(false);
  });
  it("Fähigkeit ohne variants bleibt gültig", () => {
    expect(SCHEMAS.abilities.safeParse(ability(undefined)).success).toBe(true);
  });
});

describe("settings.enhancement (verbesserung.json)", () => {
  const fixture = JSON.parse(readFileSync(join(import.meta.dirname, "fixtures", "verbesserung.json"), "utf8"));

  it("Werte aus VERBESSERUNG.md / E35 sind gültig", () => {
    const c = emptyContent();
    add(c, "settings", fixture);
    for (const fam of ["amethyst", "rissquarz", "sternsaphir", "glasherz", "pfortenkristall"])
      add(c, "items", gem(`${fam}-perfekt`, 0, undefined, fam));
    expect(errors(c)).toEqual([]);
    expect(warnings(c)).toEqual([]);
  });

  it("meldet eine Stufe, deren Chancen nicht 100 % ergeben", () => {
    const c = emptyContent();
    const bad = structuredClone(fixture);
    bad.enhancement.steps[3].stay = 10; // 75 + 10 + 5 = 90
    add(c, "settings", bad);
    expect(errors(c).join()).toContain("+3 → +4: Chancen ergeben 90 %");
  });

  it("meldet fehlende und doppelte Stufen", () => {
    const c = emptyContent();
    const bad = structuredClone(fixture);
    bad.enhancement.steps[5].from = 4;
    add(c, "settings", bad);
    const e = errors(c).join("\n");
    expect(e).toContain("Stufe doppelt");
    expect(e).toContain("+5 → +6 fehlen");
  });

  it("Rückfall muss nach unten gehen", () => {
    const c = emptyContent();
    const bad = structuredClone(fixture);
    bad.enhancement.steps[4].fallback[0].to = 5;
    add(c, "settings", bad);
    expect(errors(c).join()).toContain("kein Rückfall");
  });

  it("Bonus muss je Stufe einen Wert haben und steigen", () => {
    const c = emptyContent();
    const bad = structuredClone(fixture);
    bad.enhancement.bonusPercent = [3, 6, 5];
    add(c, "settings", bad);
    const e = errors(c).join("\n");
    expect(e).toContain("bonusPercent hat 3 Werte");
    expect(e).toContain("kleiner als");
  });

  it("gilde.json (nur values) bleibt gültig", () => {
    expect(SCHEMAS.settings.safeParse({ id: "gilde", contentVersion: 1, values: { a: 1 } }).success).toBe(true);
  });
});

describe("dungeons.bosses[].bonusLoot", () => {
  const dungeon = (bonusLoot: unknown) => ({
    id: "d", contentVersion: 1, name: "D", zone: "z", chapter: "k",
    groupSize: { min: 1, max: 5 }, difficulties: ["normal"],
    bosses: [{ id: "b", name: "Boss", story: "-", mechanics: [{ id: "m", name: "M", from: "normal", telegraph: false, description: "-" }], bonusLoot }],
  });
  const base = () => {
    const c = emptyContent();
    add(c, "zones", { id: "z", contentVersion: 1, name: "Z", kind: "dungeon", levelRange: [1, 5], pvp: false, description: "-" });
    add(c, "story", { id: "k", contentVersion: 1, name: "K", act: "prolog", levelRange: [1, 5], zones: ["z"], mainQuests: ["q"], chronicleHint: "-", summary: "-" });
    return c;
  };
  const relevant = (c: Content) => errors(c).filter((m) => m.includes("Zusatzbeute"));

  it("gültige Zusatzbeute", () => {
    const c = base();
    add(c, "items", item("amethyst-splitter-1"));
    add(c, "dungeons", dungeon([{ item: "amethyst-splitter-1", chance: 0.5, min: 1, max: 2 }]));
    expect(relevant(c)).toEqual([]);
  });
  it("Gegenstand muss existieren, min ≤ max", () => {
    const c = base();
    add(c, "dungeons", dungeon([{ item: "fehlt", chance: 0.5, min: 3, max: 2 }]));
    const e = relevant(c).join("\n");
    expect(e).toContain('"fehlt" gibt es nicht');
    expect(e).toContain("min > max");
  });
  it("Chance muss > 0 und ≤ 1 sein", () => {
    expect(SCHEMAS.dungeons.safeParse(dungeon([{ item: "x", chance: 0 }])).success).toBe(false);
    expect(SCHEMAS.dungeons.safeParse(dungeon([{ item: "x", chance: 1.5 }])).success).toBe(false);
    expect(SCHEMAS.dungeons.safeParse(dungeon([{ item: "x", chance: 1 }])).success).toBe(true);
  });
});

describe("quests.prerequisitesAny", () => {
  const quest = (id: string, prerequisitesAny: string[] = []) => ({
    id, contentVersion: 1, name: id, giver: "npc", turnIn: "npc", prerequisitesAny,
    objectives: [{ type: "sprechen", npc: "npc" }], rewards: { xp: 10 }, text: { intro: "-", done: "-" },
    kind: "neben", chapter: "k", level: 1,
  });
  const relevant = (c: Content) => errors(c).filter((m) => m.includes("eine von") || m.includes("selbst voraus"));

  it("IDs müssen existieren", () => {
    const c = emptyContent();
    add(c, "quests", quest("a"));
    add(c, "quests", quest("b"));
    add(c, "quests", quest("c", ["a", "b", "fehlt"]));
    expect(relevant(c)).toEqual(['Voraussetzung (eine von): "fehlt" gibt es nicht']);
  });
  it("Hauptquestreihe: prerequisitesAny zählt als Fortsetzung jeder genannten Vorgängerin (P2-11)", () => {
    const zone = { id: "z", contentVersion: 1, name: "Z", kind: "offen", levelRange: [1, 5], pvp: false, description: "-" };
    const haupt = (id: string, chapter: string, prerequisites: string[] = [], prerequisitesAny: string[] = []) =>
      ({ ...quest(id), kind: "haupt", chapter, prerequisites, prerequisitesAny });
    const chapter = (id: string, mainQuests: string[]) =>
      ({ id, contentVersion: 1, name: id, act: "akt-1", levelRange: [1, 5], zones: ["z"], mainQuests, chronicleHint: "-", summary: "-" });
    const chain = (c: Content) => errors(c).filter((m) => m.includes("Hauptquestreihe"));

    // Zwei Prologe münden in dieselbe Akt-I-Quest; in jedem Prolog-Kapitel steht sie als Fortsetzung.
    const c = emptyContent();
    add(c, "zones", zone);
    add(c, "quests", haupt("einladung-a", "prolog-a"));
    add(c, "quests", haupt("einladung-b", "prolog-b"));
    add(c, "quests", haupt("risse-am-fluss", "prolog-a", [], ["einladung-a", "einladung-b"]));
    add(c, "story", chapter("prolog-a", ["einladung-a", "risse-am-fluss"]));
    add(c, "story", chapter("prolog-b", ["einladung-b", "risse-am-fluss"]));
    expect(chain(c)).toEqual([]);

    // Ohne Eintrag in prerequisitesAny bleibt es ein Bruch.
    const d = emptyContent();
    add(d, "zones", zone);
    add(d, "quests", haupt("einladung-a", "k"));
    add(d, "quests", haupt("weiter", "k", [], ["etwas-anderes", "noch-etwas"]));
    add(d, "quests", haupt("etwas-anderes", "k"));
    add(d, "quests", haupt("noch-etwas", "k"));
    add(d, "story", chapter("k", ["einladung-a", "weiter"]));
    expect(chain(d)).toEqual(['Hauptquestreihe unterbrochen: "weiter" setzt "einladung-a" nicht voraus']);
  });

  it("Quest darf sich nicht selbst voraussetzen", () => {
    const c = emptyContent();
    add(c, "quests", quest("a"));
    add(c, "quests", quest("c", ["a", "c"]));
    expect(relevant(c).join()).toContain("selbst voraus");
  });
});

describe("loading-tips (P2-2)", () => {
  const zone = { id: "falkenrast", contentVersion: 1, name: "Falkenrast", kind: "stadt", levelRange: [1, 5], pvp: false, description: "-" };
  it("Tipp mit Stufe und Zitat mit Gebiet sind gültig", () => {
    const c = emptyContent();
    add(c, "zones", zone);
    add(c, "loading-tips", { id: "tipp-1", contentVersion: 1, kind: "tipp", text: "Tab wählt.", minLevel: 1 });
    add(c, "loading-tips", { id: "zitat-1", contentVersion: 1, kind: "zitat", text: "„Blau.“", zone: "falkenrast" });
    expect(errors(c)).toEqual([]);
  });
  it("Gebiet muss existieren", () => {
    const c = emptyContent();
    add(c, "loading-tips", { id: "zitat-1", contentVersion: 1, kind: "zitat", text: "x", zone: "gibt-es-nicht" });
    expect(errors(c).join()).toContain('"gibt-es-nicht" gibt es nicht (zones)');
  });
  it("lehnt unbekannte Art, leeren Text und Stufe 0 ab", () => {
    const ok = { id: "t", contentVersion: 1, kind: "tipp", text: "x" };
    expect(SCHEMAS["loading-tips"].safeParse(ok).success).toBe(true);
    expect(SCHEMAS["loading-tips"].safeParse({ ...ok, kind: "witz" }).success).toBe(false);
    expect(SCHEMAS["loading-tips"].safeParse({ ...ok, text: "" }).success).toBe(false);
    expect(SCHEMAS["loading-tips"].safeParse({ ...ok, minLevel: 0 }).success).toBe(false);
  });
  it("Texte in content-data stehen wörtlich in LADEBILDSCHIRM.md", () => {
    const root = join(import.meta.dirname, "..", "..", "..");
    const md = readFileSync(join(root, "docs", "design", "LADEBILDSCHIRM.md"), "utf8");
    const dir = join(root, "content-data", "loading-tips");
    const files = readdirSync(dir).filter((f) => f.endsWith(".json"));
    expect(files.length).toBe(21);
    for (const f of files) {
      const tip = JSON.parse(readFileSync(join(dir, f), "utf8"));
      expect(md, f).toContain(`| ${tip.text} |`);
    }
  });
});

describe("gathering-nodes.profession optional", () => {
  it("Totholz ohne Beruf ist gültig", () => {
    const c = emptyContent();
    add(c, "zones", { id: "z", contentVersion: 1, name: "Z", kind: "offen", levelRange: [1, 5], pvp: false, description: "-" });
    add(c, "items", item("totholz"));
    add(c, "gathering-nodes", { id: "totholz", contentVersion: 1, name: "Totholz", skill: 1, zone: "z", yields: [{ item: "totholz" }] });
    expect(errors(c)).toEqual([]);
  });
});
