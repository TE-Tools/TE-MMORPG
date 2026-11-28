import { Hono, type MiddlewareHandler } from "hono";
import { z } from "zod";
import { AuthError, type AuthService } from "./service.js";
import { RateLimiter } from "../../shared/rate-limit.js";

const Username = z.string().regex(/^[A-Za-z0-9_]{3,20}$/, "3–20 Zeichen: Buchstaben, Ziffern, Unterstrich");
const Password = z.string().min(10, "mindestens 10 Zeichen").max(200);

const RegisterBody = z.object({ username: Username, email: z.email().max(200), password: Password });
const LoginBody = z.object({ username: z.string().min(1).max(50), password: z.string().min(1).max(200) });
const RefreshBody = z.object({ refreshToken: z.string().min(20).max(200) });

const STATUS: Record<AuthError["code"], 401 | 403 | 409> = {
  name_vergeben: 409,
  email_vergeben: 409,
  falsche_daten: 401,
  gesperrt: 403,
  token_ungueltig: 401,
};

export type AuthVars = { Variables: { accountId: string; username: string } };

/** Middleware: verlangt ein gültiges Zugangstoken („Authorization: Bearer …“). */
export function requireAuth(auth: AuthService): MiddlewareHandler<AuthVars> {
  return async (c, next) => {
    const header = c.req.header("authorization") ?? "";
    const token = header.startsWith("Bearer ") ? header.slice(7) : "";
    try {
      const who = await auth.verifyAccess(token);
      c.set("accountId", who.accountId);
      c.set("username", who.username);
    } catch {
      return c.json({ error: "token_ungueltig" }, 401);
    }
    await next();
  };
}

export function authRoutes(auth: AuthService, limiter = new RateLimiter(10, 60_000)): Hono<AuthVars> {
  const r = new Hono<AuthVars>();

  r.onError((err, c) => {
    if (err instanceof AuthError) return c.json({ error: err.code }, STATUS[err.code]);
    throw err;
  });

  r.post("/register", async (c) => {
    const body = RegisterBody.safeParse(await c.req.json().catch(() => null));
    if (!body.success) return c.json({ error: "ungueltige_eingabe", details: z.flattenError(body.error).fieldErrors }, 400);
    const res = await auth.register(body.data.username, body.data.email, body.data.password);
    return c.json(res, 201);
  });

  r.post("/login", async (c) => {
    const body = LoginBody.safeParse(await c.req.json().catch(() => null));
    if (!body.success) return c.json({ error: "ungueltige_eingabe" }, 400);
    const ip = c.req.header("x-forwarded-for") ?? "lokal";
    if (!limiter.take(`${ip}|${body.data.username.toLowerCase()}`)) return c.json({ error: "zu_viele_versuche" }, 429);
    return c.json(await auth.login(body.data.username, body.data.password));
  });

  r.post("/refresh", async (c) => {
    const body = RefreshBody.safeParse(await c.req.json().catch(() => null));
    if (!body.success) return c.json({ error: "ungueltige_eingabe" }, 400);
    return c.json(await auth.refresh(body.data.refreshToken));
  });

  r.post("/logout", async (c) => {
    const body = RefreshBody.safeParse(await c.req.json().catch(() => null));
    if (body.success) await auth.logout(body.data.refreshToken);
    return c.body(null, 204);
  });

  r.get("/me", requireAuth(auth), (c) => c.json({ accountId: c.get("accountId"), username: c.get("username") }));

  return r;
}
