# Regelvorschlag: Gilden-Nachbarschaft und Gilden-Dungeon

**Von PC 1 für Thomas, 01.12.2026. Status: von Thomas bestätigt (01.12., „passt so“) als E63, mit einer Änderung bei den Belohnungen (2.7).**
Grundlage: E56 und E57 (`docs/ENTSCHEIDUNGEN.md`), [PLANUNG-2026-12-01-TEIL2.md](PLANUNG-2026-12-01-TEIL2.md), Gildenplan [design/GILDE.md](../design/GILDE.md), Technik in Leitplanke 9 ([01-Gesamtarchitektur.md](../01-Gesamtarchitektur.md)).
Alle Zahlen sind Startwerte. Sie stehen später als Daten in `content-data/` und lassen sich ohne Umbau ändern.

**Leitgedanken**
1. **Gemeinsam bauen statt allein farmen:** Die Nachbarschaft wächst mit der Gildenstufe und mit Material, das alle beitragen.
2. **Fair:** Nichts aus Nachbarschaft oder Gilden-Dungeon macht stärker als das normale Spiel (wie Ruf, E55).
3. **Sicher:** Jeder Gilden-Dungeon ist nachweislich schaffbar, nicht ausnutzbar und ohne beleidigende Namen.
4. **Leistung:** feste Bauplätze und ein Raster aus Bausteinen statt freiem Bauen. So läuft es auf jedem Rechner (Thomas: „lieber Grafik sparen“).

---

## Teil 1: Die Gilden-Nachbarschaft

### 1.1 Freischaltung und Wachstum

| Gildenstufe | Nachbarschaft |
|---|---|
| 3 | **Nachbarschaft mit Gildenhalle** und **4 Bauplätzen** (ersetzt „kleine Halle in einer Stadt“) |
| 6 | 8 Bauplätze |
| 9 | Gildenhalle Stufe 2 (Werkstätten wie in GILDE.md), 10 Bauplätze |
| 10 | **Gildenpforte Schritt 1** in der Halle → **Gilden-Dungeon wird frei**, 12 Bauplätze |
| 14 | Gildenhalle Stufe 3, 14 Bauplätze |
| 15 | 16 Bauplätze, zweites Gestaltungsthema gleichzeitig (z. B. Erde-Halle mit Wasser-Garten) |
| 20 | **Gildenpforte erwacht** (wie GILDE.md), 20 Bauplätze |

Bauplätze gibt es in drei Größen: **klein, mittel, groß**. Ihre Lage ist je Thema fest vorgegeben.

### 1.2 Gebäude (Vorschlag für den Katalog)

| Gebäude | Platz | Nutzen | Nur Gilde? |
|---|---|---|---|
| Gildenhalle | fest | Treffpunkt, Gildenverwalter (Gildenquests), Gildenpforte | Besucher dürfen hinein |
| Werkstatt (je Beruf) | mittel | Herstellen wie in der Stadt, keine besseren Rezepte | ja |
| Gewölbe der Gildenbank | mittel | Zugang zur Gildenbank | ja |
| Taverne | groß | Lagerfeuer-Bonus (+10 % EP wie E43), Musik, Ort für Gildenfeste | Besucher willkommen |
| Übungsplatz | mittel | Übungspuppen, Kampftests | Besucher willkommen |
| Stall | mittel | Reittiere der Mitglieder ausstellen | Besucher willkommen |
| Trophäenhalle | groß | zeigt Gildenerfolge, besiegte Raid-Bosse, Bestenlisten | Besucher willkommen |
| Markt | mittel | Mitglieder können Waren an Besucher verkaufen (Stand je Mitglied) | Besucher willkommen |
| Garten / Platz | klein | reine Gestaltung (Brunnen, Bäume, Bänke, Statuen) | – |
| Eingang Gilden-Dungeon | fest (ab Stufe 10) | sichtbarer Torbogen zum aktiven Gilden-Dungeon | Besucher, wenn öffentlich |

