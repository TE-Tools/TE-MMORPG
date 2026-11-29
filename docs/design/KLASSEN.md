# Klassen im MVP: Krieger und Priester – Entwurf 1, 28.11.2026

> **Status:** Entwurf von mmorpg-2a (Quests & Story), noch nicht von Thomas bestätigt. Alle Namen
> sind Arbeitstitel, alle Zahlen erste Schätzungen und werden beim Spielen angepasst.
> Grundlage: E6 (Krieger und Priester), [docs/01](../01-Gesamtarchitektur.md) „Kampf und
> Fähigkeiten“, `content-data/classes/`. Gegenstände und Werte: [BEUTE.md](BEUTE.md).

## Ziel

Vier Spielweisen, die sich **wirklich unterschiedlich anfühlen**, nicht nur andere Zahlen:

| Spezialisierung | Rolle | Gefühl beim Spielen | Kernfrage in jedem Kampf |
|---|---|---|---|
| **Krieger – Schutz** | Tank | Fels in der Brandung. Wut kommt aus **eingesteckten** Schlägen. | Wann blocke ich, wann halte ich die Gegner zusammen? |
| **Krieger – Waffen** | Nahkampf | Wenige, schwere Schläge mit großem Zweihänder. | Spare ich Wut für den nächsten Tödlichen Stoß oder fürs Hinrichten am Ende? |
| **Priester – Heilung** | Heiler | Haushalten. Mana reicht nie für alles. | Heile ich günstig und langsam oder teuer und schnell? |
| **Priester – Zorn des Lichts** | Fernkampf | Lichtfunken aufbauen und in einem Strahl entladen. | Stehe ich still für den großen Zauber, oder muss ich laufen? |

## Kampf-Grundregeln

- **Zielauswahl (Tab-Targeting)** mit **Bewegung**: Sofortzauber und Nahkampfschläge gehen auch im
  Laufen. **Zauber mit Zauberzeit brechen ab, wenn man sich bewegt.** Das ist der Kern des
  Bewegungsspiels: Wer einer Gefahrenzone ausweichen muss, verliert seinen Zauber.
- **Globale Abklingzeit:** 1,5 Sekunden nach fast jeder Fähigkeit. Eile verkürzt sie bis auf 1,0 s.
- **Gefahrenzonen (Telegraphs):** Jede Fläche, die Schaden macht, wird **vorher am Boden angezeigt**
  (Form, Größe, Zeit bis zum Einschlag), egal ob vom Boss oder vom Spieler. Auch die Flächen der
  Spieler (z. B. *Kristallsäule*) sind für die eigene Gruppe sichtbar. Alle Gefahrenzonen sind
  Datensätze (`telegraph: true` bei den Bossmechaniken), damit Anhänger-NPCs später darauf
  reagieren können.
- **Unterbrechen:** Beide Klassen können unterbrechen. Das ist im Dungeon Pflicht
  (*Flüsternde Worte* bei Aldric).
- Der **Server entscheidet** über Treffer, Schaden, Wut und Mana. Der Client zeigt nur an und darf
  vorhersagen (Gameplay Ability System).

## Werte

Welche Werte es überhaupt gibt (gilt auch für die Gegenstände in [BEUTE.md](BEUTE.md)):

| Wert | Wer braucht ihn | Wirkung |
|---|---|---|
| **Stärke** | Krieger | Angriffskraft = 2 × Stärke. Erhöht allen Nahkampfschaden. |
| **Intellekt** | Priester | Zaubermacht = 1 × Intellekt. Erhöht Schaden und Heilung. Je Punkt +10 Mana. |
| **Ausdauer** | alle | Je Punkt +8 Leben. |
| **Rüstung** | alle | Mindert körperlichen Schaden. Platte viel, Stoff wenig. |
| **Wucht** | alle | Chance auf kritische Treffer und Heilungen (doppelte Wirkung). |
| **Eile** | alle | Schnellere Angriffe, kürzere Zauberzeiten und globale Abklingzeit. |
| **Standfestigkeit** | Tank | Chance zu blocken und zu parieren. Für alle anderen nutzlos, darum nur auf Tank-Ausrüstung. |
| **Willenskraft** | Priester | Mana-Erholung im Kampf. |

**Umrechnung der Nebenwerte (Wucht, Eile, Standfestigkeit):** Auf Stufe 10 bringt 1 Punkt
0,5 %. Mit jeder Stufe braucht man etwas mehr Punkte für dasselbe Prozent, damit Werte nicht
ausufern. Grundwert ohne Ausrüstung: 5 % Wucht, 0 % Eile, Krieger 5 % Blocken und 5 % Parieren.

