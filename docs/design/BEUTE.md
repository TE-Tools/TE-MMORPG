# Beute und Ausrüstung im MVP (Stufe 1–10) – Entwurf 1, 28.11.2026

> **Status:** Entwurf von mmorpg-2a. Zahlen sind erste Schätzungen. Werte und ihre Wirkung:
> [KLASSEN.md](KLASSEN.md), Abschnitt „Werte“. Quests: `content-data/quests`, Dungeon:
> `content-data/dungeons/versunkene-pforte.json`.

## Grundregeln

- **Plätze im MVP:** Kopf, Brust, Hände, Beine, Füße, Hals, Ring, Haupthand, Nebenhand
  (Schild oder Gebetsbuch). Schultern, Umhang und zweiter Ring kommen später.
- **Rüstungsarten:** Krieger tragen Platte, Priester Stoff. Leder und Kette kommen mit späteren
  Klassen.
- **Qualitäten:** normal (weiß), gut (grün), selten (blau). „Episch“ (lila) gibt es im MVP nur
  einmal: als Heroisch-Beute des Endbosses.
- **Gegenstandsstufe (GS):** etwa die Stufe, auf der man den Gegenstand bekommt. Tragen darf man
  ihn ab GS − 2.

### Wertebudget

Jeder Gegenstand hat ein Budget an Wertepunkten, das auf Stärke/Intellekt, Ausdauer und Nebenwerte
verteilt wird (1 Punkt = 1 Wert):

**Punkte = GS × Platzfaktor × Qualitätsfaktor** (gerundet)

| Platz | Faktor | | Qualität | Faktor |
|---|---|---|---|---|
| Brust, Beine, Zweihandwaffe | 1,0 | | normal | 1,0 |
| Kopf | 0,9 | | gut | 1,25 |
| Hände, Füße | 0,7 | | selten | 1,5 |
| Einhandwaffe | 0,6 | | episch | 1,8 |
| Hals, Ring, Schild, Nebenhand | 0,55 | | | |

**Rüstungswert (Platte):** Brust und Beine 40 + 9 × GS, Kopf 80 %, Hände und Füße 60 %, Schild
110 % davon. **Stoff** hat ein Fünftel davon. Höhere Qualität: +10 % (gut) bzw. +20 % (selten).

**Waffen:** Zweihandwaffen sind langsam (Krieger 3,4 s, Stab 3,0 s), Einhandwaffen 2,4 s.
Waffenschaden je Sekunde ungefähr 2 + 1 × GS (Zweihand) bzw. 1,5 + 0,7 × GS (Einhand). Für Priester
zählt der Stabschaden kaum, entscheidend ist der Intellekt.

### Was „Heroisch spürbar besser“ heißt

Auf Heroisch lassen die Bosse **dieselben Gegenstände** fallen, aber in einer **Pfortenlicht-Fassung**:
1. Rund 20 % mehr Werte (GS 12 statt 10).
2. **Ein zusätzlicher Effekt**, der zur Mechanik des Bosses passt (in den Tabellen „Heroisch:“).
3. **Sichtbar anders:** blau schimmernde Nähte und Kanten, wie das Pfortenlicht. Man sieht also,
   wer die Pforte auf Heroisch geschlossen hat.
4. Dazu ein Gegenstand, den es **nur auf Heroisch** gibt (Splitter der Anderen Seite).

Normal- und Heroisch-Teile zählen gemeinsam für den Setbonus.

## Startausrüstung (normal, GS 1)

| ID | Name | Klasse | Platz | Werte |
|---|---|---|---|---|
| `rekrutenschwert` | Rekrutenschwert | Krieger | Haupthand (Einhand) | 2–4 Schaden, 2,4 s · Stärke +1 |
| `rekrutenschild` | Rekrutenschild | Krieger | Nebenhand (Schild) | Rüstung 54 · Ausdauer +1 |
| `rekrutenzweihaender` | Rekrutenzweihänder | Krieger | Haupthand (Zweihand) | 8–12 Schaden, 3,4 s · Stärke +1 |
| `rekrutenpanzer` | Rekrutenpanzer | Krieger | Brust | Rüstung 49 · Ausdauer +1 |
| `novizenstab` | Novizenstab | Priester | Haupthand (Stab) | 6–11 Schaden, 3,0 s · Intellekt +1 |
| `novizenrobe` | Novizenrobe | Priester | Brust | Rüstung 10 · Intellekt +1 |

