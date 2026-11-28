/**
 * Einstellungen des Backends. Alles kommt aus Umgebungsvariablen (bzw. `.env`),
 * damit dieselbe Software lokal, im Test und auf einem Server läuft.
 * Geheimnisse stehen nie im Code.
 */
export interface Config {
  /** Port für die öffentliche API (Clients). */
  publicPort: number;
  /** Version des Backends, wird bei /health ausgegeben. */
  version: string;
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
  };
}
