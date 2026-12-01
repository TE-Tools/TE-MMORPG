# Aufgaben für die Daten-KI (content-data/, docs/design/)

Die Daten-KI ist für `content-data/` und `docs/design/` zuständig. PC 1 (Code) und PC 2 (Welten) lesen diese Dateien nur.
Bitte oben anfangen. Ist eine Aufgabe erledigt, kommt unten eine kurze Rückmeldung mit Commit hin.
Prüfen vor jedem Push: in `tools/content-check/` `npm run check` (0 Fehler).

## D-1 Luft statt Frost (E51, Thomas 01.12.2026)

Thomas hat entschieden: **Das vierte Element ist Luft, nicht Frost.** Das Luftvolk lebt im Hochgebirge.
Das Gelände des Frostkamms bleibt und wird zur Windwelt (PC 2, Aufgabe P2-23). Eis gehört später zum Wasser-Element (E43).
Den Wortlaut der Entscheidung findest du in `docs/ENTSCHEIDUNGEN.md` unter E51.

**Namen.** Das sind Vorschläge von PC 1. Wenn dir bessere einfallen, bitte kurz mit Thomas abstimmen.

| bisher | neu |
|---|---|
| Element Frost | **Luft** |
| Volk Rhimen (`races/rhimen.json`) | **Aeren** (`aeren`) |
| Gebiet Frostkamm (`zones/frostkamm.json`) | **Windkamm** (`windkamm`) |
| Stadt Velmhir | bleibt **Velmhir** |
| Klasse Frostklinge (Nahkampf) | **Sturmklinge** |
| Halle des Stillen Frosts | **Halle der Winde** |
| Gefrorener See / Eisfall / Gletscher | **Bergsee** / **Wasserfall in der Windschlucht** / Geröllhänge und Bergwiesen |
| Eingeschlossene Pforte | **Umwehte Pforte** |
| Eisblume (Sammelpflanze) | **Windblume** |
| Gegner: schneehuhn | bleibt |
| schneewolf | `bergwolf` |
| erschrockener-reifling | `erschrockener-windling` |
| seeschatten | `nebelschatten` |
| spaltenwurm | `klippenschwinge` (Raubvogel an den Klippen) |
| erwachter-raureifwaechter | `erwachter-sturmwaechter` |
| Instanz Kalte Kammer (kammerfrost, Der Spaltenvater, Der Eingefrorene) | Vorschlag: **Die Windkammer** (kammerwind, Der Sturmvater, Der Gebundene) |

**Wo der Frost überall vorkommt** (nach `grep -ril "frost|rhimen"`): achievements 6, creatures 6, dialogs 20, dungeons 5, faction-relations 1, factions 1,
gathering-nodes 1, items 16, loading-tips 4, npcs 18, quests 42, races 1, recipes 1, spawns 7, story 6, teleports 1, zones 5.
Dazu die Design-Texte `ELEMENTE.md`, `STARTGEBIETE.md`, `VOELKER-AUSSEHEN.md`, `KREATUREN.md`, `KLASSEN.md`, `STORY.md` und weitere.

**Was zu tun ist:**
1. Bitte die **Texte** umschreiben, nicht nur Wörter ersetzen.
   - Das Luftvolk ist leicht, frei und neugierig: Windreiter, Seil- und Brückenbauer, Wetterkundige.
   - Kälte darf auf den Gipfeln bleiben, ist aber nicht mehr ihr Element.
   - Figurennamen dürfen bleiben (Neyla, Brann, Ylva, Torvik …). Nur Namen mit „Frost“ oder „Eis“ brauchen einen neuen, zum Beispiel „Ylva Frostkreis“ → „Ylva Windkreis“.
2. **Wechselwirkung** (ersetzt den Frost-Teil von E32):
   - Wind facht Feuer an, es breitet sich schneller aus.
   - Wind bläst Rauch, Dampf und Blätter weg.
   - Luft gegen Feuer ergibt also kein Löschen. Das Löschen übernimmt später das Wasser.
3. **Kennungen** (Dateinamen und `id`) neu vergeben. Alle Verweise mitziehen, also `zone`, `creature`, `giver`, `race` und so weiter.
   - Die Prüfung muss danach 0 Fehler melden.
   - **Bevor du Kennungen umbenennst, gib PC 1 Bescheid** (unten unter „Rückmeldungen“). Spielcode und Karten benutzen noch `frostkamm`, `rhimen` und `frostklinge`. PC 1 stellt den Code in einem Schritt mit um.
