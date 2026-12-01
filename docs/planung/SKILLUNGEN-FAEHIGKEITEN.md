# Fähigkeiten der vier Skillungen, Volksfähigkeiten, Talentbaum, Ausrüstung und Animationen

**Von PC 1, 01.12.2026. Status: Grundsätze von Thomas bestätigt (E65, E66). Die Zahlen sind Startwerte und lassen sich als Daten ändern.**

Auftrag von Thomas:
- Skills je **4 Angriff, 2 Abwehr, 2 Macht** (Macht verstärkt Angriff und/oder Abwehr) als Anfang.
- **Volksfähigkeiten** der fünf Völker, die **alle Skillungen** haben.
- Die passenden **Gegenstände**.
- **Alle Animationen**, die es braucht, gründlich durchdacht.
- Einen **Talentbaum**, der die Fähigkeiten verstärkt.

Antworten von Thomas (01.12.):
- „Je Klasse 4 Skillungen Tank, Nahkampf, Fernkampf, Heiler. Man kann immer wieder tauschen. Um die Skillungen komplett zu haben, Quests machen, um den Skillbaum freizuspielen.“
- **Keine festen Klassen.**
- **Eine Skillung frei, der Rest per Quest.**
- Fähigkeiten „vom Prinzip je Volk gleich, nur andere Animationen“.
- Volksfähigkeiten für die fünf Völker.
- Talentbaum wie besprochen.

Grundlage: [design/KLASSEN.md](../design/KLASSEN.md) (Zahlen, Wut, Mana, Funken, Bedrohung), E34, E40, E47, E51–E53, E59, E61.
**Vorhandene Fähigkeiten werden weiterverwendet** (Kennungen aus `content-data/abilities/`).

---

## 1. Keine Klassen – vier Skillungen für jeden Charakter (E65)

- **Jeder Charakter kann alle vier Skillungen** spielen: **Tank, Nahkampf, Fernkampf, Heiler**. Es gibt keine Klassenwahl mehr.
- **Das Volk bestimmt das Element:** Namen, Aussehen, Animationen und Umgebungswirkung der Fähigkeiten. **Die Zahlen sind in allen Völkern gleich.**
- **Bei der Erstellung** wählt man Volk, Aussehen, Name und die **erste Skillung**. Sie ist sofort spielbar, ihre 8 Fähigkeiten kommen nach und nach mit den Stufen.
- **Freispielen (E66):**
  - Die drei anderen Skillungen spielt man mit je einer **Questreihe** frei. Sie beginnt beim **Lehrer** der Skillung in der Hauptstadt des Volkes. Lehrer gibt es schon in den Daten (Rolle `lehrer`, 20 Figuren).
  - Die Questreihe startet **ab Stufe 5** und hat 3–5 Quests. Sie bringt Schritt für Schritt bei, wie die Rolle in der Gruppe funktioniert, zum Beispiel als Tank „Halte drei Gegner von der Heilerin fern“.
  - **Der Talentbaum** einer Skillung öffnet sich mit einer kurzen Lehrer-Quest **ab Stufe 10**. Für weitere Skillungen ist er Teil ihrer Questreihe.
- **Wechseln:** jederzeit **außerhalb des Kampfes**, 5 Sekunden Zauberzeit, nicht in Dungeons während eines Bosskampfes. Je Skillung werden gespeichert:
  - eigene **Aktionsleiste**
  - eigene **Talentpunkte**
  - eigener **Ausrüstungssatz** (wird beim Wechsel automatisch angelegt, wenn die Teile in den Taschen sind)
- **Stufe und Erfahrung** gehören dem Charakter, nicht der Skillung. Wer mit dem Tank Stufe 20 erreicht, ist auch als Heiler Stufe 20.

**Namen je Element** (E47, nur Anzeige):

| Skillung | Erde (Menschen) | Feuer (Ezhari) | Luft (Aeren) | Natur (Velthari) | Wasser (Nerai) |
|---|---|---|---|---|---|
| Tank | Steinwall | Glutwall | Sturmwall | Borkenwall | Gezeitenwächter |
| Nahkampf | Felsklinge | Flammenklinge | Sturmklinge | Dornenklinge | Wellenklinge |
| Fernkampf (Magier, E59) | Kristallrufer | Glutrufer | Sturmrufer | Rankenrufer | Flutrufer |
| Heiler | Kristallheiler | Herdheiler | Hauchheiler | Wurzelheiler | Quellheiler |

