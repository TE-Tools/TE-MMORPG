# 7. MVP – die erste spielbare Version

## Ziel in einem Satz

> **Freunde loggen sich ein, erstellen Charaktere, spielen gemeinsam die Questkette der Stadt,
> gründen eine Gilde und bezwingen zusammen den ersten Dungeon.**

Das MVP ist kein Testgelände, sondern ein kleines, **echtes** Stück des Spiels: eine
atmosphärische Stadt mit Umgebung. Daran testen wir alle Grundsysteme.

## Im MVP enthalten

### Welt
- **Eine Stadt:** Gasthaus (mit Wirt, Koch, Ruhebonus), Marktplatz (Händler, Schmied als NPC),
  **Magierturm** (Teleport-Magier, Ausgangspunkt für die Portal-Geschichte), Stadttor, Wachen.
- **Umgebung:** Wald mit Jagdgebiet, ein Bauernhof, eine Ruine, ein Außenposten der Expedition.
- **Ein Dungeon-Eingang** in der Ruine.
- Tag-und-Nacht-Wechsel und Wetter, falls die Zeit reicht (keine Pflicht).

### Charakter
- **1 Volk** (Menschen eines Königreichs). Die Regel, welche Rasse welche Klasse lernen darf, ist
  im Datenmodell aber schon eingebaut.
- **2 Klassen mit je 2 Spezialisierungen**, damit alle Rollen abgedeckt sind:
  - **Krieger**: Schutz (Tank) oder Waffen (Nahkampf-Schaden)
  - **Priester**: Heilung (Heiler) oder Zorn des Lichts (Fernkampf-Schaden)
- Pro Spezialisierung 6 bis 8 Fähigkeiten, noch keine Talentbäume.
- Stufen 1 bis 10.
- Einfacher Charakter-Editor (Geschlecht, Gesicht, Haare, Farben – je nach Grafikpaket).

### Spielsysteme
- Konto, Login, Charakterauswahl, Speichern.
- Kampf mit Zielauswahl, Gegner mit KI (etwa 5 Gegnerarten), Tod und Wiederbelebung.
- Inventar, Ausrüstung, etwa 30 Gegenstände, Beute, Gold, Händler.
- **Questkette „Versorgung der Expedition“** (aus dem Auftrag):
  Koch braucht Fleisch → Jagd → Fleisch zum Koch → selbst kochen (erster Beruf: **Kochen**) →
  Nahrung zur Expedition → Expedition braucht mehr → Folgequest führt zum Dungeon.
  Das Questfenster zeigt die ganze Kette mit erledigten, aktuellen und kommenden Schritten.
- Dazu 5 bis 10 Nebenquests.
- **Teleport-Magier**: Reise Stadt ↔ Außenposten gegen Gold, mit Portal-Animation.
- Gruppen bis 5 Spieler, Chat (Sagen, Gruppe, Gilde, Flüstern, Zone), Freundesliste.
- **Gilde:** gründen, einladen, Ränge mit Rechten, Gildenchat, Mitgliederliste, einfache Gildenbank.
- **Dungeon:** 5 Spieler, 3 Bosse, **Normal** und **Heroisch** (Heroisch mit zusätzlichen
  Mechaniken, nicht nur mehr Leben), wöchentliche Sperre, bessere Beute auf Heroisch.

### Technik
- Zonenserver unter Linux, Backend und Datenbank in Docker, Weltverwaltung mit mindestens
  2 Zonen und Dungeon-Instanzen auf Abruf.
- Monitoring der wichtigsten Messwerte.
- Automatische Tests für Login, Speichern, Gegenstände, Quests und Gilden.
- Lasttest: 20 gleichzeitige Spieler stabil, mit Messprotokoll.

## Bewusst NICHT im MVP

| Später | Warum |
|---|---|
| Weitere Völker und Klassen, Talentbäume | erst die zwei Klassen gut machen |
| Berufe außer Kochen, Auktionshaus | Wirtschaft braucht viele Spieler, um sinnvoll zu sein |
| Mythisch, Gruppengrößen 4/7 | erst muss eine Größe gut ausbalanciert sein |
| Raids | Aufwand und Last deutlich höher |
| Anhänger-NPCs | brauchen die Mechanik-Bausteine aus dem ersten Dungeon als Grundlage |
| Dimensionsrisse, dynamische Ereignisse | nach dem Teleport-Magier als nächster Schritt |
| Gildenkalender, Gildenfortschritt, Gildenquests | direkt nach dem MVP (Phase 5b) |
| Chronik-System | nur die Vorbereitung im Datenmodell ist enthalten |
| Bezahlung, Shop, Mac/Konsole | kein Thema für ein MVP |

## Abnahme

Das MVP ist fertig, wenn Thomas und mindestens vier Freunde an einem Abend ohne Hilfe von außen:
1. Konten anlegen und Charaktere erstellen,
2. die Questkette bis zum Dungeon spielen,
3. eine Gilde gründen,
4. den Dungeon auf Normal schaffen,
5. sich am nächsten Tag einloggen und alles ist noch da.
