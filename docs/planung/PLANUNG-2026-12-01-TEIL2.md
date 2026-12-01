# Planung vom 01.12.2026 – Teil 2 (bereinigt)

**Herkunft:** Zwei Texte von ChatGPT (Projektleitung), die Thomas am 01.12. an PC 1 gegeben hat:
- [quellen/chatgpt-2026-12-01-ergaenzte-planung.md](quellen/chatgpt-2026-12-01-ergaenzte-planung.md)
- [quellen/chatgpt-2026-12-01-gespraechszusammenfassung.md](quellen/chatgpt-2026-12-01-gespraechszusammenfassung.md)

Beide liegen unverändert unter `quellen/`. Sie wiederholen sich stark und widersprechen sich an einigen Stellen. PC 1 hat sie sortiert, mit dem Projekt abgeglichen und Thomas die vier Widersprüche zur Entscheidung vorgelegt.

**Maßgeblich ist diese Datei** zusammen mit den Entscheidungen **E56–E61** in [../ENTSCHEIDUNGEN.md](../ENTSCHEIDUNGEN.md) und den Leitplanken 9–12 in [../01-Gesamtarchitektur.md](../01-Gesamtarchitektur.md).

## A. Was schon im Projekt steht – nicht neu aufnehmen

| Thema bei ChatGPT | Steht schon in |
|---|---|
| Fünf Völker, Luft statt Frost, Aussehen, fünf Rufe und Höfe, Transmog, Abenteuerführer, Mikroleiste, Questverfolgung, Alltagsaufträge, NPC-Tagesabläufe, Homepage-Aufnahmen nur auf Anfrage | E51–E55, [PLANUNG-2026-12-01.md](PLANUNG-2026-12-01.md), Leitplanken 1–8 |
| Housing als Erweiterung, Technik früh berücksichtigt | E26, Leitplanke 3/4 |
| Gildenstufen 1–20, Gildenquests, Herausforderungen, Gildenhalle, Gildenpforte | [design/GILDE.md](../design/GILDE.md) |
| Flex-Raids (zuerst 10–20, später 40), Schwierigkeitsgrade, Fünfer-Dungeons mit Bossen | [05-Entwicklungsplan.md](../05-Entwicklungsplan.md), [08-Risiken.md](../08-Risiken.md), `content-data/dungeons/` |
| Kampf: Tab/Maus-Zielauswahl, Leiste 1–0, Abklingzeiten, Wut | E38, E49, Kampf-Prototyp (gebaut) |
| Unreal Engine 5.8.4, Ziel bis 10.000 Spieler, eigenes Backend (Login, Charaktere, Welt), PGlite für Tests | [02-Technologie.md](../02-Technologie.md), [04-Skalierung.md](../04-Skalierung.md), `backend/` |
| Element-Rätsel (Elementlösung schneller/leichter, nie Pflicht) | [design/ELEMENTE.md](../design/ELEMENTE.md) |
| „Prolog und Startgebiet Hohe Mark“ | **Korrektur:** Die Hohe Mark ist das erste **gemeinsame** Gebiet nach den fünf Prologen (Akt I, E22, E33). Jedes Volk hat sein eigenes Startgebiet. |
| Charaktermenü, Portale, Karten, Taschen, Lava, vier Welten, Kalte Kammer, sprechende Figuren | gebaut (PC 1 / PC 2, 30.11.–01.12.) |

## B. Neu und von Thomas bestätigt

### B1. Fernkampf heißt Magier (E59)
- Je Element gibt es vier Rollen: **Tank, Heiler, Nahkampf (DD), Magier (Fernkampf)**.
- Der Magier ist eine **eigene Klasse**, nicht der Priester. Der Priester ist nur noch Heiler.
- Die **Glutruferin** (Zerah) ist eine **Feuer-Magierin**. Ihre Zauber bleiben, nur die Zuordnung ändert sich.
- E6 (MVP-Klassen Krieger und Priester) gilt damit für Tank/Nahkampf und Heiler. Der Fernkampf wandert zum Magier.

