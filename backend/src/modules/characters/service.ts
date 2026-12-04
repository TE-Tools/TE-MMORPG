/**
 * Charaktere eines Kontos: anlegen, auflisten, löschen.
 * Welche Klasse ein Volk lernen darf, kommt aus content-data (races/*.json).
 *
 * E65 (keine festen Klassen): Jeder Charakter hat die vier Skillungen Tank, Nahkampf, Fernkampf, Heiler.
 * `class` ist dann die Skillung, mit der er startet – erlaubt für jedes Volk. Die alten Klassen aus
 * content-data/classes (krieger, priester) bleiben gültig, bis die Inhalte umgestellt sind.
 * P2-25: Vor- und Nachname (je 2–16 Buchstaben), der ganze Name ist eindeutig.
 */
import type { Content } from "@portalis/content";
import type { Db } from "../../shared/db.js";

export const MAX_CHARACTERS_PER_ACCOUNT = 10;

/** 2–16 Buchstaben, erster groß, Rest klein; deutsche Umlaute erlaubt. */
const NAME_RE = /^[A-ZÄÖÜ][a-zäöüß]{1,15}$/;

/** Die vier Skillungen (E65) – jedes Volk darf jede. */
export const SPECS = ["tank", "nahkampf", "fernkampf", "heiler"] as const;

/** Kennungen aus dem Spiel, die in content-data anders heißen (Spiel: „mensch“, Inhalte: „mensch-aldren“). */
const RACE_ALIAS: Record<string, string> = { mensch: "mensch-aldren" };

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
  firstName: string | null;
  lastName: string | null;
  /** Aussehen aus der Erstellung (Spiel: figure, female). */
  appearance: Record<string, unknown>;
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
      `SELECT id, name, first_name AS "firstName", last_name AS "lastName", race, class, level, zone, appearance, last_played AS "lastPlayed"
         FROM characters WHERE account_id = $1 AND deleted_at IS NULL ORDER BY created_at`,
      [accountId],
    );
  }

  async create(
    accountId: string,
    input: { name?: string | undefined; firstName?: string | undefined; lastName?: string | undefined; race: string; class: string; appearance?: Record<string, unknown> },
  ): Promise<CharacterSummary> {
    let first: string | null = null;
    let last: string | null = null;
    let name: string;
    if (input.firstName !== undefined || input.lastName !== undefined) {
      first = input.firstName ?? "";
      last = input.lastName ?? "";
      if (!NAME_RE.test(first) || !NAME_RE.test(last)) throw new CharacterError("name_ungueltig");
      name = `${first} ${last}`;
    } else {
      name = input.name ?? "";
      if (!NAME_RE.test(name)) throw new CharacterError("name_ungueltig");
    }
    const raceId = RACE_ALIAS[input.race] ?? input.race;
    const race = this.content.races.find((r) => r.id === raceId);
    if (!race) throw new CharacterError("volk_unbekannt");
    const isSpec = (SPECS as readonly string[]).includes(input.class);
    if (!isSpec) {
      if (!this.content.classes.some((c) => c.id === input.class)) throw new CharacterError("klasse_unbekannt");
      if (!race.classes.includes(input.class)) throw new CharacterError("klasse_nicht_erlaubt");
    }

    return this.db.transaction(async (tx) => {
      // Sperre auf das Konto, damit zwei gleichzeitige Anfragen die Obergrenze nicht überlisten.
      await tx.query("SELECT id FROM accounts WHERE id = $1 FOR UPDATE", [accountId]);
      const [{ n }] = (await tx.query<{ n: number }>(
        "SELECT count(*)::int AS n FROM characters WHERE account_id = $1 AND deleted_at IS NULL",
        [accountId],
      )) as [{ n: number }];
      if (n >= MAX_CHARACTERS_PER_ACCOUNT) throw new CharacterError("zu_viele_charaktere");
      const taken = await tx.query("SELECT 1 FROM characters WHERE lower(name) = lower($1) AND deleted_at IS NULL", [name]);
      if (taken.length) throw new CharacterError("name_vergeben");
      const [row] = await tx.query<CharacterSummary>(
        `INSERT INTO characters (account_id, name, first_name, last_name, race, class, zone, appearance)
         VALUES ($1, $2, $3, $4, $5, $6, $7, $8::jsonb)
         RETURNING id, name, first_name AS "firstName", last_name AS "lastName", race, class, level, zone, appearance, last_played AS "lastPlayed"`,
        [accountId, name, first, last, race.id, input.class, race.startZone, JSON.stringify(input.appearance ?? {})],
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