| Skillung | Ressource | Waffe | Rüstung | Hauptwerte |
|---|---|---|---|---|
| Tank | Wut aus **eingesteckten** Treffern | Einhandwaffe + **Schild** | Platte | Ausdauer, Standfestigkeit |
| Nahkampf | Wut aus **eigenen** Treffern | **Zweihandwaffe** | Platte | Stärke, Wucht |
| Fernkampf | Mana + **Funken** | Stab, oder Zauberstab + Fokus | Stoff | Intellekt, Eile |
| Heiler | Mana | Stab, oder Kolben + Fokus | Stoff | Intellekt, Willenskraft |

Jede Skillung hat zusätzlich **2 Werkzeuge**, die jede Gruppe braucht: Bewegung, und Spott oder Unterbrechen. Diese zählen nicht zu den 8.

---

## 2. Fähigkeiten je Skillung (4 Angriff · 2 Abwehr · 2 Macht)

Namen in der **Erde-Fassung**. Andere Elemente siehe Teil 3. „WS“ = Waffenschaden, „ZM“ = Zaubermacht.

### Tank – Wächter
| Art | Fähigkeit | Stufe | Kosten | Abkl. | Wirkung | Animation |
|---|---|---|---|---|---|---|
| Angriff | **Felsenhieb** `felsenhieb` | 1 | – | – | 100 % WS, **+10 Wut** | Einhand-Hieb schräg (nur Oberkörper) |
| Angriff | **Schildschlag** `schildschlag` | 2 | – | 6 s | 80 % WS, **+12 Wut**, Bedrohung ×3 | Schildstoß nach vorn |
| Angriff | **Donnerstampfer** `donnerstampfer` | 4 | 20 Wut | 6 s | 60 % WS an allen in 8 m, Angriffstempo −20 % für 10 s | Stampfen, Schild in den Boden |
| Angriff | **Rache** `rache` | 7 | 10 Wut | 3 s | Nur nach Block/Parieren: 120 % WS, viel Bedrohung | Konter: Schild weg, Hieb |
| Abwehr | **Schildblock** `schildblock` | 5 | 25 Wut | 2 × 12 s | 6 s lang jeder Nahkampftreffer geblockt (−40 %) | Schild hoch (Haltung, Schleife) |
| Abwehr | **Letztes Bollwerk** `letztes-bollwerk` | 10 | – | 3 min | 15 s +30 % maximales Leben | Schild vor der Brust, Leuchten |
| Macht | **Steinhaut** *(neu)* | 6 | 15 Wut | 1 min | 10 s: −15 % erlittener Schaden, Schildschlag und Rache +30 % Schaden | Faust auf die Brust |
| Macht | **Schlachtruf** `schlachtruf` | 12 | – | 2 min | Gruppe 10 s: +10 % Schaden und +10 % Rüstung | Ruf mit erhobener Waffe |
| Werkzeug | Ansturm `ansturm`, Spott `spott` | 1 / 3 | | | wie KLASSEN.md | Sprint + Aufprall; Ruf mit Fingerzeig |

### Nahkampf – Klinge
| Art | Fähigkeit | Stufe | Kosten | Abkl. | Wirkung | Animation |
|---|---|---|---|---|---|---|
| Angriff | **Felsenhieb** `felsenhieb` | 1 | – | – | 100 % WS, **+10 Wut** | Zweihand-Hieb schräg |
| Angriff | **Tödlicher Stoß** `toedlicher-stoss` | 2 | 30 Wut | 6 s | 180 % WS, Ziel −25 % Heilung für 8 s | Zweihand von oben, wuchtig |
| Angriff | **Wirbelwind** `wirbelwind` | 4 | 30 Wut | 8 s | 100 % WS an allen in 8 m | Drehung mit dem Zweihänder |
| Angriff | **Hinrichten** `hinrichten` | 7 | 20–50 Wut | – | Nur Ziel unter 20 %: Schaden steigt mit der Wut | weit ausholen, Abwärtshieb |
| Abwehr | **Klingenwall** *(neu)* | 5 | 10 Wut | 90 s | 6 s: 50 % Parieren, −20 % erlittener Schaden | Klinge quer vor dem Körper (Schleife) |
| Abwehr | **Zweiter Atem** `zweiter-atem` | 10 | – | 2 min | Heilt 30 % Leben über 10 s | tief durchatmen, kurz aufs Knie |
| Macht | **Schlachtrausch** `schlachtrausch` | 8 | – | 2 min | 12 s: +20 % Schaden, +5 Wut je Sekunde | Brüllen, Waffe hoch |
| Macht | **Kampfeswut** *(neu)* | 12 | 20 Wut | 45 s | Die nächsten 3 Angriffe sind sicher kritisch | Waffe aufladen (Klinge glüht im Element) |
| Werkzeug | Ansturm `ansturm`, Kehlschlag `kehlschlag` | 1 / 6 | | | wie KLASSEN.md | Sprint + Aufprall; Knaufschlag gegen den Hals |

