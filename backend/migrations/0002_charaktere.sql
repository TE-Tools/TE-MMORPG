-- Charaktere (Modul characters)

CREATE TABLE characters (
  id          uuid PRIMARY KEY DEFAULT gen_random_uuid(),
  account_id  uuid NOT NULL REFERENCES accounts (id) ON DELETE CASCADE,
  name        text NOT NULL,
  race        text NOT NULL,
  class       text NOT NULL,
  level       integer NOT NULL DEFAULT 1 CHECK (level BETWEEN 1 AND 60),
  xp          bigint NOT NULL DEFAULT 0 CHECK (xp >= 0),
  copper      bigint NOT NULL DEFAULT 0 CHECK (copper >= 0),
  zone        text NOT NULL,
  pos_x       double precision NOT NULL DEFAULT 0,
  pos_y       double precision NOT NULL DEFAULT 0,
  pos_z       double precision NOT NULL DEFAULT 0,
  -- Aussehen aus der Charaktererstellung (E19), als kleiner Datensatz
  appearance  jsonb NOT NULL DEFAULT '{}'::jsonb,
  created_at  timestamptz NOT NULL DEFAULT now(),
  last_played timestamptz,
  deleted_at  timestamptz
);

-- Namen sind weltweit eindeutig (ohne Groß-/Kleinschreibung), gelöschte geben den Namen frei.
CREATE UNIQUE INDEX characters_name_uq ON characters (lower(name)) WHERE deleted_at IS NULL;
CREATE INDEX characters_account_idx ON characters (account_id) WHERE deleted_at IS NULL;
