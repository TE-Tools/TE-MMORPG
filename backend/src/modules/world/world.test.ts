import { afterAll, beforeAll, describe, expect, it } from "vitest";
import type { Hono } from "hono";
import { createInternalApp, createPublicApp } from "../../app.js";
import { openPglite, type Db } from "../../shared/db.js";
import { migrate } from "../../shared/migrate.js";
import { loadGameContent } from "../../shared/content.js";
import { WorldRegistry } from "./registry.js";

const SERVER_KEY = "zonen-server-schluessel-".padEnd(40, "z");
let db: Db;
let pub: Hono;
let internal: Hono;
let clock = 1_000_000;
const world = new WorldRegistry(() => clock);
let token = "";
let charId = "";

const call = (app: Hono, method: string, path: string, body?: unknown, headers: Record<string, string> = {}) =>
  app.request(path, {
    method,
    headers: { "content-type": "application/json", ...headers },
    ...(body === undefined ? {} : { body: JSON.stringify(body) }),
  });
const srv = (method: string, path: string, body?: unknown) => call(internal, method, path, body, { "x-server-key": SERVER_KEY });
const player = (method: string, path: string, body?: unknown) => call(pub, method, path, body, { authorization: `Bearer ${token}` });

beforeAll(async () => {
  db = await openPglite("memory");
  await migrate(db);
  const cfg = { version: "test", jwtSecret: "w".repeat(40), serverKey: SERVER_KEY };
  const deps = { db, content: loadGameContent(), world };
  pub = createPublicApp(cfg, deps);
  internal = createInternalApp(cfg, deps);
  await call(pub, "POST", "/auth/register", { username: "Weltgast", email: "w@example.org", password: "geheim-und-lang" });
  token = (await (await call(pub, "POST", "/auth/login", { username: "Weltgast", password: "geheim-und-lang" })).json()).accessToken;
  charId = (await (await player("POST", "/characters", { name: "Wanda", race: "mensch-aldren", class: "priester" })).json()).id;
});
afterAll(() => db.close());

describe("Weltverwaltung", () => {
  it("interne API nur mit Server-Schlüssel", async () => {
    expect((await call(internal, "POST", "/servers", { zone: "falkenrast", address: "x", port: 7777, capacity: 2 })).status).toBe(401);
    expect((await call(internal, "POST", "/servers", {}, { "x-server-key": "falsch" })).status).toBe(401);
  });

  it("ohne laufenden Zonenserver: Zone nicht verfügbar", async () => {
    const res = await player("POST", "/world/enter", { characterId: charId });
    expect(res.status).toBe(503);
    expect(await res.json()).toMatchObject({ error: "zone_nicht_verfuegbar", zone: "falkenrast" });
  });

  it("Welt betreten → Ticket → Zonenserver löst es genau einmal ein", async () => {
    const reg = await (await srv("POST", "/servers", { zone: "falkenrast", address: "127.0.0.1", port: 7777, capacity: 2 })).json();
    const enter = await (await player("POST", "/world/enter", { characterId: charId })).json();
    expect(enter).toMatchObject({ zone: "falkenrast", address: "127.0.0.1", port: 7777 });

    const first = await srv("POST", "/tickets/redeem", { ticket: enter.ticket, serverId: reg.serverId });
    expect(first.status).toBe(200);
    expect((await first.json()).character).toMatchObject({ name: "Wanda", zone: "falkenrast", level: 1 });

    const again = await srv("POST", "/tickets/redeem", { ticket: enter.ticket, serverId: reg.serverId });
    expect(again.status).toBe(401);
  });

  it("ein Ticket gilt nur für seinen Server und nur 60 Sekunden", async () => {
    const other = await (await srv("POST", "/servers", { zone: "graufichtenwald", address: "127.0.0.1", port: 7778, capacity: 50 })).json();
    const enter = await (await player("POST", "/world/enter", { characterId: charId })).json();
    expect((await srv("POST", "/tickets/redeem", { ticket: enter.ticket, serverId: other.serverId })).status).toBe(401);

    const late = await (await player("POST", "/world/enter", { characterId: charId })).json();
    const sid = world.alive("falkenrast")[0]!.id;
    clock += 61_000;
    // Herzschlag halten, damit nur das Ticket abläuft, nicht der Server
    expect(world.heartbeat(sid, 0)).toBe(true);
    expect((await srv("POST", "/tickets/redeem", { ticket: late.ticket, serverId: sid })).status).toBe(401);
  });

  it("Wunschgebiet: der Client nennt die Karte, in die er will", async () => {
    await srv("POST", "/servers", { zone: "glutkessel", address: "*", port: 7779, capacity: 50 });
    const res = await player("POST", "/world/enter", { characterId: charId, zone: "glutkessel" });
    expect(res.status).toBe(200);
    expect(await res.json()).toMatchObject({ zone: "glutkessel", address: "*", port: 7779 });
    expect((await player("POST", "/world/enter", { characterId: charId, zone: "Böse/Zone" })).status).toBe(400);
    expect((await player("POST", "/world/enter", { characterId: charId, zone: "zollfeste" })).status).toBe(503);
  });

  it("fremde Charaktere kann man nicht betreten", async () => {
    expect((await player("POST", "/world/enter", { characterId: "00000000-0000-4000-8000-000000000000" })).status).toBe(404);
  });

  it("volle Ebene → zweite Ebene; Server ohne Herzschlag fällt raus", async () => {
    const w = new WorldRegistry(() => clock);
    const a = w.register({ zone: "z", address: "a", port: 1, capacity: 2 });
    const b = w.register({ zone: "z", address: "b", port: 2, capacity: 2 });
    w.heartbeat(a.id, 1);
    expect(w.pick("z")!.id).toBe(a.id); // vollste Ebene mit Platz zuerst
    w.issueTicket(a, "acc", "ch"); // a jetzt voll (1 Spieler + 1 unterwegs)
    expect(w.pick("z")!.id).toBe(b.id);
    expect(w.pick("z", [a.id])!.id).toBe(b.id); // auch Gruppe kann nicht in volle Ebene
    clock += 16_000;
    w.heartbeat(b.id, 0);
    expect(w.alive("z").map((s) => s.id)).toEqual([b.id]);
  });
});