Krieger bekommen beides (Schwert und Schild sowie Zweihänder), damit sie beide Spezialisierungen
ausprobieren können.

## Questbelohnungen (gut)

Wo zwei Gegenstände stehen, **wählt** der Spieler einen (je nach Klasse). Dafür braucht das
Questschema ein Feld für Auswahlbelohnungen (siehe „Für die Daten“).

| Quest (Stufe) | ID | Name | Klasse | Platz | Werte |
|---|---|---|---|---|---|
| Aufgewühlte Felder (3) | `beschlagene-hofstiefel` | Beschlagene Hofstiefel | Krieger | Füße | Rüstung 44 · Stärke +1, Ausdauer +2 |
| | `gefuetterte-wanderschuhe` | Gefütterte Wanderschuhe | Priester | Füße | Rüstung 9 · Intellekt +1, Ausdauer +1, Willenskraft +1 |
| Was die Rehe meiden (4) | `rehhorn-ring` | Ring aus Rehhorn | beide | Ring | Ausdauer +3 |
| Der Händler im Hohlweg (5) | `fuhrmannsaxt` | Fuhrmannsaxt | Krieger | Haupthand (Zweihand) | 18–27 Schaden, 3,4 s · Stärke +3, Ausdauer +2, Wucht +1 |
| | `ottmars-wanderstab` | Ottmars Wanderstab | Priester | Haupthand (Stab) | 13–20 Schaden, 3,0 s · Intellekt +3, Ausdauer +2, Willenskraft +1 |
| Kein gewöhnlicher Raub (6) | `brustplatte-der-stadtwache` | Brustplatte der Stadtwache | Krieger | Brust | Rüstung 103 · Stärke +3, Ausdauer +4 |
| | `gebetsschnur-der-stadtkapelle` | Gebetsschnur der Stadtkapelle | Priester | Nebenhand | Intellekt +2, Willenskraft +2 |
| Was von der Expedition blieb (7) | `expeditions-beinschienen` | Beinschienen der Expedition | Krieger | Beine | Rüstung 113 · Stärke +4, Ausdauer +4, Standfestigkeit +1 |
| | `expeditions-beinkleid` | Beinkleid der Expedition | Priester | Beine | Rüstung 23 · Intellekt +4, Ausdauer +3, Eile +2 |
| Ein Lied für die Verschollenen (8) | `fennas-gluecksring` | Fennas Glücksring | beide | Ring | Ausdauer +3, Wucht +2 |
| Kalte Hände (9) | `faeustlinge-der-expedition` | Fäustlinge der Expedition | Krieger | Hände | Rüstung 73 · Stärke +3, Ausdauer +3, Standfestigkeit +2 |
| | `waermende-handschuhe` | Wärmende Handschuhe | Priester | Hände | Rüstung 15 · Intellekt +3, Ausdauer +2, Willenskraft +3 |
| In die Tiefe (8, Hauptquest) | `siegelring-der-sternwacht` | Siegelring der Sternwacht | beide | Ring | **selten** · Ausdauer +4, Wucht +2, Eile +2 |

Kleine Geschichten in den Beschreibungen (Vorschlag):
- *Brustplatte der Stadtwache:* „Rudgers Ersatzrüstung. Er hat sie nie gebraucht, weil er nie
  jemanden gefunden hat, dem er sie geben wollte.“
- *Fennas Glücksring:* „Fenna sagt, er hat ihr dreimal das Leben gerettet. Sie sagt nicht, wie.“
- *Siegelring der Sternwacht:* „Elwine gibt ihn nur denen, denen sie vertraut. Es sind nicht viele.“

