# Monster im Umland von Falkenrast (Stufe 1–3) – Vorschlag PC 2, 30.11.2026

> Aufgabe P2-5 aus [AUFGABEN-PC2.md](../AUFGABEN-PC2.md). Grundlage: `content-data/creatures/`,
> `content-data/spawns/`, `content-data/zones/`, `content-data/progression/erfahrung.json` und die
> Platzhalter in `game/Source/PortalisGame/Private/PortalisMonster.cpp` (`MakeTypes()`).
> Wunsch Thomas: Gegner laufen frei herum, Streifradius 100–150 m, man bekommt EP.
> Die Werte (Leben, Schaden, Tempo) sind **ein Vorschlag**, die Daten haben dafür noch keine Felder.

## Kurz gesagt

1. **Die Daten haben vor dem Dorf zu wenig Gegner der Stufe 1–3.** Im Graufichtenwald (das offene
   Gebiet um Falkenrast, Stufe 1–10) gibt es nur drei: **Reh** (1–2, scheu), **Graufichtenwolf**
   (2–4) und **Keiler** (3–5). Für Wolf, Keiler und Reh fehlen im Spiel noch die Modelle.
2. **Der Wegelagerer im Prototyp passt nicht zu den Daten.** In `creatures/wegelagerer.json` hat er
   **Stufe 5–7** und lauert im Hohlweg (`spawns/wegelagerer-hohlweg`), im Prototyp ist er Stufe 1
   direkt vor dem Dorf. Wildererin, Söldner und Felsling gibt es in den Daten gar nicht.
3. **Vorschlag:** Für den Anfang vor dem Dorf **drei neue Arten mit Menschen-/Steinmodellen**
   (Strauchdieb, Wildererin, Felsling), die es im Spiel schon zu sehen gibt, dazu der **Graufichtenwolf**
   aus den Daten, sobald es ein Wolfsmodell gibt (bis dahin: Söldner als Platzhalter).
   Die neuen Arten müsste die Daten-KI anlegen – PC 2 darf `content-data/creatures/` nicht ändern.
4. **Streifradius:** Der Prototyp nutzt 50 m. Laut E15/KREATUREN.md sollen es **100–150 m** sein;
   der content-check warnt in der offenen Welt bei weniger als 100 m.

## Die Liste

| # | ID | Name | Stufe | Leben | Schaden | Angriffstempo | Laufen / Verfolgen | Streifradius | EP je Kill | Verhalten | Modell |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `strauchdieb` **(neu)** | Strauchdieb | 1 | 90 | 5–8 | alle 2,2 s | 1,4 / 4,2 m/s | 110 m | **50** | angreifend, zu zweit | Mensch (Kellan) |
| 2 | `wildererin` **(neu)** | Wildererin | 2 | 120 | 7–11 | alle 2,0 s | 1,4 / 4,2 m/s | 130 m | **60** | revierhaft: warnt, greift dann an | Mensch (Echo) |
| 3 | `felsling` **(neu)** | Felsling | 2 | 170 | 7–11 | alle 2,6 s | 1,1 / 3,3 m/s | 100 m | **60** | friedlich (wehrt sich nur) | Steingestalt (vorhanden) |
| 4 | `graufichtenwolf` (vorhanden, St. 2–4) | Graufichtenwolf | 2–3 | 95 / 120 | 5–8 / 7–11 | alle 1,6 s | 1,6 / 5,0 m/s | 120–130 m (wie in den Daten) | **60 / 70** | revierhaft, Rudel 2–4 | **Wolf (fehlt)** – bis dahin Söldner (TwinBlast), St. 3, 150 Leben, 9–14, 70 EP |

Zum Vergleich der Prototyp heute: Wegelagerer St. 1 (90 Leben, 5–8, alle 2,2 s, 50 EP),
Wildererin St. 2 (115, 6–10, 2,0 s, 60 EP), Söldner St. 3 (150, 8–12, 2,4 s, 75 EP),
Felsling St. 2 (170, 7–11, 2,6 s, 65 EP, friedlich). **Die Werte sind schon fast richtig** – die
Tabelle oben ändert nur Kleinigkeiten, damit alles einer Regel folgt (unten).

**Danach (Stufe 3–5):** Der **Keiler** (`keiler`, St. 3–5, revierhaft, tagsüber) ist wichtig, weil die
Nebenquest „Aufgewühlte Felder“ (St. 3, 6 Keiler) und der Erfolg „Rübenretter“ an ihm hängen. Er
braucht ein Wildschwein-Modell. Das **Reh** (St. 1–2, scheu, flieht) ist gut für die Stimmung,
gibt aber keine Beute und sollte nur wenig EP geben (Vorschlag: die Hälfte).

