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

/** dataDir: Ordner für die Daten oder "memory" für Tests. */
export async function openPglite(dataDir: string): Promise<Db> {
  const pg = dataDir === "memory" ? new PGlite() : new PGlite(dataDir);
  await pg.waitReady;
  const noClose = async () => {};
  return wrap(
    pg,
    (fn) => pg.transaction((t) => fn(wrap(t, () => Promise.reject(new Error("Verschachtelte Transaktion")), noClose))),
    () => pg.close(),
  );
}
