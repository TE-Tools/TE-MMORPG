/**
 * Erfahrung und Stufenaufstieg (Aufgabe P2-4).
 * Die Tabelle kommt aus content-data/progression/erfahrung.json (xpToNext), gerechnet wird mit applyXp.
 */
import type { Content } from "@portalis/content";
import type { Db } from "../../shared/db.js";
import { applyXp, maxLevel } from "../combat/rules.js";

/** Obergrenze je Gutschrift – schützt vor Fehlern im Zonenserver (z. B. falsche Einheit). */
export const MAX_XP_PER_GRANT = 100_000;

export class ProgressionError extends Error {
  constructor(public readonly code: "nicht_gefunden" | "betrag_ungueltig") {
    super(code);
  }
}

export interface XpResult {
  xp: number;
  level: number;
  levelUp: boolean;
  /** Wie viele Stufen auf einmal (meist 0 oder 1). */
  levelUps: number;
  maxLevel: number;
}

export class ProgressionService {
  private readonly xpToNext: readonly number[];

  constructor(private readonly db: Db, content: Content) {
    const table = content.progression.find((p) => p.id === "erfahrung") ?? content.progression[0];
    if (!table) throw new Error("content-data/progression/erfahrung.json fehlt");
    this.xpToNext = table.xpToNext;
  }

  get maxLevel(): number {
    return maxLevel(this.xpToNext);
  }

  /** Schreibt Erfahrung gut; sperrt die Zeile, damit gleichzeitige Gutschriften nichts verlieren. */
  async grant(characterId: string, amount: number, source: string): Promise<XpResult> {
    if (!Number.isInteger(amount) || amount <= 0 || amount > MAX_XP_PER_GRANT) throw new ProgressionError("betrag_ungueltig");
    return this.db.transaction(async (tx) => {
      const [ch] = await tx.query<{ level: number; xp: string | number }>(
        "SELECT level, xp FROM characters WHERE id = $1 AND deleted_at IS NULL FOR UPDATE",
        [characterId],
      );
      if (!ch) throw new ProgressionError("nicht_gefunden");
      const next = applyXp(ch.level, Number(ch.xp), amount, this.xpToNext);
      await tx.query("UPDATE characters SET level = $2, xp = $3 WHERE id = $1", [characterId, next.level, next.xp]);
      await tx.query(
        "INSERT INTO xp_log (character_id, amount, source, level_before, level_after) VALUES ($1, $2, $3, $4, $5)",
        [characterId, amount, source, ch.level, next.level],
      );
      return { xp: next.xp, level: next.level, levelUp: next.levelUps > 0, levelUps: next.levelUps, maxLevel: this.maxLevel };
    });
  }
}
