import { describe, expect, it } from "vitest";
import { loadGameContent } from "../../shared/content.js";
import {
  GLOBAL_COOLDOWN, WARRIOR_ABILITIES, abilityDamage, afterUse, areaTargets, canUse, cooldownRemaining, hit,
  maxHealth, trainingSwordDamage, warriorAbilities, xpForKill, type CombatState,
} from "./rules.js";

describe("maxHealth", () => {
  it("100 + 20 × Stufe", () => {
    expect(maxHealth(1)).toBe(120);
    expect(maxHealth(10)).toBe(300);
    expect(maxHealth(60)).toBe(1300);
  });
});

describe("xpForKill", () => {
  it("gleiche Stufe: volle EP", () => expect(xpForKill(50, 3, 3)).toBe(50));
  it("höhere Gegner: +10 % je Stufe, höchstens 1,4", () => {
    expect(xpForKill(60, 2, 1)).toBe(66);
    expect(xpForKill(50, 5, 1)).toBe(70);   // +4 → 1,4
    expect(xpForKill(50, 9, 1)).toBe(70);   // gedeckelt
  });
  it("niedrigere Gegner: −10 % je Stufe, ab 5 darunter 0", () => {
    expect(xpForKill(50, 3, 4)).toBe(45);
    expect(xpForKill(50, 6, 10)).toBe(30);  // −4 → 0,6
    expect(xpForKill(50, 5, 10)).toBe(0);   // −5 → nichts
    expect(xpForKill(50, 1, 20)).toBe(0);
  });
  it("rundet wie der Prototyp (RoundToInt)", () => {
    expect(xpForKill(45, 2, 1)).toBe(50);   // 49,5 → 50
    expect(xpForKill(65, 2, 1)).toBe(72);   // 71,5 → 72
  });
});

describe("kritische Treffer", () => {
  it("unter 0,1 kritisch (doppelt), sonst normal", () => {
    expect(hit(20, 0)).toEqual({ damage: 40, crit: true });
    expect(hit(20, 0.0999)).toEqual({ damage: 40, crit: true });
    expect(hit(20, 0.1)).toEqual({ damage: 20, crit: false });
    expect(hit(20, 0.99)).toEqual({ damage: 20, crit: false });
  });
  it("Übungsschwert 18–24", () => {
    expect(trainingSwordDamage(0)).toBe(18);
    expect(trainingSwordDamage(1)).toBe(24);
  });
});

const base = (over: Partial<CombatState> = {}): CombatState => ({
  now: 100, rage: 0, globalReadyAt: 0, readyAt: {},
  target: { distance: 3, hostile: true, alive: true }, ...over,
});
const { felsenhieb, ansturm, erdstoss } = WARRIOR_ABILITIES;

describe("canUse – Krieger", () => {
  it("Felsenhieb: Ziel bis 4 m, kostet nichts", () => {
    expect(canUse(felsenhieb, base())).toEqual({ ok: true });
    expect(canUse(felsenhieb, base({ target: { distance: 4, hostile: true, alive: true } }))).toEqual({ ok: true });
    expect(canUse(felsenhieb, base({ target: { distance: 4.01, hostile: true, alive: true } }))).toEqual({ ok: false, reason: "zu_weit" });
  });
  it("Ansturm: nur zwischen 8 und 25 m", () => {
    const at = (d: number) => canUse(ansturm, base({ target: { distance: d, hostile: true, alive: true } }));
    expect(at(7.9)).toEqual({ ok: false, reason: "zu_nah" });
    expect(at(8)).toEqual({ ok: true });
    expect(at(25)).toEqual({ ok: true });
    expect(at(25.1)).toEqual({ ok: false, reason: "zu_weit" });
  });
  it("Erdstoß: braucht kein Ziel, aber 20 Wut", () => {
    expect(canUse(erdstoss, base({ target: null, rage: 19 }))).toEqual({ ok: false, reason: "zu_wenig_wut" });
    expect(canUse(erdstoss, base({ target: null, rage: 20 }))).toEqual({ ok: true });
  });
  it("Ziel fehlt, ist freundlich oder tot", () => {
    expect(canUse(felsenhieb, base({ target: null }))).toEqual({ ok: false, reason: "kein_ziel" });
    expect(canUse(felsenhieb, base({ target: { distance: 2, hostile: false, alive: true } }))).toEqual({ ok: false, reason: "ungueltiges_ziel" });
    expect(canUse(felsenhieb, base({ target: { distance: 2, hostile: true, alive: false } }))).toEqual({ ok: false, reason: "ungueltiges_ziel" });
  });
  it("während Ansturm oder tot: nichts", () => {
    expect(canUse(felsenhieb, base({ charging: true }))).toEqual({ ok: false, reason: "beschaeftigt" });
    expect(canUse(erdstoss, base({ dead: true, rage: 100 }))).toEqual({ ok: false, reason: "beschaeftigt" });
  });
  it("Abklingzeit wird vor Wut und Ziel geprüft (wie im Prototyp)", () => {
    expect(canUse(erdstoss, base({ rage: 0, globalReadyAt: 100.5, target: null }))).toEqual({ ok: false, reason: "nicht_bereit" });
  });
});

