import { afterAll, beforeAll, describe, expect, it } from "vitest";
import type { Hono } from "hono";
import { createInternalApp, createPublicApp } from "../../app.js";
import { openPglite, type Db } from "../../shared/db.js";
import { migrate } from "../../shared/migrate.js";
import { loadGameContent } from "../../shared/content.js";
import { WorldRegistry } from "../world/registry.js";
import { BASE_SLOTS, capacityOf, placeItems, rollLoot, type LootEntry, type Rng } from "./rules.js";

/** Liefert die Werte der Reihe nach (danach immer 0,99 = „nichts“). */
const seq = (...v: number[]): Rng => () => (v.length ? v.shift()! : 0.99);

describe("rollLoot", () => {
  const loot: LootEntry[] = [
    { item: "fleisch", chance: 0.7, min: 1, max: 2 },
    { item: "fell", chance: 0.5, min: 1, max: 1 },
    { item: "questding", chance: 0.5, min: 1, max: 1, quest: "die-quest" },
  ];
  it("Chance: Wurf unter der Chance trifft", () => {
    // fleisch: 0,69 < 0,7 ✓, Menge-Wurf 0,0 → 1; fell: 0,5 nicht < 0,5 ✗
    expect(rollLoot(loot, seq(0.69, 0.0, 0.5))).toEqual([{ item: "fleisch", count: 1 }]);
  });
  it("Menge gleichverteilt zwischen min und max", () => {
    expect(rollLoot(loot, seq(0.1, 0.49, 0.9))).toEqual([{ item: "fleisch", count: 1 }]);
    expect(rollLoot(loot, seq(0.1, 0.5, 0.9))).toEqual([{ item: "fleisch", count: 2 }]);
    expect(rollLoot(loot, seq(0.1, 0.999999, 0.9))).toEqual([{ item: "fleisch", count: 2 }]);
  });
  it("Quest-Beute nur mit passender aktiver Quest", () => {
    expect(rollLoot(loot, seq(0.9, 0.9, 0.1, 0))).toEqual([]);
    expect(rollLoot(loot, seq(0.9, 0.9, 0.1, 0), ["andere"])).toEqual([]);
    expect(rollLoot(loot, seq(0.9, 0.9, 0.1, 0), ["die-quest"])).toEqual([{ item: "questding", count: 1 }]);
  });
  it("gleiche Gegenstände werden zusammengefasst", () => {
    const twice: LootEntry[] = [{ item: "a", chance: 1, min: 2, max: 2 }, { item: "a", chance: 1, min: 3, max: 3 }];
    expect(rollLoot(twice, seq(0, 0, 0, 0))).toEqual([{ item: "a", count: 5 }]);
  });
  it("über viele Würfe ungefähr die erwartete Häufigkeit", () => {
    let s = 12345;
    const lcg: Rng = () => ((s = (s * 1103515245 + 12345) % 2 ** 31) / 2 ** 31);
    let fell = 0;
    for (let i = 0; i < 20000; i++) if (rollLoot(loot, lcg).some((d) => d.item === "fell")) fell++;
    expect(fell / 20000).toBeGreaterThan(0.47);
    expect(fell / 20000).toBeLessThan(0.53);
  });
});

