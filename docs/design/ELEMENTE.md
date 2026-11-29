# Elemente und Umgebung (E32) – Entwurf 1, 29.11.2026

> **Status:** Entwurf von mmorpg-2a nach dem Wunsch von Thomas (E32), noch nicht bestätigt. Alle
> Zahlen sind erste Schätzungen und werden beim Spielen angepasst. Technik baut mmorpg-01.
> Zusammenhang: Völker [VOELKER-AUSSEHEN.md](VOELKER-AUSSEHEN.md), Fähigkeiten [KLASSEN.md](KLASSEN.md),
> Geschichte [STORY.md](STORY.md) (Abschnitt „Die vier Elemente“).

## Grundsatz

Die Elemente sind **das Merkmal, an dem man Portalis erkennt.** Zauber wirken nicht nur auf
Gegner, sondern auch auf die Welt: Gras fängt Feuer, Wasser gefriert, Ranken wachsen aus dem
Boden. Dabei gelten drei Regeln:

1. **Natürlich, nicht übertrieben.** Kleine Flammen, die sich langsam ausbreiten und von selbst
   ausgehen. Raureif, der über den Boden kriecht. Kein Feuerwerk über der ganzen Karte.
2. **Immer vorübergehend.** Nichts bleibt dauerhaft zerstört. Verbranntes wächst nach, Eis taut.
3. **Der Server entscheidet.** Er kennt den Zustand jeder Stelle. Der Client zeigt ihn nur an
   (Partikel, Materialien, Geräusche).

## Die fünf Elemente

| Element | Wer nutzt es | Was es mit der Umgebung macht |
|---|---|---|
| **Erde** | Menschen von Aldren, Krieger, Priester | Steine, Staub, Kristalle. **Erstickt Feuer** (Sand, Erde), macht nassen Boden zu **Schlamm** |
| **Feuer** | Ezhari (Feuervolk) | **Entzündet** Pflanzen und Holz, **taut** Eis, trocknet Nässe |
| **Frost** | Rhimen (Frostvolk) | **Vereist** Boden und Wasser, **löscht** Feuer (dabei entsteht Dampf) |
| **Natur** | Velthari (Naturvolk) | Lässt **Ranken, Wurzeln, Blätter und Äste** wachsen, saugt Nässe auf |
| **Wasser** | Regen (E28), Seen, Flüsse, Tränke, später Klassen | **Löscht** Feuer, macht **nass** |

Wasser ist kein Volk, sondern kommt aus der Welt: Regen, Flüsse und Seen sowie der
**Wasserschlauch** (Gegenstand, kann geworfen werden, stellt die Alchemie her).

## Zustände der Umgebung

Der Server teilt jedes offene Gebiet in ein **Raster aus Feldern von 2 × 2 m**. Jedes Feld hat
eine feste **Grundart** (aus der Karte) und höchstens **einen** veränderlichen Zustand.

**Grundarten:** Gras, Unterholz, Baum (Stamm und Krone als ein Feld), Holzbau, Erde, Fels, Sand,
Schnee, Wasser (flach), Wasser (tief).

| Zustand | Entsteht durch | Dauer | Wirkung auf Figuren | Aussehen |
|---|---|---|---|---|
| **brennt** | Feuer auf Gras, Unterholz, Baum, Äste | 15–40 s je Grundart | Wer darin steht: Feuerschaden je Sekunde, Zustand **brennend** | Kleine Flammen, Rauch, Funkenflug |
| **verkohlt** | Ende von „brennt“ | 10 min, dann wächst es nach | keine; **nicht erneut entzündbar** | Schwarzer Boden, Asche, kahle Äste |
| **vereist** | Frost auf Erde, Gras, Fels, flachem Wasser | 20 s (auf nassem Feld 40 s) | Rutschig: Wenden träge, Laufen +10 % bei geradem Weg | Raureif, Eisschicht, glitzernd |
| **gefroren** | Frost auf flachem oder tiefem Wasser | 20 s | **Begehbar** (Brücke über Wasser) | Eisfläche mit Rissen, knackt kurz vor dem Ende |
| **nass** | Wasser, Regen, Ende von „vereist“ | 30 s (bei Regen dauerhaft) | Feuerschaden −30 %, Frost wirkt doppelt so lange; **nicht entzündbar** | Glänzender Boden, Pfützen |
| **Dampf** | Feuer trifft Eis oder Frost trifft Feuer | 5 s | **Sichtschutz:** Fernkampfziele im Dampf sind schwerer zu treffen (−20 %) | Weiße Schwaden |
| **bewachsen** | Natur auf Erde, Gras, verkohltem Boden | 60 s | Ranken halten fest (siehe unten), Blätter geben Deckung | Ranken, junge Triebe, Blätter |
| **Äste** | Natur-Fähigkeit *Astwerk* oder Totholz sammeln | 5 min | keine | Ein Haufen Äste am Boden |
| **Schlamm** | Erde auf nassem Feld | 20 s | Laufen −30 % | Brauner, aufgewühlter Boden |
| **Lagerfeuer** | Feuer auf „Äste“ | 5 min | Wärme-Bonus nach 30 s (siehe unten) | Kleines Feuer mit Steinring |