describe("Abklingzeiten", () => {
  it("nach jeder Fähigkeit 1 s global, dazu die eigene", () => {
    const s = afterUse(erdstoss, base({ rage: 50 }));
    expect(s.rage).toBe(30);
    expect(s.globalReadyAt).toBe(100 + GLOBAL_COOLDOWN);
    expect(s.readyAt.erdstoss).toBe(108);
    expect(cooldownRemaining(felsenhieb, s)).toBe(1);            // nur global
    expect(cooldownRemaining(erdstoss, s)).toBe(8);              // eigene ist länger
    expect(canUse(felsenhieb, { ...s, now: 100.99 })).toEqual({ ok: false, reason: "nicht_bereit" });
    expect(canUse(felsenhieb, { ...s, now: 101 })).toEqual({ ok: true });
    expect(canUse(erdstoss, { ...s, now: 107.9, target: null })).toEqual({ ok: false, reason: "nicht_bereit" });
    expect(canUse(erdstoss, { ...s, now: 108, target: null })).toEqual({ ok: true });
  });
  it("Ansturm 15 s", () => {
    const s = afterUse(ansturm, base({ target: { distance: 10, hostile: true, alive: true } }));
    expect(cooldownRemaining(ansturm, { ...s, now: 110 })).toBe(5);
    expect(cooldownRemaining(ansturm, { ...s, now: 115 })).toBe(0);
  });
});

describe("Schaden und Wirkung", () => {
  it("Felsenhieb: Waffenschaden + 3, kritisch doppelt; +10 Wut", () => {
    expect(abilityDamage(felsenhieb, 20, 0.5)).toEqual({ damage: 23, crit: false });
    expect(abilityDamage(felsenhieb, 20, 0.05)).toEqual({ damage: 46, crit: true });
    expect(felsenhieb.rageGain).toBe(10);
  });
  it("Ansturm: kein Schaden, 1 s Betäubung, +15 Wut", () => {
    expect(abilityDamage(ansturm, 20, 0.5)).toEqual({ damage: 0, crit: false });
    expect(ansturm.stun).toBe(1);
    expect(ansturm.rageGain).toBe(15);
  });
  it("Erdstoß: 60 % Waffenschaden an bis zu 8 Gegnern in 6 m, 4 s um 30 % langsamer", () => {
    expect(abilityDamage(erdstoss, 20, 0.5).damage).toBeCloseTo(12);
    expect(abilityDamage(erdstoss, 20, 0.01).damage).toBeCloseTo(24);
    const units = [
      ...Array.from({ length: 10 }, (_, i) => ({ id: `g${i}`, distance: 1 + i * 0.5, hostile: true, alive: true })),
      { id: "freund", distance: 1, hostile: false, alive: true },
      { id: "tot", distance: 1, hostile: true, alive: false },
    ];
    const hits = areaTargets(erdstoss, units);
    expect(hits).toHaveLength(8);
    expect(hits.every((u) => u.distance <= 6 && u.hostile && u.alive)).toBe(true);
    expect(areaTargets(erdstoss, [{ distance: 6.01, hostile: true, alive: true }])).toEqual([]);
    expect(erdstoss.slow).toEqual({ duration: 4, amount: 0.3 });
  });
});

describe("Abgleich mit content-data", () => {
  it("Kosten und Abklingzeit in den Daten stimmen mit den festen Regeln überein", () => {
    const fromData = warriorAbilities(loadGameContent());
    for (const id of ["felsenhieb", "ansturm", "erdstoss"] as const) {
      expect(fromData[id]!.cost, id).toBe(WARRIOR_ABILITIES[id].cost);
      expect(fromData[id]!.cooldown, id).toBe(WARRIOR_ABILITIES[id].cooldown);
    }
  });
  it("ohne Daten gelten die festen Regeln", () => {
    expect(warriorAbilities().erdstoss).toEqual(WARRIOR_ABILITIES.erdstoss);
  });
});