### Heiler
Alle Heilungen gehen auf das **Maus-Ziel**, dann aufs gewählte Ziel, dann auf sich selbst. Dazu Klickheilung im Gruppenfenster (E61, gebaut).
| Art | Fähigkeit | Stufe | Kosten | Zauber / Abkl. | Wirkung | Animation |
|---|---|---|---|---|---|---|
| Heilung* | **Linderndes Licht** `linderndes-licht` | 1 | 4 % | 2,5 s / – | Heilt 220 % ZM. Günstig, langsam | Zauber kanalisieren, Hände zum Ziel |
| Heilung* | **Rasches Licht** `rasches-licht` | 3 | 9 % | 1,5 s / – | Heilt 200 % ZM. Schnell, teuer | kurzer Wurf mit einer Hand |
| Heilung* | **Erneuerung** `erneuerung` | 2 | 5 % | sofort | 180 % ZM über 12 s, im Laufen | Fingerzeig (nur Oberkörper) |
| Heilung* | **Heilkreis** *(neu, E61; ersetzt Gebetskreis)* | 6 | 12 % | 1,5 s / 10 s | Kreis 8 m am Boden, 8 s: jeder darin wird geheilt (insg. 150 % ZM) | Stab in den Boden, Kreis leuchtet |
| Abwehr | **Lichtschild** `lichtschild` | 4 | 6 % | sofort / 6 s | Fängt 250 % ZM Schaden ab, 15 s | Schutzgeste, Hand vor dem Ziel |
| Abwehr | **Läuterung** `laeuterung` (Dispel, E61) | 5 | 4 % | sofort / 8 s | Entfernt eine Schwächung (Magie, Krankheit, Gift) | Wischbewegung, Funken |
| Macht | **Lichtflut** *(neu)* | 10 | – | 2 min | 15 s: Heilungen +25 %, Kosten −25 % | Arme ausbreiten, Lichtsäule |
| Macht | **Segen des Steins** `segen-des-steins` | 12 | 8 % | 1 h Wirkung | Gruppe: +8 % Ausdauer | Segensgeste über die Gruppe |
| Werkzeug | Lichtschlag `lichtschlag` (allein kämpfen), Lichtschritt `lichtschritt` | 1 / 7 | | | wie KLASSEN.md | Zauberwurf; kurzer Sprung |

\*Beim Heiler sind die 4 „Angriffe“ seine **Heilungen**. Das ist seine Hauptaufgabe (E34). Zum Alleinspielen hat er Lichtschlag.

### Fernkampf – Magier
| Art | Fähigkeit | Stufe | Kosten | Zauber / Abkl. | Wirkung | Animation |
|---|---|---|---|---|---|---|
| Angriff | **Lichtschlag** `lichtschlag` | 1 | 3 % | 1,5 s | 100 % ZM, **+1 Funke** | Geschoss aus der Hand |
| Angriff | **Splitterwort** `splitterwort` | 2 | 4 % | sofort | 150 % ZM über 18 s, 10 % Chance je Treffer auf +1 Funke | Fingerzeig (im Laufen) |
| Angriff | **Lichtlanze** `lichtlanze` | 3 | 6 % | 2,5 s / 8 s | 250 % ZM, **+2 Funken** | großer Zauber, beide Hände |
| Angriff | **Strahl des Urteils** `strahl-des-urteils` | 5 | 3 Funken | sofort | 320 % ZM | Strahl aus beiden Händen |
| Abwehr | **Kristallbarriere** *(neu, Magier-Fassung von Lichtschild)* | 4 | 6 % | sofort / 20 s | Fängt 300 % ZM Schaden ab (nur selbst) | Barriere um sich, Arme kreuzen |
| Abwehr | **Steinschwere** `steinschwere` | 6 | 5 % | sofort / 15 s | Gegner in 8 m 50 % langsamer für 6 s | Hand nach unten drücken |
| Macht | **Sternenzorn** `sternenzorn` | 10 | – | 2 min | 15 s: doppelte Funken | Aufladen, Funken kreisen |
| Macht | **Fokus** *(neu)* | 12 | – | 45 s | Nächster Zauber sofort und +30 % | kurzes Konzentrieren, Augen leuchten |
| Werkzeug | Lichtschritt `lichtschritt`, Gebot des Schweigens `gebot-des-schweigens` | 7 / 6 | | | wie KLASSEN.md | Sprung; Unterbrechungsgeste |

