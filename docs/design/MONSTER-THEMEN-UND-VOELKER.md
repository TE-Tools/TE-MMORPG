# Monster-Themengebiete und ausgefallenere Völker (Konzept, PC 2, 04.12.2026)

Auftrag von Thomas (04.12.):
- „Mehr unterschiedliche Monster, nicht so viele Menschen und nicht so oft das, was man selber ist, als Gegner.
  Viele unterschiedliche Monster in Instanzen und Welt, immer ein Themengebiet – z. B. Katzen und Leoparden zusammen.
  Schau dir andere Spiele an.“
- „Die Charaktere nicht als Standard-Mensch nur mit Feuer, sondern etwas ausgefallener – überlege, wie das möglich wäre.“

Status: **Vorschlag**, Thomas entscheidet (siehe „Entscheidungen“ am Ende).

## 1. Ist-Stand (gezählt im Code, `PortalisMonster.cpp`, 04.12.)

| | Anzahl feindlicher Arten |
|---|---|
| eigenes Tiermodell (Wolf, Fuchs, Keiler, Hirsch, Krähe, Greif, Drache, Barghest …) | 17 |
| echte Menschenmodelle (Kellan, Echo: Strauchdieb, Wildererin, Schmuggler, Wegelagerer, Marga) | 5 |
| **Spielerpuppe mit Elementhaut** (Käfer, Schnecke, Krebs, Pflanzenwesen, alle Elementarwesen, Wächter) | **20** |

Thomas hat also recht: Fast die Hälfte der Gegner sieht aus wie die eigene Spielfigur, nur umgefärbt.
Auch ein Käfer oder eine Schnecke ist im Moment eine kleine Menschenpuppe.

## 2. Wie andere Spiele das machen (allgemeine Muster)

Gesicherte Quellen zu den genauen Regeln der Hersteller gibt es kaum; die Muster sieht man aber beim Spielen
(z. B. im Startgebiet „Elwynn Forest“ in WoW: Wölfe, Kobolde, Gnolle, Murlocs – jede Gruppe hat ihre Ecke und ihre Geschichte).
- **Jede Zone hat 3–5 Kreaturen-Familien**, die zur Landschaft und zur Geschichte der Zone passen
  (Wald: Wölfe, Spinnen, Bären; Sumpf: Krokodile, Schlammwesen, Echsenvolk).
- **Eine Familie = mehrere Varianten**: Jungtier, ausgewachsen, Alpha/Elite, seltene Farbvariante, benannter Seltener.
  So reichen wenige Modelle für viele Gegner (andere Größe, Farbe, Leuchten, Name, Fähigkeit).
- **Höchstens eine „Menschen-Fraktion“ je Zone** (Banditen, Kultisten), meist mit eigenem Lager. Der Rest sind Tiere und Monster.
- **Familien ziehen sich durch die Welt**, werden aber je Zone abgewandelt (Waldspinne → Höhlenspinne → Aschespinne).
- **Dungeons haben ein einziges Thema** (Spinnennest, Schmugglerfestung, Golemwerkstatt), Bosse sind die „Spitze“ dieser Familie.
- **Wildtiere ohne Angriff** (Rehe, Vögel, Hasen) machen die Welt lebendig, zählen aber nicht als Gegner.

## 3. Vorschlag: Themengebiete je Zone

Jede Zone bekommt 3–4 Familien (★ = neu, braucht ein Modell). Menschen höchstens als eine Fraktion.