## Wechselwirkungen

| Trifft … | … auf „brennt“ | … auf „vereist/gefroren“ | … auf „nass“ | … auf „bewachsen“ | … auf „Äste“ |
|---|---|---|---|---|---|
| **Feuer** | verlängert um 5 s (höchstens bis zur Grenze) | taut: **Dampf**, danach „nass“ | trocknet: wird normal | **brennt doppelt so schnell und breitet sich leichter aus** | **Lagerfeuer** |
| **Frost** | löscht: **Dampf**, danach „nass“ | verlängert um 5 s | **vereist 40 s** | Ranken erstarren (halten 1 s länger) | nichts |
| **Wasser** | löscht: kurzer Rauch, danach „nass“ | nichts | verlängert | nichts | Äste werden nass, nicht entzündbar für 30 s |
| **Natur** | nichts (Pflanzen wachsen nicht in Flammen) | nichts | saugt auf: wird normal, Ranke wächst | verlängert um 10 s | nichts |
| **Erde** | **erstickt** (Sand, Staub): sofort aus, keine Ausbreitung | zerbricht Eis: wird normal | **Schlamm** | Ranken werden zerdrückt | nichts |

**Lieblingskombinationen für Gruppen** (so soll das Merkmal im Spiel auffallen):
- **Ranken + Feuer:** Der Naturspieler hält Gegner mit Ranken fest, der Feuerspieler zündet sie an.
  Die Ranken brennen, die Gegner nehmen Schaden, die Ranken lösen sich dabei.
- **Wasser + Frost:** Ein Gegner im Fluss oder im Regen wird von Frost **doppelt so lange**
  verlangsamt.
- **Frost auf einen See:** Eine Brücke aus Eis für 20 Sekunden, auch für Abkürzungen und Rätsel.
- **Feuer + Eis:** Dampf als Sichtschutz, um sich zurückzuziehen oder Fernkämpfern auszuweichen.
- **Erde gegen Feuer:** Der Mensch erstickt einen Flächenbrand, den ein Gegner gelegt hat.

## Wirkung auf Figuren

| Zustand an der Figur | Auslöser | Wirkung | Dauer | Ende |
|---|---|---|---|---|
| **brennend** | Feuerzauber mit Brennwirkung, Stehen in „brennt“ | Feuerschaden je Sekunde | 6 s | Wasser, Frost, Erde, ins Wasser springen |
| **unterkühlt** | Frostzauber | −30 % Laufen, −10 % Angriffstempo | 6 s | Feuer, Lagerfeuer |
| **eingefroren** | 3 Frosttreffer in 6 s oder Frost auf „nass“ | Kann sich 2 s nicht bewegen (Zaubern geht) | 2 s | Schaden über 10 % des Lebens bricht es |
| **durchnässt** | Wasser, Regen, Fluss | Feuerschaden −30 %, Frostdauer ×2 | 20 s | Feuer, Lagerfeuer |
| **umrankt** | Natur-Fähigkeit oder Stehen in „bewachsen“ beim Wachsen | Festgehalten | 2 s | Feuer verbrennt die Ranke sofort |

**Schutz vor Dauerkontrolle:** Wird dieselbe Figur innerhalb von 15 s erneut eingefroren oder
umrankt, hält es nur halb so lange, beim dritten Mal gar nicht. Gilt für Spieler und Bosse
(Bosse sind gegen Festhalten meist ganz immun, nur Verlangsamen wirkt).

## Die Völker und ihr Element

| Volk | Vorteil | Nachteil |
|---|---|---|
| **Menschen (Erde)** | Standfest: kein Rückstoß, Schlamm bremst nur halb | keiner |
| **Ezhari (Feuer)** | Nehmen in „brennt“ keinen Schaden, erholen sich am Lagerfeuer doppelt schnell | keiner (E45: im Regen nicht schwächer; ihre Haut dampft nur sichtbar) |
| **Rhimen (Frost)** | Rutschen nicht auf Eis, „unterkühlt“ wirkt halb so lang | Brennend wirkt 2 s länger |
| **Velthari (Natur)** | Bewuchs verbirgt sie (Gegner bemerken sie 30 % später), Ranken halten sie nicht fest | Brennend wirkt 2 s länger |

Die Nachteile sind bewusst klein. Sie sollen nur zeigen, woraus ein Volk besteht.

