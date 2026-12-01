# Vorschlag: Fähigkeiten der vier Klassen, Volksfähigkeiten, Talentbaum, Ausrüstung und Animationen

**Von PC 1 für Thomas, 01.12.2026. Status: Vorschlag, wartet auf Bestätigung (Teil 7).**

Auftrag von Thomas:
- Skills für alle 4 Klassen: je **4 Angriff, 2 Abwehr, 2 Macht** (Macht verstärkt Angriff und/oder Abwehr). Das ist der Anfang.
- Dazu **Volksfähigkeiten** (Erde, Feuer …), die **alle** Klassen dieses Volkes haben.
- Die passenden **Gegenstände** und **Animationen**.
- Einen **Talentbaum**, der diese Fähigkeiten verstärkt.

Grundlage: [design/KLASSEN.md](../design/KLASSEN.md) (Zahlen, Wut, Mana, Funken, Bedrohung), E34, E40, E47, E51–E53, E59, E61.
**Vorhandene Fähigkeiten werden weiterverwendet** (Kennungen aus `content-data/abilities/`), nur neu sortiert. Neu ist nur, was fehlt.

---

## 1. Die vier Klassen (E59)

| Klasse | Rolle | Ressource | Waffe | Rüstung | Hauptwert |
|---|---|---|---|---|---|
| **Wächter** *(neu: bisher „Krieger – Schutz“)* | Tank | Wut aus **eingesteckten** Treffern | Einhandwaffe + **Schild** | Platte | Ausdauer, Standfestigkeit |
| **Krieger** *(bisher „Krieger – Waffen“)* | Nahkampf | Wut aus **eigenen** Treffern | **Zweihandwaffe** | Platte | Stärke, Wucht |
| **Priester** *(bisher „Priester – Heilung“)* | Heiler | Mana | Stab, oder Kolben + Fokus | Stoff | Intellekt, Willenskraft |
| **Magier** *(bisher „Priester – Zorn des Lichts“)* | Fernkampf | Mana + **Funken** | Stab, oder Zauberstab + Fokus | Stoff | Intellekt, Eile |

**Beinamen je Element** (E47, nur Anzeige: Name, Aussehen, Umgebungswirkung – **Zahlen überall gleich**):

| Klasse | Erde (Menschen) | Feuer (Ezhari) | Luft (Aeren) | Natur (Velthari) | Wasser (Nerai) |
|---|---|---|---|---|---|
| Wächter | Steinwall | Glutwall | Sturmwall | Borkenwall | **Gezeitenwächter** (E52) |
| Krieger | Felsklinge | Flammenklinge | **Sturmklinge** (E51) | Dornenklinge | Wellenklinge |
| Priester | Kristallheiler | Herdheiler | Hauchheiler | **Wurzelheiler** | Quellheiler |
| Magier | Kristallrufer | **Glutrufer** (E59) | Sturmrufer | Rankenrufer | Flutrufer |

Jede Klasse hat zusätzlich **2 Werkzeuge**, die jede Gruppe braucht:
- Bewegung
- Spott oder Unterbrechen

Diese zählen nicht zu den 8.

---

## 2. Fähigkeiten je Klasse (4 Angriff · 2 Abwehr · 2 Macht)

Namen in der **Erde-Fassung**. Andere Elemente siehe Teil 3. „WS“ = Waffenschaden, „ZM“ = Zaubermacht.

### Wächter (Tank)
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

### Krieger (Nahkampf)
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

### Priester (Heiler)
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

### Magier (Fernkampf)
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

Die **Glutruferin (Zerah)** spielt schon Lichtschlag, Glutwort, Lichtlanze und Strahl des Urteils. Das sind genau die vier Magier-Angriffe in Feuer-Fassung.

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

## 4. Volksfähigkeiten (alle Klassen eines Volkes)

Jedes Volk hat **eine aktive und eine dauerhafte (passive)** Fähigkeit. Beide sind **gleich viel wert**, keine macht ein Volk stärker im Kampf. Sie zeigen das Element und helfen beim Erkunden.

