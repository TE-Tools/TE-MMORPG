# Quelle: ChatGPT (Projektleitung) – „Portalis – ergänzte Planung“, 01.12.2026

> Unverändert abgelegt, wie Thomas ihn am 01.12. an PC 1 gegeben hat. **Nicht maßgeblich.** Maßgeblich ist die bereinigte Fassung [../PLANUNG-2026-12-01-TEIL2.md](../PLANUNG-2026-12-01-TEIL2.md) mit den Antworten von Thomas (E56–E61).

---

# Portalis – ergänzte Planung

> **Stand:** 1. Dezember 2026. Diese Datei ist eine kopierbare Ergänzung für `docs/planung/PLANUNG-2026-12-01.md` im Repository `TE-Tools/TE-MMORPG`, Branch `main` als Ausgangspunkt. Die konkrete Dungeon- und Housing-Ergänzung folgt Thomas' Klarstellung in diesem Chat. Sie ist kein Auftrag, Spielcode zu ändern.
>
> **Dokumentationsregeln:** `docs/ENTSCHEIDUNGEN.md` bleibt unverändert; Claude Code trägt dort erst nach Thomas' Bestätigung Entscheidungen ein. Vor Umsetzung vorhandene Dateien und Funktionen prüfen, Erledigtes nicht doppelt planen. Eine Ablage auf einem eigenen Branch ist erwünscht, sofern Schreibzugriff besteht.

## 1. Aktueller Projektstand

### Bestätigte Entscheidungen

- **E51 – Luft statt Frost:** Das vierte Element ist Luft. Aeren (technische Kennung vorerst `rhimen`), Windkamm (Umbau des bisherigen Frostkamm-Gebiets), Velmhir und die Nahkampfklasse Sturmklinge. Hochgebirge mit Wind, schwebenden Felsen und Hängebrücken. Eis gehört künftig zum Wasser.
- **E52 – fünf Völker von Anfang an:** Erde/Menschen/Falkenrast; Feuer/Ezhari/Glutkessel und Asharra; Luft/Aeren/Windkamm und Velmhir; Natur/Velthari/Grünschleier und Lethwyn; Wasser/Nerai/Gezeitenbucht und Maelis. Die Gezeitenwächterin ist als Verteidigerin/Tank mit Dreizack in Vorbereitung.
- **E53 – visuelle Richtung:** Menschen mit Stein-, Holz- und Moosrüstung und leuchtenden Runen; Ezhari mit Lavanähten und Flammen; Aeren mit blasser Haut, weißem wehenden Haar, Schleiergewändern und schwebender Bewegung; Velthari mit Rinde, Ranken und Blättern; Nerai mit blauer Haut, Flossenkamm und Dreizack. Referenz: `docs/bilder/vorbild-charactere.jpeg`, nur interne Vorlage.
- **E54 – Planung vom 01.12.:** große Questmenge, Questverfolgung, Alltagsaufträge, Abenteuerführer, Mikroleiste, Transmog, NPC-Tagesabläufe und Homepage-Aufnahmen nur auf Anfrage.
- **E55 – fünf Elementarrufe und Höfe:** Feuer, Luft, Natur, Erde und Wasser; Feuerhof, Windhof, Naturhof, Erdhof und Wasserhof. Rufbelohnungen sind nur kosmetisch. Wappenbilder fehlen im Repository; Thomas legt sie unter `docs/bilder/` ab.
- **E26 – Housing:** Spieler-Housing ist für eine Erweiterung vorgesehen, die Technik soll aber früh berücksichtigt werden. Housing-Gebiete sind eigene Instanzen (`zones.kind = housing`); Hausrat wird als Gegenstand mit Besitzer „Haus“ geführt; späteres Backend-Modul `housing` umfasst Grundstücke, Möbel und Rechte für Freunde und Gilde.

### Bereits als Prototyp gebaut

- Charaktermenü mit bis zu zehn Charakteren, Vor- und Nachname, Volk, Klasse, Geschlecht sowie Löschen mit Rückfrage.
- Portale zwischen Welten und Gebietskarten auf `M`.
- Taschen und Beute aus `content-data`.
- Schaden durch Lava.
- Die Welten Falkenrast, Glutkessel, Frostkamm und Grünschleier.
- Erste Dungeoninstanz „Die Kalte Kammer“.
- NPC-Figuren, die sprechen.

### Derzeit in Arbeit

Quaternius-Tiere (PC 2), danach Windkamm, Questsystem, die Klassen Sturmklinge und Wurzelheilerin sowie die Wasserwelt.

