# 6. Entwicklungswerkzeuge

## Prüfung dieses Rechners (28.11.2026)

| Teil | Vorhanden | Bewertung |
|---|---|---|
| Prozessor | Intel i7-9700 (8 Kerne) | reicht; die Engine einmal zu bauen dauert aber mehrere Stunden |
| Arbeitsspeicher | 32 GB | reicht für Editor + Server + Datenbank gleichzeitig |
| Grafikkarte | RTX 2060 Super (8 GB) | reicht zum Entwickeln; Lumen eher auf mittleren Einstellungen |
| Festplatte D: | SSD, ~188 GB frei | **knapp**: Engine-Quellcode + Build + Projekt + Zwischenspeicher sind leicht 200 GB und mehr |
| Festplatte C: | SSD, ~106 GB frei | Visual Studio und Werkzeuge kommen hierhin |
| Git + Git LFS | vorhanden | ✔ |
| Node.js | vorhanden | ✔ für Backend |
| Python | vorhanden (3.14) | für eigene Werkzeuge; Unreal bringt sein eigenes Python mit |
| .NET | vorhanden | wird von Unreal-Bauwerkzeugen genutzt |
| Visual Studio | **fehlt** | muss installiert werden |
| Docker | **fehlt** | muss installiert werden |
| Unreal Engine | **fehlt** | Quellcode-Fassung nötig |

**Lösung ohne Anschaffung (Budget 0 €):** Die Engine kommt nach `G:\UnrealEngine`. Das liegt
außerhalb des OneDrive-Ordners `G:\OneDrive`, dort sind rund 208 GB frei. Das Projekt bleibt in
`D:\MMORPG\TE-MMORPG`. Wir bauen nur das, was wir brauchen (Editor und Server für Windows und
Linux, keine Konsolen oder Mobilgeräte), damit der Platz reicht.

## Werkzeugliste

### Pflicht – kostenlos
| Werkzeug | Wofür | Kosten |
|---|---|---|
| **Unreal Engine 5** (Quellcode von GitHub) | Spiel, Editor, Server | kostenlos; 5 % Lizenzgebühr erst ab 1 Mio. $ Umsatz |
| **Visual Studio 2022 Community** (bzw. die Version, die unsere Unreal-Version verlangt) | C++-Übersetzer, Fehlersuche | kostenlos für Einzelpersonen |
| **Unreal-Werkzeuge für Linux** (Cross-Compile-Toolchain von Epic) | Linux-Server unter Windows bauen | kostenlos |
| **Git + Git LFS** | Versionsverwaltung, große Dateien | kostenlos |
| **Docker Desktop** (mit WSL2) | PostgreSQL, Valkey, Backend lokal | kostenlos für Privatpersonen und kleine Firmen |
| **Node.js (LTS) + TypeScript** | Backend, Host-Agent, Werkzeuge | kostenlos |
| **PostgreSQL**, **Valkey** | Datenbank, Cache (laufen in Docker) | kostenlos |
| **Blender** | Grafik anpassen, umwandeln | kostenlos |

### Empfohlen – kostenlos
| Werkzeug | Wofür |
|---|---|
| VS Code (schon vorhanden) | Backend, Daten, Doku, Arbeit mit der KI |
| JetBrains Rider | angenehmer als Visual Studio für Unreal-C++; für nicht-kommerzielle Nutzung kostenlos |
| Prometheus, Grafana, Loki | Messwerte, Diagramme, Protokolle |
| Vitest | Tests im Backend |
| Unreal Automation Tests | Tests in C++ |
| DBeaver oder pgAdmin | in die Datenbank schauen |

### Grafik und Ton – woher? (Budget 0 €)
Die Grafik ist der größte Aufwand. Entschieden ist der **klassische MMORPG-Stil** (stilisiert).
Das passt gut zu freier Grafik unter der Lizenz **CC0**: Sie darf ohne Kosten und ohne Nennung
verwendet werden, auch in einem kommerziellen Spiel.

| Quelle | Inhalt | Lizenz |
|---|---|---|
| **Quaternius** | stilisierte Fantasy-Figuren **mit Animationen**, Monster, mittelalterliche Dorfgebäude, Waffen | CC0 |
| **Kenney** | Fantasy-Städte, Burgen, Requisiten, Oberflächen-Grafik, Töne | CC0 |
| **Poly Haven** | Oberflächen (Stein, Holz, Erde), Himmel, einige Modelle | CC0 |
| **Blender** (per Skript, ohne Fenster) | eigene einfache Gebäude, Anpassungen, Umwandeln von Formaten | Blender kostenlos; Ergebnis gehört uns |
| Freie Musik und Töne (nur CC0 oder CC-BY, Nennung in den Credits) | Musik, Geräusche | je Datei prüfen |
| Fab (Marktplatz von Epic), Mixamo (Adobe) | weitere Gratispakete und Animationen | kostenlos, **benötigt aber Thomas' Konto** und Klicks im Browser, daher nur als Ergänzung |

Jede Fremddatei bekommt einen Eintrag in `docs/credits.md` (Quelle, Lizenz, Datum). So bleibt
nachweisbar, dass wir alles verwenden dürfen.

**Wichtig:** Ein **einheitlicher Stil** ist wichtiger als die einzelne Qualität. Freie Pakete
mischen wir deshalb nur, wenn sie zusammenpassen, und gleichen Farben und Materialien per Skript an.

### Später (Betrieb)
| Werkzeug | Wofür | Kosten |
|---|---|---|
| Gemietete Linux-Server (z. B. Hetzner, OVH, netcup) | Zonenserver, Backend, Datenbank | ab einem kleinen zweistelligen Betrag pro Monat und Server. **Erst nötig, wenn Spieler von außen mitspielen sollen.** Bis dahin läuft alles kostenlos auf diesem Rechner. |
| pgBackRest | Datenbanksicherung | kostenlos |
| Agones + Kubernetes | Zonenserver automatisch verteilen (erst ab mehreren Maschinen) | kostenlos, aber aufwendig |

### Versionsverwaltung großer Dateien
GitHub bietet für Git LFS nur ein kleines kostenloses Kontingent. Unreal-Projekte werden schnell
viele Gigabyte groß. Darum:
- Start mit GitHub + LFS. Grafikpakete bleiben als Originaldownload gesichert, nicht doppelt im Repo.
- Wird das Kontingent knapp: zusätzlichen Speicher bei GitHub buchen oder auf **Perforce/P4**
  wechseln (für kleine Teams kostenlos; der Standard in der Spielebranche).