Die **Glutruferin (Zerah)** = Fernkampf-Skillung der Ezhari. Sie spielt schon Lichtschlag, Glutwort, Lichtlanze und Strahl des Urteils. Das sind genau die vier Magier-Angriffe in Feuer-Fassung.

---

## 3. Element-Fassungen (E32, E47 – jetzt mit Luft und Wasser)

Nur sichtbare Element-Fähigkeiten haben fünf Fassungen. Zahlen sind überall gleich. Die Zusatzwirkung ist klein, etwa 5 % Schaden oder eine kurze Behinderung.

| Grundfähigkeit | Erde | Feuer | Luft | Natur | Wasser |
|---|---|---|---|---|---|
| Felsenhieb | Felsenhieb: bricht Eis | Glutschlag: entzündet Gras | **Böenhieb**: Ziel 1 m zurück | Dornenhieb: 3 s Blutung | **Gischthieb**: Ziel nass |
| Donnerstampfer | Erdstoß: Schlamm | Glutstoß: Boden brennt | **Windstoß**: Gegner 2 m zurück, Rauch weg | Wurzelstoß: 1 s umrankt | **Flutstoß**: löscht Feuer, nass |
| Splitterwort | Kristallsplitter | Glutwort | **Sturmwort** (−10 % Tempo) | Sporenwort (Gift) | **Strudelwort** (nass) |
| Lichtschild / Kristallbarriere | Kristallschild | Glutschild | **Windschild** (Geschosse −20 %) | Rindenschild | **Wasserschild** (löscht Brennen) |
| Heilkreis | Kristallkreis | Herdkreis | **Hauchkreis** | Blütenkreis | **Quellkreis** |
| Steinschwere | Schlamm | Aschewolke | **Gegenwind** | Ranken | **Strömung** |

---

## 4. Volksfähigkeiten (alle Skillungen eines Volkes, fünf Völker – bestätigt)

Jedes Volk hat **eine aktive und eine dauerhafte (passive)** Fähigkeit, in **jeder** Skillung. Beide sind **gleich viel wert**, keine macht ein Volk stärker im Kampf. Sie zeigen das Element und helfen beim Erkunden.

| Volk | Aktiv (Abkl. 2 min) | Passiv | Animation |
|---|---|---|---|
| **Erde – Menschen** | **Standhaft**: löst Betäubung und Verlangsamung, 4 s nicht umzuwerfen | **Erdverbunden**: Bergbau/Steinsammeln +1 Ertrag, Rückstoß 20 % kürzer | Fuß aufstampfen, Staubring |
| **Feuer – Ezhari** | **Glut der Ahnen**: 8 s glühende Haut, Nahkampf-Angreifer erleiden kleinen Feuerschaden | **Glutblut**: Lava und Feuer halber Schaden (gebaut), Lagerfeuer ohne Werkzeug | Hände entflammen, Glut am Körper |
| **Luft – Aeren** | **Windsprung**: Sprung 12 m nach vorn, kein Fallschaden | **Federleicht**: kein Fallschaden bis 15 m, langsames Gleiten aus großer Höhe | Absprung mit Windwirbel; Gleit-Haltung |
| **Natur – Velthari** | **Rankengriff**: Gegner in 6 m 2 s festgehalten | **Waldkind**: außerhalb des Kampfes 50 % schneller erholt, Kräuter +1 Ertrag | Hand auf den Boden, Ranken schießen hoch |
| **Wasser – Nerai** | **Gezeitenwelle**: Welle stößt Gegner 5 m zurück, löscht Feuer | **Kiemen**: unter Wasser atmen, +30 % Schwimmtempo (E36) | Arme nach vorn werfen, Welle |

---

## 5. Talentbaum je Skillung (verstärkt die Fähigkeiten – bestätigt)

