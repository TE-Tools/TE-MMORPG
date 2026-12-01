# Entscheidungen

## Getroffen

| Datum | Nr. | Entscheidung | Begründung |
|---|---|---|---|
| 28.11.2026 | – | PostgreSQL für alle dauerhaften Daten | Wunsch Thomas; zuverlässig, Transaktionen, kostenlos |
| 28.11.2026 | – | Erste Welt ist eine echte, atmosphärische Stadt (Gasthaus, Marktplatz, Magierturm, Umgebung), keine Testkarte | Wunsch Thomas |
| 28.11.2026 | – | Projektordner `D:\MMORPG\TE-MMORPG` (nicht OneDrive), Repo `TE-Tools/TE-MMORPG` | Wunsch Thomas: Arbeitsordner `D:\MMORPG`; Unterordner, weil dort schon RunesOfMagic und aion liegen |
| 28.11.2026 | E1 | **Unreal Engine 5. Die KI bedient die Engine selbst** über Kommandozeile, Python-Skripte im Editor und Screenshots. Thomas macht nichts Technisches von Hand. | Thomas: „Ich kann nichts selber machen.“ Siehe [02-Technologie.md](02-Technologie.md), Abschnitt „Wie die KI Unreal bedient“ |
| 28.11.2026 | E2 | Backend in TypeScript/Node mit Hono | Vorschlag angenommen |
| 28.11.2026 | E3 | Valkey statt Redis | Vorschlag angenommen |
| 28.11.2026 | E4 | Codename „Portalis“ | Thomas: „passt so“ |
| 28.11.2026 | E5 | ~~Klassischer, stilisierter Stil~~ → **geändert: realistische Grafik, die „vom Hocker haut“**: detailreich, bewegtes Wasser, Wind in Bäumen und Gras, Regen und Wetter, Tag und Nacht. Spielweise bleibt klassisches MMORPG. Umsetzung mit den eingebauten Mitteln von UE5 (Lumen, Nanite, Water, Niagara, Volumetrische Wolken, PCG) und freier realistischer Grafik, siehe [06-Werkzeuge.md](06-Werkzeuge.md) | Thomas (Korrektur am selben Tag) |
| 28.11.2026 | E6 | MVP-Klassen: Krieger (Tank/Nahkampf), Priester (Heiler/Fernkampf) | Thomas: ja |
| 28.11.2026 | E7 | Mehrspieler ab Phase 1 | Vorschlag angenommen |
| 28.11.2026 | E8 | Git-Repo `TE-Tools/TE-MMORPG` mit Git LFS; Commit und Push der Unterlagen freigegeben | Thomas |
| 28.11.2026 | E9 | **Budget 0 €.** Nur kostenlose Werkzeuge und frei nutzbare Grafik (CC0); keine neue SSD | Thomas: „gar keins“ |
| 28.11.2026 | E11 | **Fraktionen: zum Start alle Völker gegeneinander; in Erweiterungen verbünden sich je zwei.** Beziehungen werden als Daten geführt, damit Bündnisse ohne Umbau möglich sind. Jedes Volk muss alle Rollen abdecken. | Thomas; lässt Platz für Erweiterungen |
| 28.11.2026 | E12 | **PvP nur in bestimmten Gebieten.** Dort gibt es Burgen, die ein Volk erobern kann; andere Völker können es zur **Burgschlacht** herausfordern (eigene Termin-Instanz mit Obergrenze je Seite). **Feature für später.** Vorbilder für die Mechanik: Burgschlachten aus Laghaim (Shilon) und Seven Eden (GWH) – nur als Ideengeber, nichts übernehmen | Thomas |
| 28.11.2026 | E13 | **Reden, Handeln und gemeinsame Dungeons über Völkergrenzen erlaubt** (in der Welt erklärt durch den „Bund der Brücke“) | Thomas: „es gibt immer welche, die sagen, es bringt nichts, gegeneinander zu kämpfen“ |
| 28.11.2026 | E14 | Story-Grundlage bestätigt: Pfortenfall/Erwachen/Andere Seite, Höchststufe 60, vier Völker | Thomas: „1–3 passt alles“ |
| 28.11.2026 | E15 | **Kreaturen streifen frei** um einen festen Erscheinungsort (Radius ca. 100–150 m), mit Tätigkeiten, Rudeln, Tageszeit und Wetter; in Dungeons kleinerer Radius plus Wanderer. Siehe [design/KREATUREN.md](design/KREATUREN.md) | Thomas: „soll nicht fest gescriptet aussehen“ |
| 28.11.2026 | E16 | **Burgschlacht-Ablauf:** 4 Flaggen außen, Kristall in der Mitte; Halten bringt laufend Gildenpunkte; Träger erhalten Stärkungen (Kristall deutlich mehr). Siehe [design/STORY.md](design/STORY.md) | Thomas, Vorbild GWH |
| 28.11.2026 | E17 | **Betrieb:** bis auf Weiteres alles kostenlos auf Thomas' Rechner; gemietete Server erst später | Thomas |
| 28.11.2026 | E18 | **Zwischensequenzen (Cutscenes) an wichtigen Stellen der Geschichte, mit dem eigenen Charakter.** Technik: Sequenzen laufen in Echtzeit in der Engine (Unreal Sequencer), nicht als fertiges Video. Nur so kann der eigene Charakter mit Aussehen und Ausrüstung darin vorkommen; in Gruppen-Szenen (z. B. Dungeon) die ganze Gruppe. Abspielen auf dem Client, der Server schützt den Spieler währenddessen. Beim ersten Mal Pflicht, danach überspringbar und im Questlog wieder ansehbar. Kapitel in `content-data/story/` verweisen auf ihre Sequenzen. **Für später** (nach dem MVP; im MVP höchstens eine kurze Szene am Ende des Dungeons) | Thomas |
| 28.11.2026 | E19 | **Charaktererstellung sehr gut und detailliert**: je Volk eigene Gesichter, Körperbau, Haut, Haare, Bart, Narben, Tätowierungen/Bemalungen, Stimme; Vorschau in passender Umgebung mit Licht und Animation. Technik: eigenes Anpassungssystem mit Formreglern (Morph Targets) und Material-Parametern, gespeichert als kleiner Datensatz am Charakter. **Für später** ausbauen; im MVP eine solide Grundversion für die Menschen. Ehrlich: Das ist bei realistischer Grafik und 0 € einer der aufwendigsten Teile, vor allem für die drei nichtmenschlichen Völker | Thomas |
| 28.11.2026 | E20 | **Früh und regelmäßig anschauen:** Sobald es eine erste Welt und eine Spielfigur gibt, startet Thomas sie per Doppelklick und gibt Verbesserungsvorschläge („Erster Rundgang“, danach regelmäßig). Siehe [05-Entwicklungsplan.md](05-Entwicklungsplan.md) | Thomas |
| 28.11.2026 | E21 | **Alle Völker bleiben menschenähnlich**; Unterschiede nur über Körperbau, Haut und Kultur (gemeinsames Skelett, Morph Targets, Hautmasken). Siehe [design/VOELKER-AUSSEHEN.md](design/VOELKER-AUSSEHEN.md). Waldvolk heißt **Velthari** (statt „Sylvari“, Namenskonflikt) | Thomas (über mmorpg-2a) |
| 28.11.2026 | E22 | **Akt I bestätigt:** Hohe Mark → Nebelhain → Glutsteppe → Eisenzinnen (Stufe 10–25) | Thomas (über mmorpg-2a) |
| 28.11.2026 | E23 | **Raid 1 „Die Kartenlose Warte“** für 10 Spieler als Abschluss von Akt I | Thomas (über mmorpg-2a) |
| 28.11.2026 | E24 | **Die Erwachten** sind vorerst nur Gegenspieler; als spielbares Volk „erst viel später, vielleicht“ | Thomas (über mmorpg-2a) |
| 29.11.2026 | E25 | **Häuser betretbar.** Gebäude in Städten und Dörfern haben Innenräume (Gasthaus, Läden, Magierturm, Wohnhäuser). Normale Häuser liegen ohne Ladezeit in der offenen Welt; nur große Anlagen (z. B. Keller, Burgen) dürfen eigene Instanzen sein. Folge: Gebäude brauchen Innenräume – Fassaden-Modelle reichen nicht | Thomas nach dem 1. Rundgang |
| 29.11.2026 | E26 | **Housing (eigene Häuser für Spieler) in einer Erweiterung, Technik schon jetzt berücksichtigt:** Housing-Gebiete als eigene Instanzen (zones.kind `housing`), Hausrat als Gegenstände mit Besitzer „Haus“ (`item_instances` hat schon Besitzertypen), späteres Backend-Modul `housing` (Grundstücke, Möbel, Rechte für Freunde und Gilde) | Thomas nach dem 1. Rundgang |
| 29.11.2026 | E27 | **Bewegung und Interaktion:** über Hindernisse springen und klettern (Motion Matching des Game Animation Sample kann das schon), sich auf Mauern und Bänke setzen, Türen öffnen, Gegenstände benutzen. Technik: Smart Objects / Gameplay Interactions von Unreal, serverseitig geprüft | Thomas nach dem 1. Rundgang |
| 29.11.2026 | E28 | **Sonne und Schatten:** Tagesablauf mit wandernder Sonne und mitlaufenden Schatten (Tageszeit vom Server vorgegeben, für alle gleich), später mit Wetter | Thomas nach dem 1. Rundgang |
| 29.11.2026 | E29 | **Feuer- und Frostwesen:** zuerst als Gegner (passend zur Story: kommen durch Dimensionsrisse oder aus alten Pfortenbauer-Orten), **irgendwann als spielbare Völker**. Hinweis: Als Völker wären sie die erste Ausnahme von E21 (menschenähnlich) und bräuchten eigene Figuren und Animationen – deshalb erst in einer späteren Erweiterung | Thomas |
| 29.11.2026 | E30 | **Grafikstufe im Rundgang: „Hoch“.** Gemessen am Startpunkt im Dorf (RTX 2060 Super, Editor-Fassung): Hoch ca. 26–30 Bilder/s, Mittel ca. 43; Engpass ist die Grafikkarte (dichtes Laub, Licht). Ein fertig verpacktes Spiel läuft schneller als die Editor-Fassung; Feinoptimierung folgt | KI, Messung |
| 29.11.2026 | E31 | **Vier Elementar-Völker (ersetzt E21 und den Zeitplan von E29):** **Erde** = Menschen (Startgebiet Falkenrast, das wir gerade bauen), **Feuer** (Wesen, die dauerhaft brennen), **Frost** (Eiswesen), **Natur** (druidenhaft, Blätter, Wurzeln, Baumhäuser). Ziel: sich klar von anderen Spielen abheben. Jedes Volk hat ein Startgebiet in seinem Element (Feuer: Glut/Vulkan, Frost: Eis/Gebirge, Natur: Wald mit Baumhäusern). **Bestätigt:** Natur = Velthari (Wald im Westen), Feuer = Ezhari (statt Kharun, heißer Süden), Frost = Rhimen (statt Durgen, kalter Norden) | Thomas |
| 29.11.2026 | E32 | **Elementar-Wechselwirkungen (Kernmerkmal):** Feuer-Fähigkeiten entzünden Pflanzen in der Umgebung, das Feuer geht langsam von selbst aus; Frost lässt die Umgebung vereisen, trifft Frost auf Feuer, entsteht Dampf/Rauch (Feuer wird gelöscht); Natur lässt Blätter, Wurzeln und Äste wachsen; **Äste + Feuer = Lagerfeuer**, wer 30 s am Lagerfeuer steht, bekommt einen Bonus auf Erfahrung; Wasser löscht Feuer. Technik: Zustände der Umgebung (brennt, vereist, nass, bewachsen) liegen auf dem Server, begrenzte Ausbreitung, Effekte (Niagara, Materialien) auf dem Client. Muss natürlich und realistisch aussehen, nicht übertrieben | Thomas |
| 29.11.2026 | E33 | **Spielablauf:** eigenes Startgebiet je Volk mit Einführungsquests → danach **gemeinsame Questgebiete für alle**, jede Karte mit eigenen Stufenbereichen, Gegnerstärken und eigenem Aussehen (passt zum Aufbau Prolog → Akt I–IV) | Thomas |
| 29.11.2026 | E34 | **Fähigkeiten je Klasse: bis etwa 16**, davon **6–8 zum Angreifen**, **2–4 für Berufe**, der Rest Stärkungen und Sonstiges – damit die Leiste nicht überfrachtet ist | Thomas |
| 29.11.2026 | E35 | **Gegenstände verbessern (+1 bis +10) mit Edelsteinen:** jede Waffe und jedes Rüstungsteil. Splitter: 5 × Stufe 3 → 1 × Stufe 2; 5 × Stufe 2 → 1 × Stufe 1; 5 × Stufe 1 → 1 perfekter Stein; der perfekte Stein wird eingesetzt. Chancen: **+0 → +3 immer erfolgreich**; **+3 → +4:** 75 % gelingt, 20 % bleibt, 5 % fällt auf +0; **+4 → +9:** 80 % gelingt, 20 % fällt eine Stufe zurück; **+9 → +10:** 75 % gelingt, 20 % fällt auf +8, 5 % fällt auf +0 (Thomas: etwas weniger Fehlschlag, aber nicht zu schnell); **+10 ist das Maximum.** Je Gegenstandsstufe eine eigene Edelsteinart (Gegenstände 1–15: Amethyst; weitere Steine schlägt die KI vor); anfangs häufige Splitter, später seltener, die höchsten nur aus Dungeons, Raids und Weltbossen. Würfel nur auf dem Server, jede Verbesserung wird protokolliert | Thomas |
| 29.11.2026 | E36 | **Wasser zum Hineingehen:** in Seen und Flüssen schwimmen und tauchen können (Hinweis für später, nicht sofort). Der Teich im Dorf ist derzeit nur eine glatte Fläche aus dem ElderBoom-Paket | Thomas |
| 29.11.2026 | E37 | **Einstellungsmenü** (Esc): Grafikstufe, Auflösung, Vollbild, Mausempfindlichkeit, Lautstärke | Thomas |
| 29.11.2026 | E38 | **Steuerung und Interaktion wie in WoW:** W/S laufen, A/D drehen (mit rechter Maustaste: seitwärts), Q/E seitwärts, beide Maustasten = vorwärts, Dauerlauf (Num/R), Leertaste springen, Linksklick = anvisieren, Rechtsklick = ansprechen/benutzen/angreifen, Tab = nächster Gegner, Mauszeiger zeigt, was man mit einem Objekt tun kann. Technik: eigene Spielfigur und Steuerung in C++ (statt der Vorlage des Game Animation Sample) | Thomas |
| 29.11.2026 | E39 | **Ladebildschirm** mit Bild aus der Welt, Ladebalken mit echtem Fortschritt und wechselnden Tipps/Zitaten aus der Welt | Thomas |
| 29.11.2026 | E40 | **Klassen:** vorerst kann jedes Volk jede Klasse spielen; das Element kommt vom Volk | Thomas |
| 29.11.2026 | E41 | **Geschichte:** Ezhari und Rhimen stammen von der Anderen Seite und wissen es anfangs nicht | Thomas |
| 29.11.2026 | E42 | **Startgebiete:** Namen Glutkessel/Asharra, Frostkamm/Velmhir, Grünschleier/Lethwyn bestätigt; Baumhäuser bis 40 m; **in Lava fallen** gibt Schaden und Rückstoß | Thomas |
| 29.11.2026 | E43 | **Elemente:** Spielerfeuer schadet anderen Spielern außerhalb von PvP nie; **Lagerfeuer +10 % EP, ohne Pause** – man kann es jederzeit erneuern; **Wasser** wird später ein fünftes Element für eine Klasse | Thomas |
| 29.11.2026 | E44 | **Verbesserung:** **Schutzrune** gegen den Fall auf +0, hergestellt von einem Beruf; Edelsteinnamen (Amethyst, Rissquarz, Sternsaphir, Glasherz, Pfortenkristall) bestätigt; +10 = +45 % Grundwerte | Thomas |
| 29.11.2026 | E45 | **Velthari-Laub** wechselt mit den Jahreszeiten; Ezhari sind im Regen **nicht** schwächer | Thomas |
| 29.11.2026 | E46 | **Häuser betretbar:** Türen öffnen und schließen; die Figurgröße wird an die Häuser angepasst, falls nötig (realistischer) | Thomas |
| 29.11.2026 | E47 | **Alle Rollen in jedem Volk:** jedes Volk hat in seinem Element immer Tank, Heiler, Fernkampf und Nahkampf (z. B. Feuertank, Feuerheiler, Feuerfernkampf, Feuernahkampf) | Thomas |
| 29.11.2026 | E48 | **Feen** (spätere Erweiterung) sind eine bewusste Ausnahme von E47: nur Unterstützer-Sonderklassen, kein Tank/Nahkampf; sie schweben nur knapp über dem Boden | Thomas |
| 29.11.2026 | E49 | **Oberfläche frei anpassbar** wie WoW/FF14: Aktionsleisten (Tasten 1–0), Spieler-/Zielfenster frei verschieben, Größe und Form einstellen, gespeichert je Spieler; jeder baut sich seine eigene Oberfläche | Thomas |
| 29.11.2026 | E50 | **Menschen = Erde:** Effekte der Menschen-Fähigkeiten nur im Erd-Stil (Staub, Steinsplitter, Erdrisse) – keine Feuer- oder Frost-Optik bei Bodeneffekten | Thomas |
| 01.12.2026 | E51 | **Luft statt Frost (ändert E31, E32, E42):** Das vierte Element ist **Luft**, nicht Frost. Das Luftvolk lebt im **Hochgebirge**: Der bisherige Frostkamm bleibt als Gelände und wird zur Windwelt umgebaut – Wind, schwebende Felsen, Hängebrücken, Windräder, Adlerhorste, Fahnen und Wimpel; Schnee nur noch auf den Gipfeln, kein Gletscher als Hauptmerkmal. **Eis** wandert später zum Wasser-Element (E43). Wechselwirkung statt Frost: **Wind facht Feuer an** (breitet sich schneller aus) und **bläst Rauch, Dampf und Blätter weg**. Vorschläge von PC 1 (Thomas kann ändern): Volk **Aeren**, Gebiet **Windkamm**, Stadt bleibt **Velmhir**, Nahkampfklasse **Sturmklinge**, Figur Rhuna bleibt | Thomas („statt Eis eher Luft“), Umfang: „Luft im Gebirge“ |
| 28.11.2026 | E10 | **Alles auf `D:`**: Engine in `D:\MMORPG\UnrealEngine`, Projekt in `D:\MMORPG\TE-MMORPG` | Thomas schafft Platz auf D: (224 GB frei am 28.11.2026) |