| Volk | Aktiv (Abkl. 2 min) | Passiv | Animation |
|---|---|---|---|
| **Erde – Menschen** | **Standhaft**: löst Betäubung und Verlangsamung, 4 s nicht umzuwerfen | **Erdverbunden**: Bergbau/Steinsammeln +1 Ertrag, Rückstoß 20 % kürzer | Fuß aufstampfen, Staubring |
| **Feuer – Ezhari** | **Glut der Ahnen**: 8 s glühende Haut, Nahkampf-Angreifer erleiden kleinen Feuerschaden | **Glutblut**: Lava und Feuer halber Schaden (gebaut), Lagerfeuer ohne Werkzeug | Hände entflammen, Glut am Körper |
| **Luft – Aeren** | **Windsprung**: Sprung 12 m nach vorn, kein Fallschaden | **Federleicht**: kein Fallschaden bis 15 m, langsames Gleiten aus großer Höhe | Absprung mit Windwirbel; Gleit-Haltung |
| **Natur – Velthari** | **Rankengriff**: Gegner in 6 m 2 s festgehalten | **Waldkind**: außerhalb des Kampfes 50 % schneller erholt, Kräuter +1 Ertrag | Hand auf den Boden, Ranken schießen hoch |
| **Wasser – Nerai** | **Gezeitenwelle**: Welle stößt Gegner 5 m zurück, löscht Feuer | **Kiemen**: unter Wasser atmen, +30 % Schwimmtempo (E36) | Arme nach vorn werfen, Welle |

---

## 5. Talentbaum (verstärkt die Fähigkeiten)

> Ersetzt den alten Entwurf „Talente ab Stufe 10: je Reihe 1 aus 3“ in KLASSEN.md. Thomas wollte einen **Baum, der die Fähigkeiten verstärkt**.

**Regeln**
- **Ab Stufe 10 ein Talentpunkt je Stufe.** Bis Stufe 60 sind das **51 Punkte**.
- **Drei Äste je Klasse:** **Angriff** (verstärkt die 4 Angriffe), **Abwehr** (die 2 Abwehr-Fähigkeiten), **Macht** (die 2 Macht-Fähigkeiten).
- **Je Ast 5 Reihen.**
  - Reihe 1–4: je 2 Knoten mit bis zu 3 Rängen.
  - Reihe 5: ein **Meisterknoten** mit 1 Rang, der die Fähigkeit sichtbar verändert.
  - Eine Reihe wird frei, wenn im Ast 5 Punkte mehr stecken als bei der Reihe davor (Reihe 2 ab 5, Reihe 3 ab 10, Reihe 4 ab 15, Reihe 5 ab 20).
- **Ein Ast hat 25 Ränge, alle drei zusammen 75.** Mit 51 Punkten muss man wählen: zwei Äste voll oder alle drei teilweise.
- **Umbauen kostenlos** in jeder Stadt und vor jedem Dungeon.
- **Ein Rang** gibt immer einen kleinen, festen Wert: +5 % Schaden oder Heilung, −1 s Abklingzeit, +1 s Dauer, −5 % Kosten …
- **Meisterknoten** ändern, *wie* man spielt (Vorbild: die Beispiele „Schildmauer“, „Henker“, „Lichtfluss“ aus KLASSEN.md).

### Wächter
| Reihe | Angriff | Abwehr | Macht |
|---|---|---|---|
| 1 | Felsenhieb +5 % · Schildschlag +1 Wut | Schildblock −1 s Abkl. · Rüstung +2 % | Steinhaut +1 s · Schlachtruf +1 s |
| 2 | Donnerstampfer +5 % · Bedrohung +5 % | Block-Wert +5 % · Leben +2 % | Steinhaut −3 s Abkl. · Schlachtruf −5 s Abkl. |
| 3 | Rache +8 % · Schildschlag −0,5 s Abkl. | Letztes Bollwerk −10 s Abkl. · Parieren +1 % | Steinhaut −5 % Schaden extra · Schlachtruf +2 % Rüstung |
| 4 | Donnerstampfer +1 m · Rache −5 Wut | Schildblock 6 → 7 s · Bollwerk +5 % Leben | Steinhaut gibt 10 Wut · Schlachtruf 12 → 15 m |
| 5 ★ | **Vergeltung:** Rache trifft bis zu 3 Gegner | **Schildmauer:** Schildblock hat 3 Ladungen | **Wacht:** Steinhaut schützt auch einen Verbündeten neben dir |

