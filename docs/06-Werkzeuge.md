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

**Lösung ohne Anschaffung (Budget 0 €):** Thomas hat Platz auf `D:` geschaffen. Die Engine kommt
nach `D:\MMORPG\UnrealEngine`, das Projekt liegt in `D:\MMORPG\TE-MMORPG`. Wir bauen nur das, was
wir brauchen (Editor und Server für Windows und Linux, keine Konsolen oder Mobilgeräte), damit der
Platz reicht.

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

### Grafik und Ton – woher? (Budget 0 €, realistischer Stil)
Entschieden ist **realistische Grafik** (E5): detailreich, bewegtes Wasser, Wind, Regen, Wetter,
Tag und Nacht.

**Was Unreal 5 kostenlos mitbringt** (das ist der große Vorteil dieser Engine):

| Effekt | Eingebautes Werkzeug |
|---|---|
| Licht, Schatten, Spiegelungen | Lumen |
| Sehr detaillierte Felsen, Gebäude, Gelände | Nanite, Landscape |
| Seen, Flüsse, Meer mit Wellen und Strömung | Water-Plugin |
| Regen, Schnee, Funken, Magie, Portale | Niagara (Partikel) |
| Wolken, Himmel, Sonnenstand, Nebel | Sky Atmosphere, Volumetric Clouds, Exponential Height Fog |
| Wind in Bäumen und Gras | Wind-Einstellungen der Pflanzen-Materialien |
| Wälder und Wiesen automatisch verteilen | PCG (prozedurale Erzeugung) |
| Realistische Menschen | MetaHuman (in Unreal integriert, für Unreal-Projekte kostenlos) |

**Woher die Modelle und Oberflächen kommen:**

| Quelle | Inhalt | Lizenz / Zugang |
|---|---|---|
| **Poly Haven** | fotorealistische Oberflächen (Stein, Holz, Erde), Himmel (HDRIs), Modelle | CC0, KI kann selbst herunterladen |
| **ambientCG** | fotorealistische Oberflächen | CC0, KI kann selbst herunterladen |
| **Kostenlose Beispielprojekte von Epic** (u. a. Game Animation Sample mit vielen Bewegungsaufnahmen) | Animationen, Natur, Effekte | kostenlos für Unreal-Projekte; **Zugang über Thomas' Epic-Konto** |
| **Fab** (Marktplatz von Epic) | regelmäßig kostenlose Pakete, darunter realistische Natur und Gebäude | kostenlos, **benötigt Thomas' Konto** |
| **Blender** (per Skript) | eigene Gebäude, Anpassungen | kostenlos; Ergebnis gehört uns |
| Freie Musik und Töne (nur CC0 oder CC-BY) | Musik, Geräusche | je Datei prüfen |

Jede Fremddatei bekommt einen Eintrag in `docs/credits.md` (Quelle, Lizenz, Datum).

**Ehrliche Einschätzung:**
- **Landschaft, Wasser, Wetter, Licht, Gebäude aus Stein und Holz** können mit diesen Mitteln
  wirklich beeindruckend aussehen.
- **Figuren, Rüstungen und Fantasy-Monster** in realistischer Qualität sind bei 0 € der schwerste
  Teil. Menschen gehen mit MetaHuman gut. Für Elfen-, Zwergen- und Nomadenvölker, Rüstungssets und
  Monster wird es lange Zwischenlösungen geben.
- Realistische Grafik braucht **starke Rechner** bei den Spielern. Deshalb bekommt das Spiel von
  Anfang an Grafikstufen (niedrig bis episch), damit es auch auf schwächeren PCs läuft.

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