## Was Thomas trotzdem einmalig selbst tun muss

Ganz ohne Thomas geht es an wenigen Stellen nicht, weil dort **seine** Zustimmung oder **sein**
Konto gefragt ist. Das darf und kann die KI nicht für ihn erledigen:

1. **Epic-Games-Konto mit GitHub verknüpfen** und dabei der Unreal-Lizenz zustimmen
   (einmalig, ca. 5 Minuten im Browser). Erst danach darf das GitHub-Konto `TE-Tools` den
   Quellcode der Engine herunterladen.
2. **„Ja“ klicken**, wenn Windows beim Installieren von Visual Studio und Docker nach
   Administratorrechten fragt.
3. Später: **Spielen und sagen, wie es sich anfühlt.** Das kann keine KI ersetzen.

## Offen

| Nr. | Frage | Stand |
|---|---|---|
| – | Name des Spiels | später; Codename reicht vorerst |
| – | **Idee für eine spätere Erweiterung (Thomas, 29.11.2026):** Feen als Volk – kleiner, können fliegen, spielen **nur Unterstützerklassen** | nur als Idee aufgenommen |
| – | Weltgeschichte im Detail (Kapitel, Namen) | Grundlage bestätigt (E14), Ausarbeitung laufend in [design/STORY.md](design/STORY.md) |