### Grundwerte ohne Ausrüstung

| Stufe | Krieger: Grundleben | Stärke | Ausdauer | → Leben | Priester: Grundleben | Intellekt | Ausdauer | → Leben | Mana |
|---|---|---|---|---|---|---|---|---|---|
| 1 | 100 | 20 | 10 | 180 | 80 | 20 | 8 | 144 | 450 |
| 5 | 220 | 30 | 18 | 364 | 170 | 30 | 14 | 282 | 550 |
| 10 | 400 | 45 | 28 | 624 | 300 | 45 | 22 | 476 | 700 |

Leben = Grundleben + 8 × Ausdauer. Mana = 250 + 10 × Intellekt. Mit der Ausrüstung aus dem
Dungeon hat ein Schutzkrieger auf Stufe 10 etwa 900 Leben, ein Priester etwa 700 Leben und
1.000 Mana.

### Wut (Krieger)

- 0 bis 100. Startet bei 0. Außerhalb des Kampfes sinkt sie nach 5 Sekunden um 2 pro Sekunde.
- **Schutz:** Wut kommt vor allem aus **eingesteckten Treffern** (+4 je Treffer, +6 bei einem
  Block) und aus *Schildschlag*. Der Tank hat also genau dann Wut, wenn er angegriffen wird.
- **Waffen:** Wut kommt aus **eigenen Treffern** (+12 je automatischem Schlag mit einer langsamen
  Zweihandwaffe, +6 extra bei kritischen Treffern). Schneller schlagen heißt mehr Wut.
- *Ansturm* gibt beiden 15 Wut für den Einstieg.

### Mana (Priester)

- Im Kampf erholen sich 1 % des Höchstwerts je 2 Sekunden, plus Willenskraft.
- **5-Sekunden-Regel:** Wer 5 Sekunden lang nichts wirkt, erholt sich dreimal so schnell. Das
  belohnt kluges Pausieren.
- Kosten stehen in % des Grundmanas (bei Stufe 10: 1 % = 7 Mana), so stimmen sie auf jeder Stufe.
- **Zorn des Lichts** hat zusätzlich **Lichtfunken** (0 bis 3): Bestimmte Zauber erzeugen sie,
  *Strahl des Urteils* verbraucht alle drei. Außerhalb des Kampfes verfliegen sie nach 10 Sekunden.

### Bedrohung (Aggro)

- 1 Schaden = 1 Bedrohung. Heilung = 0,5 Bedrohung, verteilt auf alle Gegner im Kampf.
- **Schutzhaltung** (Schutz, dauerhaft): Bedrohung × 3, 10 % weniger erlittener Schaden.
- Ein Gegner wechselt das Ziel erst, wenn jemand **110 %** (Nahkampf) bzw. **130 %** (Fernkampf)
  der Bedrohung des aktuellen Ziels hat. Das gibt dem Tank Luft.
- *Spott* setzt die eigene Bedrohung auf den Höchstwert plus 10 % und zwingt den Gegner 3 Sekunden
  auf den Tank.
- **Gegenprobe:** Ein Schutzkrieger macht etwa 60 % des Schadens eines Waffenkriegers, erzeugt mit
  ×3 also rund 1,8-mal so viel Bedrohung. Auch ein gut ausgerüsteter Schadensspieler zieht die
  Gegner nicht ab, solange der Tank seine Fähigkeiten nutzt.

## Bauvorlage: die ersten drei Fähigkeiten (Krieger, Element Erde, 29.11.2026)

> Für mmorpg-01 zum Programmieren. Der Krieger ist die erste Klasse der Menschen (Erde, E31).
> Alle drei gibt es ab **Stufe 1**, in beiden Spezialisierungen. Element-Regeln: [ELEMENTE.md](ELEMENTE.md).

**Grundlagen für die Zahlen (Stufe 1):**
- **Waffenschaden** = Wurf der Waffe (min–max) + Angriffskraft × 0,1. Angriffskraft = 2 × Stärke.
  Krieger Stufe 1: Stärke 20 → Angriffskraft 40 → +4. Mit dem Startschwert (5–9) sind das **9–13**.
- **Wut** 0–100, startet bei 0, sinkt außerhalb des Kampfes nach 5 s um 2 je Sekunde.
- **Globale Abklingzeit** 1,5 s nach jeder der drei Fähigkeiten.
- **Gegner zum Testen:** ein Wolf der Stufe 1 hat etwa 60 Leben (5–6 Treffer).
- Der Server prüft Reichweite, Sichtlinie (außer bei *Erdstoß*), Kosten und Abklingzeit.

