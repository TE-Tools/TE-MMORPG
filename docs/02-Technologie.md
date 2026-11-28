# 2. Technologie-Empfehlung

## Kurz gesagt

| Bereich | Empfehlung | Status |
|---|---|---|
| Spiel-Engine | **Unreal Engine 5**, aus dem Quellcode gebaut | empfohlen, mit Bedingungen (siehe unten) |
| Kernsysteme | **C++** | empfohlen |
| Blueprints | **sparsam**: nur für Aussehen, Animationen, Effekte und kleine Abläufe | weniger als im Auftrag vorgesehen |
| Fähigkeiten/Kampf | **Gameplay Ability System (GAS)** von Unreal | empfohlen |
| Spielserver | **Dedicated Server** von Unreal unter **Linux** | empfohlen |
| Backend | **TypeScript auf Node.js** (Hono, wie bei der Gilden-Website) | empfohlen |
| Datenbank | **PostgreSQL** | bestätigt |
| Cache/Echtzeit | **Valkey** (freie Abspaltung von Redis, wird genauso bedient) | empfohlen statt Redis |
| Schnittstellen | HTTPS/JSON (REST) und WebSocket für Soziales; Unreal-Netzwerk (UDP) für das Spiel | empfohlen |
| Server-Umgebung | **Docker** (Docker Compose zum Entwickeln) | bestätigt |
| Hosting | gemietete Linux-Server bei beliebigen Anbietern, keine Cloud-Spezialdienste | bestätigt |
| Versionsverwaltung | **Git + Git LFS**, eigenes Repo in `D:\MMORPG\TE-MMORPG` (nicht in OneDrive) | empfohlen |

## Unreal Engine 5 – geprüft

**Dafür spricht:**
- Unreal sieht für eine „atmosphärische mittelalterliche Stadt“ am besten aus (Licht mit Lumen,
  Detailreichtum mit Nanite).
- Mehrspieler übers Netzwerk, Dedicated Server und Vorhersage auf dem Client sind eingebaut und in
  sehr großen Spielen erprobt.
- **GAS** (Fähigkeiten), **Behavior Trees/StateTree** (Gegner-KI) und **Common UI** (Oberfläche)
  sind fertig vorhanden.
- Die Nutzung ist kostenlos. Eine Lizenzgebühr fällt erst ab 1 Mio. US-Dollar Umsatz pro Spiel an
  (dann 5 %).
- Zonenserver und Client teilen sich den Code, deshalb gibt es weniger doppelte Arbeit.

**Dagegen spricht / Bedingungen:**
1. **Dedicated Server gehen nur mit einer selbst gebauten Engine.** Die Version aus dem Epic
   Launcher kann keine Server bauen. Man lädt den Quellcode von GitHub (dazu das Epic-Konto mit
   GitHub verknüpfen) und kompiliert ihn einmal. Auf diesem Rechner dauert das mehrere Stunden und
   braucht **deutlich über 150 GB** Platz.
2. **Unreal ist kein fertiges MMO-System.** Ein Unreal-Server schafft typischerweise *Dutzende bis
   wenige Hundert* Spieler (Fortnite: 100). Für 10.000 Spieler brauchen wir also **viele
   Zonenserver plus eine eigene Weltverwaltung**. Das ist in der Architektur eingeplant.
3. **Die KI kann im Unreal-Editor nicht mit der Maus klicken.** Blueprints und Karten sind
   Binärdateien. Unreal lässt sich aber fast vollständig **ohne Klicken** steuern, deshalb
   bedient die KI die Engine selbst (Entscheidung E1). Wie das geht, steht im nächsten Abschnitt.
4. Updates der Engine können Dinge kaputt machen. Deshalb **legen wir eine Version fest** und
   wechseln nur geplant.

### Wie die KI Unreal bedient (ohne Maus)

| Aufgabe | Wie |
|---|---|
| Engine herunterladen und bauen | Git und Kommandozeile (`Setup.bat`, `GenerateProjectFiles.bat`, Build-Werkzeug von Unreal) |
| Projekt anlegen | `.uproject`, `Config/*.ini` und `Source/` sind Textdateien, die ich direkt schreibe |
| Spiellogik | **C++**, übersetzt über die Kommandozeile; Fehlermeldungen lese ich selbst |
| Karten, Gelände, Gebäude platzieren | **Python-Skripte**, die der Editor ohne Fenster ausführt (`UnrealEditor-Cmd … -run=pythonscript`) |
| Grafik importieren, Materialien anlegen | ebenfalls Python im Editor |
| Spielinhalte | **JSON-Dateien** in `content-data/`, Import per Skript |
| **Ergebnis ansehen** | Das Spiel startet per Skript, fährt eine Kamerafahrt ab und speichert **Screenshots**. Bilder kann ich lesen und beurteilen. |
| Testen | automatische Tests von Unreal über die Kommandozeile; Test-Bots für Mehrspieler |
| Server und Client bauen | Kommandozeile (BuildCookRun) |

Die Grenzen sind ehrlich gesagt diese: Feinarbeit nach Gefühl (z. B. ein Licht „etwas
wärmer“ stellen) geht langsamer, weil jeder Schritt über Skript und Screenshot läuft. Und ob
sich das Spiel gut **anfühlt**, muss am Ende ein Mensch beim Spielen sagen.

