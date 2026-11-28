# 5. Entwicklungsplan

## Kurz gesagt

Gegenüber dem Auftrag ändere ich **eine wichtige Sache**: Mehrspieler kommt nicht erst in Phase 3,
sondern ist **vom ersten Tag an** eingebaut. Wer ein Spiel erst für einen Spieler baut und
„Multiplayer nachrüstet“, schreibt fast immer große Teile neu. Deshalb läuft schon der erste
Prototyp über einen echten Server, anfangs eben nur mit 1 bis 2 Spielern.

Die Zeitangaben sind **grobe Schätzungen** bei regelmäßiger Arbeit (mehrere Abende pro Woche).
Wie schnell es wirklich geht, hängt vor allem davon ab, wie gut der Bau der Welt über Skripte
und Screenshots klappt (Stadt bauen, Grafik einbinden). Nach Phase 1 schätzen wir neu.

## Phase 0 – Werkstatt einrichten (ca. 1–2 Wochen)
- **Thomas (einmalig, ca. 10 Minuten):** Epic-Konto mit GitHub verknüpfen; bei den Installationen
  „Ja“ zu den Administratorrechten klicken.
- **KI:** Visual Studio Build Tools, Linux-Werkzeuge und Docker installieren; Quellcode der Engine
  nach `D:\MMORPG\UnrealEngine` laden und einmal komplett bauen (läuft mehrere Stunden von allein).
- Eigenes privates Git-Repo `TE-Tools/TE-MMORPG` (existiert bereits) mit LFS in `D:\MMORPG\TE-MMORPG`.
- Ein leeres Unreal-Projekt, ein leeres Backend und Docker Compose (PostgreSQL, Valkey) laufen.

**Fertig, wenn:** Das leere Projekt startet und ein Screenshot zeigt die Fläche, das Backend
antwortet auf `/health`, und der Linux-Server lässt sich bauen.

## Zwischenschritt „Erster Rundgang“ (Wunsch Thomas, direkt nach Phase 0)
Thomas will die Welt so früh wie möglich selbst ansehen und Verbesserungen vorschlagen.
- Eine erste Karte: Gelände mit dem Dorf aus ElderBoom Hollow als Grundstock für Falkenrast,
  Himmel mit Tageszeit, Wolken, Nebel, Wasser, Wind in Bäumen und Gras.
- Eine Spielfigur aus dem Game Animation Sample: laufen, rennen, springen, MMO-Kamera
  (rechte Maustaste dreht, Mausrad zoomt).
- **Start per Doppelklick:** eine Verknüpfung „Portalis – Rundgang“ auf dem Desktop, ohne Login und
  ohne Server.
- Thomas läuft herum und sagt, was ihm gefällt und was nicht. Die KI setzt das um, dann der
  nächste Rundgang. Diese Schleife wiederholen wir während der ganzen Entwicklung regelmäßig.

**Fertig, wenn:** Thomas per Doppelklick in der Welt steht und herumlaufen kann.

## Phase 1 – Technische Grundlage, schon mit Server (ca. 1–2 Monate)
- Konto anlegen, Login, Charakter erstellen (1 Volk, 2 Klassen), Charakterliste.
- Einfache Weltverwaltung: ein Zonenserver, Tickets, Laden und Speichern.
- Spielfigur mit Bewegung und Kamera (wie in MMOs üblich: rechte Maustaste dreht, Mausrad zoomt).
- Erste Umgebung: eine grobe Fassung der Stadt mit Platzhalter-Gebäuden.
- Ein NPC, den man ansprechen kann.
- Automatische Tests für Login, Charaktererstellung und Speichern.

**Fertig, wenn:** Zwei Rechner (oder zwei Fenster) loggen sich ein und sehen sich gegenseitig
laufen, und Thomas steht nach Aus- und Wiedereinloggen an derselben Stelle.

**Entscheidungspunkt:** Kommt die KI mit dem Bedienen von Unreal über Skripte gut voran? Wenn
nicht, prüfen wir jetzt Godot.

