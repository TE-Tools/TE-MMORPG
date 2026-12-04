/**
 * Einstellungen des Backends. Alles kommt aus Umgebungsvariablen (bzw. `.env`),
 * damit dieselbe Software lokal, im Test und auf einem Server läuft.
 * Geheimnisse stehen nie im Code.
 */
import { randomBytes } from "node:crypto";

export interface Config {
  /** Port für die öffentliche API (Clients). */
  publicPort: number;
  /** Version des Backends, wird bei /health ausgegeben. */
  version: string;
  /** Schlüssel zum Signieren der Zugangstokens. */
  jwtSecret: string;
  /** Datenordner für PGlite oder "memory". */
  dataDir: string;
  /** Port der internen API (nur Zonenserver, nicht aus dem Internet erreichbar). */
  internalPort: number;
  /** Adresse, an die die interne API gebunden wird (Standard: nur dieser Rechner). */
  internalHost: string;
  /** Gemeinsamer Schlüssel für Zonenserver. */
  serverKey: string;
  /** Launcher (E60): Ordner der freigegebenen Spielfassung mit manifest.json (leer = <Repo>/release/current). */
  releaseDir: string;
}

function secret(env: NodeJS.ProcessEnv, name: string): string {
  const v = env[name] ?? "";
  if (v === "") {
    if (env.NODE_ENV === "production") throw new Error(`${name} fehlt`);
    // Entwicklung: zufälliger Schlüssel, gilt nur bis zum Neustart.
    return randomBytes(32).toString("hex");
  }
  if (v.length < 32) throw new Error(`${name} muss mindestens 32 Zeichen lang sein`);
  return v;
}

function readPort(value: string | undefined, fallback: number): number {
  if (value === undefined || value === "") return fallback;
  const port = Number(value);
  if (!Number.isInteger(port) || port < 1 || port > 65535) {
    throw new Error(`Ungültiger Port: "${value}"`);
  }
  return port;
}

export function loadConfig(env: NodeJS.ProcessEnv = process.env): Config {
  return {
    publicPort: readPort(env.PORTALIS_PUBLIC_PORT, 8080),
    version: env.PORTALIS_VERSION ?? "0.1.0-dev",
    jwtSecret: secret(env, "PORTALIS_JWT_SECRET"),
    dataDir: env.PORTALIS_DATA_DIR ?? ".data/pglite",
    internalPort: readPort(env.PORTALIS_INTERNAL_PORT, 8081),
    internalHost: env.PORTALIS_INTERNAL_HOST ?? "127.0.0.1",
    serverKey: secret(env, "PORTALIS_SERVER_KEY"),
    releaseDir: env.PORTALIS_RELEASE_DIR ?? "",
  };
}
