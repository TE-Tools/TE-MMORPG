# Material für die Homepage (für die Homepage-KI)

> **Neu (01.12.2026, E64): Das Spiel heißt „Portalis – Way of Elements“.** Programm-Symbol: `game/Content/Slate/Logo/portalis_icon.png` (512 px, fünf Element-Farben). Fünf Völker (E52): Erde/Menschen, Feuer/Ezhari, Luft/Aeren, Natur/Velthari, Wasser/Nerai. Fernkampf-Klasse heißt Magier (E59). Das Logo mit Untertitel folgt (P2-28).

Die Homepage baut eine eigene KI. Hier steht, welches Material es gibt und wo es liegt.

| Material | Ort | Im Git? |
|---|---|---|
| **Weltkarte Vaelmar** (vier Elementebenen) – 3840 × 2160 mit/ohne Text, 1920 × 1080 JPG | `docs/bilder/weltkarte.png`, `weltkarte_ohne_text.png`, `weltkarte_klein.jpg` | ja |
| **Orte der Weltkarte** (37 Orte, Pixel- und relative Koordinaten, Element, Stufen) – für eine klickbare Karte | `docs/bilder/weltkarte_orte.json` | ja |
| **Logo „PORTALIS“** (transparent) und Ladebalken-Rahmen | `game/Content/Slate/Logo/portalis_logo.png`, `ladebalken_rahmen.png`; Vorschau `docs/bilder/p2-12.png` | ja |
| **Fähigkeitssymbole** (45 Stück, 128 × 128) | `game/Content/Slate/Icons/*.png` | ja |
| **Werbefilm 30 s** – 16:9 (1920 × 1080) und 9:16 (1080 × 1920), mit Logo am Ende | auf PC 1: `G:\OneDrive\Addons\Videos\Portalis_30s_16x9.mp4` / `…_9x16.mp4` | nein (zu groß) – bei Bedarf über Thomas |
| **Pressebilder** (12 Spielszenen, 1920 × 1080) | auf PC 1: `D:\MMORPG\TE-MMORPG\game\Saved\Presse\` | nein – bei Bedarf über Thomas |

Inhalte zum Spiel (Texte): Geschichte `docs/design/STORY.md`, Völker `docs/design/VOELKER-AUSSEHEN.md`, Elemente `docs/design/ELEMENTE.md`,
Klassen `docs/design/KLASSEN.md`, Startgebiete `docs/design/STARTGEBIETE.md`, Entscheidungen `docs/ENTSCHEIDUNGEN.md`.

**Hinweis zum Stand (30.11.2026):** Boden noch zu blass, Wasser grau, Spielfigur noch die graue Testpuppe – Film und Bilder werden neu erzeugt,
sobald das besser ist (`tools/film/film_aufnehmen.ps1`, `tools/film/pressebilder.ps1`, Karte: `tools/assets/weltkarte_zeichnen.py`).
Alle Bilder sind eigene Aufnahmen aus dem Spiel; fremde Inhalte darin siehe `docs/credits.md` (Fab-Standardlizenz erlaubt Screenshots/Videos des Spiels).
