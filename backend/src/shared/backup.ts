/**
 * Automatische Sicherung der Datenbank (Konten, Charaktere, Inventar).
 *
 * - Eine Datei je Sicherung: <Ordner>/portalis-JJJJ-MM-TT_HHMM.tar.gz (ganze Datenbank, im laufenden Betrieb erstellt).
 * - Kurz nach dem Start und danach alle `everyHours` Stunden.
 * - Es bleiben die neuesten `keep` Sicherungen liegen; ältere Sicherungsdateien dieses Ordners werden entfernt.
 * - Zurückspielen: tools/server/sicherung-zurueckspielen.ps1 (Server vorher beenden).
 */
import { mkdirSync, readdirSync, unlinkSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import type { Db } from "./db.js";

const PATTERN = /^portalis-\d{4}-\d{2}-\d{2}_\d{4}\.tar\.gz$/;

function stamp(d: Date): string {
  const p = (n: number) => String(n).padStart(2, "0");
  return `${d.getFullYear()}-${p(d.getMonth() + 1)}-${p(d.getDate())}_${p(d.getHours())}${p(d.getMinutes())}`;
}

/** Erstellt eine Sicherung und räumt alte auf. Gibt den Dateinamen zurück. */
export async function backupNow(db: Db, dir: string, keep: number, now = new Date()): Promise<string> {
  if (!db.dump) throw new Error("Diese Datenbank kann nicht gesichert werden");
  mkdirSync(dir, { recursive: true });
  const blob = await db.dump();
  const file = join(dir, `portalis-${stamp(now)}.tar.gz`);
  writeFileSync(file, Buffer.from(await blob.arrayBuffer()));
  const all = readdirSync(dir).filter((f) => PATTERN.test(f)).sort();
  for (const old of all.slice(0, Math.max(0, all.length - keep))) unlinkSync(join(dir, old));
  return file;
}

/** Startet die regelmäßige Sicherung (erste nach `firstAfterMs`). */
export function startBackups(db: Db, dir: string, opts: { keep?: number; everyHours?: number; firstAfterMs?: number } = {}) {
  const keep = opts.keep ?? 30;
  const every = (opts.everyHours ?? 24) * 3600_000;
  const run = async () => {
    try {
      console.log(`Sicherung erstellt: ${await backupNow(db, dir, keep)}`);
    } catch (e) {
      console.error(`Sicherung fehlgeschlagen: ${(e as Error).message}`);
    }
  };
  const first = setTimeout(run, opts.firstAfterMs ?? 60_000);
  const timer = setInterval(run, every);
  first.unref();
  timer.unref();
  return () => {
    clearTimeout(first);
    clearInterval(timer);
  };
}
