# Startgebiete der vier Völker (E31, E33) – Bauplan 1, 29.11.2026

> **Status:** Entwurf von mmorpg-2a für den Geländebau durch mmorpg-01, noch nicht von Thomas
> bestätigt. Namen sind Arbeitstitel. Zuordnung bestätigt (E31): Erde = Menschen von Aldren,
> Feuer = Ezhari, Frost = Rhimen, Natur = Velthari. Elemente: [ELEMENTE.md](ELEMENTE.md).

## Gemeinsame Regeln für alle vier Gebiete

- **Größe 2 × 2 km**, Koordinaten in Metern, **Mitte (0, 0) = Hauptort**, **x nach Osten,
  y nach Norden**. Höhen in Metern über dem tiefsten Punkt der Gebietsmitte.
- **Vier Bodenschichten** wie in Falkenrast (Grund, Erde, Weg, Fels). Texturen von
  **Poly Haven (CC0)**, Namen genau wie in `api.polyhaven.com/assets?t=textures` (geprüft am
  29.11.2026). Lava und Eis gibt es dort nicht: dafür eigene Materialien (Hinweise unten).
- **Randberge** schließen jedes Gebiet ab. Es gibt **einen Ausgang** (Pass), der später in die
  gemeinsamen Gebiete von Akt I führt (Hohe Mark). Bis dahin endet der Pass an einem Felssturz.
- **Prolog Stufe 1–10**, wie Falkenrast: Hauptort, 5–7 Questorte, eine Pfortenbauer-Ruine mit
  dem Prolog-Dungeon am Ende. Die Geschichte der Prologe steht in [STORY.md](STORY.md).
- Wo Spieler laufen, höchstens **35° Steigung**. Steiler ist Fels und bleibt Kulisse (Klettern
  E27 nur an markierten Stellen).

| Volk | Element | Gebiet (Arbeitstitel) | Hauptort | Prolog-Dungeon |
|---|---|---|---|---|
| Menschen von Aldren | Erde | **Falkenrast** und Graufichtenwald (steht) | Falkenrast | Die Versunkene Pforte |
| Ezhari | Feuer | **Der Glutkessel** | **Asharra** | Das Aschenherz |
| Rhimen | Frost | **Der Frostkamm** | **Velmhir** | Die Kalte Kammer |
| Velthari | Natur | **Der Grünschleier** | **Lethwyn** | Der Dornenhort |

---

## Erde: Falkenrast (steht, nur zum Vergleich)

2 × 2 km, Dorf in der Mitte, Fluss im Osten, See im Südwesten, Wald, Randberge.
Böden: `leafy_grass`, `forest_ground_04`, `grass_path_2`, `rock_face_03`.

---

## Feuer: Der Glutkessel (Ezhari)

**Bild in einem Satz:** Ein großer, alter **Vulkankrater** mit schwarzem Basalt, Ascheebenen,
glühenden Lavarinnen und einer Stadt auf Basaltterrassen, über der immer ein Feuer brennt.

### Gelände
| Teil | Lage | Höhe | Form |
|---|---|---|---|
| **Kraterrand** | rundum, ca. 800–1.000 m von der Mitte | 250–400 m, im Norden am höchsten | Steile Innenwand (50–70°, Kulisse), oben gezackt |
| **Kraterboden** | innerhalb ca. 750 m | 0–40 m, leicht wellig | Ascheebenen, erstarrte Lavaströme als flache Rücken (2–6 m hoch) |
| **Basaltplateau** (Asharra) | Mitte, Ø 300 m | 30 m über dem Boden | Drei Terrassen (je 10 m), Rampen an Süd- und Ostseite |
| **Schlackenkegel** | Nordwesten (−500, +650) und Osten (+650, +250) | 60–90 m | Kleine Vulkankegel, Kegelform mit 30° |
| **Lavasee** | Nordosten (+500, +450) | Senke −10 m | Rund, Ø 300 m, Ufer aus Basaltstufen |
| **Lavarinnen** | vom Lavasee nach Süden und Westen | 2–4 m eingeschnitten | Zwei Rinnen, je 8–15 m breit, mit **3 Basaltbrücken** |
| **Pass** (Ausgang) | Süden (0, −950) | Sattel 180 m | Serpentinen in einer Schlucht |

