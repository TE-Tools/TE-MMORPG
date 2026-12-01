# Stil der Oberfläche (Thomas, 01.12.2026)

> **Thomas:** „So soll das UI bunter wirken … modernere Icons usw., hellere Farben, nicht schwarz.“
> **Vorbild:** `docs/bilder/UI-Beispiel.png`. Das ist ein Bildschirmfoto aus einem anderen Spiel und **nur interne Vorlage** für die Machart. Wir übernehmen keine Grafiken, Symbole, Schriften oder Namen daraus (CLAUDE.md: keine fremden Marken/Grafiken). Alles wird selbst gezeichnet oder kommt aus CC0-Quellen.

## Was wir vom Vorbild lernen
1. **Hell und warm statt schwarz.** Rahmen und Flächen in Bronze, Gold und warmem Braun, halb durchsichtig. Die Welt scheint durch. Schwarz kommt höchstens als dünne Kontur vor.
2. **Kräftige Farben, die man sofort versteht.**
   - Leben leuchtend grün, Mana leuchtend blau, Wut rot, Funken orange
   - Questnamen nach Schwierigkeit gefärbt (grün leicht, gelb passend, rot schwer)
   - Beute in Qualitätsfarben
3. **Rundes Porträt mit Stufen-Abzeichen** am Spielerfenster, Balken mit Prozent links und Zahl rechts.
4. **Symbole sind kleine Gemälde:**
   - kräftige Farben, Licht und Schatten
   - ein klares Motiv, das den Rahmen füllt
   - Element-Farbe als Leuchten
   - **keine** flachen Strichzeichnungen auf dunklem Grund
5. **Goldene, leicht gewölbte Rahmen** um Aktionsknöpfe und Taschenplätze. Die Tastenziffer steht klein oben rechts, die Anzahl unten rechts.
6. **Schrift:**
   - Titel und Namen in einer schönen Serifenschrift (**Cinzel**, OFL – liegt in `tools/assets/schriften/`)
   - Fließtext gut lesbar mit leichter dunkler Kontur

## Farben (für Code und Bilder gleich)
| Zweck | Farbe (RGB 0–255) |
|---|---|
| Fläche (Fenster, Leisten), 80 % deckend | 58 · 44 · 30 |
| Fläche innen (Plätze, Zeilen) | 40 · 31 · 22 |
| Rahmen Gold | 240 · 196 · 100 |
| Rahmen Bronze (schwächer) | 170 · 120 · 60 |
| Titel / Hervorhebung | 255 · 220 · 130 |
| Text hell | 245 · 238 · 222 |
| Text gedämpft | 200 · 185 · 160 |
| Leben | 60 · 210 · 70 |
| Mana | 50 · 130 · 255 |
| Wut | 220 · 50 · 40 |
| Funken | 255 · 150 · 40 |
| Gegner-Leben | 230 · 50 · 40 |
| Qualität gewöhnlich / gut / selten / episch | 235 · 235 · 235 / 30 · 255 · 0 / 0 · 112 · 221 / 163 · 53 · 238 |
| Elemente Erde / Feuer / Luft / Natur / Wasser | 196 · 150 · 80 / 255 · 120 · 40 / 170 · 225 · 235 / 110 · 190 · 80 / 60 · 140 · 235 |

## Wer macht was
- **PC 1 (Oberfläche):** Farben, Rahmen, Porträt, Balken und Schrift in allen Fenstern und Leisten nach dieser Tabelle.
- **PC 2 (P2-30):** **neue, moderne Symbole**
  - für alle Fähigkeiten (`symbole_zeichnen.py`)
  - für Gegenstände (`gegenstand_symbole_zeichnen.py`, von PC 1 übernommen)
  - für die Mikroleiste: Charakter, Taschen, Questlog, Führer, Karte, Menü
  - Dazu der Questverfolger im selben Stil (P2-19).