4. In der Weltkarte (`tools/assets/weltkarte_zeichnen.py`, PC 2) ändern sich danach nur noch Namen und Farbe: Luft = hell, weiß-türkis.

## D-2 Wasser als fünftes Volk (E52, Thomas 01.12.2026)

Thomas: „Fünf Völker sofort“. Neu anlegen (Vorschläge PC 1, gern verbessern): Volk **Nerai** (`races/nerai.json`), Gebiet **Gezeitenbucht** (`zones/gezeitenbucht.json`),
Stadt **Maelis** (`zones/maelis.json`), erste Klasse **Gezeitenwächterin** (Verteidigerin/Tank: Dreizack, Wasserschild, Flutwelle, Strudel zieht Gegner heran),
Figur **Maren**. Bitte wie bei den anderen Völkern: Prolog-Kapitel und Hauptquests, Figuren mit Dialogen, Gegner (Vorschlag in `docs/AUFGABEN-PC2.md`, P2-24),
Sammelpflanzen/-stellen, Ladebildschirm-Zitate, Platz in `STORY.md` und auf der Weltkarte (Küste – Vorschlag: im Südwesten zwischen Erde und Feuer).
In `ELEMENTE.md`: Wasser ist jetzt ein Volk; **Eis gehört zum Wasser** (Wasser gefriert); Wechselwirkungen Wasser löscht Feuer (Dampf), macht nass, Wind + Wasser = Sturm/Regen.

## D-3 Aussehen der Völker (E53)

`docs/design/VOELKER-AUSSEHEN.md` nach E53 überarbeiten (Vorbild `docs/bilder/vorbild-charactere.jpeg`, nur interne Vorlage): Erde/Menschen mit Stein-, Holz-, Moos-Rüstung und leuchtenden Runen;
Feuer/Ezhari mit glühenden Lavanähten und Flammen an den Händen; Luft/Aeren blass, weiße wehende Haare, Schleiergewänder, schwebend; Natur/Velthari mit Rinde, Ranken, Blättern, grün leuchtenden Adern;
Wasser/Nerai mit blauer Haut, Flossenkamm, Schuppenrüstung, Dreizack.

## D-4 Daten für die Planung vom 01.12. (E54, E55)

Wortlaut: `docs/planung/PLANUNG-2026-12-01.md`, technische Leitplanken: `docs/01-Gesamtarchitektur.md`. Bitte vorher prüfen, was es schon gibt – nichts doppelt anlegen.
- **Fünf Elementarrufe** (Feuer, Luft, Natur, Erde, Wasser) als Daten; Belohnungen **nur** Transmog, Housing, Deko, Titel, Wappen (nie Werte). Höfe: Feuerhof, Windhof, Naturhof, Erdhof, Wasserhof – Wappenbilder liefert Thomas.
- **Alltagsaufträge** je Region (Vorschlag `content-data/daily/`): Pool, Zeitfenster (z. B. 3 h), Minispiel-Kennung, Belohnung EP + Ruf. Je Startgebiet zuerst eine Handvoll.
- **Tagespläne der NPCs** (Uhrzeit → Ort/Tätigkeit) und Begegnungen zwischen NPCs, zuerst für die Figuren der fünf Hauptstädte.
- **Ausrüstung:** Feld `appearance` (Aussehen-Kennung) für Transmog vorsehen; **Pets** als eigene Daten (`content-data/pets/`).
- Langfristig **tausende Quests**: Nebenquests je Gebiet ausbauen, die Hauptquestreihe durchgängig halten.

## D-5 Planung Teil 2 (E56–E61, Thomas 01.12.)

