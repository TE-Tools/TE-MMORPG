import { Hono } from "hono";
import { z } from "zod";
import { requireServerKey } from "../../shared/server-key.js";
import { MAX_XP_PER_GRANT, ProgressionError, type ProgressionService } from "./service.js";

const Grant = z.object({
  amount: z.number().int().min(1).max(MAX_XP_PER_GRANT),
  /** Woher die Erfahrung kommt, z. B. "kill:wegelagerer", "quest:ankunft-in-falkenrast". */
  source: z.string().min(1).max(64),
});

/** Interne API (nur Zonenserver): Erfahrung gutschreiben. */
export function internalProgressionRoutes(serverKey: string, progression: ProgressionService): Hono {
  const r = new Hono();
  r.use("*", requireServerKey(serverKey));

  r.post("/characters/:id/xp", async (c) => {
    const id = z.uuid().safeParse(c.req.param("id"));
    const body = Grant.safeParse(await c.req.json().catch(() => null));
    if (!id.success || !body.success) return c.json({ error: "ungueltige_eingabe" }, 400);
    try {
      const res = await progression.grant(id.data, body.data.amount, body.data.source);
      return c.json(res);
    } catch (e) {
      if (e instanceof ProgressionError) return c.json({ error: e.code }, e.code === "nicht_gefunden" ? 404 : 400);
      throw e;
    }
  });

  return r;
}
