# TE-MMORPG (Arbeitstitel offen, Codename im Code: „Portalis“)

Ein eigenes Online-Rollenspiel in einer mittelalterlichen Fantasywelt. Wir fangen klein an, und
die technische Grundlage soll später bis zu 10.000 gleichzeitige Spieler tragen können.

**Stand 28.11.2026:** Planungsphase, noch kein Programmcode. Hier liegt der erste Arbeitsauftrag:
Architektur, Technik, Plan, MVP und Risiken.

- Ordner: `D:\MMORPG\TE-MMORPG` (bewusst nicht in OneDrive)
- GitHub: `TE-Tools/TE-MMORPG` (privat)

## Wichtigste Projektregel

> Wir entwickeln ein kleines, funktionierendes MMORPG, dessen technische Grundlage groß genug ist,
> um daraus langfristig ein eigenständiges, umfangreiches Online-Rollenspiel zu entwickeln.

## Unterlagen – in dieser Reihenfolge lesen

| Nr. | Datei | Inhalt |
|---|---|---|
| 1 | [docs/01-Gesamtarchitektur.md](docs/01-Gesamtarchitektur.md) | Aus welchen Teilen das Spiel besteht und wie sie zusammenspielen |
| 2 | [docs/02-Technologie.md](docs/02-Technologie.md) | Welche Technik wir nehmen und warum (mit geprüften Alternativen) |
| 3 | [docs/03-Projektstruktur.md](docs/03-Projektstruktur.md) | Vollständige Ordnerstruktur des Repos |
| 4 | [docs/04-Skalierung.md](docs/04-Skalierung.md) | Wie wir von 10 auf 10.000 Spieler wachsen |
| 5 | [docs/05-Entwicklungsplan.md](docs/05-Entwicklungsplan.md) | Phasen, Meilensteine, „fertig, wenn …“ |
| 6 | [docs/06-Werkzeuge.md](docs/06-Werkzeuge.md) | Benötigte Programme, Kosten, Prüfung dieses Rechners |
| 7 | [docs/07-MVP.md](docs/07-MVP.md) | Was die erste spielbare Version enthält und was nicht |
| 8 | [docs/08-Risiken.md](docs/08-Risiken.md) | Stolpersteine und wie wir ihnen begegnen |
| – | [docs/ENTSCHEIDUNGEN.md](docs/ENTSCHEIDUNGEN.md) | Getroffene und offene Entscheidungen |

## Rollen

- **Thomas:** Auftraggeber, Spielidee und Welt, Entscheidungen, Abnahme, gelegentliches Probespielen.
  Keine technische Handarbeit (bis auf die einmaligen Schritte in [ENTSCHEIDUNGEN.md](docs/ENTSCHEIDUNGEN.md)).
- **KI (Claude):** alles Technische: Architektur, Programmcode (C++, Backend), **Bedienung der
  Unreal Engine** über Kommandozeile, Skripte und Screenshots, Welt- und Levelbau, Datenformate,
  Tests, Dokumentation.
- **Budget:** 0 €. Nur kostenlose Werkzeuge und frei nutzbare Grafik.
