import { Hono } from "hono";
import { Readable } from "node:stream";
import type { LauncherService } from "./service.js";

/**
 * Öffentliche Launcher-Routen (ohne Login: der Launcher braucht sie schon vor dem Anmelden).
 *   GET /launcher/info      – Serverfassung, Spielfassung, laufende Wartung
 *   GET /launcher/news      – Neuigkeiten, Patchnotes, Wartungen, Events
 *   GET /launcher/manifest  – Dateiliste der aktuellen Spielfassung (Pfad, Größe, SHA-256)
 *   GET /launcher/files/*   – eine Datei aus der Liste
 */
export function launcherRoutes(launcher: LauncherService, serverVersion: string): Hono {
  const r = new Hono();

  r.get("/info", (c) => {
    const m = launcher.getManifest();
    const w = launcher.getMaintenance();
    return c.json({
      serverVersion,
      gameVersion: m?.version ?? null,
      totalSize: m?.totalSize ?? 0,
      maintenance: w ? { active: true, title: w.title, text: w.text } : { active: false },
    });
  });

  r.get("/news", (c) => c.json({ items: launcher.getNews() }));

  r.get("/manifest", (c) => {
    const m = launcher.getManifest();
    if (!m) return c.json({ error: "keine_fassung" }, 404);
    return c.json(m);
  });

  r.get("/files/*", (c) => {
    const prefix = "/launcher/files/";
    const url = new URL(c.req.url);
    const at = url.pathname.indexOf(prefix);
    const rel = at >= 0 ? decodeURIComponent(url.pathname.slice(at + prefix.length)) : "";
    const file = launcher.openFile(rel);
    if (!file) return c.json({ error: "nicht_gefunden" }, 404);
    const body = Readable.toWeb(file.stream() as Readable) as ReadableStream;
    return new Response(body, {
      headers: {
        "content-type": "application/octet-stream",
        "content-length": String(file.entry.size),
        "x-sha256": file.entry.sha256,
      },
    });
  });

  return r;
}
