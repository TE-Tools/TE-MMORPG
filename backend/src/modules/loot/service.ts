/**
 * Beute und Inventar in der Datenbank (Aufgabe P2-10).
 * Würfeln und Stapeln stehen als reine Funktionen in rules.ts.
 */
import { randomInt } from "node:crypto";
import type { Content } from "@portalis/content";
import type { Db } from "../../shared/db.js";
import { capacityOf, placeItems, rollLoot, type Drop, type Rng, type Slot } from "./rules.js";

/** Kryptografisch guter Zufall, 0 ≤ x < 1 (Server würfelt, Client nie). */
export const secureRng: Rng = () => randomInt(0, 2 ** 32) / 2 ** 32;

export class LootError extends Error {
  constructor(public readonly code: "nicht_gefunden" | "kreatur_unbekannt") {
    super(code);
  }
}

export interface Inventory {
  capacity: number;
  used: number;
  items: (Slot & { container: "inventar" | "tasche" })[];
}

export interface LootResult {
  /** Was gewürfelt wurde. */
  rolled: Drop[];
  /** Was ins Inventar kam. */
  added: Drop[];
  /** Was nicht mehr hineinpasste (bleibt z. B. an der Leiche liegen). */
  notAdded: Drop[];
  inventoryFull: boolean;
}

export class LootService {
  private readonly stack = new Map<string, number>();
  private readonly bagSlots = new Map<string, number>();

  constructor(private readonly db: Db, private readonly content: Content, private readonly rng: Rng = secureRng) {
    for (const it of content.items) {
      this.stack.set(it.id, it.stack);
      if (it.bagSlots) this.bagSlots.set(it.id, it.bagSlots);
    }
  }

  private stackOf = (item: string) => this.stack.get(item) ?? 1;

  private async load(tx: Db, characterId: string): Promise<{ slots: Slot[]; capacity: number; all: Inventory["items"] }> {
    const rows = await tx.query<{ id: string; item: string; count: number; enhancement: number; container: "inventar" | "tasche" }>(
      `SELECT id, item_id AS item, count, enhancement, container FROM item_instances
        WHERE character_id = $1 ORDER BY created_at, seq`,
      [characterId],
    );
    const bags = rows.filter((r) => r.container === "tasche").map((r) => this.bagSlots.get(r.item) ?? 0);
    return {
      slots: rows.filter((r) => r.container === "inventar").map(({ id, item, count, enhancement }) => ({ id, item, count, enhancement })),
      capacity: capacityOf(bags),
      all: rows,
    };
  }

  private async lockCharacter(tx: Db, characterId: string) {
    const [ch] = await tx.query("SELECT id FROM characters WHERE id = $1 AND deleted_at IS NULL FOR UPDATE", [characterId]);
    if (!ch) throw new LootError("nicht_gefunden");
  }

  async inventory(characterId: string): Promise<Inventory> {
    return this.db.transaction(async (tx) => {
      const [ch] = await tx.query("SELECT id FROM characters WHERE id = $1 AND deleted_at IS NULL", [characterId]);
      if (!ch) throw new LootError("nicht_gefunden");
      const { slots, capacity, all } = await this.load(tx, characterId);
      return { capacity, used: slots.length, items: all };
    });
  }

  /** Gegenstände direkt ins Inventar legen (z. B. Questbelohnung); gibt zurück, was hineinpasste. */
  async give(characterId: string, drops: Drop[]): Promise<Omit<LootResult, "rolled">> {
    return this.db.transaction(async (tx) => {
      await this.lockCharacter(tx, characterId);
      const { slots, capacity } = await this.load(tx, characterId);
      const p = placeItems(slots, capacity, drops, this.stackOf);
      for (const u of p.updates) await tx.query("UPDATE item_instances SET count = $2 WHERE id = $1", [u.id, u.count]);
      for (const c of p.creates)
        // clock_timestamp statt now(), dazu die laufende Nummer seq: neue Plätze behalten ihre Reihenfolge
        await tx.query("INSERT INTO item_instances (character_id, item_id, count, created_at) VALUES ($1, $2, $3, clock_timestamp())", [characterId, c.item, c.count]);
      return { added: p.added, notAdded: p.notAdded, inventoryFull: p.notAdded.length > 0 };
    });
  }

  /** Würfelt die Beute einer Kreatur und legt sie ins Inventar. */
  async loot(characterId: string, creatureId: string, activeQuests: string[]): Promise<LootResult> {
    const creature = this.content.creatures.find((c) => c.id === creatureId);
    if (!creature) throw new LootError("kreatur_unbekannt");
    const rolled = rollLoot(creature.loot, this.rng, activeQuests);
    return { rolled, ...(await this.give(characterId, rolled)) };
  }
}
