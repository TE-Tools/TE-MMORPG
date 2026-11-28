import { afterAll, beforeAll, describe, expect, it } from "vitest";
import { Hono } from "hono";
import { openPglite, type Db } from "../../shared/db.js";
import { migrate } from "../../shared/migrate.js";
import { AuthService } from "./service.js";
import { authRoutes } from "./routes.js";
import { RateLimiter } from "../../shared/rate-limit.js";

let db: Db;
let app: Hono;
const secret = "test-geheimnis-".padEnd(40, "x");

beforeAll(async () => {
  db = await openPglite("memory");
  await migrate(db);
  app = new Hono().route("/auth", authRoutes(new AuthService(db, secret), new RateLimiter(5, 60_000)));
});
afterAll(() => db.close());

const post = (path: string, body: unknown) =>
  app.request(`/auth${path}`, { method: "POST", headers: { "content-type": "application/json" }, body: JSON.stringify(body) });

describe("Konto anlegen", () => {
  it("legt ein Konto an", async () => {
    const res = await post("/register", { username: "Thomas", email: "t@example.org", password: "geheim-und-lang" });
    expect(res.status).toBe(201);
    expect((await res.json()).accountId).toMatch(/[0-9a-f-]{36}/);
  });

  it("lehnt denselben Namen in anderer Schreibweise ab", async () => {
    const res = await post("/register", { username: "thomas", email: "x@example.org", password: "geheim-und-lang" });
    expect(res.status).toBe(409);
    expect(await res.json()).toEqual({ error: "name_vergeben" });
  });

  it("lehnt eine schon benutzte E-Mail ab", async () => {
    const res = await post("/register", { username: "Anna", email: "T@example.org", password: "geheim-und-lang" });
    expect(res.status).toBe(409);
    expect(await res.json()).toEqual({ error: "email_vergeben" });
  });

  it("lehnt zu kurze Passwörter und falsche Namen ab", async () => {
    expect((await post("/register", { username: "Bert", email: "b@example.org", password: "kurz" })).status).toBe(400);
    expect((await post("/register", { username: "a b", email: "c@example.org", password: "geheim-und-lang" })).status).toBe(400);
  });

  it("speichert das Passwort nicht im Klartext", async () => {
    const [row] = await db.query<{ password_hash: string }>("SELECT password_hash FROM accounts WHERE username = 'Thomas'");
    expect(row!.password_hash.startsWith("$argon2id$")).toBe(true);
  });
});

describe("Anmelden, angemeldet bleiben, abmelden", () => {
  it("meldet mit richtigem Passwort an und /me kennt das Konto", async () => {
    const res = await post("/login", { username: "THOMAS", password: "geheim-und-lang" });
    expect(res.status).toBe(200);
    const tokens = await res.json();
    const me = await app.request("/auth/me", { headers: { authorization: `Bearer ${tokens.accessToken}` } });
    expect(await me.json()).toMatchObject({ username: "Thomas" });
  });

  it("lehnt falsches Passwort und unbekannte Namen gleich ab", async () => {
    const a = await post("/login", { username: "Thomas", password: "falsch-falsch" });
    const b = await post("/login", { username: "Niemand", password: "falsch-falsch" });
    expect(a.status).toBe(401);
    expect(b.status).toBe(401);
    expect(await a.json()).toEqual(await b.json());
  });

  it("ohne gültiges Token gibt es kein /me", async () => {
    expect((await app.request("/auth/me")).status).toBe(401);
    expect((await app.request("/auth/me", { headers: { authorization: "Bearer quatsch" } })).status).toBe(401);
  });

  it("erneuert Tokens und erkennt ein gestohlenes, schon benutztes Erneuerungstoken", async () => {
    const first = await (await post("/login", { username: "Thomas", password: "geheim-und-lang" })).json();
    const second = await post("/refresh", { refreshToken: first.refreshToken });
    expect(second.status).toBe(200);
    const fresh = await second.json();

    // Das alte Token wird noch einmal benutzt → abgelehnt, und alle Anmeldungen enden.
    expect((await post("/refresh", { refreshToken: first.refreshToken })).status).toBe(401);
    expect((await post("/refresh", { refreshToken: fresh.refreshToken })).status).toBe(401);
  });

  it("nach dem Abmelden ist das Erneuerungstoken ungültig", async () => {
    const t = await (await post("/login", { username: "Thomas", password: "geheim-und-lang" })).json();
    expect((await post("/logout", { refreshToken: t.refreshToken })).status).toBe(204);
    expect((await post("/refresh", { refreshToken: t.refreshToken })).status).toBe(401);
  });

  it("bremst zu viele Anmeldeversuche", async () => {
    const codes: number[] = [];
    for (let i = 0; i < 7; i++) codes.push((await post("/login", { username: "Bremse", password: "falsch-falsch" })).status);
    expect(codes.slice(0, 5).every((c) => c === 401)).toBe(true);
    expect(codes.slice(5)).toEqual([429, 429]);
  });
});