| | **1 · Felsenhieb** | **2 · Ansturm** | **3 · Erdstoß** |
|---|---|---|---|
| ID | `felsenhieb` | `ansturm` | `erdstoss` |
| Taste | 1 | 2 | 3 |
| Art | Nahkampfangriff | Spurt auf ein Ziel | Fläche um den Krieger |
| Ziel | Gegner (vorn, ausgewählt) | Gegner (ausgewählt) | alle Gegner im Kreis um sich selbst |
| Kosten | keine, **erzeugt +10 Wut** | keine, **erzeugt +15 Wut** | **20 Wut** |
| Abklingzeit | keine (nur 1,5 s global) | 15 s | 8 s |
| Reichweite | 3 m (Server erlaubt 4 m wegen Verzögerung) | 8–25 m, Ziel muss auf dem Boden erreichbar sein | Kreis 6 m um den Krieger |
| Zauberzeit | sofort, im Laufen möglich | sofort | sofort, Krieger bleibt 0,6 s stehen |
| Wirkung | **100 % Waffenschaden + 3** (Stufe 1: 12–16) | Krieger rennt mit 25 m/s zum Ziel (höchstens 1 s), am Ziel **betäubt 1 s** | **60 % Waffenschaden** an allen Gegnern im Kreis (höchstens 8), **verlangsamt um 30 % für 4 s** |
| Bedrohung | normal | normal | ×1,5 (hilft beim Halten mehrerer Gegner) |
| Element | Erde | Erde | Erde |
| Umgebung (E32) | Trifft er einen **vereisten** Gegner, bricht das Eis (Zusatzschaden +20 %) | Am Ankunftsort Staubwolke: Feuer im Umkreis 2 m **erstickt** | Im Kreis 6 m: Feuer **erstickt**, Eis **zerbricht**, nasser Boden wird **Schlamm** (20 s, −30 % Laufen) |
| Sichtbarer Effekt | Schlag von oben, kleine Steinsplitter und Staub beim Treffer | Staubspur hinter dem Krieger, Bodenriss am Ziel | Schwert wird in den Boden gerammt: Ring aus Erde und Steinen hebt sich kurz (0,5 s), Staubwelle, **Gefahrenzone** am Boden für Gegner sichtbar |
| Ton | dumpfer Aufschlag, Steinknirschen | Laufgeräusch, Aufprall | tiefes Grollen, Steine rieseln |
| Fehlermeldungen | „Zu weit entfernt“, „Kein Ziel“ | „Zu nah“, „Zu weit entfernt“, „Weg versperrt“ | „Nicht genug Wut“ |

**Wie sie zusammenspielen:** *Ansturm* eröffnet den Kampf und gibt 15 Wut, dazu einmal *Felsenhieb*
(+10) → genug Wut für *Erdstoß*. Danach *Felsenhieb*, bis *Erdstoß* wieder bereit ist. Bei mehreren
Gegnern bremst *Erdstoß* alle, damit der Krieger nicht umzingelt wird.

### Benötigte Animationen

Die Bewegungs-Animationen des Game Animation Sample reichen für das Laufen. Dazu kommen:

| Fähigkeit | Animation | Länge | Hinweis |
|---|---|---|---|
| Felsenhieb | **Einhändiger Schlag** von schräg oben (rechts nach links unten) | 0,6–0,8 s, Treffer bei ca. 0,35 s | Nur Oberkörper (Montage mit Slot „UpperBody“), damit man dabei laufen kann; besser 2 Varianten im Wechsel |
| Ansturm | **Sprint** (schneller abgespielter Lauf reicht vorerst) + **Aufprall/Abbremsen** mit Schulterstoß | Aufprall 0,4 s | Ganzkörper; Root Motion nicht nötig, der Server bewegt die Figur |
| Erdstoß | **Schwert mit beiden Händen in den Boden rammen** (ausholen, Stoß, aufrichten) | 1,0 s, Einschlag bei ca. 0,5 s | Ganzkörper, Figur steht 0,6 s still |
| alle | **Treffer-Reaktion** und **Betäubt** (für Gegner, mindestens für den Wolf) | 0,3 s / Schleife | Ohne sie wirkt der Kampf leblos |

Bis echte Animationen da sind, reichen Platzhalter: eine kurze Drehung des Oberkörpers für den
Schlag, eine schnellere Laufschleife für *Ansturm* und ein Ducken für *Erdstoß*. Kostenlose Quellen
mit Spiel-Lizenz (z. B. CC0-Pakete) bitte vorher auf die Lizenz prüfen (Budget 0 €).