### Bekannte Nacharbeit

`docs/design/STORY.md` und `content-data` sprechen noch von vier Völkern und Frost. Das ist in den Aufgaben D-1 bis D-4 aus `docs/AUFGABEN-DATEN.md` erfasst. Technische Kennungen wie `rhimen` sind vorerst noch vorhanden und müssen abgestimmt mit Code und Karten migriert werden.

## 2. Quests und Fortschritt

- Langfristig soll Portalis **tausende Quests** mit vielen Nebenquests umfassen. Inhalte müssen in Welt, Region und Geschichte verankert sein. Bestehende Questketten und Story-Entscheidungen bleiben Grundlage.
- Die gebietsweisen Hauptquestreihen werden als durchgängiger Ingame-Hauptqueststrang verbunden. Ein Questlog und Questverfolgung zeigen Haupt- und Nebenquests, Fortschritt und Chronik.
- Töten- und Sammelziele werden in der Welt visuell erkennbar. Quest- und Gegenstandszahlen werden angezeigt; Kartenhinweise führen zum passenden Ort.
- Regionale Alltagsaufträge erscheinen zeitabhängig und teils zufällig. Ein Zeitfenster kann beispielsweise drei Stunden betragen. Beispiele sind Zutaten in der angesagten Reihenfolge anklicken, Fleisch für ein Essen besorgen oder eine Gute-Nacht-Geschichte vorlesen. Belohnungen: Erfahrung und Ruf.
- Genaue Zeitlogik, Wiederholung, Auswahlverfahren und Verfallsverhalten sind bei der Detailplanung festzulegen.

## 3. Dungeon-System

### Bestehende storygebundene Dungeons

- Story-Dungeons sind Höhepunkte der Kapitel und folgen der Story-Bibel. Das Content-Modell sieht Dungeon- und Bossdaten sowie Loot vor; Dungeons sind nicht mit dem Gildenbau-System gleichzusetzen.
- Die erste gebaute Instanz ist **„Die Kalte Kammer“**. Laut vorhandenem Projektstand sind Ein- und Ausgang prototypisch vorhanden. Bossmechaniken und serverseitige Gruppen-/Instanzlogik waren in den Projektaufzeichnungen noch offen.
- Der Abenteuerführer soll Dungeonübersichten mit Erklärungen, Bildern, Bossmechaniken und Loot enthalten.

### Eigene Gilden-Dungeons und Gildennachbarschaften

**Bestätigte Anforderung von Thomas:** Gilden sollen eigene Dungeons herstellen beziehungsweise gestalten können. Diese eigenen Dungeons sind für **Gilden und Gildennachbarschaften** gedacht.

Das ist ein eigenständiges Feature und soll neben den regulären, handgebauten Story-Dungeons bestehen. Es darf nicht als bloße weitere Dungeonkarte oder als Housing-Dekoration behandelt werden. Die spätere Planung soll klären, wie Gilden einen Dungeon aufbauen, konfigurieren, zugänglich machen und in ihrer Gildennachbarschaft nutzen können.

**Noch nicht spezifiziert und deshalb nicht vorweggenommen:** konkrete Bauteile/Editor, Gegner- und Bossauswahl, Schwierigkeitsregeln, Belohnungen, Besuchs- und Berechtigungsmodell, Speicher-/Instanzgrenzen sowie Moderation und Schutz vor missbräuchlichen Inhalten. Diese Ausgestaltung soll Claude Code bei der technischen Planung nach sinnvollster Lösung vorbereiten und Thomas zur Bestätigung vorlegen, bevor verbindliche Spielregeln festgelegt werden.

### Dungeon- und Gildenoberflächen

- Der Abenteuerführer zeigt Fortschritt, Dungeons, Erklärungen, Bossmechaniken, Bilder und Loot.
- Gruppen- und Schlachtzugsfenster enthalten eine Heilungsanzeige und konfigurierbare UI-Elemente.
- Die UI-Mikroleiste bietet Zugriff auf Questlog, Charakter, Abenteuerführer, Gruppe/Schlachtzug und Pets.

## 4. Housing und Gildennachbarschaften

