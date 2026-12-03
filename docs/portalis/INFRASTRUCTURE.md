# Infrastruktur

Stand: 03.12.2026. Alles mit „offen“ ist **nicht bekannt** und darf nicht als Fakt verwendet werden.
Zusammenhang: [SERVER_ROADMAP.md](SERVER_ROADMAP.md), [SERVER_ARCHITECTURE.md](SERVER_ARCHITECTURE.md), Kosten: [BUSINESS_MODEL.md](BUSINESS_MODEL.md).

## 1. Grundsatz

- Start mit **ca. 0 € im Monat** (E9 Budget 0 €, E17 Betrieb auf eigenem Rechner).
- **Heim-Hosting nur für Tests**, nicht für einen öffentlichen Betrieb.
- Gemietete Linux-Server erst, wenn Spieler von außen dauerhaft mitspielen (`docs/06-Werkzeuge.md`:
  „ab einem kleinen zweistelligen Betrag pro Monat und Server“ – grobe Angabe, keine Preisprüfung).

## 2. Entwicklungsrechner

| Rechner | Zweck | Bekannt | Offen |
|---|---|---|---|
| PC 1 | bisher Engine-KI, seit 03.12.2026 gestoppt | in `docs/EINRICHTUNG-PC2.md` und `docs/AUFGABEN-PC2.md` beschrieben | – |
| PC 2 | heute alle Arbeiten (Windows 11 Home) | Unreal 5.8 **Launcher-Version** unter `C:\Program Files\Epic Games\UE_5.8`; Projekt unter `C:\Users\fam-e\TE-MMORPG` | Quellcode-Engine für Dedicated Server fehlt |

Hinweis: `CLAUDE.md` und E10 nennen `D:\MMORPG\TE-MMORPG` und `D:\MMORPG\UnrealEngine`. Das gilt für PC 1;
auf PC 2 liegt das Projekt woanders und `D:\MMORPG\UnrealEngine` existiert nicht.

Gemessene Bildraten (E30 auf PC 1 mit RTX 2060 Super; Tour-Messungen auf PC 2 in `docs/AUFGABEN-PC2.md`)
betreffen nur die **Client-Grafik**, nicht die Server-Leistung.

## 3. Testserver zu Hause

| Punkt | Stand |
|---|---|
| Gerät | **Acer Aspire XC-885, Modell RMN-D17E6** (Vorgabe Thomas) |
| Betriebssystem | heute Windows; **Linux wird erwogen** – nicht entschieden |
| Prozessor | **offen** |
| Arbeitsspeicher | **offen** (wichtig: jeder Zonenserver-Prozess braucht eigenen Speicher; Bedarf je Prozess ebenfalls **offen**) |
| Festplatte/SSD | **offen** |
| Eignung für Unreal Dedicated Server | **offen**, erst nach Messung beurteilbar |
| Eignung als Bau-Rechner (Quellcode-Engine >150 GB) | **offen** |

Vorschlag zur Klärung: Gerätedaten unter Windows mit `msinfo32` bzw. `Get-ComputerInfo` auslesen und hier eintragen.

## 4. Internet-Anschluss

| Punkt | Stand |
|---|---|
| Anbieter | **Vodafone / Kabel Deutschland** (Kabel) (Vorgabe Thomas) |
| Upload-Geschwindigkeit | **offen** – messen |
| CGNAT / DS-Lite (keine eigene öffentliche IPv4) | **offen** – bei Kabelanschlüssen häufig; dann sind Portfreigaben für IPv4 nicht möglich |
| Feste oder wechselnde IP | **offen** (vermutlich wechselnd → DynDNS nötig) |
| IPv6 erreichbar | **offen** |
| Latenz und Stabilität | **offen** – über mehrere Tage messen |

Unreal-Zonenserver nutzen **UDP**, das Backend HTTP(S). Bei CGNAT ohne IPv4-Freigabe müssten Tester per
IPv6, über ein VPN-Overlay oder einen kleinen Weiterleitungs-Server verbunden werden – **noch nicht geprüft
oder entschieden**. Upload-Bedarf je Spieler: **offen** (erst messbar, wenn Replikation läuft).

## 5. Was heute schon lokal läuft

- Backend: `npm` im Ordner `backend/` (Node ≥ 22), Datenbank PGlite im Ordner `.data/pglite`, **ohne Docker**.
- Einstellungen über Umgebungsvariablen (`PORTALIS_*`, siehe `backend/src/shared/config.ts`). Eine Datei
  `.env.example` ist in `.gitignore` vorgesehen, **existiert aber nicht**.
- Keine Dockerfiles, kein Docker Compose, keine CI (`.github/workflows`), kein Monitoring, keine Sicherungsskripte,
  kein Reverse Proxy, keine Lasttest-Werkzeuge im Repo.

## 6. Geplante Infrastruktur (nicht umgesetzt)

| Baustein | Status | Quelle |
|---|---|---|
| Docker / Docker Compose für Backend und Datenbank | **geplant** | `docs/02`, `docs/03` (Ordner `infra/compose`, `infra/docker`) |
| PostgreSQL-Server | **beschlossen**, nicht aufgebaut | `docs/ENTSCHEIDUNGEN.md` |
| Valkey | **beschlossen** (E3), Einsatz erst bei mehreren Backend-Kopien | `docs/02` |
| Prometheus, Grafana, Loki | **geplant** | `docs/01` |
| Sicherung mit pgBackRest | **geplant** | `docs/04` |
| Linux für Zonenserver | **geplant** | `docs/02` |
| Gemietete Server (Beispiele in `docs/06`: Hetzner, OVH, netcup) | **geplant**, Anbieter **nicht entschieden** | `docs/06` |
| DDoS-Schutz über den Hoster | **geplant** | `docs/04` |
| Launcher-Updates über GitHub Releases | **geplant**, vor dem Einsatz mit Thomas klären | `docs/01`, E60 |
