import { Hono } from "hono";
import type { Content } from "@portalis/content";
import type { Config } from "./shared/config.js";
import type { Db } from "./shared/db.js";
import { AuthService } from "./modules/auth/service.js";
import { authRoutes } from "./modules/auth/routes.js";
import { CharacterService } from "./modules/characters/service.js";
import { characterRoutes } from "./modules/characters/routes.js";

export interface Deps {
  db: Db;
  content: Content;
}

/**
 * Baut die öffentliche API zusammen. Jedes Modul (auth, characters, world, …)
 * hängt hier seine Routen ein. Die App ist ohne Netzwerk testbar.
 */
export function createPublicApp(config: Pick<Config, "version" | "jwtSecret">, deps: Deps): Hono {
  const app = new Hono();
  const auth = new AuthService(deps.db, config.jwtSecret);
  const characters = new CharacterService(deps.db, deps.content);

  app.get("/health", (c) =>
    c.json({
      status: "ok",
      service: "portalis-backend",
      version: config.version,
    }),
  );

  app.route("/auth", authRoutes(auth));
  app.route("/characters", characterRoutes(auth, characters));

  app.notFound((c) => c.json({ error: "not_found" }, 404));

  app.onError((err, c) => {
    console.error("Unerwarteter Fehler:", err);
    return c.json({ error: "internal_error" }, 500);
  });

  return app;
}
