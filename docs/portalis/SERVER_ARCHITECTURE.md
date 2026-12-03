# Server-Architektur – Soll und Ist

Stand: 03.12.2026. Kennzeichnung: **umgesetzt / beschlossen / geplant / offen** (siehe [PROJECT_OVERVIEW.md](PROJECT_OVERVIEW.md)).
Das ausführliche Soll steht in `docs/01-Gesamtarchitektur.md` und `docs/02-Technologie.md`. Dieses Dokument
stellt dem den **tatsächlichen Code-Stand** gegenüber.

## 1. Soll-Bild (aus der Planung)

```
Unreal-Client ──HTTPS──▶ Backend „Plattform“ (TypeScript/Node, Hono) ──▶ PostgreSQL (Wahrheit)
     │                        │  Login, Charaktere, Weltverwaltung, …        Valkey (Kurzlebiges)
     │                        │
     └──UDP (Unreal-Netz)──▶ Zonenserver (UE5 Dedicated Server, Linux)
                              je Zone/Ebene/Instanz ein Prozess, meldet sich per interner API am Backend
```

| Baustein | Status | Quelle |
|---|---|---|
| Unreal Engine 5 für Client und Zonenserver | **beschlossen** (E1) | `docs/ENTSCHEIDUNGEN.md` |
| Backend in TypeScript/Node mit Hono | **beschlossen** (E2) und **umgesetzt** | `backend/` |
| PostgreSQL für alle dauerhaften Daten | **beschlossen** (28.11.2026) | `docs/ENTSCHEIDUNGEN.md` |
| Valkey für Kurzlebiges (Online-Status, Tickets, Chat-Verteilung) | **beschlossen** (E3) als Wahl „Valkey statt Redis“; Einsatz erst bei mehreren Backend-Kopien **geplant** | `docs/02-Technologie.md` |
| Ein Prozess je Zone/Ebene/Instanz, Ebenen (Layering) | **geplant** | `docs/01`, `docs/04` |
| Zonenserver unter Linux | **geplant** | `docs/02` |
| Host-Agent je Maschine, später Agones | **geplant** | `docs/01` |
| Mehrspieler ab Phase 1 | **beschlossen** (E7), **nicht eingehalten** (siehe Abschnitt 3) | `docs/05` |
| Docker / Docker Compose | in `docs/02` als „bestätigt“ geführt; **in ENTSCHEIDUNGEN.md nicht als eigene Entscheidung** → hier als **geplant** gewertet | – |
| Prometheus, Grafana, Loki | **geplant** | `docs/01` |
| Server-Tick 20–30/s | **geplant**; `NetServerMaxTickRate=30` ist in `game/Config/DefaultEngine.ini` gesetzt, aber nie unter Last gelaufen | `docs/04` |

## 2. Ist-Stand im Code

### 2.1 Backend – umgesetzt

- **Einstieg** `backend/src/main.ts`: lädt Einstellungen, öffnet Datenbank, spielt Migrationen ein,
  prüft `content-data/` (startet nicht bei Inhaltsfehlern) und startet **zwei HTTP-Server**:
  - öffentliche API, Port `PORTALIS_PUBLIC_PORT` (Standard 8080),
  - interne API für Zonenserver, Port `PORTALIS_INTERNAL_PORT` (8081), gebunden an `PORTALIS_INTERNAL_HOST`
    (Standard `127.0.0.1`), geschützt mit Schlüssel im Kopf `x-server-key`.
- **Einstellungen** nur über Umgebungsvariablen (`backend/src/shared/config.ts`); Geheimnisse mind. 32 Zeichen,
  in Produktion Pflicht, in Entwicklung zufällig bis zum Neustart.
- **Öffentliche Routen:** `/health`, `/auth/register|login|refresh|logout|me`, `/characters` (Liste, Anlegen,
  Löschen als „weiches Löschen“, Optionen), `/world/enter` (wählt Zonenserver, gibt Einmal-Ticket für 60 s).
- **Interne Routen:** Zonenserver anmelden/abmelden, Herzschlag (alle 5 s, Ausfall nach 15 s),
  Ticket einlösen, Erfahrung vergeben, Beute würfeln, Inventar lesen.
- **Anmeldung:** Passwörter als Argon2id; Zugangstoken (JWT, 15 Min.); Erneuerungstoken 30 Tage, nur als Hash
  gespeichert, wird bei jeder Erneuerung getauscht, Wiederverwendung sperrt alle Sitzungen.
