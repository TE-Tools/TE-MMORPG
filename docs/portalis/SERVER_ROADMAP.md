# Server-Roadmap

Stand: 03.12.2026. Alle Spielerzahlen sind **Ziele**, keine Messwerte. Eine Stufe gilt erst als erreicht,
wenn ein Lasttest mit Protokoll in `docs/betrieb/lasttests/` vorliegt (Regel aus `CLAUDE.md`, `docs/04-Skalierung.md`).
Ist-Stand der Technik: [SERVER_ARCHITECTURE.md](SERVER_ARCHITECTURE.md). Rechner und Leitung: [INFRASTRUCTURE.md](INFRASTRUCTURE.md).

Die Stufen ordnen die Phasen aus `docs/05-Entwicklungsplan.md` (Phase 1 „Technische Grundlage, schon mit Server“,
Phase 3 „Gemeinsam spielen“, Phase 7 „Skalierung“) dem heutigen Stand zu. Die Reihenfolge innerhalb einer
Stufe ist ein **Vorschlag**, keine Entscheidung.

## Stufe 0 – Heute: Einzelspieler-Prototyp (umgesetzt)

- Welt, Kampf, Quests, Dungeon im Unreal-Client; Backend getrennt davon lauffähig und getestet.
- Kein Mehrspieler.

## Stufe 1 – Erster echter Server (geplant, entspricht Phase 1)

Ziel: Zwei Fenster/Rechner loggen sich ein und sehen sich gegenseitig laufen (Fertig-Kriterium Phase 1).

1. **Quellcode-Engine bereitstellen** und das Ziel `PortalisServer` bauen (Windows zuerst, Linux danach).
   Speicherbedarf laut `docs/02`: über 150 GB. Ob PC 2 oder der Testrechner das schafft: **offen**.
2. Client: Login-Bildschirm und Charakterliste gegen `/auth` und `/characters` statt `GameUserSettings.ini`.
3. Client: `/world/enter` → mit Adresse und Ticket zum Zonenserver verbinden.
4. Zonenserver: beim Start `POST /servers`, Herzschlag, Ticket über `/tickets/redeem` prüfen, Position speichern.
5. Bewegung und Figuren replizieren (Spieler sehen sich).

## Stufe 2 – Geschlossene Tests mit 5–10 Spielern (Ziel, Vorgabe Thomas)

- Spiellogik schrittweise auf den Server: Kampf, Erfahrung (`/characters/:id/xp`), Beute (`/characters/:id/loot`),
  Inventar, Quests. Grundsatz „Server entscheidet, Client wünscht“ (`CLAUDE.md`).
- Ein Zonenserver-Prozess je Gebiet, das gerade getestet wird.
- Betrieb **auf dem Testrechner zu Hause** (Acer, siehe [INFRASTRUCTURE.md](INFRASTRUCTURE.md)), nur für Tests.
- Vorher klären: Erreichbarkeit von außen (Upload, CGNAT), Datensicherung der PGlite-Daten.
- Erster Lasttest mit Bots, Protokoll anlegen.

## Stufe 3 – Tests mit 15–20 Spielern (Ziel; `docs/07-MVP.md`: Lasttest 20)

- Gruppen, Chat, Freunde (Phase 3), Zonenwechsel über Portale zwischen Zonenservern.
- Dungeon-Instanzen als eigene Prozesse auf Abruf (Phase 4).
- Messen: Speicher je Zonenserver-Prozess, Bildrate des Servers (Tick), Upload-Bedarf je Spieler.
  Diese Werte sind heute **unbekannt** und entscheiden, ob Heim-Hosting reicht.
- Fertig-Kriterium Phase 3: 10–20 echte Spieler zwei Stunden stabil.

## Stufe 4 – 100–200 Spieler (Ziel, später)

- Heim-Hosting reicht dafür voraussichtlich **nicht** (Upload, Verfügbarkeit) – Wechsel zu gemietetem
  Linux-Server **geplant** (E17: „gemietete Server erst später“). Kosten: siehe [BUSINESS_MODEL.md](BUSINESS_MODEL.md).
- PostgreSQL-Server statt PGlite, Docker Compose für Backend + Datenbank (**geplant**).
- Valkey, sobald mehr als eine Backend-Kopie läuft (Tickets, Login-Bremse, Server-Liste wandern dorthin –
  so in den Code-Kommentaren vorgesehen).
- Monitoring (Prometheus/Grafana/Loki), tägliche Datensicherung mit Rücksicherungs-Test.
- Datenschutzerklärung, Impressum, Spielregeln vor dem ersten öffentlichen Test (`docs/05`, Phase 7).

## Stufe 5 – Langfrist-Szenario 10.000 Spieler (nur Architekturziel)

- Beschrieben in `docs/04-Skalierung.md`: Zonen, Ebenen, Instanzen, mehrere Backend-Kopien, Host-Agent/Agones,
  Datenbank-Skalierung. Die dortigen Zahlen (~100 Spieler je Ebene, ~600 Prozesse, 10–30 Server) sind
  **Annahmen**.
- Professionelles Hosting nötig. Kein Zeitpunkt festgelegt.

## Skalierungsprinzip (geplant, über alle Stufen gleich)

| Baustein | Wie skaliert er? |
|---|---|
| Welt/Zonen | getrennte Zonenserver-Prozesse je Zone, bei Bedarf mehrere Ebenen je Zone |
| Dungeons, Burgschlachten | eigene Instanz-Prozesse auf Abruf |
| Login, Charaktere, Weltverwaltung | zentrales Backend, später mehrere Kopien hinter einem Verteiler |
| Dauerhafte Daten | eine zentrale PostgreSQL-Datenbank |
| Verpackung | Docker, **wo es sinnvoll ist** (Backend, Datenbank); für Unreal-Server offen |