## Weltbeute

| ID | Name | Qualität | Klasse | Platz | Werte | Quelle |
|---|---|---|---|---|---|---|
| `graufichten-kurzschwert` | Graufichten-Kurzschwert | gut | Krieger | Haupthand (Einhand) | 7–11 Schaden, 2,4 s · Stärke +2, Ausdauer +2 | Wegelagerer, 4 % |
| `rissgezeichnetes-amulett` | Rissgezeichnetes Amulett | selten | beide | Hals | Ausdauer +3, Wucht +3 | Risskriecher, 1 % |

## Dungeon „Die Versunkene Pforte“ (selten, GS 10; Heroisch GS 12)

Jeder Boss lässt **2 Gegenstände** fallen (5 Spieler), auf Heroisch ebenfalls 2 plus Chancen auf
die Heroisch-Sonderbeute.

### Boss 1: Der Verzerrte Waldwächter

| ID | Name | Klasse | Platz | Werte (Normal) | Heroisch: |
|---|---|---|---|---|---|
| `rindenschild-des-waechters` | Rindenschild des Waldwächters | Krieger | Nebenhand (Schild) | Rüstung 156 · Ausdauer +5, Standfestigkeit +3 | **Splitterrinde:** Wer dich im Nahkampf trifft, erleidet geringen Schaden. |
| `wurzelstab` | Wurzelstab | Priester | Haupthand (Stab) | 18–27 Schaden, 3,0 s · Intellekt +7, Ausdauer +5, Willenskraft +3 | **Wurzelgriff:** *Erneuerung* auf einem Verbündeten verlangsamt Gegner, die ihn angreifen, 3 s um 30 %. |
| `helm-der-pfortenwacht` | Helm der Pfortenwacht (Set) | Krieger | Kopf | Rüstung 125 · Stärke +5, Ausdauer +6, Standfestigkeit +2 | Set-Teil |
| `kapuze-des-pfortenlichts` | Kapuze des Pfortenlichts (Set) | Priester | Kopf | Rüstung 25 · Intellekt +5, Ausdauer +5, Willenskraft +3 | Set-Teil |

### Boss 2: Aldric Wendel, der Besessene

| ID | Name | Klasse | Platz | Werte (Normal) | Heroisch: |
|---|---|---|---|---|---|
| `aldrics-expeditionsklinge` | Aldrics Expeditionsklinge | Krieger | Haupthand (Einhand) | 10–15 Schaden, 2,4 s · Stärke +4, Ausdauer +3, Eile +2 | **Pfortenblitz:** Treffer haben 5 % Chance auf eine kurze Lichtlinie, die Gegner dahinter trifft. |
| `aldrics-sternkarte` | Aldrics Sternkarte | Priester | Nebenhand | Intellekt +3, Willenskraft +3, Eile +2 | **Flüstern:** Alle 30 s kostet der nächste Zauber kein Mana. |
| `brustpanzer-der-pfortenwacht` | Brustpanzer der Pfortenwacht (Set) | Krieger | Brust | Rüstung 156 · Stärke +6, Ausdauer +7, Standfestigkeit +2 | Set-Teil |
| `robe-des-pfortenlichts` | Robe des Pfortenlichts (Set) | Priester | Brust | Rüstung 31 · Intellekt +6, Ausdauer +5, Willenskraft +4 | Set-Teil |

### Boss 3: Der Flüsterer jenseits der Pforte