> Ersetzt den alten Entwurf „Talente ab Stufe 10: je Reihe 1 aus 3“ in KLASSEN.md. Thomas wollte einen **Baum, der die Fähigkeiten verstärkt**.

**Regeln**
- **Jede Skillung hat ihren eigenen Baum und ihre eigenen Punkte.** Ab Stufe 10 gibt es einen Talentpunkt je Stufe (bis 60: **51 Punkte**), und zwar in **jeder freigespielten** Skillung. Der Baum einer Skillung öffnet sich erst mit ihrer Questreihe (Teil 1).
- **Drei Äste je Skillung:** **Angriff** (verstärkt die 4 Angriffe), **Abwehr** (die 2 Abwehr-Fähigkeiten), **Macht** (die 2 Macht-Fähigkeiten).
- **Je Ast 5 Reihen.**
  - Reihe 1–4: je 2 Knoten mit bis zu 3 Rängen.
  - Reihe 5: ein **Meisterknoten** mit 1 Rang, der die Fähigkeit sichtbar verändert.
  - Eine Reihe wird frei, wenn im Ast 5 Punkte mehr stecken als bei der Reihe davor (Reihe 2 ab 5, Reihe 3 ab 10, Reihe 4 ab 15, Reihe 5 ab 20).
- **Ein Ast hat 25 Ränge, alle drei zusammen 75.** Mit 51 Punkten muss man wählen: zwei Äste voll oder alle drei teilweise.
- **Umbauen kostenlos** in jeder Stadt und vor jedem Dungeon.
- **Ein Rang** gibt immer einen kleinen, festen Wert: +5 % Schaden oder Heilung, −1 s Abklingzeit, +1 s Dauer, −5 % Kosten …
- **Meisterknoten** ändern, *wie* man spielt (Vorbild: die Beispiele „Schildmauer“, „Henker“, „Lichtfluss“ aus KLASSEN.md).

### Tank – Wächter
| Reihe | Angriff | Abwehr | Macht |
|---|---|---|---|
| 1 | Felsenhieb +5 % · Schildschlag +1 Wut | Schildblock −1 s Abkl. · Rüstung +2 % | Steinhaut +1 s · Schlachtruf +1 s |
| 2 | Donnerstampfer +5 % · Bedrohung +5 % | Block-Wert +5 % · Leben +2 % | Steinhaut −3 s Abkl. · Schlachtruf −5 s Abkl. |
| 3 | Rache +8 % · Schildschlag −0,5 s Abkl. | Letztes Bollwerk −10 s Abkl. · Parieren +1 % | Steinhaut −5 % Schaden extra · Schlachtruf +2 % Rüstung |
| 4 | Donnerstampfer +1 m · Rache −5 Wut | Schildblock 6 → 7 s · Bollwerk +5 % Leben | Steinhaut gibt 10 Wut · Schlachtruf 12 → 15 m |
| 5 ★ | **Vergeltung:** Rache trifft bis zu 3 Gegner | **Schildmauer:** Schildblock hat 3 Ladungen | **Wacht:** Steinhaut schützt auch einen Verbündeten neben dir |

### Nahkampf – Klinge
| Reihe | Angriff | Abwehr | Macht |
|---|---|---|---|
| 1 | Felsenhieb +5 % · Tödlicher Stoß +5 % | Klingenwall +1 s · Leben +2 % | Schlachtrausch +1 s · Kampfeswut −3 s |
| 2 | Wirbelwind +5 % · Wut aus Treffern +1 | Zweiter Atem +5 % Heilung · Parieren +1 % | Schlachtrausch +1 Wut/s · Kampfeswut −2 Wut |
| 3 | Hinrichten +8 % · Tödlicher Stoß −0,5 s Abkl. | Klingenwall −10 s Abkl. · Rüstung +2 % | Schlachtrausch −10 s Abkl. · Wucht +1 % |
| 4 | Wirbelwind +1 m · Tödlicher Stoß −2 Wut | Zweiter Atem −10 s Abkl. · Verlangsamung −10 % | Kampfeswut +1 Angriff · Schlachtrausch +2 % Schaden |
| 5 ★ | **Henker:** Hinrichten ab 30 % Leben | **Blutgier:** Tödlicher Stoß heilt 5 % | **Schwungkraft:** Nach Tödlichem Stoß kostet Wirbelwind die Hälfte |

