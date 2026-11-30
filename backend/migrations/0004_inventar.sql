-- Gegenstände der Charaktere (Modul loot, Aufgabe P2-10). Grundlage auch für die Verbesserung (VERBESSERUNG.md).
-- Eine Zeile = ein belegter Platz (ein Stapel). container: 'inventar' = Rucksack/Taschenplätze, 'tasche' = angelegte Tasche.

CREATE TABLE item_instances (
  id            uuid PRIMARY KEY DEFAULT gen_random_uuid(),
  character_id  uuid NOT NULL REFERENCES characters (id) ON DELETE CASCADE,
  item_id       text NOT NULL,
  count         integer NOT NULL CHECK (count >= 1),
  enhancement   integer NOT NULL DEFAULT 0 CHECK (enhancement BETWEEN 0 AND 10),
  container     text NOT NULL DEFAULT 'inventar' CHECK (container IN ('inventar', 'tasche')),
  created_at    timestamptz NOT NULL DEFAULT now()
);

CREATE INDEX item_instances_character_idx ON item_instances (character_id, container);
