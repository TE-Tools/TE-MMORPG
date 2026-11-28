import { Hono, type MiddlewareHandler } from "hono";
import { timingSafeEqual } from "node:crypto";
import { z } from "zod";
import { requireAuth, type AuthVars } from "../auth/routes.js";
import type { AuthService } from "../auth/service.js";
import type { Db } from "../../shared/db.js";
import type { WorldRegistry } from "./registry.js";

/** Öffentlich (Client): „Welt betreten“ → Adresse des Zonenservers + Einmal-Ticket. */
export function worldRoutes(auth: AuthService, db: Db, world: WorldRegistry): Hono<AuthVars> {
  const r = new Hono<AuthVars>();
  r.use("*", requireAuth(auth));

  r.post("/enter", async (c) => {
    const body = z.object({ characterId: z.uuid() }).safeParse(await c.req.json().catch(() => null));
    if (!body.success) return c.json({ error: "ungueltige_eingabe" }, 400);
    const [ch] = await db.query<{ id: string; zone: string }>(
      "SELECT id, zone FROM characters WHERE id = $1 AND account_id = $2 AND deleted_at IS NULL",
      [body.data.characterId, c.get("accountId")],
    );
    if (!ch) return c.json({ error: "nicht_gefunden" }, 404);
    const server = world.pick(ch.zone);
    if (!server) return c.json({ error: "zone_nicht_verfuegbar", zone: ch.zone }, 503);
    const t = world.issueTicket(server, c.get("accountId"), ch.id);
    return c.json({ zone: ch.zone, address: server.address, port: server.port, ticket: t.ticket, expiresIn: 60 });
  });

  return r;
}

/** Nur für Zonenserver: Schlüssel im Kopf „x-server-key“. */
function requireServerKey(serverKey: string): MiddlewareHandler {
  const expected = Buffer.from(serverKey);
  return async (c, next) => {
    const got = Buffer.from(c.req.header("x-server-key") ?? "");
    if (got.length !== expected.length || !timingSafeEqual(got, expected)) return c.json({ error: "kein_zugriff" }, 401);
    await next();
  };
}

const Register = z.object({
  zone: z.string().min(1).max(64),
  address: z.string().min(1).max(255),
  port: z.number().int().min(1).max(65535),
  capacity: z.number().int().min(1).max(1000),
});

/** Interne API (nicht aus dem Internet erreichbar): Anmeldung, Herzschlag, Ticket einlösen. */
export function internalWorldRoutes(serverKey: string, db: Db, world: WorldRegistry): Hono {
  const r = new Hono();
  r.use("*", requireServerKey(serverKey));

  r.post("/servers", async (c) => {
    const body = Register.safeParse(await c.req.json().catch(() => null));
    if (!body.success) return c.json({ error: "ungueltige_eingabe" }, 400);
    const s = world.register(body.data);
    return c.json({ serverId: s.id, heartbeatSeconds: 5 }, 201);
  });

  r.post("/servers/:id/heartbeat", async (c) => {
    const body = z.object({ players: z.number().int().min(0) }).safeParse(await c.req.json().catch(() => null));
    if (!body.success) return c.json({ error: "ungueltige_eingabe" }, 400);
    if (!world.heartbeat(c.req.param("id"), body.data.players)) return c.json({ error: "unbekannter_server" }, 404);
    return c.body(null, 204);
  });

  r.delete("/servers/:id", (c) => {
    world.unregister(c.req.param("id"));
    return c.body(null, 204);
  });

  r.post("/tickets/redeem", async (c) => {
    const body = z.object({ ticket: z.string().min(10).max(100), serverId: z.uuid() }).safeParse(await c.req.json().catch(() => null));
    if (!body.success) return c.json({ error: "ungueltige_eingabe" }, 400);
    const t = world.redeem(body.data.ticket, body.data.serverId);
    if (!t) return c.json({ error: "ticket_ungueltig" }, 401);
    const [ch] = await db.query(
      `SELECT id, name, race, class, level, xp, copper, zone, pos_x AS "x", pos_y AS "y", pos_z AS "z", appearance
         FROM characters WHERE id = $1 AND deleted_at IS NULL`,
      [t.characterId],
    );
    if (!ch) return c.json({ error: "nicht_gefunden" }, 404);
    await db.query("UPDATE characters SET last_played = now() WHERE id = $1", [t.characterId]);
    return c.json({ accountId: t.accountId, character: ch });
  });

  return r;
}