| ID | Name | Klasse | Platz | Werte (Normal) | Heroisch: |
|---|---|---|---|---|---|
| `klinge-des-fluesterers` | Klinge des Flüsterers | Krieger | Haupthand (Zweihand) | 28–42 Schaden, 3,4 s · Stärke +7, Ausdauer +5, Wucht +3 | **Zwei Stimmen:** Nach *Hinrichten* ist *Tödlicher Stoß* sofort wieder bereit. |
| `stab-der-kartenlosen-sterne` | Stab der kartenlosen Sterne | Priester | Haupthand (Stab) | 18–27 Schaden, 3,0 s · Intellekt +7, Ausdauer +4, Eile +4 | **Sternenlicht:** *Lichtlanze* erzeugt 3 statt 2 Funken; *Gebetskreis* heilt einen sechsten Verbündeten. |
| `beinschienen-der-pfortenwacht` | Beinschienen der Pfortenwacht (Set) | Krieger | Beine | Rüstung 156 · Stärke +6, Ausdauer +7, Standfestigkeit +2 | Set-Teil |
| `beinkleid-des-pfortenlichts` | Beinkleid des Pfortenlichts (Set) | Priester | Beine | Rüstung 31 · Intellekt +6, Ausdauer +5, Eile +4 | Set-Teil |
| `splitter-der-anderen-seite` | Splitter der Anderen Seite | beide | Hals | **episch, nur Heroisch (20 %)** · Ausdauer +5, Wucht +4 · Bei Treffer oder Heilung 5 % Chance: 6 s lang +10 % Eile, der Charakter schimmert dabei blau. | – |

Beschreibung des Splitters (Vorschlag): „Kalt wie Winterwasser. Wenn man ihn ans Ohr hält, hört
man ein Flüstern, das man nicht verstehen will.“

### Setboni

| Set | 2 Teile | 3 Teile |
|---|---|---|
| **Rüstung der Pfortenwacht** (Krieger: Helm, Brustpanzer, Beinschienen) | *Ansturm*: Abklingzeit −3 s | **Schutz:** *Schildblock* hält 2 s länger. **Waffen:** *Tödlicher Stoß* +10 % Schaden. |
| **Gewänder des Pfortenlichts** (Priester: Kapuze, Robe, Beinkleid) | *Lichtschritt*: Abklingzeit −5 s | **Heilung:** *Erneuerung* hält 3 s länger. **Zorn des Lichts:** *Strahl des Urteils* +10 % Schaden. |

Der 3er-Bonus hängt von der Spezialisierung ab, so taugt dasselbe Set für beide Rollen einer Klasse.
Wer alle 3 Teile in der Heroisch-Fassung trägt, bekommt zusätzlich einen dauerhaften, schwachen
blauen Schimmer um die Hände (nur Optik).

## Überblick

| Gruppe | Anzahl |
|---|---|
| Startausrüstung | 6 |
| Questbelohnungen | 13 |
| Weltbeute | 2 |
| Dungeon (Boss 1–3) | 12 |
| Heroisch-Sonderbeute | 1 |
| **Gesamt** | **34** |

**Grobe Gegenprobe Stufe 10:** Ein Schutzkrieger mit Questausrüstung und 3 Dungeonteilen hat etwa
+35 Ausdauer aus Gegenständen (→ +280 Leben, zusammen etwa 900) und rund 900 Rüstung. Ein Priester
kommt auf etwa +30 Intellekt (→ +300 Mana, zusammen etwa 1.000) und rund 700 Leben. Der Sprung von
Questausrüstung (gut, GS 5–9) zum Dungeon (selten, GS 10) liegt bei etwa 50 % mehr Werten je
Teil. Das ist spürbar, macht die Questausrüstung aber nicht wertlos.

## Für die Daten (Hinweis an mmorpg-01)

Das Itemschema braucht für Ausrüstung zusätzlich: `slot`, `armorType` (platte/stoff),
`itemLevel`, `classes`, `weapon` (`{ min, max, speed, hands }`), `armor`, `stats` (Wert → Zahl),
`effect` (Text plus ID für die Spiellogik), `set` (ID), und für Heroisch entweder eine eigene ID je
Fassung (`…-heroisch`) oder ein Feld `variants`. Dazu ein Set-Typ mit Teilen und Boni je Anzahl
(Boni je Spezialisierung). Die Quest braucht `rewards.choice` (Liste, aus der man einen
Gegenstand wählt), die Dungeon-Bosse brauchen eine Beuteliste je Schwierigkeitsgrad.
