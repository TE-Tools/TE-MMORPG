/**
 * Kampf- und Fortschrittsregeln als reine Funktionen (ohne Datenbank, ohne eigenen Zufall:
 * Zufallswerte kommen als Parameter herein, damit alles testbar ist).
 * Der Server rechnet damit genau so wie der Spiel-Prototyp (game/Source/PortalisGame/Private/PortalisCombat.cpp).
 * Entfernungen in Metern, Zeiten in Sekunden.
 */
import type { Content } from "@portalis/content";

// --- Leben und Erfahrung --------------------------------------------------------

/** Höchstes Leben eines Spielers (Prototyp: ApplyLevelStats). */
export const maxHealth = (level: number) => 100 + 20 * level;

/**
 * Erfahrung für einen besiegten Gegner (Prototyp: OnMonsterKilled).
 * Höhere Gegner geben mehr, ab 5 Stufen darunter gibt es nichts.
 */
export function xpForKill(monsterXp: number, monsterLevel: number, playerLevel: number): number {
  const diff = monsterLevel - playerLevel;
  const factor = diff <= -5 ? 0 : Math.min(1.4, Math.max(0.2, 1 + 0.1 * diff));
  return Math.round(monsterXp * factor);
}

// --- Treffer --------------------------------------------------------------------

export const CRIT_CHANCE = 0.1;
export const CRIT_MULTIPLIER = 2;

/** Kritischer Treffer, wenn der Zufallswert (0 ≤ roll < 1) unter der Chance liegt – wie FMath::FRand() < 0.1. */
export function hit(baseDamage: number, roll: number): { damage: number; crit: boolean } {
  const crit = roll < CRIT_CHANCE;
  return { damage: baseDamage * (crit ? CRIT_MULTIPLIER : 1), crit };
}

/** Waffenschaden des Übungsschwerts im Prototyp: gleichverteilt 18–24 (roll 0 … 1). */
export const trainingSwordDamage = (roll: number) => 18 + 6 * roll;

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

// --- Krieger-Fähigkeiten (Prototyp: UseSlot, DoFelsenhieb, DoAnsturm, DoErdstoss) ------

/** Globale Abklingzeit nach jeder Fähigkeit. */
export const GLOBAL_COOLDOWN = 1;

export interface AbilityRule {
  id: string;
  /** Wut-Kosten. */
  cost: number;
  /** Eigene Abklingzeit in Sekunden. */
  cooldown: number;
  /** Braucht ein feindliches, lebendes Ziel in [minRange, maxRange] Metern; fehlt es, wirkt die Fähigkeit um den Krieger. */
  target?: { minRange: number; maxRange: number };
  /** Wut, die der Krieger bekommt (Ansturm erst beim Aufprall). */
  rageGain: number;
  /** Schaden = Waffenschaden × weaponFactor + flat (danach kritischer Treffer). */
  damage?: { weaponFactor: number; flat: number };
  /** Flächenwirkung um den Krieger. */
  area?: { radius: number; maxTargets: number };
  /** Betäubung in Sekunden. */
  stun?: number;
  /** Verlangsamung: Dauer in Sekunden, Stärke 0 … 1. */
  slow?: { duration: number; amount: number };
}

/** Feste Regeln; Kosten und Abklingzeit werden – wie im Prototyp – aus content-data überschrieben (warriorAbilities). */
export const WARRIOR_ABILITIES: Readonly<Record<"felsenhieb" | "ansturm" | "erdstoss", AbilityRule>> = {
  felsenhieb: { id: "felsenhieb", cost: 0, cooldown: 0, target: { minRange: 0, maxRange: 4 }, rageGain: 10, damage: { weaponFactor: 1, flat: 3 } },
  ansturm: { id: "ansturm", cost: 0, cooldown: 15, target: { minRange: 8, maxRange: 25 }, rageGain: 15, stun: 1 },
  erdstoss: {
    id: "erdstoss", cost: 20, cooldown: 8, rageGain: 0, damage: { weaponFactor: 0.6, flat: 0 },
    area: { radius: 6, maxTargets: 8 }, slow: { duration: 4, amount: 0.3 },
  },
};

