import { serve } from "@hono/node-server";
import { mkdirSync } from "node:fs";
import { createPublicApp } from "./app.js";
import { loadConfig } from "./shared/config.js";
import { openPglite } from "./shared/db.js";
import { migrate } from "./shared/migrate.js";
import { loadGameContent } from "./shared/content.js";

const config = loadConfig();
if (config.dataDir !== "memory") mkdirSync(config.dataDir, { recursive: true });
const db = await openPglite(config.dataDir);
const applied = await migrate(db);
if (applied.length) console.log(`Datenbank aktualisiert: ${applied.join(", ")}`);

const content = loadGameContent();
console.log(`Spielinhalte geladen: ${content.races.length} Völker, ${content.quests.length} Quests`);

const app = createPublicApp(config, { db, content });

serve({ fetch: app.fetch, port: config.publicPort }, (info) => {
  console.log(`Portalis-Backend ${config.version} läuft auf Port ${info.port}`);
});
