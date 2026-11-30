/**
 * Kampf- und Fortschrittsregeln als reine Funktionen (ohne Datenbank, ohne Zufall von außen).
 * Der Server rechnet damit genau so wie der Spiel-Prototyp (game/Source/PortalisGame/Private/PortalisCombat.cpp).
 */

export interface XpState {
  level: number;
  /** Erfahrung innerhalb der aktuellen Stufe (wie im Prototyp); auf der Höchststufe immer 0. */
  xp: number;
}

/** Höchststufe = Länge der Tabelle + 1 (xpToNext[i] = Erfahrung von Stufe i+1 auf i+2). */
export const maxLevel = (xpToNext: readonly number[]) => xpToNext.length + 1;

/**
 * Schreibt Erfahrung gut. Mehrere Aufstiege auf einmal sind möglich;
 * auf der Höchststufe verfällt der Rest (xp = 0).
 */
export function applyXp(level: number, xp: number, amount: number, xpToNext: readonly number[]): XpState & { levelUps: number } {
  if (!Number.isInteger(amount) || amount < 0) throw new RangeError("amount muss eine ganze Zahl >= 0 sein");
  const top = maxLevel(xpToNext);
  let lv = Math.min(Math.max(1, Math.trunc(level)), top);
  let cur = Math.max(0, Math.trunc(xp)) + amount;
  let levelUps = 0;
  while (lv < top && cur >= xpToNext[lv - 1]!) {
    cur -= xpToNext[lv - 1]!;
    lv++;
    levelUps++;
  }
  if (lv === top) cur = 0;
  return { level: lv, xp: cur, levelUps };
}

/** Stufe und Rest-Erfahrung aus der Gesamt-Erfahrung seit Stufe 1. */
export function levelFromTotalXp(total: number, xpToNext: readonly number[]): XpState {
  const { level, xp } = applyXp(1, 0, Math.max(0, Math.trunc(total)), xpToNext);
  return { level, xp };
}

/** Gesamt-Erfahrung, die man für den Stand (level, xp) gesammelt hat. */
export function totalXp(level: number, xp: number, xpToNext: readonly number[]): number {
  return xpToNext.slice(0, Math.max(0, level - 1)).reduce((a, b) => a + b, 0) + xp;
}