## Krieger

Rüstung: Platte. Beide Spezialisierungen teilen sich einige Grundfähigkeiten (in den Tabellen
mit „beide“ markiert).

### Schutz (Tank)

| Fähigkeit | Stufe | Kosten | Abklingzeit | Wirkung | Rolle in der Gruppe |
|---|---|---|---|---|---|
| **Schutzhaltung** | 1 | – | – | Dauerhaft: Bedrohung × 3, −10 % erlittener Schaden. Braucht Schild. | Grundlage fürs Tanken |
| **Schildschlag** | 1 | 0 Wut | 6 s | 80 % Waffenschaden, **+12 Wut**, hohe Zusatzbedrohung. | Hauptschlag, Wut-Quelle |
| **Ansturm** (beide) | 2 | 0 Wut | 15 s | Stürmt auf ein Ziel (8–25 m), betäubt 1 s, +15 Wut. | Schnell beim Gegner sein, Kampf eröffnen |
| **Spott** | 3 | 0 Wut | 8 s | Zwingt ein Ziel 3 s auf den Krieger, Bedrohung auf Höchstwert + 10 %. | Gegner vom Heiler wegholen |
| **Donnerstampfer** | 4 | 20 Wut | 6 s | Schaden an allen Gegnern in 8 m, Bedrohung, Angriffstempo der Getroffenen −20 % für 10 s. | Mehrere Gegner halten, Gruppenschaden mindern |
| **Schildblock** | 5 | 25 Wut | 2 Ladungen, je 12 s | 6 s lang wird **jeder** Nahkampftreffer geblockt (−40 % Schaden). | Aktive Abwehr, Heiler entlasten |
| **Kehlschlag** (beide) | 6 | 10 Wut | 15 s | Unterbricht einen Zauber, diese Zauberart ist 3 s gesperrt. | Gefährliche Zauber stoppen |
| **Rache** | 7 | 10 Wut | 3 s | Nur nach Block oder Parieren: 120 % Waffenschaden, viel Bedrohung. | Belohnt gutes Blocken |
| **Herausforderungsruf** | 8 | 0 Wut | 2 min | Spott auf alle Gegner in 10 m. | Notfall, wenn alles auf die Gruppe geht |
| **Letztes Bollwerk** | 10 | 0 Wut | 3 min | 15 s lang +30 % maximale Leben. | Notfall-Abwehr bei Bossspitzen |

**Spielablauf:** *Ansturm* hinein, *Donnerstampfer* auf die Gruppe, *Schildschlag* sobald bereit,
die Wut aus eingesteckten Treffern für *Schildblock* nutzen, wenn ein starker Schlag kommt (bei
*Splitterrinde* des Waldwächters), Überschuss in *Rache* stecken.

### Waffen (Nahkampf)

| Fähigkeit | Stufe | Kosten | Abklingzeit | Wirkung | Rolle in der Gruppe |
|---|---|---|---|---|---|
| **Kampfhaltung** | 1 | – | – | Dauerhaft: +10 % Schaden, Wut aus eigenen Treffern. Braucht Zweihandwaffe. | Grundlage |
| **Tödlicher Stoß** | 1 | 30 Wut | 6 s | 180 % Waffenschaden, das Ziel erhält 8 s lang −25 % Heilung. | Hauptschlag; schwächt heilende Gegner |
| **Ansturm** (beide) | 2 | 0 Wut | 15 s | wie oben | Schnell zum Ziel |
| **Kniesehne** | 3 | 10 Wut | – | Verlangsamt das Ziel 10 s um 50 %. | Fliehende oder Läufer stoppen |
| **Wirbelwind** | 4 | 30 Wut | 8 s | 100 % Waffenschaden an allen Gegnern in 8 m. | Gruppen von Gegnern (Risskriecher-Flut) |
| **Kehlschlag** (beide) | 6 | 10 Wut | 15 s | wie oben | Unterbrechen |
| **Hinrichten** | 7 | 20–50 Wut | – | Nur bei Zielen unter 20 % Leben. Verbraucht bis zu 50 Wut, Schaden steigt mit der Wut. | Abschluss, spannende Endphase |
| **Schlachtrausch** | 8 | 0 Wut | 2 min | 12 s lang +20 % Schaden und +5 Wut je Sekunde. | Großer Schadensmoment (z. B. Phase bei 30 %) |
| **Zweiter Atem** | 10 | 0 Wut | 2 min | Heilt 30 % des Lebens über 10 s. | Selbstständig überleben, Heiler entlasten |

