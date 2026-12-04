-- P2-25: Charaktere haben Vor- und Nachname (Thomas, 01.12.2026).
-- `name` bleibt der ganze Name („Vorname Nachname“) und ist weiter weltweit eindeutig (characters_name_uq).
-- Ältere Charaktere mit nur einem Namen behalten ihn; first_name/last_name sind dort leer.

ALTER TABLE characters ADD COLUMN first_name text;
ALTER TABLE characters ADD COLUMN last_name text;