## Phase 2 – Erster spielbarer Ausschnitt (ca. 2–3 Monate)
- Die Stadt mit Gasthaus, Marktplatz, Magierturm und Umgebung in echter Grafik.
- Kampf mit GAS: 2 Klassen mit je 2 Spezialisierungen (siehe MVP), Gegner mit KI, Tod und Wiederbelebung.
- Inventar, Ausrüstung, etwa 30 Gegenstände, Beute, Gold, Händler.
- Erste Questkette (Versorgung der Expedition), dabei Kochen als erster Beruf.
- Teleport-Magier zwischen Stadt und Außenposten.
- Die Inhalte kommen aus `content-data/`, das Prüfwerkzeug läuft.

**Fertig, wenn:** Ein neuer Spieler die Questkette von Anfang bis Ende durchspielen kann.

## Phase 3 – Gemeinsam spielen (ca. 1–2 Monate)
- Gruppen (bis 5 Spieler), Chat (Sagen, Gruppe, Flüstern, Zone), Freunde.
- Mehrere Zonen (Stadt, Umland) mit Zonenwechsel und Ebenen.
- Host-Agent und Monitoring.
- Lasttest mit 20 Bots.

**Fertig, wenn:** 10 bis 20 echte Spieler zwei Stunden lang stabil gleichzeitig spielen.

## Phase 4 – Erster Dungeon (ca. 2–3 Monate)
- Ein Dungeon für 5 Spieler mit 3 Bossen, Normal und Heroisch (Mythisch als Ausblick).
- Rollen Tank, Heiler und Schaden, Bedrohung (Aggro), Bausteine für Bossmechaniken.
- Instanzserver auf Abruf, wöchentliche Sperre, Belohnungen je Schwierigkeitsgrad.
- Lasttest mit vielen Dungeon-Instanzen gleichzeitig (Speicherverbrauch messen!).

**Fertig, wenn:** Eine Gruppe alle drei Bosse auf Heroisch besiegt.

## Phase 5 – Gilden (ca. 1–2 Monate)
- Gilde gründen, Ränge und Rechte, Gildenchat, Mitgliederliste, einfache Gildenbank.
- Erste Gildenquest, Gildenkalender mit Anmeldung.

**Fertig, wenn:** Das **MVP** steht (siehe [07-MVP.md](07-MVP.md)): Freunde loggen sich ein,
gründen eine Gilde und schaffen gemeinsam den ersten Dungeon.

## Phase 6 – Erweiterung (laufend)
Die Reihenfolge legen wir nach den Spieltests fest. Mein Vorschlag:
1. Talentbäume, dritte und vierte Klasse, zweites Volk mit eigener Startregion.
2. Sammel- und Herstellberufe (Bergbau → Schmied, Kräuterkunde → Alchemie), Auktionshaus.
3. Anhänger-Dungeons (NPC-Begleiter).
4. Mythisch und flexible Gruppengröße (4/5/7).
5. Erster Raid (zuerst flexibel 10–20 Spieler, 40 später).
6. Dynamische Ereignisse, Dimensionsrisse, Fraktionen und Ruf.
7. Chronik-System.
8. PvP-Gebiete mit Burgen und Burgschlachten (sinnvoll, sobald es mindestens zwei Völker gibt).

## Phase 7 – Skalierung (ab Phase 4 nebenher)
Stufen 100, 500, 1.000 und weiter wie in [04-Skalierung.md](04-Skalierung.md) beschrieben,
jeweils mit Messprotokoll. Vor dem ersten öffentlichen Testserver brauchen wir außerdem
Datenschutzerklärung, Impressum und Spielregeln.

## Gesamteinschätzung

Bis zum MVP rechne ich grob mit **9 bis 15 Monaten**. Das ist eine Schätzung, kein Versprechen.
Der größte Unsicherheitsfaktor ist nicht der Programmcode, sondern die **Grafik**: Völker,
Rüstungen, Animationen, Gebäude. Dafür nutzen wir freie CC0-Pakete (siehe [06-Werkzeuge.md](06-Werkzeuge.md)).