### Heiler
| Reihe | Angriff (Heilung) | Abwehr | Macht |
|---|---|---|---|
| 1 | Linderndes Licht +5 % · Erneuerung +5 % | Lichtschild +5 % · Läuterung −1 s Abkl. | Lichtflut +1 s · Segen +1 % |
| 2 | Rasches Licht −3 % Kosten · Heilkreis +5 % | Lichtschild −1 s Abkl. · Ausdauer +2 % | Lichtflut −10 s Abkl. · Mana +3 % |
| 3 | Linderndes Licht −0,2 s Zauberzeit · Erneuerung +2 s | Läuterung entfernt 2 Effekte · Lichtschild +1 s | Lichtflut +3 % Heilung · Willenskraft +3 % |
| 4 | Heilkreis +1 m · Rasches Licht +5 % | Lichtschild auf demselben Ziel −5 s Sperre · Rüstung +3 % | Segen auch +2 % Heilung erhalten · Lichtflut −5 % Kosten |
| 5 ★ | **Fürsorge:** Erneuerung springt beim Ablaufen weiter | **Schutzpatron:** Lichtschild heilt beim Zerbrechen 50 % des Restwerts | **Andacht:** Linderndes Licht senkt die Kosten des nächsten Rasches Licht um 50 % |

### Fernkampf – Magier
| Reihe | Angriff | Abwehr | Macht |
|---|---|---|---|
| 1 | Lichtschlag +5 % · Splitterwort +5 % | Kristallbarriere +5 % · Steinschwere +1 s | Sternenzorn +1 s · Fokus −3 s |
| 2 | Lichtlanze +5 % · Funken-Chance +3 % | Kristallbarriere −2 s Abkl. · Leben +2 % | Sternenzorn −10 s Abkl. · Mana +3 % |
| 3 | Strahl des Urteils +8 % · Lichtlanze −1 s Abkl. | Steinschwere +1 m · Lichtschritt −3 s | Fokus +5 % · Eile +1 % |
| 4 | Splitterwort +3 s Dauer · Lichtschlag −0,1 s | Barriere hält auch gegen Betäubung (1 ×) · Rüstung +3 % | Sternenzorn +1 Funke beim Start · Fokus +1 s Sofortfenster |
| 5 ★ | **Gleißen:** Strahl trifft 2 Gegner neben dem Ziel | **Spiegelbarriere:** Barriere wirft 20 % Schaden zurück | **Lichtfluss:** Lichtlanze im Laufen (−30 % Schaden) |

---

## 6. Ausrüstung je Skillung

| Skillung | Waffe | Nebenhand | Rüstung | Werte-Reihenfolge | Startausrüstung (aus `content-data/items`) |
|---|---|---|---|---|---|
| Tank | Einhandschwert, -axt oder -kolben | **Schild** (Pflicht) | Platte | Ausdauer > Standfestigkeit > Stärke | Rekrutenpanzer, Beschlagene Hofstiefel, Graufichten-Kurzschwert, Rekrutenschild *(fehlt noch → Daten-KI)* |
| Nahkampf | **Zweihänder** (Schwert, Axt, Hammer) | – | Platte | Stärke > Wucht > Eile | Rekrutenpanzer, Expeditions-Beinschienen, Fuhrmannsaxt |
| Fernkampf | Stab, oder Zauberstab + Fokus | Fokus (Kristall, Glutstein …) | Stoff | Intellekt > Eile > Wucht | Novizenrobe, Gefütterte Wanderschuhe, Novizenstab *(später eigener Magierstab)* |
| Heiler | Stab, oder Kolben + Fokus | Fokus (Gebetsschnur, Kristall) | Stoff | Intellekt > Willenskraft > Eile | Novizenrobe, Leinenkapuze, Novizenstab, Gebetsschnur der Stadtkapelle |

- **Ausrüstungssätze:** Weil jeder alle Skillungen spielen kann, trägt man mehrere Sätze in den Taschen. Das Charakterfenster bekommt dafür **„Satz speichern“** je Skillung, beim Wechsel der Skillung wird er angelegt (PC 1, Oberfläche).
- **Taschenplatz:** Damit mehrere Sätze passen, gibt es früh größere Taschen (`bagSlots`, vorhanden).
- **Aussehen nach E53:**
  - Menschen tragen Stein, Holz und Moos mit Runen.
  - Ezhari tragen Lavanähte.
  - Aeren tragen Federn und Wimpel.
  - Velthari tragen Rinde.
  - Nerai tragen Schuppen.
  - Die **Werte** sind gleich, nur das Aussehen (`appearance`, Transmog) unterscheidet sich.
