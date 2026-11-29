# Berufe – Entwurf 1, 29.11.2026

> **Status:** Entwurf von mmorpg-2a, noch nicht von Thomas bestätigt. Grundlage: Auftrag
> Abschnitt 11, STORY.md („Die Wirtschaft hängt am Erwachen der Pforten“), vorhandene Rezepte
> (Kochen) in `content-data/recipes`.

## Grundsatz

Berufe sollen eine **Spielerwirtschaft** tragen: Sammler liefern Rohstoffe, Hersteller machen
daraus Waren, und jeder Beruf braucht die anderen. Kein Spieler kann alles allein.

- Jeder Charakter hat **2 Hauptberufe** und beliebig viele **Nebenberufe** (Kochen, Angeln, Erste
  Hilfe später).
- **Stufen 1 bis 300**, in sechs Abschnitten zu je 50. Jeder Abschnitt passt zu einem Teil der
  Geschichte und seinen Gebieten.
- **Grund in der Welt:** Kristalle, Erze und Kräuter aus den Rissgebieten sind gefragt. Je weiter
  die Geschichte führt, desto mehr Materialien kommen von der Anderen Seite und aus dem Pfortenland.

## Die Berufe und ihre Abhängigkeiten

| Beruf | Art | Rohstoffe aus | Liefert an |
|---|---|---|---|
| **Bergbau** | Sammeln | Erzadern, Steinfresser, Golems | Schmied, Ingenieur, Juwelier (später) |
| **Kräuterkunde** | Sammeln | Kräuterstellen, Rissranken, Moosgeister | Alchemie, Kochen, Schneider (Farben) |
| **Kürschnerei** | Sammeln | Tiere (Felle, Häute) | Leder |
| **Schmied** | Herstellen | Bergbau (+ Leder für Griffe, Alchemie für Härtebäder) | Plattenrüstung, Waffen, Schilde |
| **Leder** | Herstellen | Kürschnerei (+ Schneider für Futter) | Lederrüstung (spätere Klassen), Griffe, Taschen |
| **Schneider** | Herstellen | Stoff von Gegnern, Spinnenseide (+ Alchemie für Farben) | Stoffrüstung, Taschen, Banner |
| **Alchemie** | Herstellen | Kräuterkunde (+ Bergbau für Kristalle) | Tränke, Öle, Härtebäder für Schmiede |
| **Verzauberung** | Herstellen | Zerlegen von Ausrüstung (Rissstaub, Netzstaub) | Verzauberungen auf Ausrüstung, Siegelrunen (Gildenpforte) |
| **Ingenieur** | Herstellen | Bergbau (+ Schmied für Teile, Verzauberung für Kerne) | Fernrohre, Fallen, kleine Teleportkerne, Reittier-Geräte |
| **Kochen** | Nebenberuf | Fleisch von Gegnern, Kräuter, Pilze | Speisen mit Stärkungen (vorhanden: 11 Rezepte) |

**Abhängigkeiten in einem Bild:** Bergbau → Schmied und Ingenieur; Kräuterkunde → Alchemie;
Kürschnerei → Leder; Alchemie → Schmied (Härtebäder) und Schneider (Farben); Verzauberung lebt
vom Zerlegen der Waren aller anderen. Damit lohnt sich jede Kombination aus zwei Hauptberufen,
und jeder Hersteller braucht Material von mindestens einem anderen Beruf.

## Stufenabschnitte

| Abschnitt | Stufen | Spielstufe | Gebiete | Typische Materialien |
|---|---|---|---|---|
| Lehrling | 1–50 | 1–10 | Falkenrast, Graufichtenwald | Kupfererz, Waldkräuter, Wolfsfell, Leinen |
| Geselle | 51–100 | 10–20 | Hohe Mark, Nebelhain | Eisenerz, Nebelpilz, Luchsfell, Spinnenseide |
| Fachmann | 101–150 | 20–30 | Glutsteppe, Eisenzinnen, Silbermark | Kaldrun-Erz, Glutasche, Reifkristall, Steppenwolle |
| Meister | 151–200 | 30–40 | Tiefwald, Tal der tausend Feuer, Graue Tiefen | Magmastein, Moorlichtstaub, Echsenhaut |
| Großmeister | 201–250 | 40–50 | Saelen, Ondar | Lebendes Glas, Wolkenfeder, Glasblumen |
| Pfortenmeister | 251–300 | 50–60 | Vel Karoth, Herz des Netzes, Weite | Leerenstaub, Netzstaub, Asche der alten Welt |

