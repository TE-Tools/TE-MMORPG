import { afterAll, beforeAll, describe, expect, it } from "vitest";
import type { Hono } from "hono";
import { createInternalApp, createPublicApp } from "../../app.js";
import { openPglite, type Db } from "../../shared/db.js";
import { migrate } from "../../shared/migrate.js";
import { loadGameContent } from "../../shared/content.js";
import { WorldRegistry } from "../world/registry.js";
import { applyXp, levelFromTotalXp, maxLevel, totalXp } from "../combat/rules.js";
import { MAX_XP_PER_GRANT } from "./service.js";

const content = loadGameContent();
const TABLE = content.progression.find((p) => p.id === "erfahrung")!.xpToNext;
const TOP = TABLE.length + 1;

describe("applyXp (Rechenregel)", () => {
  const T = [400, 1200, 2300]; // kleine Tabelle: Höchststufe 4

  it("unterhalb der Grenze bleibt die Stufe", () => {
    expect(applyXp(1, 0, 399, T)).toEqual({ level: 1, xp: 399, levelUps: 0 });
  });
  it("genau an der Stufengrenze steigt man auf, Rest 0", () => {
    expect(applyXp(1, 0, 400, T)).toEqual({ level: 2, xp: 0, levelUps: 1 });
    expect(applyXp(1, 399, 1, T)).toEqual({ level: 2, xp: 0, levelUps: 1 });
  });
  it("ein Punkt über der Grenze bleibt als Rest", () => {
    expect(applyXp(1, 0, 401, T)).toEqual({ level: 2, xp: 1, levelUps: 1 });
  });
  it("mehrere Stufen auf einmal", () => {
    expect(applyXp(1, 0, 400 + 1200 + 5, T)).toEqual({ level: 3, xp: 5, levelUps: 2 });
  });
  it("Höchststufe: Rest verfällt, xp = 0", () => {
    expect(applyXp(1, 0, 1_000_000, T)).toEqual({ level: 4, xp: 0, levelUps: 3 });
    expect(applyXp(4, 0, 500, T)).toEqual({ level: 4, xp: 0, levelUps: 0 });
    expect(applyXp(3, 2299, 1, T)).toEqual({ level: 4, xp: 0, levelUps: 1 });
  });
  it("0 Erfahrung ändert nichts, negative ist ein Fehler", () => {
    expect(applyXp(2, 10, 0, T)).toEqual({ level: 2, xp: 10, levelUps: 0 });
    expect(() => applyXp(2, 10, -1, T)).toThrow(RangeError);
    expect(() => applyXp(2, 10, 1.5, T)).toThrow(RangeError);
  });
  it("Gesamt-Erfahrung ↔ Stufe passen zusammen", () => {
    expect(levelFromTotalXp(0, T)).toEqual({ level: 1, xp: 0 });
    expect(levelFromTotalXp(1600, T)).toEqual({ level: 3, xp: 0 });
    expect(levelFromTotalXp(1601, T)).toEqual({ level: 3, xp: 1 });
    expect(totalXp(3, 1, T)).toBe(1601);
    expect(maxLevel(T)).toBe(4);
  });
  it("mit der echten Tabelle: Höchststufe 60", () => {
    expect(TOP).toBe(60);
    const sum = TABLE.reduce((a, b) => a + b, 0);
    expect(levelFromTotalXp(sum - 1, TABLE).level).toBe(59);
    expect(levelFromTotalXp(sum, TABLE)).toEqual({ level: 60, xp: 0 });
  });
});

const SERVER_KEY = "zonen-server-schluessel-".padEnd(40, "p");
let db: Db;
let pub: Hono;
let internal: Hono;
let charId = "";

const call = (app: Hono, path: string, body: unknown, headers: Record<string, string>) =>
  app.request(path, { method: "POST", headers: { "content-type": "application/json", ...headers }, body: JSON.stringify(body) });
const grant = (id: string, body: unknown) => call(internal, `/characters/${id}/xp`, body, { "x-server-key": SERVER_KEY });

beforeAll(async () => {
  db = await openPglite("memory");
  await migrate(db);
  const cfg = { version: "test", jwtSecret: "e".repeat(40), serverKey: SERVER_KEY };
  const deps = { db, content, world: new WorldRegistry() };
  pub = createPublicApp(cfg, deps);
  internal = createInternalApp(cfg, deps);
  await call(pub, "/auth/register", { username: "Sammlerin", email: "s@example.org", password: "geheim-und-lang" }, {});
  const login = await (await call(pub, "/auth/login", { username: "Sammlerin", password: "geheim-und-lang" }, {})).json();
  const ch = await call(pub, "/characters", { name: "Edda", race: "mensch-aldren", class: "krieger" }, { authorization: `Bearer ${login.accessToken}` });
  charId = (await ch.json()).id;
});
afterAll(() => db.close());