### Böden (Poly Haven)
| Schicht | Textur | Wo |
|---|---|---|
| Grund (Asche) | `burned_ground_01` | Kraterboden |
| Erde (rote Erde) | `cracked_red_ground` | Ränder der Lavarinnen, Mulden, um Asharra |
| Weg | `red_laterite_soil_stones` | Wege; in Asharra Platten `volcanic_rock_tiles` |
| Fels (Basalt) | `dark_rock` | Steilhänge, Plateau-Kanten, Kraterwand (Alternative `aerial_rocks_02`) |

**Lava:** eigenes Material mit **Leuchten** (Emissive), langsam fließendes Muster, oben dunkle,
erkaltende Kruste mit glühenden Rissen. Am Ufer 2–3 m heller Glührand.

### Wasser, Lava, Bewuchs
- **Lava:** Lavasee und zwei Rinnen. Wer hineinfällt, stirbt nicht sofort: starker Feuerschaden und
  Rückstoß ans Ufer. Ezhari nehmen halben Schaden.
- **Wasser kaum:** nur die **Dampfquellen** im Süden (−200, −550), heiße Becken mit Dampf
  (E32: Wasser + Feuer). Für Ezhari unangenehm, deshalb liegt dort die Siedlung der Fremden.
- **Bewuchs spärlich (ca. 5 % der Fläche):** rötlich-gelbes **Aschegras** in Büscheln, **Glutblumen**
  (leuchtende Blüten, Sammelpflanze der Kräuterkunde), dornige **Feuerdorn-Sträucher**, verkohlte
  Baumstümpfe. Am Kraterrand im Westen ein **Obsidianhain**: schwarze, glasige Bäume ohne Laub.
- Der Glutkessel brennt fast nicht (Asche und Fels, E32). Das ist Absicht: Die Heimat des
  Feuervolks ist feuerfest.

### Hauptort Asharra
- Auf dem Basaltplateau, drei Terrassen. Häuser aus **Basaltblöcken** mit gewölbten Dächern, Fenster
  ohne Glas, aus denen **Glutlicht** fällt. Türen sind Vorhänge aus Metallketten.
- In der Mitte der obersten Terrasse der **Herdstein**: eine große, offene Feuerstelle, die nie
  ausgeht (feste Feuerstelle mit Lagerfeuer-Bonus, E32). Dort sitzt die Herdmutter.
- Untere Terrasse: Markt, Schmiede (Esse in den Fels gebaut), Teleport-Magierin am Lavablick.
- Rampen führen zu den Brücken über die Lavarinnen.

### Questorte (Prolog)
| Ort | Lage (m) | Was dort passiert |
|---|---|---|
| Asharra, Herdstein | (0, 0) | Start; Herdmutter Sarekh gibt die ersten Aufgaben |
| Schlackenfelder | (+600, −100) | Junge **Glutlinge** benehmen sich verwirrt und greifen an |
| Obsidianhain | (−550, +200) | Holz gibt es nicht; Obsidian für Werkzeug brechen (Bergbau) |
| Lavasee, Ufer der Ahnen | (+500, +450) | Ein Ahnenfeuer am Ufer flackert blau statt rot |
| Dampfquellen, Lager der Fremden | (−200, −550) | Händler des Bundes der Brücke warten auf Hilfe |
| Obsidianbruch | (+450, −500) | Grabungen stoßen auf eine Pfortenbauer-Inschrift |
| **Die Erloschene Pforte** | (−500, +650), auf dem Schlackenkegel | Ruine mit Pforte, Eingang zum Dungeon **Das Aschenherz** |

### Stimmung und Licht
- **Rötlicher Dunst**: Nebel in warmem Orange-Rot, Sicht 600–800 m. Sonne gedämpft, Himmel
  rauchig-braun.
- **Ascheflocken** fallen ständig leise (wenige, große Flocken). Hitzeflimmern über den Rinnen.
- **Nachts** leuchtet der Krater von unten: Lava, Glutblumen, Fenster von Asharra. Kaum Sterne.
- Geräusche: tiefes Grollen, Knistern, Zischen am Lavasee.

---

## Frost: Der Frostkamm (Rhimen)

**Bild in einem Satz:** Ein hohes **Gletschertal**, eingerahmt von Eisgipfeln, mit einer Stadt,
die in eine blaue Eiswand gebaut ist, einem gefrorenen See und dampfenden heißen Quellen.