## Lagerfeuer (Erfahrungsbonus)

- **Entstehen:** Feuer auf einen Haufen **Äste**. Äste kommen von der Natur-Fähigkeit *Astwerk*
  oder aus **Totholz**, das jeder Spieler an Bäumen sammeln kann (dauert 3 s, gibt 1 Haufen).
  Damit kann jede Gruppe ein Lagerfeuer machen, auch ohne Naturspieler; mit Feuerspieler oder
  einem **Feuerstein** (Händlerware, 10 Kupfer).
- **Bonus „Wärme des Lagerfeuers“:** Wer **30 Sekunden** in höchstens 5 m Entfernung steht (auch
  im Sitzen, E27), bekommt **+10 % Erfahrung aus Gegnern und Quests für 30 Minuten**. Ezhari und
  Gruppen an einem gemeinsamen Feuer bekommen +15 %.
- **Kochen:** Am Lagerfeuer kann man kochen (Kochen braucht ein Feuer, siehe [BERUFE.md](BERUFE.md)).
- **Grenzen gegen Missbrauch:**
  - Der Bonus läuft 30 Minuten und lässt sich **jederzeit erneuern** (E43): Wer wieder 30 Sekunden am Feuer steht, beginnt die 30 Minuten von vorn. Er stapelt sich nicht.
  - Höchstens **ein Lagerfeuer je Spieler** gleichzeitig, es brennt 5 Minuten.
  - Nicht in Städten (dort gibt es feste Feuerstellen mit demselben Bonus), nicht in Dungeons und
    Raids, nicht im Wasser, nicht im Kampf entzündbar.
  - Gegner in der Nähe greifen trotzdem an. Das Lagerfeuer ist kein sicherer Ort.

## Ausbreitung und Grenzen (Schutz gegen abgebrannte Wälder)

Feuer breitet sich aus, aber **eng begrenzt**:

| Regel | Wert |
|---|---|
| Ausbreitung | Jede Sekunde springt ein brennendes Feld mit **15 %** Chance auf ein brennbares Nachbarfeld (bewachsen: 35 %, Wind später: in Windrichtung ×2) |
| Höchstweite | **8 m** um den Ursprung des Feuers |
| Höchstgröße | **40 Felder** je Feuer, **300 Felder** brennend je Gebiet (danach entsteht kein neues Feuer, bis Felder erlöschen) |
| Bäume | Ein Baum **brennt nicht ab**: die Krone glimmt 30 s, danach ist er 10 min verkohlt und treibt wieder aus |
| Unbrennbar | Städte und Dörfer (Holzhäuser zeigen höchstens Rauch), Sammelvorkommen (Kräuter, Erz), Questgegenstände, NPCs, Straßen |
| Regen | Löscht alle Feuer im Gebiet nach und nach; bei Regen entsteht kein Flächenbrand |
| Nachwachsen | Verkohltes wird nach 10 min wieder Gras oder Unterholz; währenddessen nicht entzündbar |

Damit kann niemand ganze Wälder abbrennen, Kräuter vernichten oder Questorte blockieren. Ein
verkohltes Stück Wald darf trotzdem für ein paar Minuten **sichtbar** bleiben; das macht die Welt
lebendig.

**Eis:** höchstens 30 Felder je Frostzauber, gefrorenes Wasser höchstens 12 m lang (Eisbrücke).
Eis taut nie unter einer Figur weg, ohne vorher zu knacken (2 s Warnung).

**Ranken:** höchstens 12 Felder je Zauber; Ranken wachsen nicht auf Straßen und in Städten.

## Welche Fähigkeiten was auslösen

Jede Fähigkeit bekommt in den Daten ein **Element** und optional eine **Umgebungswirkung**. Die
Fähigkeiten der MVP-Klassen und die Elementzuordnung stehen in [KLASSEN.md](KLASSEN.md). Beispiele:

| Fähigkeit (Beispiel) | Element | Umgebungswirkung |
|---|---|---|
| *Donnerstampfer* (Krieger, Erde) | Erde | 8 m um den Krieger: Feuer erstickt, Eis zerbricht, nass wird Schlamm |
| *Kristallsäule* (Priester) | Erde | Kreis 8 m: Feuer erstickt, Eis zerbricht |
| *Erdstoß* (Krieger) | Erde | Kreis 6 m: Feuer erstickt, Eis zerbricht, nass wird Schlamm |
| *Funkenschlag* (Krieger, Beruf) | Erde (Stahl auf Stein, E50: nur Funken und Steinstaub, keine Feuer-Optik der Fähigkeit selbst) | Haufen Äste in 3 m wird Lagerfeuer |
| *Glutwurf* (Ezhari, später) | Feuer | Ziel und 2 Felder darum: brennt |
| *Raureifwelle* (Rhimen, später) | Frost | Kegel 10 m: vereist, löscht Feuer |
| *Rankengriff* (Velthari, später) | Natur | 4 m um das Ziel: bewachsen, Ziel umrankt |
| *Astwerk* (Velthari, später) | Natur | 1 Haufen Äste vor dem Spieler |
| Wasserschlauch (Gegenstand) | Wasser | 3 m Kreis: löscht, macht nass |

