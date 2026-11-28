# 8. Risiken und technische Stolpersteine

Ehrlich vorweg: Spiele wie World of Warcraft werden von Hunderten Menschen über viele Jahre
gebaut. Wir sind eine Person plus KI. Das ist machbar, **wenn wir den Umfang klein halten und
Schritt für Schritt wachsen**. Die Technik ist dabei das kleinere Problem.

## Die großen Risiken

| # | Risiko | Wie wahrscheinlich | Gegenmaßnahme |
|---|---|---|---|
| 1 | **Umfang wächst schneller als die Arbeit vorankommt** | sehr hoch | strenges MVP; jede neue Idee kommt in `docs/design/IDEEN.md` und wird erst nach dem MVP eingeplant |
| 2 | **Realistische Grafik bei Budget 0 €** (vor allem Figuren, Rüstungen, Monster) | sehr hoch | Landschaft, Wasser, Wetter und Licht mit eingebauten UE5-Mitteln; fotorealistische CC0-Oberflächen (Poly Haven, ambientCG); Menschen mit MetaHuman; kostenlose Epic-/Fab-Pakete über Thomas' Konto; erst Platzhalter, dann echte Grafik. Bei Fantasy-Völkern und Monstern wird es länger Zwischenlösungen geben |
| 2b | **Realistische Grafik + viele Spieler = hohe Last beim Spieler-PC** | hoch | Grafikstufen von Anfang an; Burgschlachten und Raids mit vereinfachten Effekten; regelmäßig auf diesem Rechner (RTX 2060 Super) als „Mittelklasse-Prüfstand“ messen |
| 3 | **Die KI kann im Unreal-Editor nicht klicken** | sicher | alles über Kommandozeile, Python im Editor, C++ und Textdaten; Ergebnis per Screenshot prüfen; Entscheidungspunkt nach Phase 1 (sonst Godot) |
| 3b | **Niemand spielt zwischendurch Probe** | mittel | Test-Bots und Screenshots ersetzen viel, aber nicht das Spielgefühl. Thomas sollte ab Phase 1 gelegentlich kurz spielen und sagen, was ihm auffällt |
| 4 | **Einrichten der Engine** (Quellcode-Build, Linux-Werkzeuge, Speicherplatz) | hoch, aber einmalig | genaue Anleitung; zusätzliche SSD; Engine-Version festlegen |
| 5 | **Ausbalancieren** explodiert (Gruppengrößen × Schwierigkeitsgrade × Bosse × Klassen) | hoch | zuerst nur 5er-Gruppe auf Normal/Heroisch; Mechaniken als Bausteine; Testgruppen |
| 6 | **Spieler pro Zonenserver** in Unreal geringer als erhofft | mittel | früh messen (Phase 3); Ebenen und kleinere Zonen; Relevanz-Einstellungen |
| 7 | **Kosten für viele Dungeon-Instanzen** | mittel (erst bei vielen Spielern) | Speicher je Instanz messen; schlanke Server-Karten; erst bei Bedarf optimieren |
| 8 | **Verdoppelte Gegenstände, Gold-Fehler** | mittel | eindeutige Gegenstands-IDs, Transaktionen, Buchführung, Tests |
| 9 | **Schummeln** (Speedhacks, Bots, manipulierte Pakete) | sicher, sobald das Spiel öffentlich ist | Server entscheidet alles; Plausibilitätsprüfungen; Protokolle |
| 10 | **Anhänger-NPCs**, die auf Bossmechaniken reagieren | hoch (technisch anspruchsvoll) | Mechaniken von Anfang an als Daten mit Gefahrenzonen beschreiben; erst nach dem MVP |
| 11 | **Betrieb** (Server rund um die Uhr, Updates, Sicherungen, Support) | sicher, ab dem ersten öffentlichen Test | Automatisierung, Monitoring mit Alarm, geprobte Wiederherstellung, Wartungsfenster |

## Rechtliches

- **Keine fremden Marken oder Inhalte:** keine Namen, Figuren, Orte oder Grafiken aus World of
  Warcraft, Stargate oder anderen Spielen und Filmen. „Inspiriert von“ ist in Ordnung, Kopieren nicht.
  Eigene Welt, eigene Namen, eigene Geschichte.
- **Lizenzen der Grafikpakete** genau lesen (manche verbieten die Weitergabe von Rohdateien oder
  verlangen Nennung).
- **Unreal-Lizenz:** 5 % ab 1 Mio. $ Umsatz; Umsatz bei Epic melden, sobald es Einnahmen gibt.
- **Datenschutz (DSGVO):** Konten mit E-Mail-Adresse sind personenbezogene Daten. Vor dem ersten
  öffentlichen Test brauchen wir Datenschutzerklärung, Impressum, Löschmöglichkeit für Konten und
  sichere Speicherung (Passwörter nur als Hash).
- **Jugendschutz:** Bei öffentlicher Veröffentlichung Altersfreigabe bedenken (z. B. Chat-Filter,
  Melde-Funktion).

## Technische Stolpersteine im Detail

- **OneDrive:** Das Projekt liegt deshalb in `D:\MMORPG\TE-MMORPG`. Nie in einen OneDrive-Ordner verschieben.
- **Engine-Updates:** können Code und Plugins kaputt machen. Nur geplant wechseln, vorher Stand sichern.
- **Lange Bauzeiten:** Den ganzen Server neu zu bauen dauert auf diesem Rechner spürbar.
  Deshalb sauber in Module trennen, damit nur das Geänderte neu gebaut wird.
- **Git LFS-Kontingent:** wird mit Grafik schnell voll; siehe [06-Werkzeuge.md](06-Werkzeuge.md).
- **Nahtlose Welt:** bewusst **nicht** geplant. Gebietswechsel laufen über Portale und Übergänge.
  Eine nahtlose Welt über mehrere Server ist ein Forschungsprojekt.
- **Flexible Raidgrößen bis 40:** jede Größe braucht eigene Tests. Anfang mit 10–20, 40 als
  besonderes Ziel später.
- **Chronik-System:** funktioniert nur, wenn wir alte Werte und Fähigkeiten von Anfang an
  versioniert aufbewahren. Im Datenformat ist das vorgesehen.
- **Eine Person als Engpass:** Alles Wissen steht in `docs/`, nicht nur in Köpfen oder Chatverläufen.