### Gelände
| Teil | Lage | Höhe | Form |
|---|---|---|---|
| **Gipfelkranz** | Rand, besonders Ost und West | 500–700 m | Spitze, vergletscherte Gipfel (Kulisse) |
| **Gletschertal** | Mitte, von Nord nach Süd | 0–80 m, nach Norden ansteigend | U-förmiges Tal, ca. 900 m breit |
| **Gletscherzunge** | Norden (0, +700) bis (0, +350) | 80–150 m | Eisstrom mit Spalten, begehbar auf Pfaden |
| **Eiswand** (Velmhir) | Westseite der Mitte (−150, 0) | Wand 60 m hoch | Senkrechte, blaue Eiswand, Stadt am Fuß und in der Wand |
| **Gefrorener See** | Osten (+450, +50) | Senke −5 m | Oval 250 × 180 m, Eis begehbar, Ränder brüchig |
| **Eisfall** | Westen (−600, +300) | 40 m Fallhöhe | Gefrorener Wasserfall, Pfad daneben |
| **Moränenhügel** | Süden | 10–40 m | Geröllwälle, quer zum Tal |
| **Pass** (Ausgang) | Süden (0, −950) | Sattel 220 m | Schneebedeckter Sattel mit Steinmännern |

### Böden (Poly Haven)
| Schicht | Textur | Wo |
|---|---|---|
| Grund (Schnee) | `snow_02` | fast überall |
| Erde (Geröll) | `rocky_gravel` | Moränen, windfreie Stellen, um die Quellen |
| Weg (festgetretener Schnee) | `snow_floor` | Wege; in Velmhir Steinplatten `stone_tiles` |
| Fels | `rock_face_04` | Steilhänge, Gipfel (dazu `lichen_rock` an flechtigen Felsen) |

**Eis:** eigenes Material, durchscheinend blau (Subsurface), mit eingeschlossenen Luftblasen und
Rissen. Gletscherzunge, Eiswand, gefrorener See und Eisfall nutzen es.

### Wasser, Eis, Bewuchs
- **Gefrorener See:** begehbar. Im Prolog brechen dort Eislöcher auf (Quest). Feuer taut ihn
  stellenweise (E32), danach friert er in 20 s wieder zu.
- **Gletscherbach:** offen, schnell und eiskalt, fließt vom Eisfall in den See (5–8 m breit).
- **Heiße Quellen** im Südosten (+550, −450): drei dampfende Becken mit einer **grünen Moosinsel**.
  Starker Gegensatz zum Eis und guter Ort für Dampf (E32).
- **Bewuchs (ca. 10 %):** **Zwergkiefern** in windgeschützten Mulden (Frostwald im Südwesten,
  −450, −450), **Flechten** auf Felsen, **Frostgras** an den Quellen, **Eisblumen** (Kristallpflanzen,
  Sammelpflanze).

### Hauptort Velmhir
- Am Fuß der Eiswand und **in sie hinein** gebaut: Hallen mit gewölbten Eisdecken, durch die
  blaues Licht fällt. Davor Terrassen aus Stein mit Häusern aus **Stein und Eisblöcken**.
- Gänge und Treppen in der Wand bis 40 m Höhe, oben eine **Aussichtsgalerie** über das Tal.
- In der Mitte die **Halle des Stillen Frosts** (Versammlung der Ältesten), davor der Markt.
- Feuer gibt es in Velmhir nur in der Schmiede, abgeschirmt hinter Steinmauern.

### Questorte (Prolog)
| Ort | Lage (m) | Was dort passiert |
|---|---|---|
| Velmhir, Halle des Stillen Frosts | (−150, 0) | Start; Eisweberin Neyla gibt die ersten Aufgaben |
| Gefrorener See | (+450, +50) | Eislöcher brechen auf; etwas schwimmt unter dem Eis |
| Frostwald | (−450, −450) | Holz für die Schmiede, Schneewölfe mit blau schimmerndem Fell |
| Heiße Quellen, Lager der Fremden | (+550, −450) | Händler des Bundes der Brücke wärmen sich, brauchen Hilfe |
| Eisfall | (−600, +300) | Junge **Reiflinge** verlassen den Eisfall und sind verwirrt |
| Gletscherzunge, Spaltenfeld | (0, +600) | Eine Expedition steckt in einer Spalte fest |
| **Die Eingeschlossene Pforte** | (+250, +800), im Gletscher | Pforte im Eis, Eingang zum Dungeon **Die Kalte Kammer** |

