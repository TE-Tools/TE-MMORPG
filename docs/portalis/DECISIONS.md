# Entscheidungen zu Server, Betrieb und Finanzierung

Stand: 03.12.2026. **Maßgeblich bleibt `docs/ENTSCHEIDUNGEN.md`.** Dieses Dokument ordnet nur die dort und in
der Planung stehenden Punkte, die Server, Betrieb und Geld betreffen. Neue Entscheidungen bitte **dort**
eintragen und hier verlinken.

Überblick: [PROJECT_OVERVIEW.md](PROJECT_OVERVIEW.md) · [SERVER_ARCHITECTURE.md](SERVER_ARCHITECTURE.md) ·
[SERVER_ROADMAP.md](SERVER_ROADMAP.md) · [INFRASTRUCTURE.md](INFRASTRUCTURE.md) · [BUSINESS_MODEL.md](BUSINESS_MODEL.md)

## Beschlossen (in `docs/ENTSCHEIDUNGEN.md`)

| Nr. | Inhalt | Umgesetzt? |
|---|---|---|
| – | PostgreSQL für alle dauerhaften Daten | teilweise: PGlite (eingebettetes PostgreSQL) im Backend, kein eigener Datenbankserver |
| E1 | Unreal Engine 5, KI bedient die Engine | ja (Client) |
| E2 | Backend TypeScript/Node mit Hono | ja |
| E3 | Valkey statt Redis | nein (noch nicht nötig) |
| E7 | Mehrspieler ab Phase 1 | **nein** – Client ist Einzelspieler-Prototyp |
| E9 | Budget 0 € | ja |
| E17 | Betrieb bis auf Weiteres kostenlos auf eigenem Rechner, gemietete Server später | ja (es läuft nichts öffentlich) |
| E55 | Ruf gibt nur Kosmetik | Planung |
| E60 | Launcher mit Login und Updates | nein |

## Vorgaben von Thomas vom 03.12.2026 (noch ohne E-Nummer)

Diese Punkte kamen mit dem Auftrag zur Projektdokumentation. Sie sind als Rahmen gesetzt; ob sie als
E-Nummer in `docs/ENTSCHEIDUNGEN.md` übernommen werden, entscheidet Thomas.

| Punkt | Einordnung |
|---|---|
| Start mit ca. 0 €/Monat | deckt sich mit E9/E17 |
| Erste Tests 5–10 Spieler, danach 15–20 | Ziel, nicht gemessen |
| Testrechner Acer Aspire XC-885 (RMN-D17E6), Windows | gesetzt; Leistungsdaten **offen** |
| Linux für den Testrechner | **nur erwogen** |
| Internet Vodafone/Kabel Deutschland | gesetzt; Upload, CGNAT, Latenz **offen** |
| Heim-Hosting nur für Tests | Rahmen |
| Später 100–200 Spieler; 10.000 nur Langfrist-Szenario | Ziel, nicht gemessen |
| Skalierung über getrennte Welt-/Instanzprozesse, zentralen Login, zentrale Datenbank | deckt sich mit `docs/01`, `docs/04` (geplant) |
| Docker, wo sinnvoll | geplant, nicht beschlossen |
| Später professionelles Hosting | geplant, Anbieter offen |
| Kostenlos spielbar, später Spenden und Kosmetik, Einnahmen in Infrastruktur, kein Pay-to-Win | Rahmen, Details offen |

## Nur geplant oder diskutiert (nicht beschlossen)

- Docker/Docker Compose (in `docs/02` „bestätigt“ genannt, aber ohne Eintrag in `docs/ENTSCHEIDUNGEN.md`).
- Linux als Betriebssystem der Zonenserver.
- Gemietete Server bei einem bestimmten Anbieter (Hetzner/OVH/netcup nur als Beispiele).
- Prometheus/Grafana/Loki, pgBackRest, Host-Agent, Agones.
- Ebenen mit ca. 100 Spielern (Annahme aus `docs/04`).

## Offene Fragen (zu klären, bevor Stufe 2 der Roadmap startet)

1. Woher kommt die **Quellcode-Engine** für den Dedicated Server (Rechner, Speicherplatz)?
2. **Leistungsdaten** des Acer-Rechners (CPU, RAM, SSD).
3. **Upload** und **CGNAT/DS-Lite** des Vodafone-Anschlusses; wie Tester den Server erreichen.
4. Bleibt der Testrechner bei **Windows**, oder wird er auf **Linux** umgestellt?
5. Wann wird PGlite durch einen PostgreSQL-Server ersetzt (spätestens bei Stufe 4)?
6. Welche **Seite** ist für Kampfregeln maßgeblich (C++ im Zonenserver oder Backend-Regeln)?
7. Rechtliches vor öffentlichen Tests (Impressum, Datenschutz, Spenden).