describe("POST /characters/:id/xp (interne API)", () => {
  it("nur mit Server-Schlüssel und nicht über die öffentliche API", async () => {
    expect((await call(internal, `/characters/${charId}/xp`, { amount: 10, source: "test" }, {})).status).toBe(401);
    expect((await call(pub, `/characters/${charId}/xp`, { amount: 10, source: "test" }, { "x-server-key": SERVER_KEY })).status).not.toBe(200);
  });

  it("prüft Betrag, Quelle und ID", async () => {
    for (const body of [{ amount: 0, source: "x" }, { amount: -5, source: "x" }, { amount: 1.5, source: "x" },
      { amount: MAX_XP_PER_GRANT + 1, source: "x" }, { amount: 10 }, { amount: 10, source: "" }])
      expect((await grant(charId, body)).status, JSON.stringify(body)).toBe(400);
    expect((await grant("kein-uuid", { amount: 10, source: "x" })).status).toBe(400);
    expect((await grant("00000000-0000-4000-8000-000000000000", { amount: 10, source: "x" })).status).toBe(404);
  });

  it("knapp unter der Grenze: kein Aufstieg", async () => {
    const res = await grant(charId, { amount: TABLE[0]! - 1, source: "kill:wegelagerer" });
    expect(res.status).toBe(200);
    expect(await res.json()).toEqual({ xp: TABLE[0]! - 1, level: 1, levelUp: false, levelUps: 0, maxLevel: 60 });
  });

  it("genau an der Grenze: Aufstieg auf Stufe 2, Rest 0", async () => {
    expect(await (await grant(charId, { amount: 1, source: "kill:wegelagerer" })).json()).toMatchObject({ xp: 0, level: 2, levelUp: true, levelUps: 1 });
  });

  it("mehrere Stufen auf einmal und gespeichert", async () => {
    const amount = TABLE[1]! + TABLE[2]! + 7;
    expect(await (await grant(charId, { amount, source: "quest:test" })).json()).toMatchObject({ xp: 7, level: 4, levelUp: true, levelUps: 2 });
    const [row] = await db.query<{ level: number; xp: string }>("SELECT level, xp FROM characters WHERE id = $1", [charId]);
    expect({ level: row!.level, xp: Number(row!.xp) }).toEqual({ level: 4, xp: 7 });
  });

  it("Höchststufe: bleibt bei 60, xp 0", async () => {
    await db.query("UPDATE characters SET level = 59, xp = 0 WHERE id = $1", [charId]);
    expect(await (await grant(charId, { amount: MAX_XP_PER_GRANT, source: "test" })).json()).toMatchObject({ level: 59, levelUp: false });
    await db.query("UPDATE characters SET level = 59, xp = $2 WHERE id = $1", [charId, TABLE[58]! - 1]);
    expect(await (await grant(charId, { amount: 5000, source: "test" })).json()).toEqual({ xp: 0, level: 60, levelUp: true, levelUps: 1, maxLevel: 60 });
    expect(await (await grant(charId, { amount: 5000, source: "test" })).json()).toEqual({ xp: 0, level: 60, levelUp: false, levelUps: 0, maxLevel: 60 });
  });

  it("gleichzeitige Gutschriften gehen nicht verloren", async () => {
    await db.query("UPDATE characters SET level = 1, xp = 0 WHERE id = $1", [charId]);
    await Promise.all(Array.from({ length: 8 }, () => grant(charId, { amount: 50, source: "kill:test" })));
    const [row] = await db.query<{ level: number; xp: string }>("SELECT level, xp FROM characters WHERE id = $1", [charId]);
    expect(totalXp(row!.level, Number(row!.xp), TABLE)).toBe(400);
  });

  it("jede Gutschrift steht im Protokoll", async () => {
    const [{ n }] = (await db.query<{ n: number }>(
      "SELECT count(*)::int AS n FROM xp_log WHERE character_id = $1 AND source = 'kill:wegelagerer'", [charId])) as [{ n: number }];
    expect(n).toBe(2);
    const [up] = await db.query<{ level_before: number; level_after: number }>(
      "SELECT level_before, level_after FROM xp_log WHERE character_id = $1 AND source = 'quest:test'", [charId]);
    expect(up).toEqual({ level_before: 2, level_after: 4 });
  });

  it("gelöschte Charaktere bekommen nichts", async () => {
    await db.query("UPDATE characters SET deleted_at = now() WHERE id = $1", [charId]);
    expect((await grant(charId, { amount: 10, source: "x" })).status).toBe(404);
  });
});
