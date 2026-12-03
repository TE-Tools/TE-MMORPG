# Portalis – Projektüberblick

Stand: 03.12.2026, erstellt von PC 2 durch Analyse von Repository, Dokumentation und Code.

Dieser Ordner bündelt das Wissen zu **Server, Betrieb, Infrastruktur und Finanzierung**.
Spielinhalte (Welt, Völker, Quests, Kampf) stehen weiter in `docs/design/` und `docs/planung/`.

| Dokument | Inhalt |
|---|---|
| [PROJECT_OVERVIEW.md](PROJECT_OVERVIEW.md) | dieser Überblick, Stand der Umsetzung |
| [SERVER_ARCHITECTURE.md](SERVER_ARCHITECTURE.md) | Aufbau von Client, Backend, Zonenservern, Datenbank – Soll und Ist |
| [SERVER_ROADMAP.md](SERVER_ROADMAP.md) | Stufen vom Einzelspieler-Prototyp bis 100–200 Spieler (10.000 als Langfrist-Szenario) |
| [INFRASTRUCTURE.md](INFRASTRUCTURE.md) | Testrechner, Heim-Internet, Hosting, Kosten |
| [BUSINESS_MODEL.md](BUSINESS_MODEL.md) | Finanzierung: kostenlos, Spenden, Kosmetik, kein Pay-to-Win |
| [DECISIONS.md](DECISIONS.md) | Server-/Betriebsentscheidungen mit Status und Verweis auf `docs/ENTSCHEIDUNGEN.md` |

## Kennzeichnung in allen Dokumenten

| Kennzeichen | Bedeutung |
|---|---|
| **umgesetzt** | im Code vorhanden und getestet (Fundstelle angegeben) |
| **beschlossen** | als Entscheidung festgehalten (meist `docs/ENTSCHEIDUNGEN.md`), aber noch nicht gebaut |
| **geplant** | in der Planung/Architektur beschrieben, aber nicht als Entscheidung bestätigt |
| **offen** | unbekannt oder noch zu klären; keine Annahme als Fakt verwenden |

## Was ist Portalis?

- MMORPG „Portalis – Way of Elements“ (E64), Unreal Engine 5, fünf Elementar-Völker (E51, E52),
  vier Skillungen je Charakter (E65). Auftraggeber Thomas (kein Entwickler), Umsetzung durch KI
  auf zwei Rechnern (PC 1, PC 2; seit 03.12.2026 arbeitet nur noch PC 2, siehe `docs/AUFGABEN-PC2.md`).
- Budget **0 €** (E9). Betrieb bis auf Weiteres kostenlos auf eigenem Rechner (E17).
- Grundregel aus `CLAUDE.md`: **Der Server entscheidet alles Wichtige, der Client schickt nur Wünsche.**
  Im heutigen Prototyp gilt das noch **nicht** – siehe unten.

## Stand der Umsetzung (Kurzfassung)

| Bereich | Stand | Beleg |
|---|---|---|
| Spielwelt, Figuren, Kampf, Quests, Portale, Dungeon „Zollfeste“ im Unreal-Client | **umgesetzt** als Einzelspieler-Prototyp; alle Logik läuft im Client | `game/Source/PortalisGame/` |
| Charaktere und Inventar im Client | **umgesetzt**, aber nur lokal (`GameUserSettings.ini`) | `PortalisCharacters.h`: „Prototyp-Daten auf diesem Rechner“ |
| Backend (Login, Charaktere, Weltverwaltung, Erfahrung, Beute) | **umgesetzt** und getestet (88 Tests), läuft lokal | `backend/` |
| Verbindung Client ↔ Backend | **nicht vorhanden** (kein HTTP im Unreal-Code) | `PortalisGame.Build.cs` |
| Zonenserver (Unreal Dedicated Server) | Build-Ziel **vorhanden**, Funktion **nicht umgesetzt** (Spielmodus loggt nur „Zone gestartet“) | `game/Source/PortalisServer.Target.cs`, `PortalisGameMode` |
| Mehrspieler / Replikation | **nicht umgesetzt** | keine replizierten Eigenschaften oder RPCs im Code |
| PostgreSQL-Server, Valkey, Docker, Monitoring, Backups | **geplant/beschlossen**, nicht umgesetzt | nur in `docs/01`, `docs/02` |
| Lasttests | **nicht durchgeführt**, Ordner `docs/betrieb/lasttests/` existiert nicht | – |

Wichtige Abweichung zur Planung: `docs/05-Entwicklungsplan.md` und E7 sehen **Mehrspieler ab Phase 1** vor.
Tatsächlich wurde zuerst die Welt im Einzelspieler-Prototyp gebaut (Wunsch Thomas: früh ansehen, E20).
Die Server-Seite ist daher deutlich weniger weit als der Client. Details: [SERVER_ARCHITECTURE.md](SERVER_ARCHITECTURE.md).

## Zielgrößen (keine Messwerte)

| Stufe | Spieler gleichzeitig | Status |
|---|---|---|
| Erste Tests | 5–10 | Ziel (Vorgabe Thomas), nicht gemessen |
| Erweiterte Tests | 15–20 | Ziel; `docs/07-MVP.md` nennt „Lasttest: 20 gleichzeitige Spieler“ |
| Später | 100–200 | Ziel, nicht gemessen |
| Langfrist-Szenario | 10.000 | nur Architekturziel, ausdrücklich **kein** Versprechen (`docs/04-Skalierung.md`) |

## Weiterführend

- Architektur im Detail: `docs/01-Gesamtarchitektur.md`, Technik: `docs/02-Technologie.md`,
  Skalierung: `docs/04-Skalierung.md`, Plan: `docs/05-Entwicklungsplan.md`, MVP: `docs/07-MVP.md`,
  Risiken: `docs/08-Risiken.md`, Entscheidungen: `docs/ENTSCHEIDUNGEN.md`.
- Aufgaben und Übergaben: `docs/AUFGABEN-PC2.md`, Ideen: `docs/design/IDEEN.md`.
