# Einrichtung eines weiteren Rechners (PC 2)

Ziel: Auf PC 2 läuft das Spiel genauso wie auf PC 1, damit PC 2 auch in Unreal bauen und selbst testen kann.
**Gemeinsam ist nur das Git-Repository.** Alles andere (Engine, Fab-Pakete, Texturen) holt sich jeder Rechner selbst –
die Skripte unten machen das so weit wie möglich automatisch. Alles hier ist **kostenlos**.

Kurzfassung: Programme aus Abschnitt 1–3 installieren, Fab-Pakete aus Abschnitt 4 im Epic Launcher herunterladen, dann
`powershell -NoProfile -ExecutionPolicy Bypass -File tools/pc-einrichten.ps1` – das Skript prüft alles, baut und startet zum Schluss einen Probelauf.

## 1. Unreal Engine 5.8 (Epic Games Launcher)
- Epic Games Launcher → **Unreal Engine → Bibliothek → Engine-Versionen → 5.8** installieren (läuft auf PC 2 bereits).
- Bei „Optionen“ reichen die Standardteile; „Editor-Symbole zum Debuggen“ und „Starter Content“ sind **nicht** nötig.
- Liegt die Engine nicht unter `C:\Program Files\Epic Games\UE_5.8`, die Umgebungsvariable **`PORTALIS_UE`** auf den Engine-Ordner setzen
  (`tools/engine-finden.ps1` sucht sonst die üblichen Orte ab).
- Hinweis: PC 1 nutzt eine selbst gebaute 5.8.4; die Launcher-5.8 ist dazu passend. Das Projekt (`game/Portalis.uproject`) ist an keine bestimmte Engine gebunden – **die Datei bitte nicht über „Engine-Version wechseln“ ändern.**

## 2. Visual Studio (für den C++-Spielcode)
- **Visual Studio 2022 Community** (kostenlos, https://visualstudio.microsoft.com/de/vs/community/) – oder die Build Tools 2026 wie auf PC 1.
- Im Installer anhaken:
  - Arbeitsbereich **„Spieleentwicklung mit C++“** (enthält die Unreal-Unterstützung)
  - Arbeitsbereich **„Desktopentwicklung mit C++“**
  - Einzelkomponenten: **MSVC v143 – neueste Version**, **Windows 11 SDK** (10.0.22621 oder neuer), **.NET Framework 4.8 SDK**
- Danach Rechner neu starten.

## 3. Kleine Werkzeuge
- **Git LFS** (https://git-lfs.com) installieren, dann einmal `git lfs install` und im Projekt `git lfs pull` (Symbole, Materialien).
- **Python-Paket Pillow:** `python -m pip install pillow` (für Symbole, Mauszeiger und Bodentexturen).
- Node 24 / npm 11 / GitHub CLI sind schon da.

## 4. Fab-Pakete (alle kostenlos, mit Thomas' Epic-Konto im Launcher)
Im Epic Games Launcher unter **Fab-Bibliothek** (bzw. „Unreal Engine → Bibliothek → Fab-Bibliothek“):

| Paket | Was tun | Wofür |
|---|---|---|
| [Game Animation Sample](https://www.fab.com/listings/880e319a-a59e-4ed2-b268-b32dac7fa016) | **„Projekt erstellen“** für 5.8, Name so lassen (`GameAnimationSample…`), Ort z. B. `Dokumente\Unreal Projects` | Spielfigur, Animationen, MetaHumans (Kellan, Echo, TwinBlast) |
| [ElderBoom Hollow – Medieval Village](https://www.fab.com/listings/e12de9d5-be28-40df-a387-42ae6f84e05c) | **„Projekt erstellen“** (5.7 ist richtig), Name beginnt mit `ElderBoom`, Ort wie oben | Dorf Falkenrast, Wald, Gelände |
| [Free Melee Weapon Pack](https://www.fab.com/listings/da6e582c-c12b-4768-b67f-8e248339c071) | **Herunterladen** (in den Zwischenspeicher) | Schwert in der Hand |
| Free Magic Niagara | Herunterladen | Fähigkeitseffekte (Erd-Farben) |
| Niagara Slash | Herunterladen | Hieb-Effekte |
| MagicCircle VFX | Herunterladen | Zauberkreis |
| Dynamic Falling & Rolling Animation Pack | Herunterladen | Rollen/Ausweichen |

(Die letzten vier findet man in Thomas' Fab-Bibliothek unter genau diesen Namen.)
`tools/assets/fab-sync.ps1` findet die Pakete danach selbst: Projekte unter `Dokumente\Unreal Projects` bzw. `…\Epic Games`, Downloads im
Launcher-Zwischenspeicher `C:\ProgramData\Epic\EpicGamesLauncher\VaultCache`. Liegen sie woanders:
`fab-sync.ps1 -VaultCache <Ordner> -ProjectDirs <Ordner>`.
Bietet der Launcher bei einem Paket nur „Zum Projekt hinzufügen“: zum **Game-Animation-Sample-Projekt** hinzufügen – fab-sync sucht dort ebenfalls.

## 5. Einrichtungsskript
```
powershell -NoProfile -ExecutionPolicy Bypass -File tools/pc-einrichten.ps1 -NurPruefen   # nur prüfen, was fehlt
powershell -NoProfile -ExecutionPolicy Bypass -File tools/pc-einrichten.ps1               # alles einrichten (ca. 30–60 Minuten)
```
Schritte: Voraussetzungen prüfen → `git lfs pull` → Bodentexturen von Poly Haven laden (`tools/assets/polyhaven_laden.py`, CC0)
→ C++ bauen → Fab-Pakete übernehmen + Nanite-Einstellungen → Karten `Rundgang_Falkenrast` und `Falkenrast` erzeugen → Probestart mit Kampf-Bild
(`game/Saved/Rundgang/Screenshots/19_kampf.png`). Die Karten liegen absichtlich **nicht** im Repo (sie enthalten Fab-Inhalte) und werden so auf jedem PC neu erzeugt.

## 6. Spielen und testen
- Spiel starten: `tools/rundgang/Rundgang-starten.ps1` (Desktop-Verknüpfung: `tools/rundgang/Verknuepfung-anlegen.ps1`).
- Schnelltests ohne Mausklicks: Bilder-Tour mit Auswahl, z. B.
  `UnrealEditor.exe game/Portalis.uproject /Game/Portalis/Maps/Falkenrast -game -windowed -ResX=1920 -ResY=1080 -PortalisTour -PortalisTourNur=19+23 "-ExecCmds=scalability 2"`
  → Bilder in `game/Saved/Rundgang/Screenshots/`, Messwerte in `game/Saved/Rundgang/tour.txt`.
- Konsole im Spiel (Taste `^`): `portalis.ZuMonstern 1–4`, `portalis.EP 400`, `portalis.Wut 100`, `portalis.Taste 1–10`, `portalis.Oberflaeche 1`, `portalis.Zeit 18`.