## Regeln hinter den Zahlen

So kann der Server (P2-6) und das Spiel dieselben Werte ausrechnen, statt sie einzeln einzutragen:

| Wert | Regel | Stufe 1 | Stufe 2 | Stufe 3 |
|---|---|---|---|---|
| Leben | 60 + 30 × Stufe | 90 | 120 | 150 |
| Schaden min–max | (3 + 2 × Stufe) – (5 + 3 × Stufe) | 5–8 | 7–11 | 9–14 |
| EP je Kill | 40 + 10 × Stufe | 50 | 60 | 70 |

Abweichungen je Art als Faktor: **Felsling** Leben × 1,4 (zäh, aber friedlich und langsam),
**Wolf** Leben × 0,8 und Schaden × 0,75, dafür schnelleres Angriffstempo (1,6 s) und im Rudel.
Menschen 2,0–2,4 s.

**Warum diese EP?** Von Stufe 1 auf 2 braucht man laut `erfahrung.json` **400 EP**. Mit 50 EP je
Strauchdieb sind das **8 Kills**, mit gemischten Gegnern 7–8 (Stufe-2-Gegner geben laut Regel aus
P2-6 bei Spielerstufe 1 den Faktor 1,1 → 66 EP). Das trifft „Stufe 2 nach ca. 8–10 Kills“.
Für Stufe 2 → 3 (1200 EP) wären es rund 16–20 Kills (60 EP je Stufe-2-Gegner, 77 EP je Stufe-3-Gegner); dort sollen laut Story-Prüfung ohnehin
mindestens 60 % der EP aus Quests kommen.

**Verträglich mit dem Spieler:** Ein Spieler hat auf Stufe 1 laut P2-6 120 Leben. Ein Strauchdieb
macht im Schnitt 6,5 Schaden alle 2,2 s ≈ 3 Schaden pro Sekunde – man hält gegen einen etwa 40 s
durch, gegen zwei etwa 20 s. Das ist für den Anfang gutmütig, aber nicht langweilig.

## Wo sie stehen sollten

- **Vor dem Dorf, aber nicht im Dorf:** Mittelpunkt des Lagers mindestens **150 m** vom Dorfrand,
  damit ein Streifradius von 100–150 m nicht bis auf den Marktplatz reicht. Die Leine (Rückkehr)
  greift im Prototyp schon.
- **Vorhandene Orte in den Daten** (Graufichtenwald, `spawns/`): Rehe an der Lichtung (300, −400,
  r 150 m), Keiler am Kolbhof (500, −250, r 130 m), Wolfsrudel am Bachlauf (600, −1500, r 120 m)
  und am Nordhang (1200, −800, r 130 m). Strauchdiebe und Wildererin passen zwischen Dorf und
  Kolbhof; der Felsling an die Ruine der Pfortenbauer (passt zu Erde, E50).
- **Tageszeit:** Keiler und Reh nur tagsüber (Daten: `activity: "tag"`), Wölfe immer, nachts aktiver.

## Für die Daten-KI (Vorschlag, nicht von PC 2 eingetragen)

Neue Dateien in `content-data/creatures/` (Schema wie die vorhandenen), jeweils mit Amethyst-Splittern
wie alle Gegner der Stufe 1–15 (30 % Stufe 3, 1–2 Stück; 3 % Stufe 2):

- `strauchdieb`: St. [1, 2], `aggressiv`, Rudel 2–2, Tätigkeiten `wache-halten`, `am-feuer-sitzen`,
  Beute z. B. `leinenfetzen`. Beschreibung: kleine Diebe am Wegrand, die vor dem Hohlweg Reisende abfangen.
- `wildererin`: St. [2, 3], `revierhaft`, allein, Tätigkeiten `fallen-stellen`, `lauern`, Beute z. B.
  `wildbret`.
- `felsling`: St. [2, 3], `neutral`, allein, Tätigkeiten `ruhen`, `steine-sammeln`, Beute z. B.
  Steinsplitter für den Bergbau.

Und je eine Datei in `content-data/spawns/` (Zone `graufichtenwald`, `wanderRadius` 100–150).
Den **Wegelagerer** im Prototyp entweder in `strauchdieb` umbenennen oder ihm wie in den Daten
Stufe 5–7 geben und in den Hohlweg setzen.