**Spielablauf:** Wut über die langsamen, harten Schläge aufbauen, *Tödlicher Stoß* bei jeder
Gelegenheit, bei mehreren Gegnern *Wirbelwind*. Ab 20 % Leben des Bosses Wut sammeln für
*Hinrichten*. *Schlachtrausch* für den Moment aufheben, in dem der Boss verwundbar ist.

## Priester

Rüstung: Stoff. Beide Spezialisierungen teilen sich einige Grundfähigkeiten.

### Heilung (Heiler)

| Fähigkeit | Stufe | Kosten | Zauberzeit / Abklingzeit | Wirkung | Rolle in der Gruppe |
|---|---|---|---|---|---|
| **Lichtschlag** (beide) | 1 | 3 % | 1,5 s / – | 100 % Zaubermacht Lichtschaden. | Allein leveln |
| **Linderndes Licht** | 1 | 4 % | 2,5 s / – | Heilt 220 % Zaubermacht. **Günstig, aber langsam.** | Grundheilung, Mana sparen |
| **Erneuerung** | 2 | 5 % | sofort / – | Heilt 180 % Zaubermacht über 12 s. **Im Laufen wirkbar.** | Heilen beim Ausweichen |
| **Rasches Licht** | 3 | 9 % | 1,5 s / – | Heilt 200 % Zaubermacht. **Schnell, aber teuer.** | Notfall |
| **Lichtschild** (beide) | 4 | 6 % | sofort / 6 s | Absorbiert 250 % Zaubermacht Schaden für 15 s. Dasselbe Ziel 15 s lang nicht erneut. | Schaden vorher abfangen (vor *Pfortenblitz*) |
| **Läuterung** | 5 | 4 % | sofort / 8 s | Entfernt einen magischen Effekt oder eine Krankheit von einem Verbündeten. | Schwächungen von Bossen entfernen |
| **Gebetskreis** | 6 | 12 % | 2,0 s / 10 s | Heilt bis zu 5 Verbündete im Umkreis von 10 m um das Ziel, je 120 % Zaubermacht. | Gruppenheilung (*Risswellen*) |
| **Lichtschritt** (beide) | 7 | 2 % | sofort / 30 s | Kurzer Sprung 10 m nach vorn. | Schnell aus Gefahrenzonen |
| **Stille Andacht** | 10 | – | 6 s kanalisiert / 3 min | Stellt 40 % Mana wieder her. Bricht ab, wenn man sich bewegt. | Lange Bosskämpfe durchhalten |

**Spielablauf:** *Erneuerung* auf den Tank, *Linderndes Licht* als Grundheilung, *Lichtschild* vor
bekannten starken Treffern, *Rasches Licht* nur im Notfall. Der Heiler muss den Kampf lesen:
Wer zu viel *Rasches Licht* benutzt, hat im letzten Drittel kein Mana mehr.

### Zorn des Lichts (Fernkampf)

| Fähigkeit | Stufe | Kosten | Zauberzeit / Abklingzeit | Wirkung | Rolle in der Gruppe |
|---|---|---|---|---|---|
| **Lichtschlag** (beide) | 1 | 3 % | 1,5 s / – | 100 % Zaubermacht, **+1 Funke**. | Grundzauber, Funken aufbauen |
| **Splitterwort** | 2 | 4 % | sofort / – | 150 % Zaubermacht über 18 s. Jeder Schadenstick hat 10 % Chance auf +1 Funke. **Im Laufen wirkbar.** | Schaden beim Laufen |
| **Lichtlanze** | 3 | 6 % | 2,5 s / 8 s | 250 % Zaubermacht, **+2 Funken**. | Großer Zauber, Stillstehen nötig |
| **Lichtschild** (beide) | 4 | 6 % | sofort / 6 s | wie oben | Sich selbst oder andere schützen |
| **Strahl des Urteils** | 5 | 3 Funken | sofort / – | 320 % Zaubermacht. | Entladung, auch im Laufen |
| **Gebot des Schweigens** | 6 | 3 % | sofort / 20 s | Unterbricht einen Zauber auf 30 m. | Unterbrechen aus der Ferne |
| **Lichtschritt** (beide) | 7 | 2 % | sofort / 30 s | wie oben | Ausweichen |
| **Kristallsäule** | 8 | 8 % | sofort / 12 s | Markiert einen Kreis (8 m), nach 1 s brechen Kristalle aus dem Boden: 150 % Zaubermacht an allen Gegnern darin. **Eigener Telegraph**, für die Gruppe sichtbar. | Gruppen von Gegnern |
| **Sternenzorn** | 10 | – | sofort / 2 min | 15 s lang erzeugen alle Zauber doppelt so viele Funken. | Großer Schadensmoment |

