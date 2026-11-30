import type { MiddlewareHandler } from "hono";
import { timingSafeEqual } from "node:crypto";

/** Nur für Zonenserver: Schlüssel im Kopf „x-server-key“. */
export function requireServerKey(serverKey: string): MiddlewareHandler {
  const expected = Buffer.from(serverKey);
  return async (c, next) => {
    const got = Buffer.from(c.req.header("x-server-key") ?? "");
    if (got.length !== expected.length || !timingSafeEqual(got, expected)) return c.json({ error: "kein_zugriff" }, 401);
    await next();
  };
}