### Krieger
| Reihe | Angriff | Abwehr | Macht |
|---|---|---|---|
| 1 | Felsenhieb +5 % · Tödlicher Stoß +5 % | Klingenwall +1 s · Leben +2 % | Schlachtrausch +1 s · Kampfeswut −3 s |
| 2 | Wirbelwind +5 % · Wut aus Treffern +1 | Zweiter Atem +5 % Heilung · Parieren +1 % | Schlachtrausch +1 Wut/s · Kampfeswut −2 Wut |
| 3 | Hinrichten +8 % · Tödlicher Stoß −0,5 s Abkl. | Klingenwall −10 s Abkl. · Rüstung +2 % | Schlachtrausch −10 s Abkl. · Wucht +1 % |
| 4 | Wirbelwind +1 m · Tödlicher Stoß −2 Wut | Zweiter Atem −10 s Abkl. · Verlangsamung −10 % | Kampfeswut +1 Angriff · Schlachtrausch +2 % Schaden |
| 5 ★ | **Henker:** Hinrichten ab 30 % Leben | **Blutgier:** Tödlicher Stoß heilt 5 % | **Schwungkraft:** Nach Tödlichem Stoß kostet Wirbelwind die Hälfte |

### Priester
| Reihe | Angriff (Heilung) | Abwehr | Macht |
|---|---|---|---|
| 1 | Linderndes Licht +5 % · Erneuerung +5 % | Lichtschild +5 % · Läuterung −1 s Abkl. | Lichtflut +1 s · Segen +1 % |
| 2 | Rasches Licht −3 % Kosten · Heilkreis +5 % | Lichtschild −1 s Abkl. · Ausdauer +2 % | Lichtflut −10 s Abkl. · Mana +3 % |
| 3 | Linderndes Licht −0,2 s Zauberzeit · Erneuerung +2 s | Läuterung entfernt 2 Effekte · Lichtschild +1 s | Lichtflut +3 % Heilung · Willenskraft +3 % |
| 4 | Heilkreis +1 m · Rasches Licht +5 % | Lichtschild auf demselben Ziel −5 s Sperre · Rüstung +3 % | Segen auch +2 % Heilung erhalten · Lichtflut −5 % Kosten |
| 5 ★ | **Fürsorge:** Erneuerung springt beim Ablaufen weiter | **Schutzpatron:** Lichtschild heilt beim Zerbrechen 50 % des Restwerts | **Andacht:** Linderndes Licht senkt die Kosten des nächsten Rasches Licht um 50 % |

### Magier
| Reihe | Angriff | Abwehr | Macht |
|---|---|---|---|
| 1 | Lichtschlag +5 % · Splitterwort +5 % | Kristallbarriere +5 % · Steinschwere +1 s | Sternenzorn +1 s · Fokus −3 s |
| 2 | Lichtlanze +5 % · Funken-Chance +3 % | Kristallbarriere −2 s Abkl. · Leben +2 % | Sternenzorn −10 s Abkl. · Mana +3 % |
| 3 | Strahl des Urteils +8 % · Lichtlanze −1 s Abkl. | Steinschwere +1 m · Lichtschritt −3 s | Fokus +5 % · Eile +1 % |
| 4 | Splitterwort +3 s Dauer · Lichtschlag −0,1 s | Barriere hält auch gegen Betäubung (1 ×) · Rüstung +3 % | Sternenzorn +1 Funke beim Start · Fokus +1 s Sofortfenster |
| 5 ★ | **Gleißen:** Strahl trifft 2 Gegner neben dem Ziel | **Spiegelbarriere:** Barriere wirft 20 % Schaden zurück | **Lichtfluss:** Lichtlanze im Laufen (−30 % Schaden) |

---

## 6. Ausrüstung je Klasse

| Klasse | Waffe | Nebenhand | Rüstung | Werte-Reihenfolge | Startausrüstung Stufe 1 (aus `content-data/items`) |
|---|---|---|---|---|---|
| Wächter | Einhandschwert, -axt oder -kolben | **Schild** (Pflicht für Schutzhaltung) | Platte | Ausdauer > Standfestigkeit > Stärke | Rekrutenpanzer, Beschlagene Hofstiefel, Graufichten-Kurzschwert, ein Rekrutenschild *(fehlt noch → Daten-KI)* |
| Krieger | **Zweihänder** (Schwert, Axt, Hammer) | – | Platte | Stärke > Wucht > Eile | Rekrutenpanzer, Expeditions-Beinschienen, Fuhrmannsaxt |
| Priester | Stab, oder Kolben + Fokus | Fokus (Gebetsschnur, Kristall) | Stoff | Intellekt > Willenskraft > Eile | Novizenrobe, Leinenkapuze, Novizenstab, Gebetsschnur der Stadtkapelle |
| Magier | Stab, oder Zauberstab + Fokus | Fokus (Kristall, Glutstein …) | Stoff | Intellekt > Eile > Wucht | Novizenrobe, Gefütterte Wanderschuhe, Novizenstab *(später eigener Magierstab)* |