- **Kein Gebäude gibt Kampfwerte.** Bequemlichkeit (kurze Wege, Treffpunkt) ist erlaubt, Stärke nicht.
- **Bauen** kostet Gildenmaterial (Erz, Holz, Stoff, Leder aus den Lieferaufträgen in GILDE.md) und Gold aus der Gildenbank. Es dauert **1–3 Tage Echtzeit**. Ein Abriss gibt **50 %** zurück.
- **Deko** (Brunnen, Banner, Statuen, Pflanzen) gibt es als Gegenstand, also Hausrat mit Besitzer „Gilde“ (E26). Er stammt aus Berufen, Ruf (E55) und Erfolgen.

### 1.3 Gestaltungsthema

- **Fünf Themen** wie die Höfe: Feuer, Luft, Natur, Erde, Wasser. Ein Thema ist ein Satz Gelände, Licht und Gebäude-Aussehen.
- **Wechsel:** kostet Gold und geht höchstens **alle 30 Tage**. Gebäude und Deko bleiben dabei an ihrem Platz, nur ihr Aussehen ändert sich.
- Ab Gildenstufe 15 ist ein zweites Thema für einen Teil der Bauplätze möglich.

### 1.4 Rechte (Gildenränge)

Drei neue Rechte, die der Gildenmeister den Rängen gibt:
- **„Nachbarschaft bauen“:** Gebäude errichten, abreißen, Deko stellen, Thema wechseln.
- **„Gilden-Dungeon verwalten“:** Entwürfe freigeben und aktiv schalten, Sichtbarkeit einstellen.
- **„Besucher verwalten“:** Einladungsliste, Besucher hinausbitten oder sperren.

### 1.5 Besuch, Sichtbarkeit und Suche

- **Sichtbarkeit**, je Ziel getrennt (Nachbarschaft und Dungeon):
  - **Privat:** nur Mitglieder
  - **Gäste:** Mitglieder und eingeladene Spieler oder Gilden
  - **Öffentlich:** alle
- **Eingang:**
  - In jeder Hauptstadt steht am Portalplatz des Bundes der Brücke ein **Gildenportal**. Dort gibt es drei Wahlmöglichkeiten: „Meine Nachbarschaft“, „Mein Gilden-Dungeon“ und „Gilde suchen …“.
  - In der eigenen Halle bietet die Gildenpforte dieselben Ziele.
- **Suche:**
  - Nach dem Gildennamen (auch nur Teile davon), Filter nach Thema.
  - Eine Liste „Beliebt diese Woche“ zeigt die meisten Besuche.
  - Eine Liste „Neu“ zeigt neue Nachbarschaften.
- **Besucher dürfen:** herumgehen, die offenen Gebäude nutzen, am Markt kaufen und bei öffentlichem Dungeon den Dungeon betreten. Gildenbank, Werkstätten und Bauen sind für Besucher gesperrt.
- **Völker:** Besuch über Völkergrenzen ist erlaubt (Bund der Brücke, E13). In Nachbarschaften gibt es **kein PvP**.
- **Gleichzeitig höchstens 80 Personen** je Nachbarschaft, wegen der Leistung. Kommen mehr, öffnet sich eine zweite Kopie (Phase). Gildenmitglieder kommen immer hinein.
- **Hinausbitten und Sperren** von Spielern durch Ränge mit dem Recht „Besucher verwalten“.

---

## Teil 2: Der Gilden-Dungeon

### 2.1 Freischaltung

Der Gilden-Dungeon wird **ab Gildenstufe 10** frei, mit Gildenpforte Schritt 1. **Ein aktiver Gilden-Dungeon** je Gilde (E57). Die Grenze ist eine Einstellung und lässt sich später auf 2–3 anheben.

### 2.2 Der Baukasten

- **Raster 6 × 6 Felder**, je Feld 20 × 20 m, **zwei Ebenen** (oben/unten über Treppen).
- **Bausteine:**