### Stimmung und Licht
- **Kaltes, klares Licht**, Sonne niedrig im Süden, lange blaue Schatten. Himmel blass, fast weiß.
- **Schneefall** meist leicht, gelegentlich dichter (Wetter, E28). Wind trägt Schneefahnen von den
  Gipfeln.
- **Nachts** ein leises **Himmelslicht** (grün-blaue Schleier) und blau leuchtendes Eis in Velmhir.
- Geräusche: Wind, Knacken des Gletschers, gedämpfte Schritte im Schnee.

---

## Natur: Der Grünschleier (Velthari)

**Bild in einem Satz:** Ein alter, feuchter **Riesenwald** auf sanften Hügeln, mit einem Fluss,
Wasserfällen und einem Moor, und mitten darin eine Stadt aus **Baumhäusern** in sieben Kronenbäumen.

### Gelände
| Teil | Lage | Höhe | Form |
|---|---|---|---|
| **Hügelland** | ganzes Gebiet | 0–60 m | Sanfte, runde Hügel, viele Mulden |
| **Waldkamm** | Norden, Rand | 120–200 m | Bewaldete Bergkuppen, Felsen nur oben |
| **Steilstufe** | quer von (+100, +450) nach (+500, +350) | 15 m | Felskante, über die der Fluss fällt |
| **Flusstal** | Fluss von Nord (+300, +950) nach Südost (+950, −600) | 3–6 m eingeschnitten | Fluss 10–20 m breit |
| **Moor** | Südosten (+550, −500) | tiefste Stelle −3 m | Flach, Tümpel, Bulten, Nebel |
| **Lichtung** | Westen (−500, 0) | 20 m | Runde Lichtung, Ø 120 m |
| **Pass** (Ausgang) | Osten (+950, +100) | 40 m | Hohlweg zwischen Wurzeln |

### Böden (Poly Haven)
| Schicht | Textur | Wo |
|---|---|---|
| Grund (Laub und Moos) | `forest_leaves_03` | Waldboden überall (Alternative `leaves_forest_ground`) |
| Erde | `mud_forest` | Ufer, Moor, Wurzelbereiche |
| Weg | `wood_chip_path` | Wege und Plätze unter den Kronenbäumen |
| Fels | `rock_pitted_mossy` | Steilstufe, Felsen am Waldkamm (dazu `mossy_rock`) |

Rinde der Kronenbäume: `bark_willow` (Alternative `moss_wood` für bemooste Stämme), Wurzeln: `roots`.

### Wasser, Bewuchs
- **Fluss** mit **Wasserfall** an der Steilstufe (+300, +400), 15 m Fallhöhe, Gischt, darunter ein
  tiefes Becken. Zwei Furten, eine Hängebrücke.
- **Moor** mit Tümpeln, dichtem Nebel am Morgen, Irrlichtern nachts.
- **Bewuchs sehr dicht (ca. 60 %):**
  - **Kronenbäume** (nur in Lethwyn): 70–90 m hoch, Stämme 8–12 m dick.
  - **Riesenbäume** im Wald: 30–50 m, Abstand 15–30 m.
  - Darunter Farne, Moos, Pilze, Lianen, junge Bäume, Blütenbüsche auf der Lichtung.
  - Im Südwesten der **Pilzhain** (−400, −600) mit mannshohen, leicht leuchtenden Pilzen.
- Der Grünschleier ist **feucht**: Viele Flächen gelten als „nass“ und brennen schlecht (E32).
  Feuer ist dort selten und gefährlich, das prägt die Velthari.

### Hauptort Lethwyn (Baumhäuser)
- **Sieben Kronenbäume** im Kreis (Ø ca. 250 m) um einen Platz mit Wurzeln, Quelle und Werkstätten.
- **Drei Ebenen** in den Bäumen: 12 m (Läden, Gasthaus), 25 m (Wohnhäuser, Teleport-Magier),
  40 m (Rat der Ältesten, Aussicht). **Wendeltreppen** um die Stämme, **Hängebrücken** zwischen
  den Bäumen, an zwei Stellen **Aufzüge** aus Körben mit Gegengewicht.
- Häuser aus lebendem Holz, das um Plattformen gewachsen ist: runde Formen, Dächer aus großen
  Blättern, Laternen mit Glühpilzen.