**Lernen:** Je Abschnitt gibt es einen Lehrer (Kochen: Hanne Grauhut in Falkenrast, später an den
Bund-Posten). Ab „Meister“ braucht man für den nächsten Abschnitt eine **Berufsquest**, die eine
kleine Geschichte erzählt (zum Beispiel lernt ein Schmied bei Runa Hammerschlag die Klinge aus drei
Völkern).

**Rezepte je Abschnitt (Vorschlag):** 8–12 Grundrezepte beim Lehrer, 2–4 seltene Rezepte als
Beute in den Dungeons des Abschnitts, 1 besonderes Rezept über eine Berufsquest. Bei 9 Berufen
sind das insgesamt etwa 600–700 Rezepte. Für den Start reicht es, je Beruf den ersten Abschnitt
(Lehrling) vollständig anzulegen.

## Wie die Wirtschaft entsteht

- **Hergestellte Ausrüstung** ist so gut wie Questausrüstung (Qualität „gut“), seltene Rezepte so
  gut wie Dungeonbeute (Qualität „selten“). Raidbeute bleibt besser. Wer Gegenstände herstellt,
  versorgt also die Spieler zwischen den Dungeons.
- **Verbrauchsgüter** (Tränke, Speisen, Öle, Verzauberungen) werden ständig gebraucht, vor allem
  für Raids. Hier verdienen Hersteller dauerhaft.
- **Material verbraucht sich:** Verzauberung zerlegt Ausrüstung, Reparaturen brauchen Material.
  So entsteht laufend neue Nachfrage.
- **Handel über Völkergrenzen** (E13): Manche Materialien gibt es nur in einem Herzland (zum
  Beispiel Ezharisalz, Velthari-Seide, Kaldrun-Erz). Wer handelt, kommt schneller voran.
- **Gilden** ([GILDE.md](GILDE.md)) brauchen große Mengen für Gildenhalle und Gildenpforte.

## Lehrling (1–50) als Beispiel für die erste Umsetzung

| Beruf | Grundrezepte (Beispiele) |
|---|---|
| Bergbau | Kupfererz und Grausteinbrocken abbauen (Graufichtenwald, Nordhang) |
| Kräuterkunde | Waldkräuter, Bachminze, Graufichtenharz |
| Kürschnerei | Wolfsfell, Keilerschwarte |
| Schmied | Kupferbarren, Rekrutenklinge, beschlagene Handschuhe, Kupferschild |
| Leder | Gegerbtes Fell, Lederriemen, Jägerweste |
| Schneider | Leinenballen, Novizenkapuze, Leinensack (Tasche mit 6 Plätzen) |
| Alchemie | Kleiner Heiltrank, Kleiner Manatrank, Härteöl |
| Verzauberung | Rissstaub gewinnen (zerlegen), Leichte Schärfe (+1 Stärke auf Waffe), Leichte Klarheit (+1 Intellekt) |
| Ingenieur | Kupferrohr, einfaches Fernrohr, Wolfsfalle |

## Schema-Wünsche (an mmorpg-01)

1. **`professions/`**: `id`, `name`, `kind` (sammeln/herstellen/neben), `tiers` [{ id, name,
   skillRange, trainer (NPC), unlockQuest? }].
2. **`recipes`** erweitern: `profession` um bergbau, kraeuterkunde, kuerschnerei ergänzen;
   `skillColors` ({ orange, gelb, gruen, grau }: ab welcher Fertigkeit das Rezept leichter wird und
   keine Punkte mehr bringt); `source` (lehrer/beute/quest) mit Verweis; optional `tools`.
3. **`gathering-nodes/`**: `profession`, `skill`, `zone`, `yields` [{ item, min, max, chance }],
   `respawnSeconds`. Dazu Spawns für die Nodes oder ein `positions`-Feld.
