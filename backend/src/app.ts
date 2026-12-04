import { Hono } from "hono";
import type { Content } from "@portalis/content";
import type { Config } from "./shared/config.js";
import type { Db } from "./shared/db.js";
import { AuthService } from "./modules/auth/service.js";
import { authRoutes } from "./modules/auth/routes.js";
import { CharacterService } from "./modules/characters/service.js";
import { characterRoutes } from "./modules/characters/routes.js";
import { WorldRegistry } from "./modules/world/registry.js";
import { internalWorldRoutes, worldRoutes } from "./modules/world/routes.js";
import { ProgressionService } from "./modules/progression/service.js";
import { internalProgressionRoutes } from "./modules/progression/routes.js";
import { LootService } from "./modules/loot/service.js";
import { internalLootRoutes } from "./modules/loot/routes.js";
import type { Rng } from "./modules/loot/rules.js";
import type { LauncherService } from "./modules/launcher/service.js";
import { launcherRoutes } from "./modules/launcher/routes.js";

export interface Deps {
  db: Db;
  content: Content;
  world: WorldRegistry;
  /** Zufall für Beute; nur Tests setzen ihn, sonst kryptografischer Zufall. */
  rng?: Rng;
  /** Launcher (E60): Neuigkeiten, Spielfassung, Dateien. Ohne: keine /launcher-Routen. */
  launcher?: LauncherService;
}

function withErrors(app: Hono): Hono {
  app.notFound((c) => c.json({ error: "not_found" }, 404));
  app.onError((err, c) => {
    console.error("Unerwarteter Fehler:", err);
    return c.json({ error: "internal_error" }, 500);
  });
  return app;
}

/**
 * Öffentliche API für Clients. Jedes Modul (auth, characters, world, …) hängt hier seine Routen ein.
 * Die App ist ohne Netzwerk testbar.
 */
export function createPublicApp(config: Pick<Config, "version" | "jwtSecret">, deps: Deps): Hono {
  const app = new Hono();
  const auth = new AuthService(deps.db, config.jwtSecret);
  const characters = new CharacterService(deps.db, deps.content);

  app.get("/health", (c) => c.json({ status: "ok", service: "portalis-backend", version: config.version }));
  app.route("/auth", authRoutes(auth));
  app.route("/characters", characterRoutes(auth, characters));
  app.route("/world", worldRoutes(auth, deps.db, deps.world));
  if (deps.launcher) app.route("/launcher", launcherRoutes(deps.launcher, config.version));
  return withErrors(app);
}

/** Interne API für Zonenserver – läuft auf eigenem Port, nicht aus dem Internet erreichbar. */
export function createInternalApp(config: Pick<Config, "serverKey">, deps: Deps): Hono {
  const app = new Hono();
  app.get("/health", (c) => c.json({ status: "ok", service: "portalis-internal" }));
  app.route("/", internalWorldRoutes(config.serverKey, deps.db, deps.world));
  app.route("/", internalProgressionRoutes(config.serverKey, new ProgressionService(deps.db, deps.content)));
  app.route("/", internalLootRoutes(config.serverKey, new LootService(deps.db, deps.content, deps.rng)));
  return withErrors(app);
}