- Am Boden zwischen den Wurzeln: Kräutergärten, Gerberei, Schreinerei.
- Hinweis Technik: Die Ebenen sind Gebäude in der offenen Welt (E25), keine Instanz. Hängebrücken
  brauchen Geländer, damit niemand ständig herunterfällt.

### Questorte (Prolog)
| Ort | Lage (m) | Was dort passiert |
|---|---|---|
| Lethwyn, Ratsplattform | (0, 0), 40 m hoch | Start; Wurzelsprecher Tahren gibt die ersten Aufgaben |
| Lichtung der Blüten | (−500, 0) | Blüten welken an einem Tag; der Boden riecht nach Asche |
| Wasserfall | (+300, +400) | Hinter dem Wasserfall liegt ein vergessener Pfortenbauer-Gang |
| Moor | (+550, −500) | Moorgeister sind erwacht und aggressiv |
| Pilzhain | (−400, −600) | Sammeln für die Heiler; Pilze leuchten blau statt grün |
| Händlerlichtung am Pass | (+800, +100) | Händler des Bundes der Brücke dürfen nicht in die Stadt, warten hier |
| **Die Verwurzelte Pforte** | (−600, +600) | Überwucherte Pforte in einem Hügel, Eingang zum Dungeon **Der Dornenhort** |

### Stimmung und Licht
- **Grünes, gefiltertes Licht**, Lichtstrahlen durch das Laub (God Rays), viel Schatten am Boden.
- **Morgennebel** in Senken und im Moor, tagsüber feucht und warm, gelegentlich Nieselregen.
- **Nachts** Glühwürmchen, leuchtende Pilze, warme Laternen in den Kronen.
- Geräusche: Vögel, Wasser, Rauschen der Blätter, Knarren der Hängebrücken.

---

## Prolog-Geschichten in Kürze (Grundlage für die Quests)

Alle vier Prologe erzählen dasselbe aus anderer Sicht: **Eine Pforte flackert auf, die Welt um
sie herum wird unruhig, und am Ende zeigt die Pforte ein Ziel, das es auf keiner Karte gibt.** Ein
Bote des **Bundes der Brücke** lädt danach in die Hohe Mark ein (Start von Akt I, gemeinsame
Gebiete, E33).

| Volk | Was die Unruhe zeigt | Endboss im Prolog-Dungeon | Was der Spieler am Ende erfährt |
|---|---|---|---|
| Menschen | Wölfe mit blauem Fell, verschwundene Expedition | Wesen der Anderen Seite | Die Pforte zeigt ein unbekanntes Ziel |
| Ezhari | Junge Glutlinge werden wild, Ahnenfeuer brennen blau | **Die Asche, die spricht**: ein Glutwesen, das die Stimme der Anderen Seite hört | Die Glutlinge sind **Verwandte** der Ezhari; die Ezhari kamen einst selbst durch die Pforten |
| Rhimen | Reiflinge verlassen das Eis, etwas lebt unter dem See | **Der Eingefrorene**: ein Wächter, der seit 800 Jahren im Gletscher steckt | Im Eis sind Bilder einer Stadt unter einem fremden Himmel: die alte Heimat der Rhimen |
| Velthari | Blüten welken, Pilze leuchten blau, Moorgeister erwachen | **Die Welkende**: ein Baumgeist, von einem Riss verdreht | Die Velthari wuchsen aus einem Samen, den die Pfortenbauer pflanzten, um das Siegel zu hüten |

Ausführliche Fassung und Folgen für die große Geschichte: [STORY.md](STORY.md), Abschnitt „Die vier
Elemente“ (folgt).

## Von Thomas entschieden (E42, 29.11.2026)

Namen bestätigt, Baumhäuser bis 40 m Höhe, in Lava fallen gibt Schaden und Rückstoß.

## Frühere Rückfragen

1. Gefallen die Namen **Glutkessel/Asharra**, **Frostkamm/Velmhir** und **Grünschleier/Lethwyn**?
2. Sollen die Velthari-Baumhäuser drei Ebenen hoch sein (bis 40 m)? Das ist eindrucksvoll, kostet
   aber Bauzeit (Treppen, Brücken, Aufzüge).
3. Soll man im Glutkessel in Lava fallen können (Schaden und Rückstoß) oder soll Lava nur Kulisse
   hinter Absperrungen sein?
