import { Hono } from "hono";
import type { Config } from "./shared/config.js";

/**
 * Baut die öffentliche API zusammen. Jedes Modul (auth, characters, world, …)
 * hängt später hier seine Routen ein. Die App ist ohne Netzwerk testbar
 * (siehe app.test.ts), weil sie nur aus der Konfiguration erzeugt wird.
 */
export function createPublicApp(config: Config): Hono {
  const app = new Hono();

  app.get("/health", (c) =>
    c.json({
      status: "ok",
      service: "portalis-backend",
      version: config.version,
    }),
  );

  app.notFound((c) => c.json({ error: "not_found" }, 404));

  app.onError((err, c) => {
    console.error("Unerwarteter Fehler:", err);
    return c.json({ error: "internal_error" }, 500);
  });

  return app;
}