- **Für die Daten-KI:** `classes` an der Ausrüstung wird zu **`roles`** (welche Skillung den Gegenstand sinnvoll nutzt, für Hinweise im Tooltip, **keine** Sperre). Schilde und Fokusse ergänzen. Startausrüstung je Skillung.

---

## 7. Animationen – vollständige Liste (Thomas: „denke aber alle nach, wie es sein könnte“)

**Grundsatz (E65):** Die Fähigkeiten sind in allen Völkern gleich, **die Animationen nicht**. Das geht in drei Ebenen:
1. **Grund-Animation je Skillung**, für alle Völker gleich: Bewegungsablauf, Treffer-Zeitpunkt, Länge. Daran hängt die Spiellogik, deshalb muss sie überall gleich lang sein.
2. **Haltung je Volk:** Gang, Stand und Kampfhaltung sind über eigene Animationen je Volk anders.
   - Menschen: fest, breitbeinig
   - Ezhari: stolz, aufrecht, ruckartig
   - Aeren: leicht, federnd, oft kurz schwebend
   - Velthari: geschmeidig, tief, wie ein Tier
   - Nerai: fließend, wiegend
3. **Element-Effekt je Volk** (Niagara) auf derselben Animation: Staub und Steine, Glut und Funken, Windwirbel, Blätter und Ranken, Gischt und Tropfen.

So brauchen wir **nicht** jede Fähigkeit fünfmal zu animieren. Eine Animation je Fähigkeit und Skillung reicht. Pro Volk kommen nur die Haltungs-Animationen dazu (Teil 7.2).

### 7.1 Fähigkeiten (eine Fassung für alle Völker)
| Skillung | Animationen |
|---|---|
| Tank | Einhand-Hieb A/B (Wechsel, nur Oberkörper), Schildstoß, Stampfen mit Schild, Konterhieb nach Block, **Block-Haltung** (Schleife), Bollwerk-Pose, Faust auf Brust, Ruf mit Waffe, Spott (Fingerzeig + Ruf), Ansturm (Sprint + Schulterstoß) |
| Nahkampf | Zweihand-Hieb A/B, Hieb von oben, **Drehschlag**, Hinrichtungs-Hieb (ausholen), **Parier-Haltung** (Schleife), Atem holen/Knie, Brüllen mit Waffe hoch, Klinge aufladen, Kehlschlag (Knaufstoß), Ansturm |
| Fernkampf | Geschoss aus einer Hand, **großer Zauber** mit beiden Händen (Aufladen + Loslassen), **Strahl** (Schleife), Fingerzeig (im Laufen), Barriere (Arme kreuzen), Boden drücken (Verlangsamen), Aufladen mit kreisenden Funken, Konzentrieren, Unterbrechungsgeste, **Lichtschritt** (kurzer Sprung) |
| Heiler | **Kanalisieren** (Schleife), Wurf mit einer Hand, Fingerzeig (im Laufen), **Bodenzauber** (Stab in den Boden), Schutzgeste, Reinigungswisch, Arme ausbreiten (Lichtsäule), Segensgeste, Lichtschritt |
| Volksfähigkeit | Stampfen mit Staubring (Erde), Hände entflammen (Feuer), **Absprung + Gleiten** (Luft), Hand auf den Boden (Natur), Welle werfen (Wasser) |
| Skillung wechseln | 5-s-Zauber: Waffe wechseln, Element-Wirbel um die Figur |

### 7.2 Haltung je Volk (je 5 ×)
- Stehen (ruhig) mit 2–3 Varianten (umsehen, Gewicht verlagern)
- Gehen, Laufen, Rennen
- **Kampfhaltung** je Waffenart: Einhand + Schild, Zweihänder, Stab, Zauberhand
- Springen und Landen

### 7.3 Für alle Figuren (Spieler, Figuren, Gegner mit Menschenkörper)
- **Kampf:**
  - Treffer vorn, hinten und schwer
  - Ausweichen und Parieren
  - **Betäubt** (Schleife)
  - **Umgeworfen + Aufstehen**
  - **Zurückgestoßen**
  - **Festgehalten** (Ranken, Eis)
  - Verlangsamt (langsamer abspielen reicht)
  - Tod (vorwärts und rückwärts), Wiederbelebung
- **Waffen:**
  - Ziehen und Wegstecken je Waffenart: Rücken (gebaut), Hüfte, Stab auf dem Rücken
  - Schild auf dem Rücken
