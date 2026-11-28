/**
 * Zugriff des Backends auf die Spielinhalte aus content-data/.
 * Beim Start wird alles einmal geladen und geprüft; mit Fehlern startet das Backend nicht.
 */
import { fileURLToPath } from "node:url";
import { dirname, join } from "node:path";
import { checkContent, loadContent, type Content } from "@portalis/content";

export const CONTENT_DIR = join(dirname(fileURLToPath(import.meta.url)), "..", "..", "..", "content-data");

export function loadGameContent(dir: string = CONTENT_DIR): Content {
  const loaded = loadContent(dir);
  const errors = [...loaded.problems, ...checkContent(loaded)].filter((p) => p.level === "fehler");
  if (errors.length) {
    throw new Error(`Spielinhalte fehlerhaft (${errors.length}):\n` + errors.map((e) => `  ${e.file ?? "-"}: ${e.message}`).join("\n"));
  }
  return loaded.content;
}