### B2. Gilden-Nachbarschaft (E56)
- Jede Gilde bekommt eine **eigene, dauerhaft gespeicherte Nachbarschaft**. Das ist eine eigene Instanz.
- **Ab Gildenstufe 3** steht dort die **Gildenhalle** als erstes Gebäude. Sie ersetzt „kleine Halle in einer Stadt“ aus GILDE.md. Weitere eigene Gebäude errichtet die Gilde selbst.
- Die **Gildenpforte** ist das **Portal mit zwei Zielen**: **Nachbarschaft** oder **Gilden-Dungeon**. Das sind zwei getrennte Instanzen.
- **Fünf Gestaltungsthemen** wie die Höfe: Feuer, Luft, Natur, Erde, Wasser. Das Thema lässt sich später wechseln.
- **Besucher:** Mitglieder anderer Gilden und Spieler ohne Gilde. Gefunden wird eine Nachbarschaft **über den Gildennamen**.
- **Nachbarschaft und Dungeon** lassen sich **unabhängig voneinander öffentlich oder privat** stellen. ChatGPT hat das als „mittlere Sicherheit“ markiert, PC 1 übernimmt es als Vorschlag.

### B3. Gilden-Dungeons (E57)
- Jede Gilde entwirft einen **eigenen Dungeon**. Er steht neben den handgebauten Story-Dungeons und ist keine Housing-Deko.
- Bausteine:
  - **Baukasten** aus Wänden, Gängen und Element-/Themen-Designs
  - **Monsterbibliothek** mit vorhandenen Gegnern
  - **Bosse** aus **3–4 vorgefertigten** Bossen
- **Nur vorhandene Mechaniken konfigurieren**, keine neuen programmieren.
- **Jedes Mitglied darf Vorschläge einreichen**, die Gilde entscheidet intern.
- **Ein aktiver Gilden-Dungeon je Gilde**, später vielleicht zwei bis drei.
- **Andere Gilden** können veröffentlichte Gilden-Dungeons besuchen und spielen.

### B4. Stufenanpassung und Stufen-Raids (E58)
- **Stufenanpassung nur nach unten:** Stufe, Gegenstände und Fähigkeiten werden heruntergesetzt, nie hoch.
- **Besondere Stufen-Raids:**
  - **Raid auf Stufe 20** für Charaktere der Stufe 10–20
  - **Raid auf Stufe 30** für Charaktere der Stufe 10–30. ChatGPT schrieb „Stufe 50“; laut Thomas ein Tippfehler.
- Höhere Charaktere werden auf die Raidstufe heruntergesetzt.

### B5. Launcher (E60)
- **Portalis-Launcher:** startet das Spiel, prüft und installiert **Updates automatisch**. Kleine Updates übertragen **nur geänderte Dateien**.
- **Login im Launcher.** Danach öffnet das Spiel direkt das Charaktermenü (gebaut, PC 1).
- **Informationsbereich**, von den Entwicklern gepflegt: Neuigkeiten, Patchnotes, Wartungen, Events, Ankündigungen.
- **Portalis-Symbol** für Programmdatei und Desktop.

### B6. Heiler-Werkzeuge (E61)
- **Klickheilung:** Gruppen- oder Schlachtzugsfenster anklicken und heilen.
- **Mouseover-Heilung:** Heilen, wen die Maus gerade berührt, ohne Zielwechsel.
- **Dispellen:** Schwächungen entfernen.
- **Heilkreise:** Flächenheilung am Boden.
- Dazu die Heilungsanzeige in den Gruppenfenstern (schon in E54).

## C. Nur als Idee festgehalten (nicht beschlossen)
- **Versteckte, schwere Element-Rätsel für Gruppen.** ChatGPT nennt „Vierergruppen“, unsere Dungeons sind aber für fünf Spieler. Die Gruppengröße klärt PC 1 später mit Thomas.
- **Nicht beschlossen, weil nicht überliefert:**
  - Einladungen, Rechte-Stufen, Besucherlimits und Besuchsprotokoll in Nachbarschaften
  - Gebäudetypen, Kosten und Baugrenzen
  - Editor-Größen, Freigabe/Moderation und Belohnungen der Gilden-Dungeons
  - Abstimmungsverfahren

## D. Was als Nächstes daraus folgt
- **PC 1** erarbeitet einen **Regelvorschlag für Gilden-Nachbarschaft und Gilden-Dungeon** und legt ihn Thomas vor: Bauteile, Grenzen, Rechte, Veröffentlichung, Schutz vor Missbrauch, Belohnungen.
- **Daten-KI** zieht KLASSEN.md (Magier), GILDE.md (Nachbarschaft, Halle, Pforte) und STORY.md (Hohe Mark als gemeinsames Gebiet, fünf Völker) nach. Das ist Aufgabe D-5.
- **PC 2** baut die Heiler-Werkzeuge mit in die Wurzelheilerin (P2-20) und die Gruppenfenster.
- **Launcher:** später eigene Aufgabe. Er braucht einen Ort für Updates. Bei 0 € Budget kommt dafür zuerst GitHub Releases in Frage. Vor dem ersten Einsatz klärt PC 1 das mit Thomas.