describe("placeItems", () => {
  const stackOf = (i: string) => ({ fell: 20, schwert: 1 } as Record<string, number>)[i] ?? 1;
  it("füllt zuerst vorhandene Stapel, dann neue Plätze", () => {
    const p = placeItems([{ id: "s1", item: "fell", count: 18, enhancement: 0 }], 16, [{ item: "fell", count: 25 }], stackOf);
    expect(p.updates).toEqual([{ id: "s1", count: 20 }]);
    expect(p.creates).toEqual([{ item: "fell", count: 20 }, { item: "fell", count: 3 }]);
    expect(p.notAdded).toEqual([]);
    expect(p.added).toEqual([{ item: "fell", count: 25 }]);
  });
  it("nicht stapelbare Dinge brauchen je einen Platz", () => {
    const p = placeItems([], 16, [{ item: "schwert", count: 3 }], stackOf);
    expect(p.creates).toHaveLength(3);
  });
  it("verbesserte Gegenstände werden nicht mit unverbesserten gestapelt", () => {
    const p = placeItems([{ id: "s1", item: "fell", count: 1, enhancement: 2 }], 16, [{ item: "fell", count: 1 }], stackOf);
    expect(p.updates).toEqual([]);
    expect(p.creates).toEqual([{ item: "fell", count: 1 }]);
  });
  it("volles Inventar: Rest landet in notAdded, Stapel werden trotzdem aufgefüllt", () => {
    const full = Array.from({ length: 16 }, (_, i) => ({ id: `s${i}`, item: i === 0 ? "fell" : "stein", count: i === 0 ? 19 : 1, enhancement: 0 }));
    const p = placeItems(full, 16, [{ item: "fell", count: 3 }, { item: "schwert", count: 1 }], stackOf);
    expect(p.updates).toEqual([{ id: "s0", count: 20 }]);
    expect(p.creates).toEqual([]);
    expect(p.notAdded).toEqual([{ item: "fell", count: 2 }, { item: "schwert", count: 1 }]);
    expect(p.added).toEqual([{ item: "fell", count: 1 }]);
  });
  it("Inventargröße: 16 + Taschenplätze", () => {
    expect(capacityOf([])).toBe(BASE_SLOTS);
    expect(capacityOf([8, 10])).toBe(34);
  });
});

const SERVER_KEY = "zonen-server-schluessel-".padEnd(40, "l");
const content = loadGameContent();
let db: Db;
let internal: Hono;
let charId = "";
const rolls: number[] = [];

const srv = (method: string, path: string, body?: unknown) =>
  internal.request(path, {
    method,
    headers: { "content-type": "application/json", "x-server-key": SERVER_KEY },
    ...(body === undefined ? {} : { body: JSON.stringify(body) }),
  });

beforeAll(async () => {
  db = await openPglite("memory");
  await migrate(db);
  const cfg = { version: "test", jwtSecret: "l".repeat(40), serverKey: SERVER_KEY };
  const deps = { db, content, world: new WorldRegistry(), rng: () => (rolls.length ? rolls.shift()! : 0.99) };
  const pub = createPublicApp(cfg, deps);
  internal = createInternalApp(cfg, deps);
  const post = (path: string, body: unknown, token = "") =>
    pub.request(path, { method: "POST", headers: { "content-type": "application/json", authorization: `Bearer ${token}` }, body: JSON.stringify(body) });
  await post("/auth/register", { username: "Pluenderer", email: "p@example.org", password: "geheim-und-lang" });
  const { accessToken } = await (await post("/auth/login", { username: "Pluenderer", password: "geheim-und-lang" })).json();
  charId = (await (await post("/characters", { name: "Gunda", race: "mensch-aldren", class: "krieger" }, accessToken)).json()).id;
});
afterAll(() => db.close());