| Baustein | Anzahl | Hinweis |
|---|---|---|
| Eingangshalle | genau 1 | mit Ausgangsportal |
| Bossraum | genau 1 | Platz für den gewählten Boss |
| Raum klein / groß | beliebig | Gegnergruppen stehen in Räumen |
| Gang gerade / Ecke / Kreuzung / Sackgasse | beliebig | |
| Treppe / Rampe | beliebig | verbindet die Ebenen |
| Brücke über Abgrund | höchstens 3 | |
| Gefahrenfeld | höchstens 4 | nur vorhandene Gefahren: Lava, Gift, Fallbeil, Wind-Stoß – mit sichtbarer Warnung |
| Element-Rätsel | höchstens 2 | Rätsel aus ELEMENTE.md; Regel E62 (mind. 4 Elemente) |
| Schatzraum | höchstens 1 | Abschlusstruhe (siehe Belohnungen) |

- **Größe:** mindestens **8**, höchstens **30** Bausteine. Angestrebte Spielzeit: 15–30 Minuten.
- **Thema** des Dungeons: eines der fünf Themen (Aussehen der Bausteine), unabhängig von der Nachbarschaft.

### 2.3 Gegner aus der Monsterbibliothek

- **Auswahl:** alle normalen Gegnerarten aus `content-data/creatures/`, deren Gebiet ein Mitglied der Gilde schon betreten hat. So erzählt der Dungeon, wo die Gilde schon war.
- **Gegnergruppen:** **1–5 Gegner** je Gruppe, höchstens **14 Gruppen**.
- **Stufe:** Alle Gegner werden auf die Stufe des Dungeons gesetzt.
- **Kampfwert-Budget:** Jeder Gegner kostet Punkte (Elite mehr als normal). Das Budget hängt von der Schwierigkeit ab. So bleibt jeder Dungeon gleich fordernd, egal wie man ihn füllt.
- Es gibt keine eigenen Fähigkeiten. Gegner kämpfen genau wie in der Welt.

### 2.4 Bosse (3–4 vorgefertigte, E57)

| Boss (Arbeitsname) | Element | Was er prüft | Einstellbar |
|---|---|---|---|
| Der Steinhüter | Erde | Tank hält ihn, Gruppe weicht Steinschlag aus | Begleiter ja/nein, Wut ab 30 % ja/nein |
| Die Glutmutter | Feuer | Flächen am Boden meiden, Adds schnell töten | 2. Phase ja/nein, Anzahl Adds 2/4 |
| Der Sturmwächter | Luft | Rückstoß und Stellung im Raum | Windstoß-Takt langsam/schnell |
| Die Gezeitenhexe | Wasser/Natur | Heiler: Gift entfernen (Dispel, E61), Heilung unter Druck | Fluch ja/nein |

Jeder Boss hat feste Mechaniken. Die Gilde wählt nur **Boss, Thema und die Schalter**, also nichts Neues programmieren (E57).

### 2.5 Stufe und Schwierigkeit

- **Dungeonstufe** wählbar in Zehnerschritten (10, 20 … 60). **Gruppe 5 Spieler.**
- **Stufenanpassung nur nach unten (E58):** Höhere Charaktere werden auf die Dungeonstufe gesetzt, niedrigere dürfen nicht hinein.
- **Normal** und **Heroisch**. Heroisch hat 1,5-faches Budget, und alle Boss-Schalter stehen auf „schwer“.

### 2.6 Vorschläge, Abstimmung, Freigabe

1. **Jedes Mitglied** darf bis zu **3 Entwürfe** gleichzeitig bauen und einreichen.
2. **Prüfung durch den Server** beim Speichern. Er zeigt, was noch fehlt:
   - Weg vom Eingang zum Boss vorhanden
   - Größe und Budget eingehalten
   - Gefahren sichtbar
3. **Abstimmung (freiwillig):** Ränge mit „Gilden-Dungeon verwalten“ können eine Umfrage im Gildenfenster starten (48 Stunden, einfache Mehrheit). Sie können auch direkt entscheiden.
4. **Probelauf:** Bevor ein Entwurf **öffentlich** werden kann, muss eine Gruppe der eigenen Gilde ihn **einmal schaffen**. So gibt es keine unschaffbaren Dungeons.
5. **Aktiv schalten:** Der aktive Dungeon lässt sich höchstens **einmal pro Woche** wechseln. Mit dem Wechsel beginnt eine neue Bestenliste.