**Spielablauf:** *Splitterwort* auf das Ziel, mit *Lichtschlag* und *Lichtlanze* Funken bauen,
bei 3 Funken *Strahl des Urteils*. Der Reiz: *Lichtlanze* ist stark, aber man muss stillstehen.
Kommt eine Gefahrenzone, lieber *Strahl des Urteils* im Laufen entladen.

## Fähigkeitenleiste je Spezialisierung (E34, 29.11.2026)

> **E34 (Thomas):** bis etwa **16 Fähigkeiten** je Klasse, davon **6–8 für den Kampf**, **2–4 für
> Berufe**, der Rest Stärkungen und Sonstiges. Beim Heiler zählen Heilzauber als Kampffähigkeiten.
> **Element der Menschen ist Erde (E31).** Deshalb heißen drei Priesterzauber jetzt anders:
> *Flammende Säule* → **Kristallsäule**, *Sengendes Wort* → **Splitterwort**, *Zornesglut* →
> **Sternenzorn**. Die Lichtmagie der Priester von Aldren kommt aus den Kristallen der Sternwacht.

**Passen Krieger und Priester zu den Menschen (Erde)?** Ja, mit kleinen Änderungen:
- **Krieger:** passt sehr gut. Stein, Staub und Schwere sind Kern des Kriegers: *Felsenhieb*,
  *Erdstoß*, *Steinwurf*. Rolle und Wut bleiben.
- **Priester:** passt, wenn sein Licht aus **Kristall und Stein** kommt statt aus Feuer. Heilung,
  Schilde und Kristallsäule wirken wie Edelsteine, die Licht sammeln. Der Name „Priester“ bleibt.
- Später für die Menschen: **Paladin** (Steinwächter mit Hammer) und **Magier** (Kristallmagie).

Neue Fähigkeiten (Daten in `content-data/abilities`): *Steinwurf*, *Schlachtruf*, *Erdgespür*,
*Felsbrecher*, *Funkenschlag* (Krieger); *Segen des Steins*, *Ruf zurück*, *Steinschwere*,
*Kräuterblick*, *Segen der Ernte*, *Ruhe am Feuer* (Priester).

### Krieger – Schutz (16)
| Bereich | Fähigkeiten |
|---|---|
| Kampf (7) | Felsenhieb (1), Ansturm (1), Erdstoß (1, ab Stufe 4 ersetzt durch **Donnerstampfer** auf derselben Taste), Schildschlag (1), Steinwurf (4), Kehlschlag (6), Rache (7) |
| Stärkung und Sonstiges (6) | Schutzhaltung (1), Spott (3), Schildblock (5), Herausforderungsruf (8), Letztes Bollwerk (10), Schlachtruf (12) |
| Berufe (3) | Funkenschlag (3, Lagerfeuer), Erdgespür (5, Bergbau), Felsbrecher (8, Bergbau) |

### Krieger – Waffen (16)
| Bereich | Fähigkeiten |
|---|---|
| Kampf (8) | Felsenhieb (1), Ansturm (1), Erdstoß (1), Tödlicher Stoß (1), Steinwurf (4), Wirbelwind (4), Kehlschlag (6), Hinrichten (7) |
| Stärkung und Sonstiges (5) | Kampfhaltung (1), Kniesehne (3), Schlachtrausch (8), Zweiter Atem (10), Schlachtruf (12) |
| Berufe (3) | Funkenschlag (3), Erdgespür (5), Felsbrecher (8) |

### Priester – Heilung (16)
| Bereich | Fähigkeiten |
|---|---|
| Kampf (8) | Lichtschlag (1), Linderndes Licht (1), Erneuerung (2), Rasches Licht (3), Lichtschild (4), Läuterung (5), Gebetskreis (6), Steinschwere (6) |
| Stärkung und Sonstiges (5) | Lichtschritt (7), Stille Andacht (10), Ruf zurück (10), Segen des Steins (12), Gebot des Schweigens (später auch für Heilung, Stufe 14) |
| Berufe (3) | Kräuterblick (5, Kräuterkunde), Segen der Ernte (8, Sammeln), Ruhe am Feuer (15, Lagerfeuer) |