4. **`items`**: `kind` „material“ reicht; optional `tradeGood: true` für Handelswaren einzelner Völker.
5. **Prüfungen:** Jede Zutat eines Rezepts muss irgendwo herkommen (Node, Beute, anderes Rezept,
   Händler). Rezepte eines Abschnitts sollen nur Materialien dieses oder früherer Abschnitte brauchen.

## Datenstand Geselle bis Pfortenmeister (51–300), 29.11.2026

Alle sechs Abschnitte haben jetzt Rezepte und Rohstoffe (`npm run check`: 0 Fehler, 0 Warnungen).
Erzeugt mit einem Generator, alle Zahlen sind erste Schätzungen.

| Abschnitt | Lehrer (alle Berufe) | Erz (Bergbau) | Kräuter | Fell / Stoff (Beute) | Staub | Zwischenprodukte |
|---|---|---|---|---|---|---|
| Geselle 51–100 | Ottilie Brand, Hohe Mark | Eisenerz, Flussgranit | Varnwurz, Nebelpilz | Luchsfell / Wollstoff | Rissstaub | Eisenbarren, Luchsleder, Wollballen, Eisenzahnrad |
| Fachmann 101–150 | Hedda Grat, Eisenzinnen | Kaldrun-Erz, Silbererz | Glutdistel, Reifkristall (Bergbau) | Schakalfell / Steppenwolle | Rissstaub | Kaldrunstahl, Schakalleder, Steppenwollballen, Silberfeder |
| Meister 151–200 | Oyun Glutfaden, Tal der tausend Feuer | Magmastein, Tiefeneisen | Moorlilie, Feuerblüte | Echsenhaut / Sippentuch | Moorlichtstaub | Magmastahl, Echsenleder, Sippentuchballen, Tiefeneisen-Gelenk |
| Großmeister 201–250 | Ilse Brückner, Saelen | Lebendes Glas, Sternquarz | Glasblume, Gartenmoos | Glasspinnenpanzer / Glasseide | Leerenstaub | Glasstahl, Glasleder, Glasseidenballen, Sternquarzlinse |
| Pfortenmeister 251–300 | Thorn Ambosskind, Herz des Netzes | Pfortenstein, Netzerz | Aschenkraut, Leerenmohn | Leerenhaut / Schattenseide | Netzstaub | Pfortenstahl, Leerenleder, Schattenseidenballen, Netzkern |

**Je Abschnitt (insgesamt 145 Rezepte, 26 Vorkommen):**
- **Schmied:** Barren, Helm, Brustpanzer, Zweihandklinge, Schild, Panzerhandschuhe (Krieger). Braucht
  Leder (Leder) und ein **Härtebad** (Alchemie).
- **Leder:** Leder, Umhang und Armschienen (für jede Klasse), Ledertasche (Plätze 10/12/14/16/18).
- **Schneider:** Ballen, Robe, Kapuze, Handschuhe, Schärpe (Priester), Stofftasche (8/10/12/14/16).
  Braucht Kräuter oder Staub, Taschen auch Leder.
- **Alchemie:** Härtebad, Heiltrank, Manatrank, Elixier der Stärke und des Intellekts.
- **Verzauberung:** Runen der Schärfe, Klarheit und Zähigkeit (II–VI), dazu die Schutzrunen
  ([VERBESSERUNG.md](VERBESSERUNG.md)).
- **Ingenieur:** Bauteil, Fernrohr, Sprengladung, Schlingfalle, Teleportkern. Braucht Barren
  (Schmied) und Staub (Verzauberung).
- **Kochen:** hatte schon Rezepte bis 300; **Bergbau** und **Kräuterkunde** haben je Gebiet ihre
  Vorkommen; **Kürschnerei** sammelt Felle von Gegnern (wie bisher).

**Noch offen:** seltene Rezepte als Dungeonbeute (2–4 je Abschnitt) und je eine Berufsquest ab
„Meister“; Schema-Wunsch `items.bagSlots` für Taschen (bisher nur im Text).
