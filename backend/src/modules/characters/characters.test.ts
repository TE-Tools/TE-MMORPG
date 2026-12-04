import { WorldRegistry } from "../world/registry.js";
import { afterAll, beforeAll, describe, expect, it } from "vitest";
import type { Hono } from "hono";
import { createPublicApp } from "../../app.js";
import { openPglite, type Db } from "../../shared/db.js";
import { migrate } from "../../shared/migrate.js";
import { loadGameContent } from "../../shared/content.js";
import { MAX_CHARACTERS_PER_ACCOUNT } from "./service.js";

let db: Db;
let app: Hono;
let tokenA = "";
let tokenB = "";

const json = (method: string, path: string, token: string, body?: unknown) =>
  app.request(path, {
    method,
    headers: { "content-type": "application/json", authorization: `Bearer ${token}` },
    ...(body === undefined ? {} : { body: JSON.stringify(body) }),
  });

async function account(name: string): Promise<string> {
  await json("POST", "/auth/register", "", { username: name, email: `${name}@example.org`, password: "geheim-und-lang" });
  const res = await json("POST", "/auth/login", "", { username: name, password: "geheim-und-lang" });
  return (await res.json()).accessToken;
}

beforeAll(async () => {
  db = await openPglite("memory");
  await migrate(db);
  app = createPublicApp({ version: "test", jwtSecret: "y".repeat(40) }, { db, content: loadGameContent(), world: new WorldRegistry() });
  tokenA = await account("Spieler_A");
  tokenB = await account("Spieler_B");
});
afterAll(() => db.close());

describe("Charaktere", () => {
  it("ohne Anmeldung gibt es keine Charaktere", async () => {
    expect((await app.request("/characters")).status).toBe(401);
  });

  it("zeigt Völker mit ihren erlaubten Klassen", async () => {
    const res = await json("GET", "/characters/options", tokenA);
    const { races } = await res.json();
    const mensch = races.find((r: { id: string }) => r.id === "mensch-aldren");
    expect(mensch.classes.map((c: { id: string }) => c.id).sort()).toEqual(["krieger", "priester"]);
  });

  it("legt einen Charakter im Startgebiet seines Volkes an", async () => {
    const res = await json("POST", "/characters", tokenA, { name: "Aldwin", race: "mensch-aldren", class: "krieger" });
    expect(res.status).toBe(201);
    expect(await res.json()).toMatchObject({ name: "Aldwin", level: 1, zone: "falkenrast" });
  });

  it("Namen sind weltweit eindeutig, egal in welcher Schreibweise", async () => {
    const res = await json("POST", "/characters", tokenB, { name: "Aldwin", race: "mensch-aldren", class: "priester" });
    expect(res.status).toBe(409);
    expect(await res.json()).toEqual({ error: "name_vergeben" });
  });

  it("prüft Namen, Volk und erlaubte Klasse", async () => {
    const bad = async (body: object) => (await (await json("POST", "/characters", tokenA, body)).json()).error;
    expect(await bad({ name: "x", race: "mensch-aldren", class: "krieger" })).toBe("name_ungueltig");
    expect(await bad({ name: "Bob1", race: "mensch-aldren", class: "krieger" })).toBe("name_ungueltig");
    expect(await bad({ name: "Brann", race: "zwerg", class: "krieger" })).toBe("volk_unbekannt");
    expect(await bad({ name: "Brann", race: "mensch-aldren", class: "druide" })).toBe("klasse_unbekannt");
  });

  it("jeder sieht nur seine eigenen Charaktere und kann nur diese löschen", async () => {
    const listA = (await (await json("GET", "/characters", tokenA)).json()).characters;
    const listB = (await (await json("GET", "/characters", tokenB)).json()).characters;
    expect(listA.map((c: { name: string }) => c.name)).toEqual(["Aldwin"]);
    expect(listB).toEqual([]);
    expect((await json("DELETE", `/characters/${listA[0].id}`, tokenB)).status).toBe(404);
    expect((await json("DELETE", `/characters/${listA[0].id}`, tokenA)).status).toBe(204);
    expect((await (await json("GET", "/characters", tokenA)).json()).characters).toEqual([]);
  });

  it("ein gelöschter Name wird wieder frei", async () => {
    const res = await json("POST", "/characters", tokenB, { name: "Aldwin", race: "mensch-aldren", class: "priester" });
    expect(res.status).toBe(201);
  });

  it(`höchstens ${MAX_CHARACTERS_PER_ACCOUNT} Charaktere je Konto`, async () => {
    const names = ["Ada", "Bea", "Cora", "Dora", "Ella", "Frida", "Greta", "Hedi", "Ida", "Jule", "Karla"];
    const codes: number[] = [];
    for (const name of names) codes.push((await json("POST", "/characters", tokenA, { name, race: "mensch-aldren", class: "priester" })).status);
    expect(codes.filter((c) => c === 201)).toHaveLength(MAX_CHARACTERS_PER_ACCOUNT);
    expect(codes.at(-1)).toBe(409);
  });

  it("P2-25/E65: Vor- und Nachname, Spiel-Kennung „mensch“ und Skillung als Startklasse", async () => {
    const res = await json("POST", "/characters", tokenB, { firstName: "Zerah", lastName: "Aschenglut", race: "ezhari", class: "fernkampf" });
    expect(res.status).toBe(201);
    expect(await res.json()).toMatchObject({ name: "Zerah Aschenglut", firstName: "Zerah", lastName: "Aschenglut", race: "ezhari", class: "fernkampf" });
    const mensch = await json("POST", "/characters", tokenB, { firstName: "Ilka", lastName: "Falkner", race: "mensch", class: "tank" });
    expect(await mensch.json()).toMatchObject({ race: "mensch-aldren", zone: "falkenrast" });
    // ganzer Name eindeutig, egal in welcher Schreibweise
    const twin = await json("POST", "/characters", tokenA, { name: "zerah aschenglut", firstName: "Zerah", lastName: "Aschenglut", race: "ezhari", class: "heiler" });
    expect(twin.status).toBe(409);
    const bad = async (body: object) => (await (await json("POST", "/characters", tokenB, body)).json()).error;
    expect(await bad({ firstName: "Zerah", race: "ezhari", class: "tank" })).toBe("name_ungueltig");
    expect(await bad({ firstName: "Zerah", lastName: "x", race: "ezhari", class: "tank" })).toBe("name_ungueltig");
    expect(await bad({ race: "ezhari", class: "tank" })).toBe("name_ungueltig");
    expect(await bad({ firstName: "Kesh", lastName: "Glut", race: "ezhari", class: "magier" })).toBe("klasse_unbekannt");
  });
});