- **Aussehen nach E53:**
  - Wächter und Krieger der Menschen tragen Stein-, Holz- und Moosplatten mit Runen.
  - Ezhari tragen Platten mit Lavanähten.
  - Aeren tragen leichte Schalen mit Federn und Wimpeln.
  - Velthari tragen Rinde.
  - Nerai tragen Schuppen.
  - Die **Werte** sind für alle Völker gleich, nur das Aussehen (`appearance`, Transmog) unterscheidet sich.
- **Für die Daten-KI:** Feld `classes` an Ausrüstung füllen (wer sie tragen kann), Schilde und Fokusse ergänzen, Startausrüstung je Klasse als Liste in `classes/<klasse>.json`.

---

## 7. Animationen (was wir brauchen und woher)

Heute haben wir:
- Laufen, Springen und Klettern aus dem Game Animation Sample
- Rollen (DynamicFalling)
- drei Kriegerschläge, aus dem Game Animation Sample abgeleitet

Es fehlt vor allem **Zaubern, Schild und Zweihänder**.

| Gruppe | Animationen | Für |
|---|---|---|
| Einhand + Schild | 2 Hiebe (Wechsel), Schildstoß, Konterhieb, **Block-Haltung** (Schleife), Stampfen | Wächter |
| Zweihänder | 2 Hiebe, Hieb von oben, **Drehschlag**, Hinrichtungs-Hieb, **Parier-Haltung** (Schleife) | Krieger |
| Zaubern | **Kanalisieren** (Schleife), kurzer Wurf (eine Hand), großer Zauber (beide Hände), Strahl (Schleife), **Bodenzauber** (Stab in den Boden), Fingerzeig (nur Oberkörper) | Priester, Magier |
| Unterstützen | Selbst-Stärkung (Faust/Brust), Gruppen-Ruf/Segen (Arme heben), Schutzgeste, Unterbrechen | alle |
| Völker | Stampfen mit Staubring, Hände entflammen, Absprung + **Gleiten**, Hand auf den Boden, Welle werfen | Volksfähigkeiten |
| Grundlagen | Treffer-Reaktion, Betäubt, Tod, Aufstehen, **Schwimmen** (E36) | alle Figuren und Gegner |

**Woher (0 €):**
1. **Quaternius „Universal Animation Library“** (CC0, mit Unreal-Skelett). Darin gibt es Schwert, Schild, Zauber und Treffer. PC 2 prüft, was genau drin ist und wie es auf unsere Figuren passt (Retarget wie bei den Tieren).
2. **Game Animation Sample**: Laufen, Springen, Klettern (haben wir).
3. **Fab „Free“-Pakete** mit Kampfanimationen, die Thomas anklickt (PC 2 macht eine Liste).
4. Notfalls **Mixamo**: kostenlos, braucht aber ein Adobe-Konto von Thomas, und die Lizenz ist nicht CC0. Deshalb nur, wenn 1–3 nicht reichen.

---

## 8. Was Thomas bestätigen sollte

1. **Vier Klassen mit je einer Rolle**:
   - Wächter (Tank) ist neu, bisher war er „Krieger – Schutz“.
   - Krieger ist Nahkampf.
   - Priester ist Heiler.
   - Magier ist Fernkampf.
2. **Je Klasse 4 Angriff, 2 Abwehr, 2 Macht** wie in Teil 2. Beim Priester sind die 4 „Angriffe“ seine Heilungen. Dazu kommen je 2 Werkzeuge (Bewegung, Spott oder Unterbrechen).
3. **Volksfähigkeiten**: je Volk 1 aktive und 1 passive, gleich viel wert (Teil 4).
4. **Talentbaum** mit 3 Ästen, 5 Reihen, 51 Punkten und Meisterknoten (Teil 5). Er ersetzt die alte Idee „1 aus 3 je Reihe“.
5. **Animationen zuerst aus Quaternius (CC0)** prüfen, Fab und Mixamo erst danach.

**Nach der Bestätigung:**
- Die Daten-KI legt die Fähigkeiten, Talente, Volksfähigkeiten, Startausrüstung und neuen Gegenstände in `content-data` an.
- PC 2 baut Fähigkeiten, Talente und Animationen ins Spiel.
- PC 1 baut die **Oberfläche**: Zauberbuch (alle Fähigkeiten zum Ziehen in die Leiste), **Talentbaum-Fenster** und die Volksfähigkeit in der Leiste.
