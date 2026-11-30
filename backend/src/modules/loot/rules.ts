/**
 * Beute würfeln und ins Inventar legen – reine Funktionen, Zufall als Parameter (Aufgabe P2-10).
 */

/** Grundplätze ohne Taschen. */
export const BASE_SLOTS = 16;

export interface LootEntry {
  item: string;
  chance: number;
  min: number;
  max: number;
  /** Nur für Spieler mit dieser aktiven Quest. */
  quest?: string | undefined;
}

export interface Drop {
  item: string;
  count: number;
}

/** Zufallszahl 0 ≤ x < 1. */
export type Rng = () => number;

/**
 * Würfelt die Beute einer Kreatur. Je Eintrag: ein Wurf für die Chance, bei Erfolg ein zweiter für die Menge.
 * Quest-Beute ohne passende aktive Quest wird übersprungen (ohne zu würfeln).
 * Gleiche Gegenstände werden zusammengefasst.
 */
export function rollLoot(loot: readonly LootEntry[], rng: Rng, activeQuests: readonly string[] = []): Drop[] {
  const out = new Map<string, number>();
  for (const e of loot) {
    if (e.quest !== undefined && !activeQuests.includes(e.quest)) continue;
    if (!(rng() < e.chance)) continue;
    const span = Math.max(0, e.max - e.min);
    const count = e.min + Math.min(span, Math.floor(rng() * (span + 1)));
    out.set(e.item, (out.get(e.item) ?? 0) + count);
  }
  return [...out].map(([item, count]) => ({ item, count }));
}

export interface Slot {
  id: string;
  item: string;
  count: number;
  enhancement: number;
}

export interface Placement {
  /** Bestehende Stapel, die größer werden: neue Menge. */
  updates: { id: string; count: number }[];
  /** Neue Stapel. */
  creates: Drop[];
  /** Was nicht mehr hineinpasst. */
  notAdded: Drop[];
  /** Was tatsächlich dazugekommen ist. */
  added: Drop[];
}

/**
 * Legt Gegenstände ins Inventar: zuerst auf vorhandene Stapel (nur unverbesserte, bis zur Stapelgröße),
 * dann in freie Plätze. Was nicht passt, landet in notAdded.
 */
export function placeItems(slots: readonly Slot[], capacity: number, drops: readonly Drop[], stackOf: (item: string) => number): Placement {
  const work = slots.map((s) => ({ ...s }));
  const changed = new Set<string>();
  const creates: Drop[] = [];
  const notAdded: Drop[] = [];
  const added = new Map<string, number>();
  let used = work.length;

  for (const d of drops) {
    const stack = Math.max(1, stackOf(d.item));
    let rest = d.count;
    for (const s of work) {
      if (rest === 0) break;
      if (s.item !== d.item || s.enhancement !== 0 || s.count >= stack) continue;
      const n = Math.min(stack - s.count, rest);
      s.count += n;
      rest -= n;
      changed.add(s.id);
    }
    for (const c of creates) {
      if (rest === 0) break;
      if (c.item !== d.item || c.count >= stack) continue;
      const n = Math.min(stack - c.count, rest);
      c.count += n;
      rest -= n;
    }
    while (rest > 0 && used < capacity) {
      const n = Math.min(stack, rest);
      creates.push({ item: d.item, count: n });
      rest -= n;
      used++;
    }
    if (rest > 0) notAdded.push({ item: d.item, count: rest });
    if (d.count - rest > 0) added.set(d.item, (added.get(d.item) ?? 0) + d.count - rest);
  }
  return {
    updates: work.filter((s) => changed.has(s.id)).map((s) => ({ id: s.id, count: s.count })),
    creates,
    notAdded,
    added: [...added].map(([item, count]) => ({ item, count })),
  };
}

/** Inventargröße: Grundplätze + Plätze der angelegten Taschen. */
export const capacityOf = (bagSlots: readonly number[]) => BASE_SLOTS + bagSlots.reduce((a, b) => a + b, 0);