- **Bremse gegen Passwort-Raten:** nur bei `/auth/login`, 10 Versuche je 60 s, im Arbeitsspeicher.
- **Ebenen-Auswahl:** bevorzugt die Ebene der Gruppe, sonst die vollste mit freiem Platz (`modules/world/registry.ts`).
- **Tests:** 88 automatische Tests (Vitest), laufen ohne Netzwerk gegen eine Datenbank im Arbeitsspeicher.

### 2.2 Datenbank – umgesetzt, aber anders als geplant

- **PGlite** (`@electric-sql/pglite`): PostgreSQL als eingebettete Bibliothek im Node-Prozess, ohne Installation,
  Daten im Ordner `PORTALIS_DATA_DIR` (Standard `.data/pglite`, nicht im Repo).
- Eigene schlanke Datenschicht ohne ORM (`backend/src/shared/db.ts`), laut Kommentar später gegen einen
  normalen PostgreSQL-Server austauschbar – **nicht umgesetzt**.
- Migrationen `backend/migrations/0001–0004`: Tabellen `accounts`, `sessions`, `characters`, `xp_log`,
  `item_instances` (+ `schema_migrations`). Der viel größere Tabellenentwurf in `docs/01` (Gilden, Quests,
  Audit-Log, Item-Ledger usw.) ist **geplant**.

### 2.3 Zonenserver – nur Grundgerüst

- Build-Ziel `game/Source/PortalisServer.Target.cs` (Typ Server) ist **vorhanden**.
- Spielmodus `PortalisGameMode`: Kommentar „Später: Ticket prüfen, Charakter vom Backend laden, Speichern
  auslösen“ – im Code wird nur „Zone gestartet“ protokolliert.
- **Ob das Server-Ziel je gebaut wurde: offen.** Auf PC 2 liegt keine Server-Programmdatei in `game/Binaries/Win64`.
  Laut `docs/02-Technologie.md` braucht ein Dedicated Server eine **aus dem Quellcode gebaute Engine**; PC 2 nutzt
  die Launcher-Version (`C:\Program Files\Epic Games\UE_5.8`), ein Quellcode-Build (`D:\MMORPG\UnrealEngine`) ist
  auf PC 2 nicht vorhanden. → **Offener Punkt mit hoher Priorität.**

### 2.4 Unreal-Client – Einzelspieler-Prototyp

- Keine Replikation, keine Server-/Client-Aufrufe (RPCs), kein HTTP-Modul. Es gibt nur Abfragen
  „läuft als Dedicated Server?“, die Grafik-Teile überspringen.
- Kampf, Erfahrung, Beute, Inventar, Quests, Portale und Dungeon-Instanzen laufen **im Client**. Viele Kommentare
  sagen „später rechnet der Server“.
- Charaktere liegen in `GameUserSettings.ini` (`PortalisCharacters.h`).
- Kampfregeln gibt es **doppelt**: in C++ (`PortalisCombat.cpp`) und im Backend (`modules/combat/rules.ts`,
  mit Tests gegen `content-data/`). Beim Umzug auf den Server muss genau eine Seite maßgeblich werden.

## 3. Lücken zwischen Soll und Ist

| Lücke | Folge |
|---|---|
| Client spricht nicht mit dem Backend | Kein Login, keine Charaktere vom Server, kein Mehrspieler möglich |
| Zonenserver ohne Logik und ohne Replikation | Spieler können sich nicht gegenseitig sehen; alle Spiellogik muss auf den Server umziehen (größter Umbau) |
| Quellcode-Engine fehlt auf PC 2 | Dedicated Server kann hier vermutlich nicht gebaut werden (**offen**, prüfen) |
| PGlite statt PostgreSQL-Server | Für Tests mit 5–20 Spielern vermutlich ausreichend (**nicht gemessen**); nur ein Prozess kann die Daten öffnen |
| Tickets, Server-Liste, Login-Bremse nur im Arbeitsspeicher | Backend-Neustart verliert sie; nur **eine** Backend-Kopie möglich (für Tests unkritisch) |
| Keine Chat-, Gruppen-, Gilden-, Handelsmodule | Laut `backend/package.json`-Beschreibung vorgesehen, Code fehlt |
| Keine Protokollierung außer Konsole, keine Messwerte | Fehlersuche und Lasttests erschwert |
| `x-forwarded-for` wird ungeprüft übernommen | Hinter einem Proxy in Ordnung, direkt im Internet kann die Login-Bremse umgangen werden |

Reihenfolge, wie diese Lücken geschlossen werden: [SERVER_ROADMAP.md](SERVER_ROADMAP.md).
Wo das läuft: [INFRASTRUCTURE.md](INFRASTRUCTURE.md).
