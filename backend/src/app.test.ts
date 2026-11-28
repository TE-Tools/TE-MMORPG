import { WorldRegistry } from "./modules/world/registry.js";
import { afterAll, beforeAll, describe, expect, it } from "vitest";
import { createPublicApp } from "./app.js";
import { loadConfig } from "./shared/config.js";
import { openPglite, type Db } from "./shared/db.js";
import { migrate } from "./shared/migrate.js";
import { loadGameContent } from "./shared/content.js";

const content = loadGameContent();
let db: Db;
beforeAll(async () => {
  db = await openPglite("memory");
  await migrate(db);
});
afterAll(() => db.close());

describe("öffentliche API", () => {
  it("meldet sich bei /health als gesund", async () => {
    const app = createPublicApp({ version: "test", jwtSecret: "x".repeat(32) }, { db, content, world: new WorldRegistry() });
    const res = await app.request("/health");
    expect(res.status).toBe(200);
    expect(await res.json()).toEqual({ status: "ok", service: "portalis-backend", version: "test" });
  });

  it("antwortet bei unbekannten Pfaden mit 404 als JSON", async () => {
    const app = createPublicApp({ version: "test", jwtSecret: "x".repeat(32) }, { db, content, world: new WorldRegistry() });
    const res = await app.request("/gibt-es-nicht");
    expect(res.status).toBe(404);
    expect(await res.json()).toEqual({ error: "not_found" });
  });
});

describe("Konfiguration", () => {
  it("nimmt ohne Angaben Port 8080", () => {
    expect(loadConfig({}).publicPort).toBe(8080);
  });

  it("lehnt ungültige Ports ab", () => {
    expect(() => loadConfig({ PORTALIS_PUBLIC_PORT: "abc" })).toThrow();
    expect(() => loadConfig({ PORTALIS_PUBLIC_PORT: "70000" })).toThrow();
  });

  it("verlangt im Betrieb einen geheimen Schlüssel", () => {
    expect(() => loadConfig({ NODE_ENV: "production" })).toThrow();
    expect(() => loadConfig({ PORTALIS_JWT_SECRET: "zu-kurz" })).toThrow();
  });
});