| Zone | Familien (Beispiele) | Menschen |
|---|---|---|
| Falkenrast / Graufichtenwald (1–5) | Wölfe (Graufichtenwolf, Schimmerwolf, ★Alphawolf), Keiler, ★Riesenspinnen (Waldspinne, Netzweberin), Risswesen (Barghest) | Wegelagerer-Lager |
| Glutkessel (Feuer, 1–9) | ★Lavaechsen/Salamander, ★Glutkäfer (echter Käfer), Funkenhäher (Vögel), ★Magmagolems statt Glutpuppen | keine |
| Frostkamm / Windkamm (1–10) | ★Großkatzen des Nordens (Schneeleopard, Schneeluchs), Bergwölfe, Greife (Klippenschwinge), ★Eis-/Windelementare | keine |
| Grünschleier (Natur, 1–9) | ★**Katzen-Familie** (Moosluchs, Schattenpanther, Leopard – Thomas' Beispiel), ★Riesenkäfer und Schnecken (echte Modelle), ★Pflanzenwesen/Baumhirten, Füchse | keine |
| Hohe Mark (10–14) | Bären, Luchse, ★Flusskrebse/Krabben, Risswesen, ★Steinwächter (Golems) | Schmuggler |
| Kalte Kammer (Dungeon) | nur Eis: ★Eisgolems, Spaltenwürmer, Drache als Boss | – |
| Zollfeste (Dungeon) | Schmuggler **und** ihre Bestien: Rissbrut, ★abgerichtete Kampfhunde, Steinwächter | Schmuggler (Thema des Dungeons) |

## 4. Woher die Modelle kommen (Budget 0 €)

| Quelle | Was | Lizenz/Preis | Stil | Weg |
|---|---|---|---|---|
| Schon im Projekt: Animal Variety Pack, Quadruped Fantasy Creatures | Wolf, Fuchs, Hirsch, Reh, Schwein, Krähe; Greif, Drache, Barghest, **Kentaur (noch unbenutzt)** | Fab frei | realistisch | sofort |
| Quaternius „Ultimate Monsters“ (liegt schon in `downloads/`) | ca. 45 Monster: Yeti, Ork, Dämon, Drache, Pilzkönig, Frosch, Geist, Kaktus, Biene, Golem-Wesen, Dino … | CC0, 0 € | **niedlich/bunt** (am 01.12. als unpassend bewertet) | sofort, Import-Skript da |
| Fab: **Paragon-Figuren** (Epic, dauerhaft frei) | z. B. Rampage (Steinbestie), Grux, Khaimera (Tiermensch), Sevarog (Dämon), Minions | frei für Unreal-Projekte | realistisch, sehr hochwertig | **Thomas klickt auf Fab „Zur Bibliothek hinzufügen“**, dann binde ich sie ein (wie Twinblast) |
| Fab: Gratis-Angebote alle zwei Wochen | wechselnd, oft Kreaturen | zeitweise frei | gemischt | Thomas schaut alle 2 Wochen, ich prüfe die Liste |
| Großkatzen (Leopard, Panther) | kostenlos und frei nutzbar **nicht gefunden** (nur Kaufmodelle 30–290 $) | – | – | Ersatz: Luchs-/Fuchs-Körper mit Fellfarbe, bis ein freies Modell auftaucht |

Ehrlich gesagt: Realistische, animierte Monster gibt es kostenlos nur wenige. Wir müssen zwischen
**„viele Monster sofort, aber bunter Stil“** (Quaternius) und **„weniger, dafür realistisch“** (Fab/Paragon, Thomas muss klicken) wählen
– oder beides mischen (realistisch in der Welt, Quaternius nur für Geister/Elementare, wo bunt nicht stört).

Zusätzlich ohne neue Modelle sofort möglich:
- **Elementarwesen nicht mehr als Menschenpuppe**: Wesen aus Teilen bauen (schwebender Kern + Steinbrocken/Eiszapfen/Glutbrocken
  um ihn herum, Licht, Funken). Das ist C++ mit Grundformen und vorhandenen Felsen – eigenständig und kein Mensch mehr.
- **Familien-Varianten**: Jungtier/Alpha/Elite über Größe, Fellfarbe (Materialvarianten wie `Dirty`, `Dark`), Leuchten und Namen.

## 5. Ausgefallenere Völker (statt „Mensch mit Feuerhaut“)

Heute: Alle Völker sind dieselbe Grundpuppe, nur die Haut ist anders (Ezhari = Glutrisse).
Vorschläge, kombinierbar – je Volk eine **eigene Silhouette**, die man auch von weitem erkennt:

| Volk | Idee | Wie technisch |
|---|---|---|
| Ezhari (Feuer) | Hörner aus Obsidian, glühende Haarflammen statt Haaren, Glutfunken steigen auf, Schultern aus Lavagestein | Anbauteile an Knochen (Kopf, Schultern), Flammen-Effekt am Kopf, Funken-Partikel |
| Rhimen (Eis/Wind) | Eiskristalle wachsen aus Schultern und Rücken, Atemhauch, leicht durchscheinende Hände, schwebende Eissplitter um den Körper | Kristall-Anbauteile, Partikel, zweites Material für Hände |
| Velthari (Natur) | Geweih aus Ästen, Blätter/Moos auf den Schultern, Ranken an den Armen, kleine Leuchtpilze | Geweih/Äste aus den Pflanzenpaketen als Anbauteile |
| Nerai (Wasser) | Kiemen, Flossenohren, schimmernde Schuppenhaut, Wassertropfen-Aura | Schuppen-Material, Flossen-Anbauteile, Partikel |
| Aeren (Luft) | schwebend (Füße berühren den Boden nicht), Federn/Schleier, Windwirbel um die Beine | Figur 15 cm angehoben + Wirbel-Effekt |
| Mensch | bleibt normal – als Gegenstück zu den Elementvölkern |

Zusätzlich:
- **Körperbau je Volk**: Größe und Proportionen (Ezhari breit und groß, Velthari schlank und lang, Nerai kleiner) über Knochen-Skalierung.
- **Gesichter**: MetaHuman (kostenlos) als Grundlage für Menschen; Elementvölker bekommen eigene Hautmaterialien + Anbauteile.
- **Später**: freie Paragon-Helden als Basis für ein Volk (z. B. ein Tiervolk), wenn Thomas sie auf Fab holt.

Erster Schritt, den ich ohne Fremdmodelle bauen kann: **Anbauteile-System** (Hörner/Kristalle/Geweih an Kopf- und Schulterknochen,
je Volk aus Daten) plus Partikel je Volk – sichtbar in der Charakterauswahl und im Spiel.

## 5b. Umgesetzt (04.12.)

- **Wesen aus Teilen** (`PortalisMonsterParts.cpp`, Feld `Build` je Art): alle 20 bisherigen „Puppen-Gegner“ umgestellt.
  - Golem: Felsling, Schlackenkriecher, Raureif-/Glut-/Turmwächter, Der Eingefrorene, Der Zollwächter, Steinwurzel
  - Elementar: Junger Glutling, Reifling, Seeschatten, Kammerfrost, Moorgeist, Rauchpirscher
  - Käfer: Rindenkäfer, Aschekäfer · Schnecke: Leuchtschnecke · Krebs: Schlickzange · Pflanze: Welkling, Rissranke
- Bewegung per Code:
  - Beine und Arme schwingen beim Laufen.
  - Beim Angriff holen sie aus und schlagen zu; Treffer schütteln sie.
  - Tod: Golem und Elementar zerfallen, Käfer und Krebs liegen auf dem Rücken, Pflanze und Schnecke welken.
- Bild: [bilder/e67-wesen-aus-teilen.jpg](../bilder/e67-wesen-aus-teilen.jpg) (Test `-PortalisTour -PortalisTourNur=V1_tiervergleich -PortalisTierVergleich=teile` auf Grünschleier).
- **Grenze:** Das sind einfache Grundformen. Sie sind deutlich kein Mensch mehr, aber noch kein fertiges Modell.
  Sie sind die Brücke, bis Fab-/Quaternius-Modelle eingebunden sind.

## 6. Entscheidungen (Thomas, 04.12. – E67, E68)

1. Stil: **gemischt** – Welt realistisch (Fab), Quaternius für Geister/Elementare/Fantasiewesen.
2. Elementarwesen, Käfer, Schnecken: **aus Teilen neu bauen**.
3. Völker: **Anbauteile-System bauen**, zuerst Ezhari.
