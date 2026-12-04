import { afterAll, beforeAll, describe, expect, it } from "vitest";
import { mkdtempSync, mkdirSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { createHash } from "node:crypto";
import { createPublicApp } from "../../app.js";
import { openPglite, type Db } from "../../shared/db.js";
import { migrate } from "../../shared/migrate.js";
import { loadGameContent } from "../../shared/content.js";
import { WorldRegistry } from "../world/registry.js";
import { LauncherService, type Manifest } from "./service.js";

const content = loadGameContent();
let db: Db;
let dir: string;
const sha = (s: string) => createHash("sha256").update(s).digest("hex");

function app(withManifest = true) {
  const release = join(dir, withManifest ? "release" : "leer");
  return createPublicApp(
    { version: "test", jwtSecret: "x".repeat(32) },
    { db, content, world: new WorldRegistry(), launcher: new LauncherService(release, join(dir, "news.json")) },
  );
}

beforeAll(async () => {
  db = await openPglite("memory");
  await migrate(db);
  dir = mkdtempSync(join(tmpdir(), "portalis-launcher-"));
  mkdirSync(join(dir, "release", "Portalis", "Content"), { recursive: true });
  mkdirSync(join(dir, "leer"));
  writeFileSync(join(dir, "release", "Portalis.exe"), "EXE");
  writeFileSync(join(dir, "release", "Portalis", "Content", "a.pak"), "PAKDATEN");
  writeFileSync(join(dir, "geheim.txt"), "nicht herausgeben");
  const manifest: Manifest = {
    version: "2026.12.04-1",
    exe: "Portalis.exe",
    createdAt: "2026-12-04T10:00:00Z",
    totalSize: 11,
    files: [
      { path: "Portalis.exe", size: 3, sha256: sha("EXE") },
      { path: "Portalis/Content/a.pak", size: 8, sha256: sha("PAKDATEN") },
    ],
  };
  writeFileSync(join(dir, "release", "manifest.json"), JSON.stringify(manifest));
  writeFileSync(
    join(dir, "news.json"),
    JSON.stringify({
      items: [
        { id: "a", kind: "news", title: "Alt", date: "2026-12-01", text: "x" },
        { id: "b", kind: "wartung", title: "Wartung", date: "2026-12-04", text: "bis 18 Uhr", active: true },
      ],
    }),
  );
});
afterAll(() => {
  db.close();
  rmSync(dir, { recursive: true, force: true });
});

describe("Launcher", () => {
  it("meldet Spielfassung und laufende Wartung", async () => {
    const res = await app().request("/launcher/info");
    expect(res.status).toBe(200);
    expect(await res.json()).toEqual({
      serverVersion: "test",
      gameVersion: "2026.12.04-1",
      totalSize: 11,
      maintenance: { active: true, title: "Wartung", text: "bis 18 Uhr" },
    });
  });

  it("liefert Neuigkeiten, neueste zuerst", async () => {
    const res = await app().request("/launcher/news");
    const body = (await res.json()) as { items: { id: string }[] };
    expect(body.items.map((i) => i.id)).toEqual(["b", "a"]);
  });

  it("liefert die Dateiliste", async () => {
    const res = await app().request("/launcher/manifest");
    expect(res.status).toBe(200);
    expect(((await res.json()) as Manifest).files).toHaveLength(2);
  });

  it("ohne Freigabe: 404 und leere Fassung", async () => {
    expect((await app(false).request("/launcher/manifest")).status).toBe(404);
    expect(((await (await app(false).request("/launcher/info")).json()) as { gameVersion: unknown }).gameVersion).toBeNull();
  });

  it("gibt Dateien aus der Liste heraus, mit Größe und Prüfsumme", async () => {
    const res = await app().request("/launcher/files/Portalis/Content/a.pak");
    expect(res.status).toBe(200);
    expect(res.headers.get("content-length")).toBe("8");
    expect(res.headers.get("x-sha256")).toBe(sha("PAKDATEN"));
    expect(await res.text()).toBe("PAKDATEN");
  });

  it("gibt nichts heraus, was nicht in der Liste steht", async () => {
    expect((await app().request("/launcher/files/manifest.json")).status).toBe(404);
    expect((await app().request("/launcher/files/../geheim.txt")).status).toBe(404);
    expect((await app().request("/launcher/files/%2E%2E%2Fgeheim.txt")).status).toBe(404);
  });
});
