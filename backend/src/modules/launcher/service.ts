/**
 * Launcher (E60): Neuigkeiten, aktuelle Spielfassung und Dateien zum Herunterladen.
 *
 * - Freigegebene Fassung: Ordner `releaseDir` mit `manifest.json` (erstellt von tools/release/freigabe.ps1).
 *   Der Launcher vergleicht die Liste mit seinen Dateien und lädt nur geänderte nach.
 * - Heruntergeladen werden darf **nur, was in der Liste steht** – so kann niemand andere Dateien vom Rechner holen.
 * - Neuigkeiten und Wartung: `content-data/launcher/news.json` (von den Entwicklern gepflegt, Architektur §11).
 */
import { createReadStream, existsSync, readFileSync, statSync } from "node:fs";
import { join, resolve, sep } from "node:path";

export interface ManifestFile {
  path: string;
  size: number;
  sha256: string;
}

export interface Manifest {
  version: string;
  /** Startdatei relativ zum Installationsordner, z. B. "Portalis.exe". */
  exe: string;
  createdAt: string;
  totalSize: number;
  files: ManifestFile[];
}

export type NewsKind = "news" | "patch" | "wartung" | "event";

export interface NewsItem {
  id: string;
  kind: NewsKind;
  title: string;
  date: string;
  text: string;
  /** Wartung: true, solange sie läuft (der Launcher sperrt dann „Spielen“). */
  active?: boolean;
}

export class LauncherService {
  private manifest: Manifest | null = null;
  private manifestMtime = 0;
  private byPath = new Map<string, ManifestFile>();

  constructor(
    private readonly releaseDir: string,
    private readonly newsFile: string,
  ) {}

  /** Liest manifest.json neu, sobald sich die Datei ändert (neue Freigabe ohne Neustart). */
  getManifest(): Manifest | null {
    const file = join(this.releaseDir, "manifest.json");
    if (!existsSync(file)) {
      this.manifest = null;
      this.byPath.clear();
      return null;
    }
    const mtime = statSync(file).mtimeMs;
    if (!this.manifest || mtime !== this.manifestMtime) {
      const m = JSON.parse(readFileSync(file, "utf8")) as Manifest;
      this.manifest = m;
      this.manifestMtime = mtime;
      this.byPath = new Map(m.files.map((f) => [f.path, f]));
    }
    return this.manifest;
  }

  getNews(): NewsItem[] {
    if (!existsSync(this.newsFile)) return [];
    const raw = JSON.parse(readFileSync(this.newsFile, "utf8")) as { items?: NewsItem[] };
    return (raw.items ?? []).slice().sort((a, b) => b.date.localeCompare(a.date));
  }

  /** Laufende Wartung (erste aktive Meldung der Art „wartung“). */
  getMaintenance(): NewsItem | null {
    return this.getNews().find((n) => n.kind === "wartung" && n.active) ?? null;
  }

  /**
   * Datei zum Herunterladen – nur Einträge der Liste, und der Pfad muss im Freigabeordner bleiben.
   * Rückgabe null: nicht erlaubt oder nicht vorhanden.
   */
  openFile(path: string): { entry: ManifestFile; stream: () => NodeJS.ReadableStream } | null {
    this.getManifest();
    const entry = this.byPath.get(path);
    if (!entry) return null;
    const root = resolve(this.releaseDir);
    const full = resolve(root, path);
    if (!full.startsWith(root + sep)) return null;
    if (!existsSync(full) || statSync(full).size !== entry.size) return null;
    return { entry, stream: () => createReadStream(full) };
  }
}
