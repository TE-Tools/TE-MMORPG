import { afterAll, describe, expect, it } from "vitest";
import { mkdtempSync, readFileSync, readdirSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { openPglite } from "./db.js";
import { backupNow } from "./backup.js";

const dir = mkdtempSync(join(tmpdir(), "portalis-sicherung-"));
afterAll(() => rmSync(dir, { recursive: true, force: true }));

describe("Sicherung", () => {
  it("sichert die Datenbank, lässt sich zurückspielen und hält nur die neuesten", async () => {
    const db = await openPglite("memory");
    await db.query("CREATE TABLE konto (name text)");
    await db.query("INSERT INTO konto VALUES ('Thomas')");
    let file = "";
    for (let i = 0; i < 4; i++) file = await backupNow(db, dir, 3, new Date(2026, 11, 4, 10, i));
    await db.close();
    expect(readdirSync(dir).sort()).toEqual([
      "portalis-2026-12-04_1001.tar.gz",
      "portalis-2026-12-04_1002.tar.gz",
      "portalis-2026-12-04_1003.tar.gz",
    ]);
    const back = await openPglite("memory", new Blob([readFileSync(file)]));
    expect(await back.query("SELECT name FROM konto")).toEqual([{ name: "Thomas" }]);
    await back.close();
  }, 60_000);   // fünf Datenbanken anlegen/sichern dauert, besonders wenn der PC nebenbei packt
});
