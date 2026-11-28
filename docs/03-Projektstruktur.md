# 3. Ordner- und Projektstruktur

## Kurz gesagt

Alle Teile liegen in einem einzigen Git-Repository („Monorepo“): Spiel, Backend, Spieldaten,
Werkzeuge, Serverbetrieb und Dokumentation. Der Vorteil: Eine Änderung, die Spiel **und** Backend
betrifft, ist ein einziger, nachvollziehbarer Schritt.

**Ort:** `D:\MMORPG\TE-MMORPG`, also bewusst **nicht in OneDrive**. OneDrive würde ständig
Gigabytes an Zwischendateien hochladen und Dateien sperren, während Unreal sie benutzt. Das führt
zu Abstürzen und kaputten Dateien. Gesichert wird über GitHub und eine Sicherung der Festplatte.
Die Nachbarordner `D:\MMORPG\RunesOfMagic` und `D:\MMORPG\aion` gehören nicht zum Projekt.

`Portalis` ist nur ein **Codename** für Ordner und Programmnamen. Wir können ihn ändern, bevor wir
das Unreal-Projekt anlegen. Der spätere Name des Spiels hängt nicht davon ab.

## Struktur

```
D:\MMORPG\TE-MMORPG\
├─ README.md                    Überblick, Schnellstart
├─ CLAUDE.md                    Regeln für KI-Sitzungen
├─ .gitignore                   Zwischendateien von Unreal, node_modules, Geheimnisse
├─ .gitattributes               Git-LFS-Regeln für große Dateien (.uasset, .umap, .fbx, .png, .wav …)
│
├─ docs/
│  ├─ 01 … 08, ENTSCHEIDUNGEN   (diese Planungsunterlagen)
│  ├─ entscheidungen/           ADR-0001-unreal-engine.md, ADR-0002-backend-typescript.md …
│  ├─ design/                   Spieldesign: welt.md, voelker.md, klassen.md, quests.md, portale.md
│  ├─ anleitungen/              Schritt-für-Schritt für Thomas (Editor, Bauen, Testen)
│  └─ betrieb/                  Server einrichten, Sicherungen, Notfallplan, Lasttest-Protokolle
│
├─ game/                        ── Unreal-Engine-Projekt ──
│  ├─ Portalis.uproject
│  ├─ Config/                   DefaultEngine.ini, DefaultGame.ini (Netzwerk, Takt …)
│  ├─ Source/
│  │  ├─ Portalis.Target.cs            Spiel (Client + Server zusammen, zum Entwickeln)
│  │  ├─ PortalisClient.Target.cs      nur Client (Auslieferung)
│  │  ├─ PortalisServer.Target.cs      nur Zonenserver (Linux)
│  │  ├─ PortalisEditor.Target.cs      Editor
│  │  ├─ PortalisCore/          Grundtypen, Logging, Einstellungen, Hilfsfunktionen
│  │  ├─ PortalisBackend/       Verbindung zum Backend (HTTP, WebSocket, Tickets, Speichern)
│  │  ├─ PortalisAbilities/     GAS: Werte (Leben, Mana …), Fähigkeiten, Effekte, Klassen
│  │  ├─ PortalisCharacter/     Spielfigur, Bewegung, Kamera, Rasse/Klasse/Aussehen
│  │  ├─ PortalisCombat/        Zielauswahl, Bedrohung (Aggro), Schaden/Heilung, Tod
│  │  ├─ PortalisNPC/           Gegner-KI, Dialoge, Händler, Lehrer, Teleport-Magier
│  │  ├─ PortalisQuests/        Questketten, Ziele, Fortschritt, Entscheidungen
│  │  ├─ PortalisInventory/     Taschen, Ausrüstung, Gegenstände, Beute
│  │  ├─ PortalisWorld/         Portale, Zonenwechsel, Instanzen, Schwierigkeit, Ereignisse
│  │  ├─ PortalisEncounters/    Bosse: Phasen, Bausteine für Mechaniken, Gefahrenzonen
│  │  ├─ PortalisSocial/        Chat, Gruppe, Gilde (Seite des Clients)
│  │  ├─ PortalisUI/            Oberfläche (Questfenster, Inventar, Gildenfenster …)
│  │  └─ PortalisGame/          Spielmodus, Spielercontroller; verbindet alle Module
│  │     (jedes Modul hat Public/, Private/ und Private/Tests/ für automatische Tests)
│  ├─ Plugins/                  eigene oder fremde Erweiterungen
│  └─ Content/                  ── Grafik, Ton, Karten (Git LFS) ──
│     ├─ Maps/                  Stadt, Startgebiet, Dungeon_01 …
│     ├─ Characters/            Völker, Rüstungen, Animationen
│     ├─ Creatures/             Tiere, Gegner
│     ├─ Environment/           Gebäude, Pflanzen, Felsen, Requisiten
│     ├─ VFX/                   Zauber, Portale
│     ├─ Audio/                 Musik, Geräusche
│     ├─ UI/                    Symbole, Fensterrahmen
│     ├─ Blueprints/            nur „Hüllen“ für C++-Klassen
│     └─ Data/                  wird aus content-data/ erzeugt; nicht von Hand ändern
│
├─ backend/                     ── Plattform (TypeScript/Node) ──
│  ├─ package.json, tsconfig.json
│  ├─ src/
│  │  ├─ main.ts                Startpunkt
│  │  ├─ api/public/            Endpunkte für Clients
│  │  ├─ api/internal/          Endpunkte für Zonenserver und Host-Agent
│  │  ├─ modules/
│  │  │  ├─ auth/  characters/  world/  chat/  groups/  guilds/  economy/  admin/
│  │  │  └─ (je Modul: routes.ts, service.ts, repo.ts, *.test.ts)
│  │  └─ shared/                Datenbank, Valkey, Einstellungen, Logging, Fehler, Rechteprüfung
│  ├─ migrations/               Änderungen an der Datenbank als nummerierte SQL-Dateien
│  └─ test/                     übergreifende Tests (mit Test-Datenbank)
│
├─ host-agent/                  startet/stoppt Zonenserver auf einer Maschine (TypeScript)
│
├─ contracts/                   Beschreibung der Schnittstellen (OpenAPI), gemeinsam für Spiel und Backend
│
├─ content-data/                ── Spielinhalte als Text (JSON) ──
│  ├─ schema/                   Regeln, wie jede Datei aussehen muss (JSON-Schema)
│  ├─ races/  classes/  abilities/  talents/  items/  loot/  npcs/  dialogs/
│  ├─ quests/  zones/  portals/  dungeons/  encounters/  professions/  recipes/
│  └─ factions/  achievements/
│
├─ tools/
│  ├─ content-check/            prüft content-data (Verweise, Werte, Rasse-Klasse-Regeln)
│  ├─ content-import/           Python für Unreal: content-data → DataTables in game/Content/Data
│  ├─ editor-scripts/           Python für Unreal: Stadt und Gelände nach Plan bestücken
│  ├─ loadtest/                 Test-Bots, die sich einloggen und herumlaufen
│  └─ build/                    Skripte: Client bauen, Linux-Server bauen, Docker-Images
│
└─ infra/
   ├─ compose/                  docker-compose.dev.yml (PostgreSQL, Valkey, Backend, Grafana)
   ├─ docker/                   Dockerfiles für Backend, Host-Agent, Zonenserver
   ├─ monitoring/               Regeln für Prometheus, Diagramme für Grafana
   └─ backup/                   Skripte für Sicherung und Wiederherstellung
```

## Regeln für die Struktur

1. **Abhängigkeiten gehen nur in eine Richtung.** `PortalisCore` kennt kein anderes Modul,
   `PortalisGame` kennt alle. Das Quest-Modul greift zum Beispiel nicht direkt ins Gilden-Modul,
   sondern meldet Ereignisse („Quest abgeschlossen“), auf die andere Module reagieren. So bleibt
   jedes Teil einzeln testbar und austauschbar.
2. **Backend-Module sprechen nur über ihre `service.ts` miteinander** und greifen nie direkt auf
   die Tabellen eines anderen Moduls zu. So lässt sich ein Modul später als eigener Dienst herauslösen.
3. **Erzeugte Dateien** (`game/Content/Data`, die Typen aus `contracts/`) ändert niemand von Hand.
4. **Geheimnisse** (Passwörter, Server-Schlüssel) liegen nur in `.env`-Dateien, die nicht in Git landen.