### 2.7 Belohnungen – nur der Endboss, Baumaterial für die Nachbarschaft (Thomas, 01.12.)

**Thomas: „nur Endboss soll Beute geben für die Gildennachbarschaft zum Bauen Materialien“.**

| Wer | Was |
|---|---|
| **Gegner im Gilden-Dungeon** | **keine Beute** (auch kein Gold), nur Erfahrung wie üblich |
| **Endboss** | **Baumaterial für die Gilden-Nachbarschaft**: Steinquader, Bauholz, Tuchballen, Elementkristalle des Dungeon-Themas, selten ein Deko-Bauplan. Es geht **direkt an die Gilde des Spielers** (Gildenlager für den Nachbarschaftsbau), nicht in die eigenen Taschen. Menge nach Dungeonstufe und Schwierigkeit (Heroisch mehr) |
| **Spieler ohne Gilde** | bekommen das Material als handelbaren Gegenstand, z. B. zum Verschenken an eine Gilde. Sie können auch für eine Gilde sammeln, der sie später beitreten |
| **Grenze** | Endboss-Material **einmal pro Woche je Gilden-Dungeon** und Spieler |
| **Erbauer-Gilde** | **Gildenruf**, wenn fremde Gruppen ihren Dungeon schaffen (höchstens 2.000 pro Woche, wie GILDE.md), Erfolge, Bestenliste |
| **Eigene Gilde im eigenen Dungeon** | **kein Material** (außer einmal beim ersten Probelauf). Sonst würde man einen leichten Dungeon bauen und darin Material sammeln |

**Nie** Ausrüstung oder Kampfwerte aus Gilden-Dungeons.

### 2.8 Bestenlisten und Entdecken

- Je Gilden-Dungeon: **schnellste Gruppen der Woche** und Gruppen ohne Tod.
- Im Gildenportal erscheint eine Liste **„Gilden-Dungeons diese Woche“** mit Beliebtheit, Stufe, Thema und Boss. Spieler können einen Dungeon mit Daumen hoch oder runter bewerten.

### 2.9 Schutz vor Missbrauch

- **Namen und Beschreibungen** von Nachbarschaft, Dungeon und Entwürfen laufen durch denselben **Wortfilter** wie Charakternamen.
- **Melden-Knopf** im Dungeon und in der Nachbarschaft. Spielleiter können einen Entwurf oder eine Nachbarschaft **ausblenden**. Das kommt ins `audit_log`.
- **Ausnutzen verhindert durch:**
  - Budget, Stufenanpassung und Probelauf
  - Wochengrenzen für Truhe und Ruf
  - keine Beute für die eigene Gilde
- Ein Entwurf, der zu oft **in unter 3 Minuten** geschafft wird, fällt automatisch auf. Er wird dann für Spielleiter markiert.

---

## Teil 3: Was Thomas bestätigen oder ändern sollte

1. **Gilden-Dungeon ab Gildenstufe 10** (mit Gildenpforte Schritt 1), Nachbarschaft ab Stufe 3.
2. **Feste Bauplätze** (4 → 20 mit der Gildenstufe) statt freiem Bauen.
3. **Gebäudekatalog** aus 1.2 (Taverne, Markt, Trophäenhalle, Übungsplatz …).
4. **Höchstens 80 Personen** gleichzeitig je Nachbarschaft, danach zweite Kopie.
5. **Baukasten 6 × 6 Felder, 2 Ebenen, 8–30 Bausteine.** Gegner nur aus Gebieten, die die Gilde kennt.
6. **Vier Gildenbosse** aus 2.4 (Namen sind Arbeitsnamen).
7. **Probelauf** durch die eigene Gilde, bevor ein Dungeon öffentlich wird.
8. **Belohnungen** aus 2.7 → **geändert von Thomas:** nur der Endboss gibt Beute, und zwar Baumaterial für die Gilden-Nachbarschaft.
9. **Abstimmung** in der Gilde freiwillig (Umfrage 48 Stunden) statt Pflicht.
