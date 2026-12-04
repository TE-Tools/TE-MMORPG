import { Hono } from "hono";
import { z } from "zod";
import { requireAuth, type AuthVars } from "../auth/routes.js";
import type { AuthService } from "../auth/service.js";
import { CharacterError, type CharacterService } from "./service.js";

// Entweder Vor- und Nachname (P2-25, so schickt es das Spiel) oder – für ältere Aufrufer – ein einzelner Name
const CreateBody = z.object({
  name: z.string().min(1).max(32).optional(),
  firstName: z.string().min(1).max(32).optional(),
  lastName: z.string().min(1).max(32).optional(),
  race: z.string().min(1).max(64),
  class: z.string().min(1).max(64),
  appearance: z.record(z.string(), z.unknown()).optional(),
});

const STATUS: Record<CharacterError["code"], 400 | 404 | 409> = {
  name_ungueltig: 400,
  volk_unbekannt: 400,
  klasse_unbekannt: 400,
  klasse_nicht_erlaubt: 400,
  name_vergeben: 409,
  zu_viele_charaktere: 409,
  nicht_gefunden: 404,
};

export function characterRoutes(auth: AuthService, chars: CharacterService): Hono<AuthVars> {
  const r = new Hono<AuthVars>();
  r.use("*", requireAuth(auth));

  r.onError((err, c) => {
    if (err instanceof CharacterError) return c.json({ error: err.code }, STATUS[err.code]);
    throw err;
  });

  r.get("/options", (c) => c.json({ races: chars.options() }));
  r.get("/", async (c) => c.json({ characters: await chars.list(c.get("accountId")) }));

  r.post("/", async (c) => {
    const body = CreateBody.safeParse(await c.req.json().catch(() => null));
    if (!body.success) return c.json({ error: "ungueltige_eingabe" }, 400);
    if (!body.data.name && !body.data.firstName && !body.data.lastName) return c.json({ error: "name_ungueltig" }, 400);
    const { appearance, ...rest } = body.data;
    return c.json(await chars.create(c.get("accountId"), appearance ? { ...rest, appearance } : rest), 201);
  });

  r.delete("/:id", async (c) => {
    const id = c.req.param("id");
    if (!/^[0-9a-f-]{36}$/.test(id)) return c.json({ error: "nicht_gefunden" }, 404);
    await chars.remove(c.get("accountId"), id);
    return c.body(null, 204);
  });

  return r;
}
