-- Erfahrung und Stufe (Modul progression, Aufgabe P2-4)
-- xp = Erfahrung innerhalb der aktuellen Stufe (wie im Spiel-Prototyp), auf der Höchststufe 0.
-- Die Spalten gibt es seit 0002 schon; hier nur nachziehen, falls eine ältere Datenbank sie nicht hat.

ALTER TABLE characters ADD COLUMN IF NOT EXISTS xp bigint NOT NULL DEFAULT 0;
ALTER TABLE characters ADD COLUMN IF NOT EXISTS level integer NOT NULL DEFAULT 1;

-- Jede Gutschrift wird protokolliert (woher, wie viel, Stufe vorher/nachher), damit sich Beschwerden prüfen lassen.
CREATE TABLE xp_log (
  id            bigint GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
  character_id  uuid NOT NULL REFERENCES characters (id) ON DELETE CASCADE,
  amount        integer NOT NULL CHECK (amount > 0),
  source        text NOT NULL,
  level_before  integer NOT NULL,
  level_after   integer NOT NULL,
  created_at    timestamptz NOT NULL DEFAULT now()
);

CREATE INDEX xp_log_character_idx ON xp_log (character_id, created_at);
