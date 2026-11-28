/**
 * Konten und Anmeldung.
 * - Passwörter nur als Argon2id-Hash.
 * - Zugangstoken: kurzlebig (15 Min.), signiert, ohne Datenbank prüfbar.
 * - Erneuerungstoken: lang (30 Tage), nur als SHA-256-Hash gespeichert, wird bei jeder
 *   Erneuerung ausgetauscht. Wird ein bereits ersetztes Token erneut benutzt, gilt das als
 *   Diebstahl, und alle Anmeldungen des Kontos werden beendet.
 */
import { hash, verify } from "@node-rs/argon2";
import { createHash, randomBytes } from "node:crypto";
import { sign, verify as verifyJwt } from "hono/jwt";
import type { Db } from "../../shared/db.js";

export const ACCESS_TTL_SECONDS = 15 * 60;
export const REFRESH_TTL_DAYS = 30;

export class AuthError extends Error {
  constructor(public readonly code: "name_vergeben" | "email_vergeben" | "falsche_daten" | "gesperrt" | "token_ungueltig") {
    super(code);
  }
}

export interface TokenPair {
  accessToken: string;
  refreshToken: string;
  expiresIn: number;
}

interface AccountRow {
  id: string;
  username: string;
  password_hash: string;
  status: string;
}

const sha256 = (s: string) => createHash("sha256").update(s).digest("hex");

// Damit eine Anmeldung mit unbekanntem Namen genauso lange dauert wie mit bekanntem
// (sonst könnte man ausprobieren, welche Namen es gibt).
let dummyHash: Promise<string> | undefined;
const getDummyHash = () => (dummyHash ??= hash(randomBytes(16).toString("hex")));

export class AuthService {
  constructor(private readonly db: Db, private readonly jwtSecret: string) {}

  async register(username: string, email: string, password: string): Promise<{ accountId: string }> {
    const passwordHash = await hash(password);
    try {
      const [row] = await this.db.query<{ id: string }>(
        "INSERT INTO accounts (username, email, password_hash) VALUES ($1, $2, $3) RETURNING id",
        [username, email, passwordHash],
      );
      return { accountId: row!.id };
    } catch (e) {
      const msg = String((e as Error).message);
      if (msg.includes("accounts_username_uq")) throw new AuthError("name_vergeben");
      if (msg.includes("accounts_email_uq")) throw new AuthError("email_vergeben");
      throw e;
    }
  }

  async login(username: string, password: string): Promise<TokenPair> {
    const [acc] = await this.db.query<AccountRow>(
      "SELECT id, username, password_hash, status FROM accounts WHERE lower(username) = lower($1)",
      [username],
    );
    const ok = await verify(acc?.password_hash ?? (await getDummyHash()), password);
    if (!acc || !ok) throw new AuthError("falsche_daten");
    if (acc.status !== "aktiv") throw new AuthError("gesperrt");
    await this.db.query("UPDATE accounts SET last_login_at = now() WHERE id = $1", [acc.id]);
    return this.db.transaction((tx) => this.issue(tx, acc.id, acc.username));
  }

  async refresh(refreshToken: string): Promise<TokenPair> {
    const result = await this.db.transaction(async (tx): Promise<TokenPair | { stolen: string }> => {
      const [s] = await tx.query<{ id: string; account_id: string; revoked_at: string | null; expires_at: string; username: string; status: string }>(
        `SELECT s.id, s.account_id, s.revoked_at, s.expires_at, a.username, a.status
           FROM sessions s JOIN accounts a ON a.id = s.account_id
          WHERE s.refresh_hash = $1 FOR UPDATE OF s`,
        [sha256(refreshToken)],
      );
      if (!s) throw new AuthError("token_ungueltig");
      // Ein schon ersetztes Token taucht wieder auf → vermutlich gestohlen.
      if (s.revoked_at) return { stolen: s.account_id };
      if (new Date(s.expires_at).getTime() < Date.now()) throw new AuthError("token_ungueltig");
      if (s.status !== "aktiv") throw new AuthError("gesperrt");
      return this.issue(tx, s.account_id, s.username, s.id);
    });
    if ("stolen" in result) {
      // Außerhalb der Transaktion, damit das Beenden nicht mit dem Fehler zurückgerollt wird.
      await this.db.query("UPDATE sessions SET revoked_at = now() WHERE account_id = $1 AND revoked_at IS NULL", [result.stolen]);
      throw new AuthError("token_ungueltig");
    }
    return result;
  }

  async logout(refreshToken: string): Promise<void> {
    await this.db.query("UPDATE sessions SET revoked_at = now() WHERE refresh_hash = $1 AND revoked_at IS NULL", [sha256(refreshToken)]);
  }

  /** Prüft ein Zugangstoken und liefert das Konto. */
  async verifyAccess(token: string): Promise<{ accountId: string; username: string }> {
    try {
      const p = await verifyJwt(token, this.jwtSecret, "HS256");
      if (p.typ !== "access" || typeof p.sub !== "string" || typeof p.name !== "string") throw new Error();
      return { accountId: p.sub, username: p.name };
    } catch {
      throw new AuthError("token_ungueltig");
    }
  }

  private async issue(tx: Db, accountId: string, username: string, replaces?: string): Promise<TokenPair> {
    const refreshToken = randomBytes(32).toString("base64url");
    const [s] = await tx.query<{ id: string }>(
      `INSERT INTO sessions (account_id, refresh_hash, expires_at)
       VALUES ($1, $2, now() + ($3 || ' days')::interval) RETURNING id`,
      [accountId, sha256(refreshToken), String(REFRESH_TTL_DAYS)],
    );
    if (replaces) {
      await tx.query("UPDATE sessions SET revoked_at = now(), replaced_by = $2 WHERE id = $1", [replaces, s!.id]);
    }
    const now = Math.floor(Date.now() / 1000);
    const accessToken = await sign(
      { sub: accountId, name: username, typ: "access", iat: now, exp: now + ACCESS_TTL_SECONDS },
      this.jwtSecret,
      "HS256",
    );
    return { accessToken, refreshToken, expiresIn: ACCESS_TTL_SECONDS };
  }
}