- Spieler-Housing ist als spätere Erweiterung vorgesehen. Die technische Grundlage soll bereits bei Architektur und Datenmodell berücksichtigt werden, ohne jetzt das Housing-Spielsystem zu implementieren.
- Nach E26 sind Housing-Gebiete eigene Instanzen (`zones.kind = housing`). Hausrat ist als Gegenstand mit Besitzer „Haus“ vorgesehen. Ein späteres Backend-Modul `housing` verwaltet Grundstücke, Möbel sowie Zugriffsrechte für Freunde und Gilde.
- **Gildennachbarschaften** gehören zum Konzept der eigenen Gilden-Dungeons. Die konkrete Beziehung zwischen Nachbarschaft, Gildenhaus, Grundstücken und gemeinsam zugänglichen Dungeonbereichen muss noch präzisiert werden; keine ungeprüften Regeln hinzufügen.
- Housing, Dekoration und Transmog dürfen als kosmetische Rufbelohnungen dienen. Sie gewähren keine Kampfwerte.

## 5. Ruf, Transmog, Höfe und Wappen

### Fünf Elementarrufe

Es gibt genau fünf unabhängig steigerbare Elementarrufe: **Feuer, Luft, Natur, Erde und Wasser**. Es gibt keinen Frost-Ruf.

- Rufbelohnungen sind ausschließlich kosmetisch oder der Gestaltung gewidmet, darunter Transmog, Housing und Dekoration.
- Ruf gewährt niemals Kampfwerte, Kampffähigkeiten, spielerische Macht oder bessere Ausrüstung. Kosmetische Belohnungen dürfen keinen Werte-Vorteil verbergen.

### Transmog

Spieler können das Aussehen geeigneter Ausrüstung unabhängig von deren tatsächlichen Werten ändern. Inhalte und Freischaltungen sollen mit dem vorhandenen Ausrüstungssystem und dem Datenfeld `appearance` abgestimmt werden; Ruf-Transmog bleibt rein kosmetisch.

### Fünf Höfe und Wappen

- **Feuerhof**
- **Windhof**
- **Naturhof**
- **Erdhof**
- **Wasserhof**

Die verbindlichen Wappenvorlagen liefert Thomas unter `docs/bilder/`. Solange diese Bilddateien fehlen, keine Wappen erfinden, nachzeichnen oder durch ausgedachte Links ersetzen.

## 6. Abenteuerführer, Charakter und Pets

Der Ingame-Abenteuerführer bündelt persönlichen Fortschritt, Charakterübersicht, Quest-/Gebietsfortschritt und Dungeonwissen. Dungeoninhalte umfassen Erklärungen, Bilder, Bosse, Mechaniken und Loot. Eine eigene Pet-Oberfläche dient der Ansicht und Verwaltung von Pets. Bereits vorhandene Charakterfunktionen sind einzubinden statt doppelt zu planen.

## 7. Allgemeine UI

- UI-Mikroleiste mit Zugriff auf zentrale Fenster.
- Questlog mit Hauptqueststrang, Nebenquests, Questverfolgung, Zielen, Zahlen, Kartenhinweisen und Chronik.
- Gruppen-/Schlachtzugsfenster mit Heilungsanzeige.
- UI-Elemente einschließlich Gegneranzeigen konfigurierbar.
- Die bereits bestätigte freie Anpassung der Oberfläche aus E49 berücksichtigen; dieses Dokument ergänzt sie, ersetzt oder wiederholt sie nicht.

## 8. NPCs und belebte Regionen

NPCs erhalten zur Region passende Rollen und Tagesabläufe. Sie bewegen sich zwischen passenden Orten, gehen Tätigkeiten nach und interagieren sozial, wenn es zur Figur passt. Bereits vorhandene Kreaturen- und Tageszeitregeln sind einzubeziehen, nicht doppelt zu planen.

## 9. Homepage-Aufnahmen

Gameplay-Bilder und kurze Videosequenzen für die Homepage werden **bei der nächsten manuellen Anforderung** aufgenommen. Keine automatische oder dauerhafte Prüf-, Aufnahme- oder Überwachungsaufgabe einrichten.

## 10. Technische Entscheidungsfreiheit und Arbeitsgrenze

Claude Code wählt für die spätere technische Umsetzung die zum Projekt passendste Lösung selbst. Anforderungen beschreiben gewünschtes Verhalten, keine vorab festgelegte technische Architektur. Bei neu zu entscheidenden, spielregelrelevanten Details – insbesondere Regeln für Gilden-Dungeons und Gildennachbarschaften – legt Claude Code einen konkreten Vorschlag zur Bestätigung vor.

Diese Datei ist Planung. Keine Spielimplementierung beginnen und `docs/ENTSCHEIDUNGEN.md` nicht ändern. Vor jeder Umsetzung Repository-Stand und Aufgabenlisten prüfen; bereits gebaute Funktionen nicht erneut als Arbeit aufnehmen.
