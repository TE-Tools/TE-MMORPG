-- Konten und Anmeldungen (Modul auth)

CREATE TABLE accounts (
  id            uuid PRIMARY KEY DEFAULT gen_random_uuid(),
  username      text NOT NULL,
  email         text NOT NULL,
  password_hash text NOT NULL,
  status        text NOT NULL DEFAULT 'aktiv' CHECK (status IN ('aktiv', 'gesperrt')),
  created_at    timestamptz NOT NULL DEFAULT now(),
  last_login_at timestamptz
);

-- Groß-/Kleinschreibung zählt nicht: "Thomas" und "thomas" sind dasselbe Konto.
CREATE UNIQUE INDEX accounts_username_uq ON accounts (lower(username));
CREATE UNIQUE INDEX accounts_email_uq ON accounts (lower(email));

-- Eine Zeile je angemeldetem Gerät. Gespeichert wird nur der Hash des Erneuerungstokens.
CREATE TABLE sessions (
  id           uuid PRIMARY KEY DEFAULT gen_random_uuid(),
  account_id   uuid NOT NULL REFERENCES accounts (id) ON DELETE CASCADE,
  refresh_hash text NOT NULL UNIQUE,
  created_at   timestamptz NOT NULL DEFAULT now(),
  expires_at   timestamptz NOT NULL,
  revoked_at   timestamptz,
  replaced_by  uuid REFERENCES sessions (id)
);

CREATE INDEX sessions_account_idx ON sessions (account_id);