### Priester – Zorn des Lichts (16)
| Bereich | Fähigkeiten |
|---|---|
| Kampf (8) | Lichtschlag (1), Splitterwort (2), Lichtlanze (3), Strahl des Urteils (5), Gebot des Schweigens (6), Steinschwere (6), Kristallsäule (8), Sternenzorn (10) |
| Stärkung und Sonstiges (5) | Lichtschild (4), Lichtschritt (7), Ruf zurück (10), Segen des Steins (12), Stille Andacht (10) |
| Berufe (3) | Kräuterblick (5), Segen der Ernte (8), Ruhe am Feuer (15) |

**Leiste:** Tasten 1–8 für Kampf, Shift+1–5 (oder eine zweite Leiste) für Stärkungen, Berufe auf
einer eigenen kleinen Leiste neben der Karte. So bleibt die Hauptleiste übersichtlich.

**Andere Völker (später):** Dieselben Grundklassen, aber mit dem Element des Volkes (Vorschlag,
Rückfrage an Thomas in STORY.md): Der Krieger der Ezhari hat statt *Erdstoß* einen *Glutstoß*, der
Gras entzündet; der Krieger der Rhimen einen *Froststoß*, der den Boden vereist; der Borkenhüter
der Velthari einen *Wurzelstoß*, der Gegner festhält. Zahlen und Rolle bleiben gleich.

## Vier Rollen in jedem Element (E47, 29.11.2026)

> **E47 (Thomas):** Jedes Volk muss in seinem Element **immer alle vier Rollen** haben: Tank, Heiler,
> Fernkampf, Nahkampf. Zusammen mit **E40** (jedes Volk kann jede Klasse spielen, das Element kommt
> vom Volk) ist das mit den beiden MVP-Klassen schon erfüllt: Der Krieger deckt Tank und Nahkampf
> ab, der Priester Heiler und Fernkampf. Jede neue Klasse muss ebenfalls in allen vier Elementen
> spielbar sein.

| Rolle | Klasse / Spezialisierung | Erde (Menschen) | Feuer (Ezhari) | Frost (Rhimen) | Natur (Velthari) |
|---|---|---|---|---|---|
| **Tank** | Krieger – Schutz | Steinwall | Glutwall | Eiswall | Borkenwall |
| **Nahkampf** | Krieger – Waffen | Felsklinge | Flammenklinge | Frostklinge | Dornenklinge |
| **Heiler** | Priester – Heilung | Kristallheiler | Herdheiler | Eisweber | Wurzelheiler |
| **Fernkampf** | Priester – Zorn des Lichts | Kristallrufer | Glutrufer | Reifrufer | Rankenrufer |

Die Namen sind **Beinamen** (für Anzeige, Titel und Gruppensuche), keine eigenen Klassen. Mechanik,
Zahlen und Rolle bleiben in allen vier Elementen gleich, damit kein Volk stärker ist. Was sich
ändert: Name, Aussehen, Ton und die **Umgebungswirkung** nach [ELEMENTE.md](ELEMENTE.md).

### Fähigkeiten mit Element-Fassung

Nur Fähigkeiten, die sichtbar ein Element tragen, bekommen vier Fassungen. Alle anderen (z. B.
*Spott*, *Kehlschlag*, *Hinrichten*, *Linderndes Licht*) heißen überall gleich und sehen nur etwas
anders aus.

| Grundfähigkeit | Erde | Feuer | Frost | Natur |
|---|---|---|---|---|
| Felsenhieb | Felsenhieb: bricht Eis | **Glutschlag**: entzündet Gras am Ziel (10 %) | **Frosthieb**: Ziel 3 s unterkühlt | **Dornenhieb**: 3 s Blutung durch Dornen |
| Ansturm | Staubspur, erstickt Feuer am Ziel | Feuerspur (Gras brennt kurz) | Eisspur (vereist 5 s) | Laubspur, Ziel kurz umrankt (0,5 s) |
| Erdstoß | Erdstoß: erstickt Feuer, bricht Eis, Schlamm | **Glutstoß**: Boden brennt 6 s | **Froststoß**: Boden vereist, löscht Feuer | **Wurzelstoß**: bewachsen, Gegner 1 s umrankt |
| Steinwurf | Stein | **Glutbrocken** | **Eisbrocken** | **Dornenzapfen** |
| Kristallsäule | Kristalle, ersticken Feuer | **Flammensäule**: entzündet Gras | **Eissäule**: vereist, löscht | **Dornensäule**: bewachsen |
| Splitterwort | Kristallsplitter | **Glutwort** (brennend) | **Reifwort** (unterkühlt) | **Sporenwort** (Gift) |
| Lichtschild | Kristallschild | **Glutschild** | **Eisschild** | **Rindenschild** |
| Steinschwere | Verlangsamt, Schlamm auf Nässe | **Aschewolke**: verlangsamt, Sicht −20 % | **Kälte**: verlangsamt, auf Nässe eingefroren | **Ranken**: verlangsamt, Gegner 1 s umrankt |
| Funkenschlag (Beruf) | Stahl auf Stein | eigene Glut, ohne Werkzeug | Feuerstein nötig (Händler) | Reibholz aus Ästen |

