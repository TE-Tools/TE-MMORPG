/**
 * Charaktere eines Kontos: anlegen, auflisten, löschen.
 * Welche Klasse ein Volk lernen darf, kommt aus content-data (races/*.json).
 */
import type { Content } from "@portalis/content";
import type { Db } from "../../shared/db.js";

export const MAX_CHARACTERS_PER_ACCOUNT = 10;

/** 2–16 Buchstaben, erster groß, Rest klein; deutsche Umlaute erlaubt. */
const NAME_RE = /^[A-ZÄÖÜ][a-zäöüß]{1,15}$/;

export class CharacterError extends Error {
  constructor(
    public readonly code:
      | "name_ungueltig"
      | "name_vergeben"
      | "volk_unbekannt"
      | "klasse_unbekannt"
      | "klasse_nicht_erlaubt"
      | "zu_viele_charaktere"
      | "nicht_gefunden",
  ) {
    super(code);
  }
}

export interface CharacterSummary {
  id: string;
  name: string;
  race: string;
  class: string;
  level: number;
  zone: string;
  lastPlayed: string | null;
}

export class CharacterService {
  constructor(private readonly db: Db, private readonly content: Content) {}

  async list(accountId: string): Promise<CharacterSummary[]> {
    return this.db.query<CharacterSummary>(
      `SELECT id, name, race, class, level, zone, last_played AS "lastPlayed"
         FROM characters WHERE account_id = $1 AND deleted_at IS NULL ORDER BY created_at`,
      [accountId],
    );
  }

  async create(
    accountId: string,
    input: { name: string; race: string; class: string; appearance?: Record<string, unknown> },
  ): Promise<CharacterSummary> {
    if (!NAME_RE.test(input.name)) throw new CharacterError("name_ungueltig");
    const race = this.content.races.find((r) => r.id === input.race);
    if (!race) throw new CharacterError("volk_unbekannt");
    if (!this.content.classes.some((c) => c.id === input.class)) throw new CharacterError("klasse_unbekannt");
    if (!race.classes.includes(input.class)) throw new CharacterError("klasse_nicht_erlaubt");

    return this.db.transaction(async (tx) => {
      // Sperre auf das Konto, damit zwei gleichzeitige Anfragen die Obergrenze nicht überlisten.
      await tx.query("SELECT id FROM accounts WHERE id = $1 FOR UPDATE", [accountId]);
      const [{ n }] = (await tx.query<{ n: number }>(
        "SELECT count(*)::int AS n FROM characters WHERE account_id = $1 AND deleted_at IS NULL",
        [accountId],
      )) as [{ n: number }];
      if (n >= MAX_CHARACTERS_PER_ACCOUNT) throw new CharacterError("zu_viele_charaktere");
      const taken = await tx.query("SELECT 1 FROM characters WHERE lower(name) = lower($1) AND deleted_at IS NULL", [input.name]);
      if (taken.length) throw new CharacterError("name_vergeben");
      const [row] = await tx.query<CharacterSummary>(
        `INSERT INTO characters (account_id, name, race, class, zone, appearance)
         VALUES ($1, $2, $3, $4, $5, $6::jsonb)
         RETURNING id, name, race, class, level, zone, last_played AS "lastPlayed"`,
        [accountId, input.name, race.id, input.class, race.startZone, JSON.stringify(input.appearance ?? {})],
      );
      return row!;
    });
  }

  /** Löscht weich: Der Datensatz bleibt für den Support erhalten, der Name wird frei. */
  async remove(accountId: string, characterId: string): Promise<void> {
    const rows = await this.db.query(
      "UPDATE characters SET deleted_at = now() WHERE id = $1 AND account_id = $2 AND deleted_at IS NULL RETURNING id",
      [characterId, accountId],
    );
    if (!rows.length) throw new CharacterError("nicht_gefunden");
  }

  /** Was die Charaktererstellung anbieten darf: Völker mit ihren erlaubten Klassen. */
  options() {
    return this.content.races.map((r) => ({
      id: r.id,
      name: r.name,
      faction: r.faction,
      classes: r.classes.map((cid) => {
        const c = this.content.classes.find((x) => x.id === cid)!;
        return { id: c.id, name: c.name, specs: c.specs };
      }),
    }));
  }
}