/** Fähigkeiten mit Kosten und Abklingzeit aus content-data/abilities (fehlt eine Datei, gelten die festen Werte). */
export function warriorAbilities(content?: Pick<Content, "abilities">): Record<string, AbilityRule> {
  const out: Record<string, AbilityRule> = {};
  for (const rule of Object.values(WARRIOR_ABILITIES)) {
    const data = content?.abilities.find((a) => a.id === rule.id);
    out[rule.id] = data ? { ...rule, cost: data.cost?.amount ?? rule.cost, cooldown: data.cooldown } : { ...rule };
  }
  return out;
}

export interface CombatState {
  /** Jetzige Zeit in Sekunden. */
  now: number;
  rage: number;
  globalReadyAt: number;
  /** Ab wann jede Fähigkeit wieder bereit ist. */
  readyAt: Readonly<Record<string, number>>;
  /** Ziel: Entfernung in Metern, feindlich und lebendig? null = kein Ziel. */
  target: { distance: number; hostile: boolean; alive: boolean } | null;
  /** Während des Ansturms oder tot geht nichts. */
  charging?: boolean;
  dead?: boolean;
}

export type CanUse =
  | { ok: true }
  | { ok: false; reason: "beschaeftigt" | "nicht_bereit" | "zu_wenig_wut" | "kein_ziel" | "ungueltiges_ziel" | "zu_weit" | "zu_nah" };

/** Verbleibende Abklingzeit: die längere von eigener und globaler. */
export function cooldownRemaining(ability: AbilityRule, s: Pick<CombatState, "now" | "globalReadyAt" | "readyAt">): number {
  return Math.max(0, Math.max(s.readyAt[ability.id] ?? 0, s.globalReadyAt) - s.now);
}

/** Darf die Fähigkeit jetzt benutzt werden? Reihenfolge der Prüfungen wie im Prototyp. */
export function canUse(ability: AbilityRule, s: CombatState): CanUse {
  if (s.charging || s.dead) return { ok: false, reason: "beschaeftigt" };
  if (cooldownRemaining(ability, s) > 0) return { ok: false, reason: "nicht_bereit" };
  if (s.rage < ability.cost) return { ok: false, reason: "zu_wenig_wut" };
  if (ability.target) {
    if (!s.target) return { ok: false, reason: "kein_ziel" };
    if (!s.target.hostile || !s.target.alive) return { ok: false, reason: "ungueltiges_ziel" };
    if (s.target.distance > ability.target.maxRange) return { ok: false, reason: "zu_weit" };
    if (s.target.distance < ability.target.minRange) return { ok: false, reason: "zu_nah" };
  }
  return { ok: true };
}

/** Zustand nach dem Benutzen: Wut abziehen, globale und eigene Abklingzeit starten. */
export function afterUse(ability: AbilityRule, s: CombatState): CombatState {
  return {
    ...s,
    rage: s.rage - ability.cost,
    globalReadyAt: s.now + GLOBAL_COOLDOWN,
    readyAt: { ...s.readyAt, [ability.id]: s.now + ability.cooldown },
  };
}

/** Schaden einer Fähigkeit an einem Ziel (weaponDamage z. B. aus trainingSwordDamage). */
export function abilityDamage(ability: AbilityRule, weaponDamage: number, critRoll: number): { damage: number; crit: boolean } {
  if (!ability.damage) return { damage: 0, crit: false };
  return hit(weaponDamage * ability.damage.weaponFactor + ability.damage.flat, critRoll);
}

/** Welche Gegner eine Flächenfähigkeit trifft: feindlich, lebendig, im Radius, höchstens maxTargets (in gegebener Reihenfolge). */
export function areaTargets<T extends { distance: number; hostile: boolean; alive: boolean }>(ability: AbilityRule, units: readonly T[]): T[] {
  if (!ability.area) return [];
  const { radius, maxTargets } = ability.area;
  return units.filter((u) => u.hostile && u.alive && u.distance <= radius).slice(0, maxTargets);
}
