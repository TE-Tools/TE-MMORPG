/**
 * Dünne Datenbank-Schicht. Heute PGlite (echtes PostgreSQL ohne Installation),
 * später ein normaler PostgreSQL-Server – die Module merken davon nichts.
 */
import { PGlite } from "@electric-sql/pglite";

export interface Db {
  query<T = Record<string, unknown>>(sql: string, params?: unknown[]): Promise<T[]>;
  /** Alles im Rückruf passiert ganz oder gar nicht. */
  transaction<R>(fn: (tx: Db) => Promise<R>): Promise<R>;
  close(): Promise<void>;
  /** Ganze Datenbank als eine Datei (tar.gz) – für die Sicherung. Fehlt bei Teil-Verbindungen (Transaktion). */
  dump?(): Promise<Blob>;
}

type Queryable = Pick<PGlite, "query">;

function wrap(q: Queryable, tx: (fn: (tx: Db) => Promise<unknown>) => Promise<unknown>, close: () => Promise<void>): Db {
  return {
    async query<T>(sql: string, params: unknown[] = []) {
      const res = await q.query<T>(sql, params);
      return res.rows;
    },
    transaction: tx as Db["transaction"],
    close,
  };
}

/** dataDir: Ordner für die Daten oder "memory" für Tests. restore: Sicherung (tar.gz), aus der die Datenbank entsteht. */
export async function openPglite(dataDir: string, restore?: Blob): Promise<Db> {
  const opts = restore ? { loadDataDir: restore } : {};
  const pg = dataDir === "memory" ? new PGlite(opts) : new PGlite(dataDir, opts);
  await pg.waitReady;
  const noClose = async () => {};
  const db = wrap(
    pg,
    (fn) => pg.transaction((t) => fn(wrap(t, () => Promise.reject(new Error("Verschachtelte Transaktion")), noClose))),
    () => pg.close(),
  );
  db.dump = () => pg.dumpDataDir("gzip");
  return db;
}