**Ausgleich:** Die Zusatzwirkungen sind klein und gleich viel wert (etwa 5 % Schaden oder eine
kurze Behinderung). Sie sollen den Unterschied zeigen, nicht entscheiden, wer gewinnt.

**Schema-Wunsch (an die Technik):** `abilities.variants`: { erde | feuer | frost | natur: { name,
description, environment } }. Welche Fassung gilt, ergibt sich aus `races.element`.

## Wie sich die Klassen unterscheiden (Kurzprüfung)

- **Ressource:** Schutz bekommt Wut, wenn er geschlagen wird, Waffen, wenn er selbst schlägt.
  Heilung muss Mana einteilen, Zorn spielt mit Funken.
- **Bewegung:** Krieger sind im Nahkampf immer beweglich (Sofortschläge). Priester müssen
  entscheiden, wann sie stillstehen (Zauberzeit) und wann sie laufen (Sofortzauber, *Lichtschritt*).
- **Gruppenaufgaben:** Jede Spezialisierung hat eine eigene Pflicht im Dungeon: Schutz hält und
  blockt, Waffen unterbricht und richtet hin, Heilung entfernt Schwächungen und schützt vor,
  Zorn unterbricht aus der Ferne und räumt Gegnergruppen ab.

## Ausblick: Talente ab Stufe 10 (nur Konzept)

- **Ab Stufe 10 alle 5 Stufen eine Talentreihe** (10, 15, 20 … 60 = 11 Reihen). In jeder Reihe
  **eine von drei** Möglichkeiten. Jede Möglichkeit **verändert, wie man spielt**, und erhöht nicht
  nur Zahlen.
- **Umstellen kostenlos** in jeder Stadt und vor jedem Dungeon, damit man ausprobieren kann.
- Die drei Möglichkeiten einer Reihe haben immer dieselbe Art von Frage:
  Allein spielen, Gruppe oder Boss?
- Beispiele für die erste Reihe (Stufe 10):

| Spezialisierung | Möglichkeit A | Möglichkeit B | Möglichkeit C |
|---|---|---|---|
| Schutz | *Schildmauer:* Schildblock hat 3 Ladungen. | *Vergeltung:* Rache trifft bis zu 3 Gegner. | *Wacht:* Spott auf einen Verbündeten lenkt 30 % seines Schadens 6 s lang auf dich. |
| Waffen | *Blutgier:* Tödlicher Stoß heilt dich um 5 % deines Lebens. | *Schwungkraft:* Wirbelwind kostet nach einem Tödlichen Stoß nur die Hälfte. | *Henker:* Hinrichten geht schon ab 30 % Leben. |
| Heilung | *Fürsorge:* Erneuerung springt beim Ablaufen auf einen verletzten Verbündeten über. | *Andacht:* Linderndes Licht senkt die Kosten deines nächsten Rasches Licht um 50 %. | *Schutzpatron:* Lichtschild hat keine 15-s-Sperre mehr auf demselben Ziel, kostet aber mehr. |
| Zorn des Lichts | *Lichtfluss:* Lichtlanze kann im Laufen gewirkt werden, macht dann aber 30 % weniger. | *Gleißen:* Strahl des Urteils trifft auch 2 Gegner neben dem Ziel. | *Glut:* Splitterwort springt beim Tod des Ziels auf den nächsten Gegner über. |

- Später kommen je Volk Unterschiede hinzu (z. B. Priester der Velthari als Naturkult, siehe
  STORY.md). Die Grundfähigkeiten bleiben gleich, Aussehen und Name der Zauber ändern sich.

## Für die Daten (Hinweis an mmorpg-01)

Die Tabellen sind so aufgebaut, dass jede Zeile ein Datensatz werden kann: `id`, `name`, `class`,
`spec` (oder „beide“), `level`, `cost` (`{ resource, amount }`, Mana in % des Grundmanas, Funken
als eigene Ressource), `castTime`, `cooldown`, `charges`, `movable` (im Laufen wirkbar),
`requires` (z. B. „nach Block“, „Ziel unter 20 %“), `telegraph` (für *Kristallsäule*) und
`effects`.