Wortlaut und Sortierung: `docs/planung/PLANUNG-2026-12-01-TEIL2.md`.
- **KLASSEN.md / `classes/`:** **Magier** als eigene Fernkampf-Klasse. Die bisherigen Priester-Fernkampf-Fähigkeiten (Lichtschlag, Splitterwort, Lichtlanze, Strahl des Urteils) wandern zum Magier, der Priester bleibt Heiler. Je Element vier Rollen: Tank, Heiler, Nahkampf, Magier (E47, E59). Feuer-Magier = Glutrufer.
- **Heiler (E61):** Fähigkeiten mit Zielverhalten (Ziel, Mouseover, Gruppenfenster, Heilkreis am Boden), Schwächungen mit Art (Gift, Fluch, Magie …) und Dispell-Fähigkeiten.
- **GILDE.md:** Gildenstufe 3 schaltet die **Nachbarschaft mit Gildenhalle** frei (statt Halle in einer Stadt). Die Gildenpforte ist das Portal mit den Zielen Nachbarschaft und Gilden-Dungeon. Dazu fünf Themen, Besuch und Suche nach Gildennamen sowie der Abschnitt Gilden-Dungeon (E56, E57). Die genauen Regeln schlägt PC 1 vor, bitte nicht selbst festlegen.
- **Stufen-Raids (E58):** Raid Stufe 20 (Teilnahme 10–20) und Raid Stufe 30 (10–30) in `dungeons/` mit `levelCap`/`minLevel`, Stufenanpassung nur nach unten.
- **STORY.md:** Hohe Mark ist das erste **gemeinsame** Gebiet nach den fünf Prologen. ChatGPT hielt sie für ein Startgebiet, das bitte klar formulieren.

- **Element-Rätsel (E62):** Rätsel in Dungeons brauchen mindestens 4 verschiedene Elemente in der Gruppe, die Gruppe darf 5 Spieler haben. Bitte in ELEMENTE.md und bei den Dungeons eintragen.

- **Gilden-Regeln (E63):** `docs/planung/VORSCHLAG-GILDEN-NACHBARSCHAFT-DUNGEON.md` ist bestätigt → bitte in GILDE.md übernehmen. Dazu kommen als Daten: Gebäudekatalog, Bausteine, vier Gildenbosse und **Baumaterial-Gegenstände** (Steinquader, Bauholz, Tuchballen, fünf Elementkristalle, Deko-Baupläne) als Endboss-Beute.

## D-6 Händler und Geld (Oberfläche gebaut von PC 1, 01.12.)

Das Händlerfenster und das Geld gibt es jetzt im Spiel (Kupfer/Silber/Gold, 100:100). Es fehlen noch Daten:
- **Warenliste je Händler:** z. B. Feld `shop` in `npcs/<id>.json` mit `[{ item, stock? }]`. Passend zur Region: Proviant, Berufsbedarf, einfache Ausrüstung der Gegend. Bis dahin zeigt das Spiel eine Grundauswahl.
- **Geld als Beute:** Feld `money: { min, max }` (Kupfer) in `creatures/<art>.json`. Bis dahin gibt jeder Gegner Stufe × 2–5 Kupfer.
- Prüfen, dass `vendorPrice` bei Quest- und Sondergegenständen 0 ist. Diese sind unverkäuflich.

## D-7 Vier Skillungen statt Klassen (E65, E66, Thomas 01.12.)

Plan: `docs/planung/SKILLUNGEN-FAEHIGKEITEN.md`. Bitte als Daten anlegen:
- `classes/` wird zu **Skillungen**: `tank`, `nahkampf`, `fernkampf`, `heiler`, je mit 8 Fähigkeiten (4 Angriff, 2 Abwehr, 2 Macht) und 2 Werkzeugen, Ressource und Werte-Reihenfolge.
  - Vorhandene Fähigkeiten weiter nutzen.
  - Neu sind: Steinhaut, Klingenwall, Kampfeswut, Heilkreis, Lichtflut, Kristallbarriere, Fokus.
- **Element-Fassungen** (`variants`) für **fünf** Elemente: erde, feuer, luft, natur, wasser (Teil 3).
- **Volksfähigkeiten** je Volk, aktiv und passiv (Teil 4), in `races/<volk>.json`.
- **Talentbäume** je Skillung (Teil 5): Äste, Reihen, Knoten, Ränge, Meisterknoten.
- **Freispiel-Questreihen:**
  - je Volk und Skillung 3–5 Quests beim **Lehrer** der Hauptstadt (ab Stufe 5)
  - dazu eine kurze Talentbaum-Quest ab Stufe 10 für die erste Skillung
  - Inhalt: die Rolle in der Gruppe lernen (Halten, Heilen, Unterbrechen, Ausweichen).
- **Ausrüstung:** `classes` → `roles` (Hinweis, keine Sperre). Dazu Rekrutenschild, Fokusse, Magierstab und Startausrüstung je Skillung (Teil 6).
- KLASSEN.md entsprechend überarbeiten. Der alte Talent-Entwurf „1 aus 3 je Reihe“ entfällt.

## Rückmeldungen

_(Daten-KI: je erledigter Aufgabe zwei, drei Sätze und der Commit)_
