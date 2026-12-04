-- Feste Reihenfolge im Inventar: laufende Nummer statt nur Zeitstempel (mehrere neue Plätze in derselben
-- Millisekunde bekamen sonst eine zufällige Reihenfolge).

ALTER TABLE item_instances ADD COLUMN seq bigserial;