describe("interne API: Beute und Inventar", () => {
  it("nur mit Server-Schlüssel; Eingaben werden geprüft", async () => {
    expect((await internal.request(`/characters/${charId}/inventory`)).status).toBe(401);
    expect((await srv("POST", `/characters/${charId}/loot`, {})).status).toBe(400);
    expect((await srv("POST", "/characters/kein-uuid/loot", { creature: "graufichtenwolf" })).status).toBe(400);
    expect(await (await srv("POST", `/characters/${charId}/loot`, { creature: "gibt-es-nicht" })).json()).toEqual({ error: "kreatur_unbekannt" });
    expect((await srv("GET", "/characters/00000000-0000-4000-8000-000000000000/inventory")).status).toBe(404);
  });

  it("leeres Inventar: 16 Plätze", async () => {
    expect(await (await srv("GET", `/characters/${charId}/inventory`)).json()).toEqual({ capacity: 16, used: 0, items: [] });
  });

  it("Graufichtenwolf: gewürfelte Beute landet im Inventar", async () => {
    // wolfsfleisch 0,7 (Wurf 0,1 ✓, Menge 0,9 → 2), wolfsfell 0,5 (0,2 ✓), Splitter-3 0,3 (0,5 ✗), Splitter-2 0,03 (0,5 ✗)
    rolls.push(0.1, 0.9, 0.2, 0.5, 0.5);
    const res = await (await srv("POST", `/characters/${charId}/loot`, { creature: "graufichtenwolf" })).json();
    expect(res).toEqual({
      rolled: [{ item: "wolfsfleisch", count: 2 }, { item: "wolfsfell", count: 1 }],
      added: [{ item: "wolfsfleisch", count: 2 }, { item: "wolfsfell", count: 1 }],
      notAdded: [], inventoryFull: false,
    });
    const inv = await (await srv("GET", `/characters/${charId}/inventory`)).json();
    expect(inv.used).toBe(2);
    expect(inv.items.map((i: { item: string; count: number }) => [i.item, i.count])).toEqual([["wolfsfleisch", 2], ["wolfsfell", 1]]);
  });

  it("zweiter Wolf: gleiche Beute stapelt sich", async () => {
    rolls.push(0.1, 0.0, 0.2, 0.5, 0.5);
    await srv("POST", `/characters/${charId}/loot`, { creature: "graufichtenwolf" });
    const inv = await (await srv("GET", `/characters/${charId}/inventory`)).json();
    expect(inv.used).toBe(2);
    expect(inv.items.map((i: { item: string; count: number }) => [i.item, i.count])).toEqual([["wolfsfleisch", 3], ["wolfsfell", 2]]);
  });

  it("Quest-Beute nur mit aktiver Quest", async () => {
    const quest = content.creatures.find((c) => c.id === "wegelagerer")!.loot.find((l) => l.quest)!;
    rolls.push(0.0, 0.99, 0.99, 0.99, 0.99);           // ohne Quest: erster Eintrag übersprungen
    const without = await (await srv("POST", `/characters/${charId}/loot`, { creature: "wegelagerer" })).json();
    expect(without.rolled.some((d: { item: string }) => d.item === quest.item)).toBe(false);
    rolls.push(0.0, 0.99, 0.99, 0.99, 0.99, 0.99);
    const withQ = await (await srv("POST", `/characters/${charId}/loot`, { creature: "wegelagerer", activeQuests: [quest.quest] })).json();
    expect(withQ.rolled).toEqual([{ item: quest.item, count: 1 }]);
  });

  it("volles Inventar → inventoryFull, nichts geht verloren, was noch passt, kommt rein", async () => {
    const { used } = await (await srv("GET", `/characters/${charId}/inventory`)).json();
    for (let i = used; i < 16; i++)
      await db.query("INSERT INTO item_instances (character_id, item_id, count) VALUES ($1, 'stein-test', 1)", [charId]);
    rolls.push(0.1, 0.9, 0.2, 0.5, 0.5);                 // 2 Fleisch, 1 Fell – beide Stapel haben Platz
    const ok = await (await srv("POST", `/characters/${charId}/loot`, { creature: "graufichtenwolf" })).json();
    expect(ok.inventoryFull).toBe(false);
    rolls.push(0.99, 0.99, 0.0, 0.0, 0.99);              // 1 Amethystsplitter – neuer Platz nötig
    const full = await (await srv("POST", `/characters/${charId}/loot`, { creature: "graufichtenwolf" })).json();
    expect(full).toEqual({ rolled: [{ item: "amethyst-splitter-3", count: 1 }], added: [], notAdded: [{ item: "amethyst-splitter-3", count: 1 }], inventoryFull: true });
  });

  it("angelegte Tasche vergrößert das Inventar", async () => {
    const bag = content.items.find((i) => i.bagSlots)!;
    await db.query("INSERT INTO item_instances (character_id, item_id, count, container) VALUES ($1, $2, 1, 'tasche')", [charId, bag.id]);
    const inv = await (await srv("GET", `/characters/${charId}/inventory`)).json();
    expect(inv.capacity).toBe(16 + bag.bagSlots!);
    rolls.push(0.99, 0.99, 0.0, 0.0, 0.99);
    expect((await (await srv("POST", `/characters/${charId}/loot`, { creature: "graufichtenwolf" })).json()).inventoryFull).toBe(false);
  });
});
