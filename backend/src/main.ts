import { serve } from "@hono/node-server";
import { mkdirSync } from "node:fs";
import { createInternalApp, createPublicApp } from "./app.js";
import { loadConfig } from "./shared/config.js";
import { openPglite } from "./shared/db.js";
import { migrate } from "./shared/migrate.js";
import { loadGameContent } from "./shared/content.js";
import { WorldRegistry } from "./modules/world/registry.js";
import { LauncherService } from "./modules/launcher/service.js";
import { CONTENT_DIR } from "./shared/content.js";
import { startBackups } from "./shared/backup.js";
import { dirname, join, resolve } from "node:path";

const config = loadConfig();
if (config.dataDir !== "memory") mkdirSync(config.dataDir, { recursive: true });
const db = await openPglite(config.dataDir);
const applied = await migrate(db);
if (applied.length) console.log(`Datenbank aktualisiert: ${applied.join(", ")}`);

const content = loadGameContent();
console.log(`Spielinhalte geladen: ${content.races.length} Völker, ${content.quests.length} Quests`);

// Launcher (E60): freigegebene Spielfassung (tools/release/freigabe.ps1) und Neuigkeiten aus content-data/launcher
const releaseDir = config.releaseDir ? resolve(config.releaseDir) : join(dirname(CONTENT_DIR), "release", "current");
const launcher = new LauncherService(releaseDir, join(CONTENT_DIR, "launcher", "news.json"));
const m = launcher.getManifest();
console.log(m ? `Spielfassung ${m.version}: ${m.files.length} Dateien in ${releaseDir}` : `Noch keine Spielfassung freigegeben (${releaseDir})`);

// Tägliche Sicherung im Betrieb (tools/server/server-starten.ps1 setzt NODE_ENV=production) oder mit PORTALIS_BACKUP_DIR
const backupDir = process.env.PORTALIS_BACKUP_DIR
  ?? (process.env.NODE_ENV === "production" && config.dataDir !== "memory" ? join(dirname(resolve(config.dataDir)), "sicherungen") : "");
if (backupDir) {
  startBackups(db, backupDir);
  console.log(`Sicherungen: täglich nach ${backupDir} (die neuesten 30 bleiben)`);
}

const deps = { db, content, world: new WorldRegistry(), launcher };

serve({ fetch: createPublicApp(config, deps).fetch, port: config.publicPort }, (info) => {
  console.log(`Portalis-Backend ${config.version} läuft auf Port ${info.port}`);
});
serve({ fetch: createInternalApp(config, deps).fetch, port: config.internalPort, hostname: config.internalHost }, (info) => {
  console.log(`Interne API für Zonenserver auf ${config.internalHost}:${info.port}`);
});