- **Welt (E27, E36, E38):**
  - Klettern (haben wir)
  - Rollen (haben wir)
  - **Schwimmen** (an der Oberfläche, Tauchen, Ein- und Aussteigen)
  - **Gleiten** (Aeren)
  - Fallen und hart Landen
  - Sitzen (Bank, Boden, Lagerfeuer), Schlafen
- **Benutzen:**
  - Tür öffnen (vorgemerkt)
  - Truhe öffnen
  - Aufheben vom Boden
  - **Ansprechen** (zuwenden, Gesten)
  - Hebel ziehen
  - Portal betreten
- **Berufe:**
  - Bergbau (Spitzhacke), Kräuter sammeln (knien), Holz hacken, Häuten
  - Schmieden (Amboss), Kochen (Topf rühren), Nähen, Alchemie (Mörser)
- **Ausdruck:** Winken, Verbeugen, Jubeln, Lachen, Zeigen, Tanzen (je Volk ein eigener Tanz), Sitzen, Schlafen

### 7.4 Figuren mit Tagesablauf (E54, Leitplanke 7)
- Fegen, Hämmern, Kochen, Wasser tragen, Kisten tragen
- Händler-Gesten, Wache stehen und patrouillieren
- Gespräch zu zweit (gestikulieren, nicken), Trinken in der Taverne
- Kinder spielen, Musizieren, Beten am Herdstein

### 7.5 Tiere und Gegner
- Laufen, Rennen, Angriff A/B, Treffer, Tod, Stehen, Fressen/Schnüffeln
- Viele davon haben wir schon (Animal Variety Pack, Quaternius-Tiere)
- **Bosse** bekommen eigene Fähigkeits-Animationen je Mechanik (Ankündigung → Wirkung)

### 7.6 Woher (0 €) und in welcher Reihenfolge
1. **Game Animation Sample** (haben wir): Gehen, Laufen, Springen, Klettern, viele Übergänge
2. **Quaternius „Universal Animation Library“** (CC0, Unreal-Skelett): Schwert, Schild, Zauber, Treffer, Tod, Sitzen, Gesten. PC 2 prüft den genauen Umfang.
3. **Fab „Free“-Pakete** (Kampf, Zauber, Berufe, Gesten), die Thomas anklickt (Liste von PC 2)
4. **Mixamo** nur, wenn 1–3 nicht reichen: Adobe-Konto von Thomas, Lizenz nicht CC0
5. **Haltungen je Volk:** aus 1–3 durch andere Abspielgeschwindigkeit, Körperhaltungs-Ebene (Additive) und Varianten. Eigene Aufnahmen gibt es nicht (Budget 0 €).

**Reihenfolge:**
1. Tank- und Nahkampf-Animationen (Spieler spielt sie schon)
2. Fernkampf und Heiler
3. Treffer, Betäubt, Tod für alle
4. Schwimmen und Gleiten
5. Berufe und Benutzen
6. Ausdruck und Tagesabläufe

---

## 8. Status

| Punkt | Stand |
|---|---|
| Keine Klassen, vier Skillungen, jederzeit tauschbar | **bestätigt (E65)** |
| Eine Skillung frei, die anderen und die Talentbäume per Questreihe | **bestätigt (E66)** |
| Fähigkeiten in allen Völkern gleich, nur andere Animationen/Effekte | **bestätigt** |
| Volksfähigkeiten für die fünf Völker | **bestätigt** |
| Talentbaum je Skillung (3 Äste, 5 Reihen, Meisterknoten) | **bestätigt** |
| Animationen zuerst Quaternius (CC0), vollständige Liste in Teil 7 | **bestätigt** |
| Zahlen der Fähigkeiten und Talente | Vorschlag – werden beim Spielen angepasst |

**Wer macht was:**
- **Daten-KI (D-7):**
  - Skillungen, Fähigkeiten, Talente, Volksfähigkeiten und Startausrüstung als Daten
  - je Volk und Skillung eine Freispiel-Questreihe beim Lehrer
- **PC 2 (P2-20 neu):** Skillungen im Spiel, Wechsel, Fähigkeiten der vier Skillungen, Animationen nach 7.6
- **PC 1 (Oberfläche):**
  - Charaktererstellung mit „erster Skillung“ statt Klasse
  - Skillungs-Wechsel
  - Zauberbuch
  - Talentbaum-Fenster
  - Ausrüstungssätze je Skillung
