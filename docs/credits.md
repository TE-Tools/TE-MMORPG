# Fremde Inhalte (Credits und Lizenzen)

Jede fremde Datei bzw. jedes fremde Paket steht hier mit Quelle, Lizenz und Datum.

- **Programm-Symbol** (`tools/assets/icon_zeichnen.py` → `game/Build/Windows/Application.ico`, `tools/spiel/portalis.ico`, `Slate/Logo/portalis_icon.png`): eigene Zeichnung (PC 1, 01.12.2026), keine Fremdgrafik.
Fab-Pakete liegen **nicht** im Git-Repo; `tools/assets/fab-sync.ps1` kopiert sie aus den
Launcher-Projekten nach `game/Content`.

| Paket | Quelle | Lizenz | Wo im Projekt | Übernommen |
|---|---|---|---|---|
| Game Animation Sample (Epic Games), Version 5.8 | [Fab](https://www.fab.com/listings/880e319a-a59e-4ed2-b268-b32dac7fa016) | Fab-Standardlizenz (Nutzung in Unreal-Projekten) | `game/Content/{Audio, Blueprints, Characters, Input, IsolatedExamples, Levels, MetaHumans, Misc, Movies, Widgets}`; Einstellungen als Grundlage von `game/Config/*.ini` und die Plugin-Liste in `Portalis.uproject` | 28.11.2026 |
| ElderBoom Hollow – Massive Medieval Village Environment, Version 5.7 | [Fab](https://www.fab.com/listings/e12de9d5-be28-40df-a387-42ae6f84e05c) | Fab-Standardlizenz | `game/Content/ElderboomVillage` | 28.11.2026 |
| Electric Dreams Environment (Epic Games, Beispielprojekt) – daraus nur Hainbuche (European Hornbeam), Holunder (Elderberry), Flechte und die Megascans-Pflanzenmaterialien | [Fab](https://www.fab.com/listings/d79688f5) | Fab-Standardlizenz / Epic Content | `game/Content/Megascans`, `game/Content/MSPresets`, `game/Content/Custom` | 05.12.2026 |
| ANIMAL VARIETY PACK (Wolf, Fuchs, Hirsch/Reh, Krähe, Schwein, mit Animationen) | [Fab](https://www.fab.com/listings/2dd7964c-a601-4264-a53d-465dcae1644c) | Fab-Standardlizenz (kostenlos) | `game/Content/AnimalVarietyPack` – Schneewolf, Dornfuchs, Schneehuhn (Krähe als Platzhalter) | 01.12.2026 |
| Quaternius **Ultimate Animated Animals** und **Animated Fish** (Wolf, Fuchs, Husky, Reh, Hirsch, Stier; Hai, Rochen, drei Fische) | [quaternius.com](https://quaternius.com/packs/ultimateanimatedanimals.html), [Fische](https://quaternius.com/packs/animatedfish.html) | **CC0** (gemeinfrei) – liegt im Repo | `game/Content/Quaternius/` (Import: `tools/assets/quaternius_laden.py` + `tools/editor-scripts/quaternius_import.py`) | 01.12.2026 |
| Mega Spear Animation Pack (Ordner `SpearAnimationsV2`; daraus die Einhand-Hiebe) | Fab (Bibliothek von Thomas) | Fab-Standardlizenz (kostenlos) | `game/Content/SpearAnimationsV2`; umgerechnet auf das UEFN-Skelett nach `game/Content/Portalis/Animationen/Schwert/` (`schwert_animationen_bauen.py`) – beides nicht im Repo | 01.12.2026 |
| Quadruped Fantasy Creatures (Greif, Bergdrache, Barghest, Zentaur) | Fab (Bibliothek von Thomas) | Fab-Standardlizenz (kostenlos) | `game/Content/QuadrapedCreatures` – Klippenschwinge (Greif), Boss Spaltenvater (Drache), Risskriecher (Barghest); nicht im Repo | 01.12.2026 |
| Megaplants: Norway Spruce (Quixel/Epic) | Fab (Bibliothek von Thomas) | Fab-Standardlizenz (kostenlos) | `game/Content/Megaplant_Library`; umgewandelt nach `game/Content/Portalis/Pflanzen/SM_Fichte_*` (`fichte_umwandeln.py`) – vorerst nicht im Gelände benutzt | 01.12.2026 |
| Poly Haven Texturen (Boden, Fels, Rinde, Holz, Putz – Liste in `tools/assets/polyhaven_laden.py`); neu für die Gezeitenbucht: coast_sand_01, sandy_gravel, coast_land_rocks_01, white_plaster_rough_01, weathered_planks, seaworn_sandstone_brick | [polyhaven.com](https://polyhaven.com/textures) | **CC0** (gemeinfrei) | geladen von `tools/assets/polyhaven_laden.py`, eingebaut nach `game/Content/Portalis/Materialien/` | 05.12.2026 (Gezeitenbucht) |
| **Microsoft Edge WebView2 SDK** (Microsoft.Web.WebView2 1.0.4370.26) | [NuGet](https://www.nuget.org/packages/Microsoft.Web.WebView2) | Microsoft-Lizenz für das WebView2-SDK (kostenlos, Weitergabe der DLLs mit der eigenen App erlaubt) | im Launcher (`launcher/WebView2Host.cs`), Website-Reiter; der Browser selbst gehört zu Windows | 05.12.2026 |
| Schrift **Cinzel** (Copyright 2020 The Cinzel Project Authors) | [Google Fonts / GitHub](https://github.com/google/fonts/tree/main/ofl/cinzel) | SIL Open Font License 1.1 (Weitergabe erlaubt, Lizenztext liegt bei) | `tools/assets/schriften/cinzel/` (Schrift + `OFL.txt`); benutzt für das Logo `game/Content/Slate/Logo/portalis_logo.png` | 30.11.2026 |

**Regel:** Unsere eigenen Inhalte liegen unter `game/Content/Portalis/`, damit sie nie mit den
Ordnern fremder Pakete kollidieren.