## PvP (nur in PvP-Gebieten, E12)

- **Außerhalb der PvP-Gebiete** schadet ein Feuer, das ein Spieler legt, **nur Gegnern (Kreaturen)**,
  nie anderen Spielern. Auch Eis und Ranken behindern keine fremden Spieler. So kann niemand andere
  ärgern, indem er Questorte anzündet.
- **In PvP-Gebieten** wirken Zustände auf Spieler feindlicher Völker. Damit es fair bleibt:
  - Flächenschaden aus Umgebung höchstens 3 % des Lebens je Sekunde.
  - Kontrolle (eingefroren, umrankt) mit dem Schutz vor Dauerkontrolle (oben).
  - Burgschlachten: Mauern und Tore sind unbrennbar; brennbar sind nur Palisaden und Belagerungsgerät.
- **Völkergefühl:** Feuer gegen Frost ist der natürliche Gegensatz, Natur gegen Feuer ebenso. Das
  macht PvP lesbar, ohne dass ein Volk immer gewinnt (Zahlen gleichen sich aus).

## Dungeons und Raids

- Zustände gibt es auch in Dungeons, aber **nur auf markierten Flächen** (die Karte sagt, wo Gras
  brennen kann). Keine freie Ausbreitung durch den ganzen Dungeon.
- **Bossmechaniken mit Elementen** (Beispiele, kommen in die Bossdaten):
  - *Waldwächter* (Versunkene Pforte): Seine Splitterrinde lässt sich mit Feuer schneller brechen.
  - *Essenwächterin* (Tiefe Esse): „Gebundene Glut“ entzündet den Boden; Frost oder Erde löschen
    die Flächen und schaffen Platz.
  - *Herz des Netzes*: Vier Phasen, je ein Element. Die Gruppe muss mit dem Gegenelement antworten.
- **Rätsel:** Eisbrücke über einen Abgrundsee, Ranken verbrennen, die einen Gang versperren,
  Dampf, um an Wächtern vorbeizukommen.
- **Wichtig:** Jede Gruppe muss jeden Dungeon schaffen können, egal aus welchen Völkern und
  Klassen sie besteht. Elementlösungen sind **schneller oder leichter, nie Pflicht**. Für jedes Rätsel
  gibt es einen zweiten Weg (Hebel, Fackel, Wasserschlauch).

## Technik (Hinweis für mmorpg-01)

- **Server:** Je Gebiet ein dünn besetztes Raster (nur Felder mit Zustand werden gespeichert),
  Zustandsmaschine mit **Takt 1 s**. Ereignis an alle Clients in Sichtweite: Feld, neuer Zustand,
  Restzeit. Nach einem Neustart des Gebiets ist alles wieder normal (Zustände sind nicht dauerhaft).
- **Grundart der Felder:** wird beim Bauen der Karte erzeugt (aus Landschafts-Layern, Laub und
  Gebäuden), als Datei je Gebiet.
- **Client:** Niagara für Flammen, Rauch, Dampf, Funken; Material-Parameter (Raureif, Nässe,
  Verkohlung) über eine Maske, die das Raster abbildet; Geräusche je Zustand.
- **Grenzen** (oben) prüft der Server, nicht der Client.

## Schema-Wünsche (an mmorpg-01)

1. `abilities`: `element` (erde | feuer | frost | natur | wasser | keines) und optional
   `environment` { `apply`: brennt | vereist | nass | bewachsen | aeste | loeschen | ersticken,
   `shape`: kreis | kegel | ziel, `radius`, `chance` }.
2. `settings/elemente.json`: alle Zahlen dieser Seite (Dauern, Chancen, Grenzen), damit wir sie
   ohne Code ändern können.
3. `races`: `element` und `elementTraits` (Text plus Werte, z. B. `immuneTo: ["brennt"]`).
4. `dungeons.bosses[].mechanics[]`: optional `element`.
5. `items`: `use` mit Umgebungswirkung (Wasserschlauch, Feuerstein).

## Von Thomas entschieden (29.11.2026)

- **E43:** Spielerfeuer schadet anderen Spielern außerhalb der PvP-Gebiete nie. Lagerfeuer +10 %
  Erfahrung ohne Pause, jederzeit erneuerbar. Wasser wird später ein fünftes Element für eine Klasse.
- **E45:** Ezhari sind im Regen nicht schwächer.
