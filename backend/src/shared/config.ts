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
  let jwtSecret = env.PORTALIS_JWT_SECRET ?? "";
  if (jwtSecret === "") {
    if (env.NODE_ENV === "production") throw new Error("PORTALIS_JWT_SECRET fehlt");
    // Entwicklung: zufälliger Schlüssel; Anmeldungen gelten dann nur bis zum Neustart.
    jwtSecret = randomBytes(32).toString("hex");
  } else if (jwtSecret.length < 32) {
    throw new Error("PORTALIS_JWT_SECRET muss mindestens 32 Zeichen lang sein");
  }
  return {
    publicPort: readPort(env.PORTALIS_PUBLIC_PORT, 8080),
    version: env.PORTALIS_VERSION ?? "0.1.0-dev",
    jwtSecret,
    dataDir: env.PORTALIS_DATA_DIR ?? ".data/pglite",
  };
}
