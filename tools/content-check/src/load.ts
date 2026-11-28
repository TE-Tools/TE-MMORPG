import { readdirSync, readFileSync, existsSync } from "node:fs";
import { join } from "node:path";
import { SCHEMAS, type Content, type Kind } from "./schema.js";

export interface Problem {
  level: "fehler" | "warnung";
  file?: string;
  message: string;
}

export interface LoadResult {
  content: Content;
  /** Datei, aus der ein Eintrag stammt (für Meldungen). */
  fileOf: Map<object, string>;
  problems: Problem[];
}

/** Liest alle JSON-Dateien aus content-data/ und prüft sie gegen ihr Schema. */
export function loadContent(root: string): LoadResult {
  const content = Object.fromEntries(Object.keys(SCHEMAS).map((k) => [k, []])) as unknown as Content;
  const fileOf = new Map<object, string>();
  const problems: Problem[] = [];

  for (const kind of Object.keys(SCHEMAS) as Kind[]) {
    const dir = join(root, kind);
    if (!existsSync(dir)) continue;
    for (const name of readdirSync(dir).filter((f) => f.endsWith(".json")).sort()) {
      const file = `${kind}/${name}`;
      let raw: unknown;
      try {
        raw = JSON.parse(readFileSync(join(dir, name), "utf8"));
      } catch (e) {
        problems.push({ level: "fehler", file, message: `Kein gültiges JSON: ${(e as Error).message}` });
        continue;
      }
      const parsed = SCHEMAS[kind].safeParse(raw);
      if (!parsed.success) {
        for (const issue of parsed.error.issues) {
          problems.push({ level: "fehler", file, message: `${issue.path.join(".") || "(Datei)"}: ${issue.message}` });
        }
        continue;
      }
      const entry = parsed.data as object;
      (content[kind] as object[]).push(entry);
      fileOf.set(entry, file);
      const id = (entry as { id: string }).id;
      if (`${id}.json` !== name) {
        problems.push({ level: "warnung", file, message: `Dateiname passt nicht zur ID "${id}"` });
      }
    }
  }
  return { content, fileOf, problems };
}
