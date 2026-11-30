import { Hono } from "hono";
import { z } from "zod";
import { requireServerKey } from "../../shared/server-key.js";
import { LootError, type LootService } from "./service.js";

const LootBody = z.object({
  creature: z.string().min(1).max(64),
  /** Aktive Quests des Spielers (für Quest-Beute). */
  activeQuests: z.array(z.string().min(1).max(64)).max(50).default([]),
});

/** Interne API (nur Zonenserver): Beute würfeln, Inventar ansehen. */
export function internalLootRoutes(serverKey: string, loot: LootService): Hono {
  const r = new Hono();
  r.use("*", requireServerKey(serverKey));

  const fail = (e: unknown) => {
    if (e instanceof LootError) return { body: { error: e.code }, status: 404 as const };
    throw e;
  };

  r.post("/characters/:id/loot", async (c) => {
    const id = z.uuid().safeParse(c.req.param("id"));
    const body = LootBody.safeParse(await c.req.json().catch(() => null));
    if (!id.success || !body.success) return c.json({ error: "ungueltige_eingabe" }, 400);
    try {
      return c.json(await loot.loot(id.data, body.data.creature, body.data.activeQuests));
    } catch (e) {
      const f = fail(e);
      return c.json(f.body, f.status);
    }
  });

  r.get("/characters/:id/inventory", async (c) => {
    const id = z.uuid().safeParse(c.req.param("id"));
    if (!id.success) return c.json({ error: "ungueltige_eingabe" }, 400);
    try {
      return c.json(await loot.inventory(id.data));
    } catch (e) {
      const f = fail(e);
      return c.json(f.body, f.status);
    }
  });

  return r;
}