Blueprints bleiben dadurch erst recht die Ausnahme. Wo Unreal zwingend ein Blueprint verlangt,
legt es ein Skript an, und die Einstellungen kommen aus C++.

### Geprüfte Alternativen

| Alternative | Bewertung |
|---|---|
| **Godot 4** (frei, quelloffen) | Szenen sind Textdateien, die KI könnte also fast alles selbst bauen. Dafür ist die 3D-Grafik deutlich schwächer, es gibt kein fertiges Fähigkeitensystem, die Engine ist für große Mehrspielerspiele weniger erprobt, und es gibt weniger fertige Grafikpakete. **Ernsthafte Alternative**, falls sich Unreal als zu schwerfällig erweist. |
| **Unity** | Gute Werkzeuge, aber die Netzwerklösungen wechseln häufig, und die Lizenzpolitik war 2023 unberechenbar. Für dieses Ziel kein Vorteil gegenüber Unreal. |
| **Fertige MMO-Backends** (z. B. Nakama, quelloffen) | Bringen Login, Chat, Gruppen und Gilden mit. Gildenbank, Kalender, Raidplanung, Wirtschaft und Weltverwaltung müssten wir trotzdem selbst bauen, deshalb ist ein eigenes Backend hier übersichtlicher. Wir können das später neu bewerten. |
| **Kommerzielle MMO-Frameworks für Unreal** | Sparen Zeit, machen aber von einem Anbieter abhängig, was der Auftrag ausschließt. |

**Entscheidung (E1):** Unreal Engine 5, unter drei Bedingungen: C++ zuerst, Inhalte als Text,
Projekt außerhalb von OneDrive. Die KI bedient die Engine selbst. Nach Phase 1 prüfen wir
ehrlich, ob diese Arbeitsweise trägt. Wenn nicht, ist das der richtige Zeitpunkt, auf Godot
umzusteigen, denn dort sind sogar die Karten Textdateien. Bis dahin ist ein Wechsel billig,
später nicht mehr.

## Blueprints – warum weniger als im Auftrag

Blueprints eignen sich gut zum schnellen Ausprobieren. Wenn aber überwiegend eine KI den Code
schreibt, haben sie Nachteile: Ich kann sie nicht lesen, Git kann ihre Änderungen nicht anzeigen,
und zwei Personen können nicht gleichzeitig daran arbeiten. Deshalb teilen wir so auf:

- **C++** für alles mit Regeln, Netzwerk, Daten und Sicherheit (Kampf, Quests, Inventar, Gilden, Portale).
- **Blueprints** nur als „Hülle“, also welches Modell, welche Animation, welcher Effekt und welcher
  Ton. Blueprints erben von C++-Klassen und stellen nur das Aussehen ein.

## Backend: warum TypeScript

- Thomas' Gilden-Website läuft bereits mit TypeScript und Hono, die Werkzeuge sind also bekannt.
- Die Last im Backend ist überschaubar, weil die Zonenserver das eigentliche Spielgeschehen
  rechnen. Bei 10.000 Spielern fallen im Backend grob einige Hundert Anfragen pro Sekunde an
  (Speichern, Chat, Gilde). Das schafft Node.js gut, und bei Bedarf laufen mehrere Kopien parallel.
- Es gibt gute Bibliotheken: `pg`/Kysely (Datenbank mit Typprüfung), `ws` (WebSocket), Argon2
  (Passwörter) und Vitest (Tests).
- **C# (ASP.NET) oder Go** wären ebenso geeignet. Den Ausschlag gibt, dass TypeScript schon
  vertraut ist.

Wichtig: Das Backend läuft **nicht** auf Cloudflare Workers wie die Website. Das wäre eine
Abhängigkeit von einem Anbieter, und dauerhafte Verbindungen (Chat, Herzschlag der Server) passen
schlecht dazu. Stattdessen läuft das Backend als normaler Docker-Container auf jedem Linux-Server.

## Valkey statt Redis

Redis hat 2024 seine Lizenz geändert. Inzwischen gibt es zwar wieder eine quelloffene Variante,
aber die Lage war unruhig. **Valkey** ist die frei lizenzierte Abspaltung, die von der Linux
Foundation betreut wird, und wird genauso angesprochen. Technisch können wir jederzeit tauschen.

## Kommunikation – wer spricht wie mit wem

| Von → Nach | Weg | Wofür |
|---|---|---|
| Client → Backend | HTTPS (JSON) | Login, Charaktere, Gildenverwaltung, Auktionshaus |
| Client ↔ Backend | WebSocket (verschlüsselt) | Chat, Ereignisse in Gruppe und Gilde, Einladungen |
| Client ↔ Zonenserver | Unreal-Netzwerk (UDP) | Bewegung, Kampf, Welt |
| Zonenserver → Backend | HTTPS intern, mit Server-Schlüssel | Tickets prüfen, laden, speichern, Beute vergeben |
| Weltverwaltung → Host-Agent | HTTPS intern | Zonenserver starten/stoppen |

Die Schnittstellen halten wir in `contracts/` als OpenAPI-Beschreibung fest. Daraus erzeugen wir
die Typen für TypeScript, und die C++-Seite wird dagegen getestet.
