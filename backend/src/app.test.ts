import { describe, expect, it } from "vitest";
import { createPublicApp } from "./app.js";
import { loadConfig } from "./shared/config.js";

describe("öffentliche API", () => {
  const app = createPublicApp({ publicPort: 0, version: "test" });

  it("meldet sich bei /health als gesund", async () => {
    const res = await app.request("/health");
    expect(res.status).toBe(200);
    expect(await res.json()).toEqual({
      status: "ok",
      service: "portalis-backend",
      version: "test",
    });
  });

  it("antwortet bei unbekannten Pfaden mit 404 als JSON", async () => {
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
});
