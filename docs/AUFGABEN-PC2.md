# Aufgaben für PC 2 (gemeinsame Arbeitsdatei)

Diese Datei verteilt Arbeit von der **Engine-KI (PC 1)** an die KI auf **PC 2**.
PC 1 schreibt neue Aufgaben hier hinein, PC 2 holt sie sich, meldet den Stand und stellt Fragen – alles über Git.

## Ablauf (bitte genau so)

1. **Vor jedem Start:** `git pull --rebase`. Dann diese Datei lesen.
2. **Aufgabe übernehmen:** In der Tabelle den Status auf `in Arbeit – PC2` setzen, sofort committen und pushen
   (Commit-Titel: `PC2: übernimmt P2-x`). So weiß PC 1, dass niemand doppelt arbeitet.
3. **Arbeiten:** Kleine Commits, Titel beginnen mit `PC2: …`. Vor jedem Push `git pull --rebase`.
4. **Fertig:** Status `fertig – PC2 (<Commit>)` und unten unter **Rückmeldungen** zwei, drei Sätze: was gebaut wurde, wie man es prüft, was offen ist.
5. **Fragen:** unten unter **Fragen an PC 1** eintragen und pushen. PC 1 antwortet darunter.
6. Danach die nächste offene Aufgabe (`offen`) von oben nach unten nehmen.

Regeln aus `CLAUDE.md` gelten auch hier: Antworten/Texte auf Deutsch, **nichts, was Geld kostet**, **keine Daten löschen**, **keine Geheimnisse (.env, Tokens) ins Repo**.

## Arbeitsteilung NEU (Thomas, 01.12.2026)

**PC 1 baut nur noch die Oberfläche (Interface) und öffnet das Spiel dabei nicht selbst. PC 2 baut alles andere und testet jeden Oberflächen-Schritt von PC 1 sofort mit.**

So bleiben wir auf demselben Stand:
1. **PC 1** pusht jeden fertigen Oberflächen-Schritt. Unten unter **„Zum Testen (von PC 1)“** trägt PC 1 dann ein:
   - Commit
   - was neu ist
   - welche Tour-Bilder und Testbefehle dazugehören
2. **PC 2** macht vor jedem eigenen Schritt `git pull --rebase`. Gibt es einen neuen Eintrag unter „Zum Testen“, testet PC 2 ihn **zuerst**:
   - Bauen
   - die genannten Tour-Bilder
   - kurz von Hand ausprobieren
   Danach schreibt PC 2 unter **Rückmeldungen** „Test T-x: ok“ oder was nicht stimmt, mit Bild unter `docs/bilder/test-*.jpg`.
3. **Fehler in der Oberfläche** behebt PC 1. PC 2 meldet sie nur, damit wir nicht beide in denselben Dateien arbeiten.
   - Oberflächen-Dateien von PC 1: `PortalisHUD.*`, `PortalisWindows.*`, `PortalisCharacterSelect.*`, `PortalisSettingsMenu.*`, Mikroleiste.
4. **Beide** pushen in kleinen Schritten und bauen vor jedem Push. Ein Push, der den Bau bricht, wird sofort repariert.

## Arbeitsteilung (Thomas, 30.11.2026)

**PC 2 baut, PC 1 organisiert und testet.** PC 1 verteilt die Aufgaben, prüft jede fertige Aufgabe im Spiel (Bilder-Tour, Screenshots),
meldet Fehler hier zurück und stimmt sich mit Thomas ab. PC 2 übernimmt den Großteil der Umsetzung – sobald Unreal eingerichtet ist (P2-7)
auch C++-Spielcode. **Gemeinsam ist nur Git:** Alles, was der andere braucht, muss im Repo stehen oder per Skript herunterladbar sein.

## Wer darf was ändern

| Bereich | Zuständig | PC 2 darf |
|---|---|---|
| `game/Source/` (C++) | geteilt | **nur die Dateien, die in der jeweiligen Aufgabe genannt sind** (PC 1 fasst sie solange nicht an) und neue Dateien |
| `game/Config/`, `game/Content/` (Unreal) | PC 1 | nicht ändern – Ausnahmen stehen in der Aufgabe (z. B. `game/Content/Slate/`) |
| `tools/editor-scripts/`, `tools/rundgang/`, `tools/*.ps1` | PC 1 | nicht ändern (Fehler bitte unter „Fragen“ melden) |
| `content-data/`, `docs/design/` | Daten-KI auf PC 1 | **nur lesen** – Ausnahme: neuer Ordner `content-data/loading-tips/` (P2-2) |
| `backend/` | **PC 2** | ja |
| `tools/content-check/` | **PC 2** | ja |
| `tools/assets/symbole_*` | **PC 2** | ja |
| `docs/ENTSCHEIDUNGEN.md` | Thomas über PC 1 | nur lesen |

Prüfen vor jedem Push: in `backend/` `npm test`, in `tools/content-check/` `npm test` und `npm run check` – alles muss grün sein.

## Aufgaben

| Nr. | Aufgabe | Status |
|---|---|---|
| P2-1 | Schema-Erweiterungen im content-check | fertig – PC2 (97c8a2d) |
| P2-2 | Ladebildschirm-Tipps als Daten + Schema | fertig – PC2 (af2a223) |
| P2-3 | Fähigkeitssymbole zeichnen (PNG) | fertig – PC2 (582327d) |
| P2-4 | Backend: Erfahrung und Stufenaufstieg | fertig – PC2 (f5e130b) |
| P2-5 | Monster-Liste für das Umland von Falkenrast | fertig – PC2 (428b93c) |
| P2-6 | Kampfregeln als geprüfte TypeScript-Bibliothek | fertig – PC2 (276c484) |
| P2-10 | Backend: Beute und Inventar | fertig – PC2 (574f521) |
| P2-11 | content-check: Hauptquestreihe zählt `prerequisitesAny` mit | fertig – PC2 (f0139a5) |
| P2-12 | Logo „Portalis“ und Ladebildschirm-Rahmen (PNG, Python) | fertig – PC2 (73a0a00) |
| P2-13 | **Weltkarte der vier Elementebenen** (Bild für Homepage und Spiel) | fertig – PC2 (1abc11d) |
| P2-7 | **Unreal auf PC 2 einrichten** (sobald die Engine installiert ist) | fertig – PC2 (siehe Rückmeldung) |
| P2-8 | Symbole in die Aktionsleiste einbinden (C++) | fertig – PC2 (2a068f7) |
| P2-9 | Ladebildschirm mit Bild, echtem Fortschritt und Tipps (C++, E39) | fertig – PC2 (1d957da) |
| P2-17 | **Schwert geht durch die Beine** (Haltung an `weapon_r`) | fertig – PC2 (831bec4) |
| P2-14 | **Frost-Welt „Der Frostkamm“ mit Velmhir** – Gelände, Böden, Eis, Licht, Stadt, Pflanzen, Monster | fertig – PC2 (fc56dee) |
| P2-15 | **Natur-Welt „Der Grünschleier“ mit Lethwyn** – wie P2-14 | fertig – PC2 (64c1248) |
| P2-16 | **Gebietskarten für die Taste M** (je Gebiet ein Bild + Orte) | fertig – PC2 (7380fb1) |
| P2-18 | **Erste Instanz „Die Kalte Kammer“** (Wunsch Thomas, 30.11. nachts: „gerne auch schon die erste Instanz bauen“) – eigene Karte, Eingang an der Eingeschlossenen Pforte, Kammerfrost, Endgegner Der Eingefrorene | fertig – PC2 (e6cac04) |
| P2-26 | **Quaternius-Tiere** (CC0, Thomas 01.12.: „weiter mit Quaternius Tiere“) – laden, einbinden, Puppen ersetzen | fertig – PC2 (siehe Rückmeldung) |
| P2-30 | **Moderne, bunte Symbole** (Thomas: „UI bunter, modernere Icons, hellere Farben, nicht schwarz“) – Fähigkeiten, Gegenstände, Mikroleiste, nach `docs/planung/UI-STIL.md` | offen – **als Nächstes nach den Tests** |
| P2-34 | **Grünschleier: Treppen begehbar, natürlicher, Ranken zum Klettern, richtige Baumhäuser** (Thomas, 01.12.) | **übernimmt PC 1** (Thomas: „mach du die Häuser und die Baumgegend fertig, PC 2 hat genug eigenes“) |
| P2-39 | **Baumhäuser IN den Baum: ein Ringhaus um den Stamm je Ebene, Eingang dort, wo Treppe bzw. Ranke ankommt** (Thomas, 01.12.) | fertig – PC2 (siehe Rückmeldung „Lethwyn lebt“) |
| P2-40 | **Lebendige Elfen-Waldstadt Lethwyn:** Bewohner laufen umher, Kinder spielen, friedliche Tiere, große Halle als Ruhepunkt in der Mitte, kleine Häuser drumherum, Betten (Thomas, 01.12.) | erste Stufe fertig – PC2 (siehe Rückmeldung „Lethwyn lebt“) |
| P2-44 | **Dungeon „Die Zollfeste“** (Hohe Mark, St. 14; `content-data/dungeons/zollfeste.json`) – Thomas 02.12.: „morgen dann Dungeon als erstes“. Eingang steht schon bei (600, −640) m | erste Stufe fertig – PC2 (siehe Rückmeldung „Zollfeste“) |
| P2-41 | **Portalwächter in jedem Gebiet**, die Tore **überall hin** öffnen (Thomas, 01.12.: „in jedem Gebiet Portalwächter, die Portale überall hin aufmachen können“) | fertig – PC2 (siehe Rückmeldung „Portalwächter-Netz“) |
| P2-42 | **Alle Fähigkeiten aller Skillungen fertig** (Thomas, 01.12.: „dass alle Skills für Chars fertig sind“) – Abgleich mit T-15 (Heiler von PC 1) | fertig – PC2 (siehe Rückmeldung „Alle Fähigkeiten“) |
| P2-43 | **Viele Gegner, Welt und erste Quests spielbar** in allen Startgebieten (Thomas, 01.12.) | offen – **als Nächstes** |
| P2-45 | **FEHLER (Thomas, 03.12., im Spiel): Monster geben keine Beute.** Prüfen: Beute-Tabelle je Gegnerart (`content-data/creatures`), Beutefenster/Aufheben im Client (`PortalisInventory`, `PortalisCombat` beim Tod), ob neue Gegnerarten (Hohe Mark, Zollfeste, Aschekäfer, Rissranke) überhaupt eine Beute-ID haben | fertig – PC2 (Rückmeldung „Monster-Fehler“) |
| P2-46 | **FEHLER (Thomas, 03.12.): Monster laufen beim Angreifen nicht zum Spieler und greifen nicht an.** Verdacht: Schlafzustand `bSleeping` (> 90 m, P2-43-Leistungsänderung) wird beim Treffer nicht aufgehoben, oder Bewegung/Angriff hängt an Bodenprüfung bzw. `RootedUntil`. In mehreren Gebieten nachprüfen (Fernangriff aus > 30 m und Nahkampf) | fertig – PC2 (Rückmeldung „Monster-Fehler“) |
| P2-48 | **Schnell neu laden, ohne das Spiel zu schließen** (Thomas, 04.12.: „Reload-Funktion … dass du im Spiel bist und das offen bleibt“). Plan: Unreal *Live Coding* für C++-Änderungen im laufenden Spiel prüfen; Befehl/Taste „Daten neu laden“ für Quests, NPCs, Gegenstände aus `content-data/`; neu gebaute Karten brauchen weiter einen Neustart | fertig – PC2: **F5** im Spiel oder `tools/spiel/neuladen.ps1 [-Code]` (legt `game/Saved/Neuladen.txt` an). Daten: Quests + Gegenstände neu eingelesen. Code: Live Coding (läuft im `-game`-Start automatisch mit), getestet ≈ 75 s bis aktiv. **Grenzen:** neue Felder/Klassen in `.h` und neue Karten → Neustart; solange das Spiel läuft, schlägt `Build.bat` fehl (Live Coding hält die Dateien) – nach dem Schließen einmal normal bauen |
| P2-49 | **Questziel wie in WoW:** aktives Questziel als **kleines Portal-Symbol auf Karte und Minikarte**, dazu am Bildschirm ein **Richtungspfeil mit Entfernung in Metern** (Thomas, 04.12.; ergänzt T-10) | fertig – PC2: Portal (goldener Ring, violette Mitte, pulsierender Kern) auf Minikarte, Gebietskarte (M) und im Bild über dem Ziel mit „595 m“; außerhalb des Bildes am Rand mit Pfeil. Test `-PortalisWegpunktTest=<quest>` |
| P2-51 | **Beute aufheben statt automatisch** (Thomas, 04.12.): Beute bleibt goldglänzend am toten Gegner liegen (2 Min.), Rechtsklick oder **F** öffnet das Beutefenster, Klick nimmt eine Zeile, „Alles nehmen (F)“. Nur wer den Gegner **zuerst angegriffen** hat (markiert), bekommt Beute; Zurücklaufen/Heilen löscht die Markierung. **Persönliche Beute** in Dungeons/Raids: Boss gibt nur mit **30 %** einen Gegenstand (Splitter immer). Später prüft der Server Markierung und Würfe | fertig – PC2 |
| P2-50 | **Figur dreht sich beim Angreifen zum Gegner, Kamera dreht beim Laufen mit** (Thomas, 04.12.) | fertig – PC2 (Rückmeldung „Monster-Fehler“) |
| P2-47 | **Animationen fehlen bei manchen Zaubern** (Thomas, 03.12.). Alle 24 Fähigkeiten aus `PortalisSpecCombat.cpp` und die älteren je Skillung mit `-PortalisSkillTest` durchgehen, Liste „Zauber ohne Animation“ anlegen und passende Animationen aus dem Game Animation Sample zuordnen | **fertig (04.12.)** – Liste: ohne eigene Bewegung waren alle Heilzauber (linderndes/rasches Licht, Erneuerung, Heilkreis, Lichtschild, Läuterung, Lichtflut, Segen des Steins), die Stärkungen (Schildblock, Letztes Bollwerk, Steinhaut, Klingenwall, Zweiter Atem, Kampfeswut, Standhaft, Fokus, Kristallbarriere, Sternenzorn, Glut der Ahnen) und Lichtschritt/Windsprung/Rankengriff. `UseSlot` gibt jetzt jeder wirklich ausgelösten Fähigkeit ohne eigene Montage eine Geste: Mana-Nutzer Hände nach vorn (ca. 1,3 s), Wut-Nutzer Schwert hoch (`AM_Hieb_Hoch`). Protokoll `[Animation] <id>: Geste …`. Geprüft mit `-PortalisSkillTest` für Heiler, Krieger und Frostklinge. Grenze: das Projekt hat keine echten Zauber-Animationen (nur Game Animation Sample + Schwerthiebe) – eigene Zaubergesten wären ein späterer Schritt |
| P2-52 | **Monster-Themengebiete** (E67, Thomas 04.12.): Familien je Zone nach `docs/design/MONSTER-THEMEN-UND-VOELKER.md`. Erster Teil fertig: 20 Puppen-Gegner als Wesen aus Teilen. Offen: Fab-Modelle (Paragon) einbinden, sobald Thomas sie geholt hat; Quaternius-Monster für Geister/Elementare; neue Familien (Spinnen, Katzen, Echsen) | in Arbeit – PC2 |
| P2-53 | **Ausgefallenere Völker** (E68): Anbauteile, Effekte und Körperbau je Volk, zuerst Ezhari (Obsidianhörner, Flammenhaar) | offen |
| P2-54 | ~~Test-Exe zum Verschicken~~ → ersetzt durch **Launcher + Server auf Thomas' PC** (Thomas 04.12.: „exe möchte ich nicht. Also Launcher als erstes“). Teil 1 fertig: Server-Routen `/launcher/*`, Freigabe-Skript `tools/release/freigabe.ps1`, Launcher-Programm `launcher/` (Anmelden, Neuigkeiten, Wartung, nur geänderte Dateien laden, Spielen). Offen: Server dauerhaft betreiben (Router-Freigabe, feste Adresse), Spiel liest Anmeldung (`PORTALIS_TOKEN`), dann Mehrspieler. Anleitung: `docs/betrieb/LAUNCHER.md` | in Arbeit |
| P2-55 | **Zusammen spielen auf Thomas' Server** (Thomas 04.12.: „kannst du das ändern, dass man zusammen spielen kann?“, E69): Zonenserver = Editor im Server-Betrieb je Gebiet (`tools/server/zonenserver-starten.ps1`), Ticket über `/world/enter`, Steckbrief je Spieler (Name über dem Kopf, Gestalt, Haut) | in Arbeit – PC2 (3ea6ae2): Code steht, Zonenserver meldet sich an; Zwei-Spieler-Test noch nicht durch (Verbindung lief beim 2. Versuch in Zeitüberschreitung) |
| P2-56 | **Bildstimmung je Gebiet** (Thomas 05.12.: „sparsam, aber eher wie WoW aussehen“ – bunt, klar, gemütlich; nur Stil, keine fremden Designs): `content-data/grafik/stil-<karte>.json` (Farbstimmung, weichere Sonne, Himmelslicht, Ferndunst), abschaltbar mit `portalis.Stil 0` | Falkenrast fertig – PC2 (c2a302c, Thomas: „sieht schon gut aus“); Glutkessel 50727f7; Frostkamm, Grünschleier, Hohe Mark, Zollfeste offen |
| P2-57 | **Figuren mit sichtbarer Kleidung/Rüstung, Element nur auf nackter Haut** (Thomas 05.12.: „Feuer dann nur Hände und da wo keine Rüstung ist, das selbe mit Frost usw.“) | fertig – PC2 (3ea6ae2). Offen: eigene kleine Handflamme (vorhandene Effekte nicht verkleinerbar, daher aus) |
| P2-58 | **Gegner abwechslungsreicher und mit richtigen Angriffen** (Thomas 05.12.: „nicht nur Menschen, die vernünftig angreifen“): vor Falkenrast junge Tiere statt Menschen, Menschen-Gegner mit Waffe und Schwerthieben, Tiere mit zweitem Angriff; danach ungenutzte Tiere (Zentaur, Bulle, Husky) und Quaternius-Monster statt Klotz-Wesen | in Arbeit – PC2 (3896da1; 50727f7: rund 45–50 Monster mehr je Gebiet, näher an den Städten) |
| P2-59 | **NPCs individueller** (Thomas 05.12.): Kleidungsfarben, Größe, Werkzeug (Speer, Axt), verschiedene Ruhe-Animationen; `look`-Block in `content-data/npcs/*.json` | offen |
| P2-60 | **Dichte Wälder** (Thomas 05.12.: „Wälder dichter, auch die Stadt, viel mehr unterschiedliche, echtere Bäume“): Wald zur Laufzeit aus `content-data/grafik/wald-<karte>.json` | Teil 1 fertig – PC2 (50727f7, Falkenrast +6577 Bäume). Offen: mehr Baumarten (nur Schwarzerle vorhanden – braucht kostenlose Baum-Pakete) |
| P2-62 | **Element-Waffen und Element-Fähigkeiten je Volk** (E71, Thomas 05.12.): Schwert/Stab je Volk im Element-Look (Menschen normal + Erde/Kristall, Ezhari Feuer, Aeren Wind/Wirbel, Velthari Ranken/Blätter, Nerai Wasser); gleiche Fähigkeiten, nur Effekte und Animationen je Element. Schritt 1: Waffe mit Element-Material und kleinem Effekt am Griff/Klinge; Schritt 2: Effekte je Fähigkeit und Element | Schritt 1 gebaut (05.12.: `PortalisElementWeapon`, `waffen.json`, Klinge + Hülle + Licht, Velthari mit Ranken; Haare je Volk über `PortalisElementHair`/`haare.json`) – **Leuchten noch zu schwach**, Stab für Zauberer fehlt, Schritt 2 offen |
| P2-63 | **Launcher lädt nur Kleinteile:** Spiel in mehrere Pakete aufteilen (z. B. je Gebiet), damit eine kleine Änderung nicht 2,7 GB neu lädt. Fehlersuch-Datei (.pdb) wird schon nicht mehr ausgeliefert (5954c31) | fertig – PC1 06.12. (9766a4d): pakchunk0 eigene Inhalte 337 MB + 6 Fremd-Pakete, die gleich bleiben. Offen: pakchunk4 (Tiere, 315 MB) ändert sich bei jedem Bau, Ursache unbekannt |
| P2-61 | **Charakterauswahl:** Klick = Vorschau, Doppelklick oder „Beitreten“ = Spiel starten (Thomas 05.12.) | fertig – PC2 (50727f7) |
| P2-64 | **Aktionsleiste per Ziehen umsortieren** (Thomas 06.12.: „Skills anklicken, gedrückt halten, woanders hinziehen“) | fertig – PC1 06.12. (7f8bd2d), Thomas: „geht alles“ |
| P2-65 | **Richtige Schwimm-Animation** (Thomas 06.12.: „das Schwimmen sieht blöd aus, man soll wirklich brustschwimmen usw.“): Brustschwimmen beim Vorwärtsschwimmen, Wassertreten im Stand, später Tauchen. Braucht eine kostenlose Schwimm-Animation, die auf unser Skelett passt (Eintrag in `docs/credits.md`) | offen (nur vorgemerkt) |
| P2-66 | **Gezeitenbucht: einzelne Pfeiler im Wasser aufräumen** (Thomas 06.12.: „im Wassergebiet stehen teilweise nur Pfeiler rum“): Pfeiler ohne Zweck entfernen oder zu etwas Sinnvollem ergänzen (Steg, Brückenrest, Ruine mit Algen) | offen (nur vorgemerkt) |
| P2-67 | **Unter Wasser echt wirken** (Thomas 06.12.: „unter Wasser alles blau, das Gefühl, in echtem Wasser zu schwimmen, vielleicht mit Algen oder Fischen“): blauer Schleier und Nebel, sobald die Kamera unter Wasser ist, gedämpfter Ton, Lichtstrahlen; Algen/Seegras am Grund, kleine Fischschwärme. Nur kostenlose Inhalte | offen (nur vorgemerkt) |
| T-17 | **Element-Effekte beim Zaubern je Volk + Klickzauber zum Ziehen** | offen |
| P2-35 | **Porträt mit echtem Kopf** im Spieler- und Zielfenster statt Buchstabe (Thomas, 01.12.) | offen |
| P2-36 | **Minikarte: viereckige Platte weg, nur der Portalring** (Thomas, 01.12.) | offen |
| P2-37 | **Gebiets- und Weltkarten detailgetreuer, wie schöne Landkarten** (Thomas, 01.12.) | offen |
| P2-38 | **Interagieren immer mit F:** ins Bett legen, Tür öffnen, Klettern … (Thomas, 01.12.) | offen |
| T-16 | **Schneller Start: leere Menü-Welt mit Charakterauswahl, neues Portal-Ladebild, Klettern mit F** | offen – **zuerst** |
| T-15 | **Heilzauber, Heilring und Klickzauber** (PC 1 übernimmt die Heiler-Wirkungen aus P2-20) | offen – **zuerst** |
| T-14 | **Mikroleiste modern** (gemalte Symbole, Leuchten, offener Zustand) | offen |
| T-13 | **Lethwyn neu: begehbare Treppen, Kletterranken, runde Baumhäuser, Netzbrücken** (P2-34 von PC 1) | offen – **zuerst** |
| T-12 | **Startausrüstung je Skillung + eigene Leiste je Skillung mit Symbolen** | offen |
| P2-33 | **Element-Effekte selbst bauen** (Luft, Natur, Wasser) – Bilder und Materialien sind da | offen – nach P2-34 |
| P2-31 | **Leichter Fallschaden** (Thomas, 01.12.: „Fallschaden fehlt, leicht“) | fertig – PC2 (siehe Rückmeldung) |
| P2-32 | **Lava: einsinken, darin schwimmen, Leben verlieren, Auswege** (Thomas, 01.12.) | offen – nach P2-31 |
| T-11 | **Völker sehen nach ihrem Element aus + Aussehen in der Charaktererstellung** | offen – mit T-10 |
| T-10 | **Aktive Quest rechts (nur eine) + Ziel und Richtungspfeil auf der Minikarte** | offen – mit T-8 |
| T-9 | **Neue bunte Fähigkeitssymbole + Wappen der vier Skillungen** (P2-30: Fähigkeiten macht PC 1) | offen – mit T-8 |
| T-8 | **Portale in der Oberfläche: Minikarte im Portalring, Ring ums Porträt, Element-Leiste, hellere Flächen** + Tour-Fix GD/GE | offen – mit T-6/T-7 |
| T-7 | **Ausloggen und am letzten Ort weiterspielen** | getestet – PC2 (siehe Rückmeldungen) |
| T-6 | **Heller, bunter Stil der Oberfläche** (UI-STIL.md) | getestet – PC2 (siehe Rückmeldungen) |
| T-5 | **Skillungen statt Klassen in Erstellung und Auswahl** (siehe „Zum Testen“) | getestet – PC2 (GD/GE nicht prüfbar, siehe Rückmeldungen) |
| T-4 | **Händler und Geld testen** (siehe „Zum Testen“) | offen – nach T-3 |
| T-3 | **Nachtest T-1/T-2 + Spielname** (siehe „Zum Testen“) | offen – sofort |
| P2-29 | **Frostkamm → Windkamm umbenennen** (Karte, Tour, Tor, Gebietskarte, Charakter-Heimat) und **Reh, Keiler, Nebelhirsch** in Falkenrast | offen – nach T-3 |
| P2-28 | **Logo „Portalis – Way of Elements“** (E64): Untertitel ins Logo, Ring in **fünf** Farben (Erde, Feuer, Luft, Natur, Wasser) wie das neue Symbol `game/Content/Slate/Logo/portalis_icon.png` | offen – nebenbei |
| T-2 | **Ausrüstung anlegen testen** (siehe „Zum Testen“ unten) | getestet – PC2 (1 Fehler, siehe Rückmeldungen) |
| T-1 | **Oberfläche von PC 1 testen** (siehe „Zum Testen“ unten) – Mikroleiste, Charakterfenster, Abenteuerführer, Gruppenfenster, Namensschilder | getestet – PC2 (2 Punkte, siehe Rückmeldungen) |
| P2-23 | **Frostkamm wird Windkamm** (E51, Thomas 01.12.: Luft statt Frost) – Hochgebirge des Luftvolks: Wind, schwebende Felsen, Hängebrücken, Windräder | fertig – PC2 (siehe Rückmeldung) |
| P2-24 | **Wasserwelt „Gezeitenbucht“ mit Maelis** (E52, fünftes Volk Nerai) – Küste, Brandung, Pfahlstadt auf Riffen | gebaut (05.12.): Karte, Nerai spielbar, 20 Figuren, 7 Quests, 27 Gegnerlager, Gebietskarte, Weltkarte (Südwestküste am Westmeer). Meer-Dunst je Bildpunkt (war weiß). Portal-Bild aus der Luftaufnahme. Offen: Test mit echtem Spielen, Weg vor den Lehrern glänzt im Gegenlicht |
| P2-25 | **Backend: Vor- und Nachname** (Thomas, 01.12.) – `characters` mit `first_name`/`last_name` (je `^[A-ZÄÖÜ][a-zäöüß]{1,15}$`), ganzer Name eindeutig (ohne Groß/Klein), `POST /characters` nimmt beide; Völker `nerai` (vorbereitet) und `rhimen` = Aeren beachten. Das Spiel-Menü (PC 1, `PortalisCharacters.cpp`) prüft schon genauso | offen – klein, nebenbei |
| P2-19 | **Questsystem im Spiel** – Figuren vergeben Quests aus `content-data/quests/`, Questbuch, Verfolger am Rand, Belohnung | erster Stand fertig – PC2 (siehe Rückmeldung) |
| P2-20 | **NEU: Vier Skillungen für jeden Charakter** (E65/E66) – Tank, Nahkampf, Fernkampf, Heiler mit je 8 Fähigkeiten, Wechsel, Volks-Effekte, Animationen | offen – nach P2-19 |
| P2-21 | **Tiermodelle und Figuren-Teile suchen** (Tiere, dazu Rüstungen/Haare/Gewänder für die fünf Völker nach E53) – nur kostenlos, Vorschlagsliste für Thomas | in Arbeit – PC2 (Tiere eingebaut, siehe Fragen an PC 1) |
| P2-22 | Kleinkram: Tour-Kamera G1/F1/N1 steckt in der Figur, `engine-finden.ps1` ohne Laufwerk D: | offen – nebenbei |

**PC 1 macht gleichzeitig (Dateien bitte nicht anfassen):** Gebietskarten in die Taste M mit Spielerpunkt (`PortalisHUD.cpp`), Zielauswahl bei den Portalmagierinnen – Falkenrast bekommt Tore zu allen drei Welten (`PortalisPortal.h/.cpp`), Glutkessel weiter ausbauen (Pflanzen, Dampfquellen, Lava macht Schaden, Figuren in Asharra – dafür nutze ich deine `APortalisNpc`, nur Aufruf in `PortalisZoneSpawns.cpp` im Glutkessel-Block).
**Kleine Änderung in deiner `PortalisNpc.h/.cpp` (PC 1, 01.12.):** neue Haut `EPortalisNpcSkin::Ezhari` (Aschehaut mit Glut) für die sieben Figuren in Asharra – bitte vor deinem nächsten Schritt `git pull`.
**Antwort zur Spiegelung (P2-14, Punkt 1):** So lassen, nichts neu bauen. Die Karten zeigen es wie im Spiel – das zählt.

### Stand PC 1 am 01.12. (bitte einmal lesen, dann `git pull`)
Thomas: „gib PC 2 alle Infos“. Das hat PC 1 heute gebaut, und das ist für dich wichtig:

**Entscheidungen von Thomas (`docs/ENTSCHEIDUNGEN.md`)**
- **E51:** Luft statt Frost → dein Frostkamm wird Windkamm (P2-23).
- **E52:** Wasser ist das fünfte Volk (Nerai, Gezeitenbucht, P2-24).
- **E53:** Aussehen der Völker nach dem Vorbild `docs/bilder/vorbild-charactere.jpeg`.
- **E54:** Planung der Projektleitung übernommen (`docs/planung/PLANUNG-2026-12-01.md`).
- **E55:** fünf Elementarrufe und fünf Höfe, Ruf gibt nur Kosmetik.
- **Neu: Leitplanken für jede neue Technik** in `docs/01-Gesamtarchitektur.md`, Abschnitt „Leitplanken aus der Planung vom 01.12.2026“:
  - Quests in großer Menge
  - Transmog getrennt von Werten
  - Fenster als Bausteine
  - NPC-Tagespläne als Daten
- Gilt besonders für dein Questsystem (P2-19).
- Thomas (zu dir gesagt): „lieber Grafik sparen, damit das Spiel überall läuft“. Das gilt für alle.

**Reisen und Karte**
- **Portale:** Elwine in Falkenrast fragt jetzt nach dem Ziel: Asharra, Velmhir oder Lethwyn. Dafür gibt es `APortalisPortalNpc::AddTarget` und das Auswahlfenster.
  - Der echte Gang durchs Tor ist geprüft: `portalis.TorTest Frostkamm` öffnet das Tor und stellt den Spieler hinein. Er kommt dann bei Ylva an.
  - Deine Magierinnen in Velmhir und Lethwyn führen weiter nach Falkenrast. Weitere Ziele gibst du ihnen mit `AddTarget` (der Zeiger kommt aus `PortalNpc(...)`).
- **Taste M = Gebietskarte** mit mitlaufendem Punkt „Du“ und Umschalter Gebiet/Welt (`PortalisHUD.cpp`, `FindZone`). Sie nutzt deine `<gebiet>.png/.json` (`mitteWeltCm`, `bildpunkteJeMeter`, `groesseBild`).
  - Für die Gezeitenbucht bitte in `FindZone` eine Zeile ergänzen. Das darfst du.

**Glutkessel (PC 1)**
- Niagara-Feuer auf dem Herdstein und in den Schalen
- Glutblumen, Obsidianhain, Dampfquellen mit dem Lager der Fremden
- Lava verbrennt (`PortalisHazards.cpp`). Hinweis: Die Lavafläche hat trotz `NoCollision` eine Kollision, man läuft darauf. Das ist bei deinem Wasser vermutlich genauso.
- 7 Figuren mit deiner `APortalisNpc`, neue Haut `EPortalisNpcSkin::Ezhari` in deiner Datei

**Taschen und Beute**
- `UPortalisInventorySubsystem` (`PortalisInventory.h`): `Add`, `CountOf`, `Remove`, `RollLoot`, Questbeute über `IsQuestActive`.
- Taste B/I öffnet die Taschen. Testbefehle: `portalis.Gib`, `portalis.Beute`.
- Für P2-19 steht alles bei der Aufgabe.

**Charaktermenü (wichtig für deinen Code!)**
- Charaktere sind jetzt frei anlegbar: bis 10, Volk, Klasse, Frau/Mann, Gestalt, **Vor- und Nachname**. Auswahl und Löschen gehen mit Rückfrage.
- Code in `PortalisCharacters.h/.cpp`, Menü in `PortalisCharacterSelect.cpp`.
- **Die Kennung eines Charakters ist nicht mehr das Volk.** Alte Charaktere heißen weiter `mensch`, `ezhari`, `rhimen` und `velthari`, neue bekommen `c<zahl>`. Deshalb immer so prüfen:
  - Volk über `Active().PeopleId`
  - Klasse über `Active().ClassId`
  - Speicherort über `Section()`
- Jedes Volk kann zusätzlich Krieger spielen.
- Spielbarkeit steht jetzt bei **Volk und Klasse**, nicht mehr am Charakter. Für Nerai also in `Peoples()` `bPlayable` beim Volk `nerai` und in `Classes()` bei `gezeitenwaechter` auf `true` setzen (P2-24).
- Testbefehle:
  - `portalis.NeuerCharakter Vorname Nachname volk klasse [Frau|Mann]`
  - `portalis.Charakterwahl [erstellen]`
  - `-PortalisOhneAuswahl` gilt weiter.
- Tour-Bilder G0/GK.
- Das Backend stellst du auf Vor- und Nachname um (P2-25).

**Sonstiges**
- Zerah hat dauerhafte kleine Flammen in den Händen (`PortalisFireForm.cpp`, `NS_Fire_Small_Simple` brennt in einer Schleife – gut für Effekte, die bleiben sollen).
- **Deine Bitten erledigt:** `fab-sync.ps1` kennt jetzt *Animal Variety Pack* und *Megaplants Norway Spruce*.
- **Falkenrast-Wolf:** Du darfst in `PortalisMonster.cpp` bei `soeldner` (Graufichtenwolf-Platzhalter) `M.Animal = TEXT("Wolf")` setzen. Prüfe das mit Tour 23/24.
- Für Thomas neu: Daten-KI-Aufgaben in `docs/AUFGABEN-DATEN.md` (D-1 bis D-4). Fehler in den Daten weiter dort oder unter „Fragen“ melden.

### P2-26 Quaternius-Tiere (Thomas, 01.12.: „dann soll sie weiter machen mit Quaternius Tiere“) – jetzt zuerst
[Quaternius](https://quaternius.com) bietet **CC0**-Pakete, also frei verwendbar und kostenlos. Für uns passen vor allem *Ultimate Animated Animal Pack*, *Animated Animal Pack*, die Monster-/Kreaturen-Pakete und die Fisch- und Meerestiere für die Gezeitenbucht.

**So vorgehen**
- **Laden:** Lizenz auf der Seite prüfen (muss CC0 sein) und in `docs/credits.md` eintragen.
  - Wenn möglich per Skript laden (`tools/assets/quaternius_laden.py`, wie `polyhaven_laden.py`, nach `downloads/`).
  - Geht der Download nur im Browser, die Dateien committen. Low-Poly-Dateien sind klein, über Git LFS.
- **Import per Python im Editor** (neues Skript, z. B. `tools/editor-scripts/quaternius_import.py`) nach `game/Content/Quaternius/`, mit Skelett und Animationen (Laufen, Rennen, Angriff, Tod, Stehen).
- **Einbinden** über dein Feld `Animal`/`AnimalSkin` in `FPortalisMonsterType`, so wie beim Animal Variety Pack. Fehlt das Paket, bleibt die Puppe.
- **Welche Arten zuerst** (Puppen ersetzen, Daten in `content-data/creatures/`):
  - Falkenrast: Graufichtenwolf, Reh, Keiler, Hirsch
  - Grünschleier: Dornfuchs, Leuchtschnecke, Rindenkäfer (falls es passende gibt)
  - Windkamm: Bergwolf, Schneehuhn, später Greif/Klippenschwinge
  - Gezeitenbucht: Strandkrabbe, Riffhai
  - Feuerwesen bleiben unsere eigenen Figuren.
- **Stil prüfen:** Quaternius ist Low-Poly mit einfachen Farben, unsere Welt ist eher realistisch.
  - Bitte je Tier ein Vergleichsbild in unserer Welt machen (`docs/bilder/p2-26-*.jpg`).
  - Wenn nötig, mit eigenem Material angleichen (Fell-Farbe, Rauheit).
  - Passt ein Tier gar nicht, unter „Fragen an PC 1“ melden. Thomas entscheidet.
- **Leistung:** Low-Poly ist gut für „überall lauffähig“. Bildrate in der Tour mit angeben.
- Danach weiter mit P2-23 → P2-19 → P2-20 → P2-24.

### P2-23 Frostkamm wird Windkamm (E51, Thomas 01.12.: „statt Eis eher Luft“)
Thomas hat entschieden: Das vierte Element ist **Luft**, nicht Frost. Das Luftvolk lebt im **Hochgebirge** – dein Frostkamm-Gelände bleibt, die Welt wird umgebaut. Bitte **vor P2-19**:
- **Gelände** (`PortalisFrostkamm.cpp`): Tal und Gipfel bleiben. Den **Gletscher** in Fels, Geröll und Bergwiesen umwandeln (Schnee nur oberhalb von ca. 250 m und an den Gipfeln). Gefrorener See → **Bergsee mit Wasser** (dein Gletscherwasser-Material), Eisfall → **Wasserfall in einer Windschlucht**. Die heißen Quellen bleiben.
- **Luft sichtbar machen:** **schwebende Felsen** (einzelne Brocken bis Inselchen 5–40 m über dem Boden, einige mit Gras und kleinen Bäumen, Ketten/Seile nach unten), **Hängebrücken** zwischen Felsen und Galerie, **Windräder** und Windfänger auf den Dächern von Velmhir, **Fahnen und Wimpel** (Stoff – `M_Portalis_Tuch`), Adlerhorste an den Klippen. Wenn möglich Gras und Fahnen mit Wind-Bewegung (World Position Offset im Material).
- **Velmhir:** Steinhäuser bleiben, aber **keine Eisblöcke/Eisfenster/Eiskuppel** mehr – stattdessen Holzaufbauten, Windräder, Tuchdächer; die Halle in der Wand wird **Halle der Winde** (offene Bögen statt Eis).
- **Pflanzen:** Zwergkiefern bleiben (Gebirge), Eisblumen → **Windblumen** (helle, zarte Blüten, leuchten schwach weiß-türkis).
- **Gegner (Vorschlag – die Daten stellt die Daten-KI um, Liste unten):** schneehuhn bleibt, schneewolf → `bergwolf`, erschrockener-reifling → `erschrockener-windling`, seeschatten → `nebelschatten`, spaltenwurm → `klippenschwinge` (Raubvogel), erwachter-raureifwaechter → `erwachter-sturmwaechter`. Bis die Daten da sind, die alten Kennungen weiter benutzen und nur Aussehen/Farbe ändern (hell, türkis-weiß statt eisblau).
- **Volkshaut:** Rhimen-Eis → **Aeren**: helle Haut mit feinen, hellen Windlinien (türkis-weiß), kein Eis. In `PortalisNpc.cpp` die Rhimen-Haut entsprechend umfärben.
- **Kalte Kammer:** vorerst so lassen (später Umbau zur Windkammer, eigene Aufgabe).
- **Namen:** Karte und Dateien dürfen erst einmal `Frostkamm` heißen (Kartenname steckt im Code, in der Charakterwahl und bei den Toren). Umbenennen auf `Windkamm` machen wir gemeinsam, wenn die Daten umgestellt sind – bitte vorher unter „Fragen“ melden.
- Tour-Bilder `docs/bilder/p2-23-*.png`, in kleinen Schritten pushen (erst Gelände, dann schwebende Felsen und Brücken, dann Stadt, dann Gegner).

### P2-24 Wasserwelt „Gezeitenbucht“ mit Maelis (E52, Thomas 01.12.: „Fünf Völker sofort“)
Nach P2-23, gebaut wie deine anderen Welten (`PortalisGezeitenbucht.cpp`, `welt_gezeitenbucht_bauen.py`, `gezeitenbucht_bauen.ps1`, Karte `Gezeitenbucht.umap` in `.gitignore`).
- **Gelände:** Bucht mit Steilküste und Sandstrand, vorgelagerte Riffe und Felsinseln, Gezeitentümpel, Mangroven/Schilf am Flussdelta, eine Grotte. Meer = eine große Wasserfläche wie unsere Lava (eigenes Meer-Material mit Wellen und Schaum an der Küste).
- **Maelis:** Stadt auf Pfählen und Riffen, Stege und Brücken, Häuser aus hellem Stein, Muschelkalk und Treibholz, Netze, Boote, Leuchtturm. Hauptplatz mit Brunnen/Wasserbecken.
- **Gegner (Vorschlag, Daten folgen über die Daten-KI, D-2):** Strandkrabbe St. 1, Riffhai 3, Gischtgeist 4, Schlickkriecher 5, Tiefenrufer 6, Gezeitenwächter-Golem 8 – bis zu den Daten eigene Kennungen in `MakeTypes()` (Werte nach P2-5), Haut über `M_Portalis_Ezhari_Haut` in Blau-Türkis.
- **Portalmagierin** am Hafen (Tor nach Falkenrast), Bild `game/Content/Slate/Portal/gezeitenbucht.jpg`. In `PortalisCharacters.cpp` bei Maren (`nerai`) `bPlayable = true` setzen, sobald die Welt steht – Klasse baut PC 1.
- Figuren der Nerai über `EPortalisNpcSkin` (neue Haut `Nerai`: blaue Haut, schimmernde Schuppenlinien).
- Gebietskarte `gezeitenbucht.png/.json` wie P2-16; Tour W1–W…, Bilder `docs/bilder/p2-24-*.png`.

**Zu P2-21 (Figuren-Teile, E53):** Thomas möchte die Völker so wie im Vorbild `docs/bilder/vorbild-charactere.jpeg` (nur interne Vorlage!). Bitte zusätzlich **kostenlose** Quellen für Rüstungsteile, Gewänder, lange Haare, Flossen/Ranken suchen (Fab „Free“, MetaHuman Creator, CC0) und in die Liste unter „Fragen an PC 1“ schreiben.

### P2-19 Questsystem im Spiel (Thomas, 01.12.: „Grund weiter bauen“)
**Neu (E54, Leitplanken in `docs/01-Gesamtarchitektur.md`, Abschnitt 1):** gleich für **tausende Quests** bauen – beim Laden einen Index (nach Geber, Abgabe, Gebiet, Gegnerart, Gegenstand), nie alle Quests durchsuchen; Zielarten als erweiterbare Liste; Quests **verfolgen/abwählen** (`tracked`, Obergrenze als Einstellung); Ziele verfolgter Quests in der Welt **hervorheben** (Umriss an Gegner/Gegenstand, „3/8“) und als **Kreis auf der Gebietskarte** (Ort aus `spawns/` bzw. deinen Gebietskarten-JSONs).
Die Daten sind fertig (278 Quests in `content-data/quests/`, Ziele `toeten`, `erreichen`, `sammeln`, `sprechen` …, Geber `giver`, Abgabe `turnIn`, Texte `intro`/`done`). Bitte daraus den ersten spielbaren Questablauf bauen:
- **Neue Dateien** `PortalisQuests.h/.cpp` (z. B. `UPortalisQuestSubsystem`, GameInstance): Quests laden, Zustand je Charakter in `GameUserSettings.ini` unter `PortalisCharacters::Section()` speichern (wie Stufe/EP – Charakterwechsel muss gehen).
- **Figuren:** In deiner `PortalisNpc.cpp` beim Ansprechen: Quest verfügbar → Fenster mit `intro` und „Annehmen“; fertig → `done` und „Abschließen“. Über dem Kopf **gelbes „!“** (verfügbar) bzw. **„?“** (abgeben). Voraussetzungen `prerequisites`/`prerequisitesAny` und `level` beachten.
- **Taschen gibt es jetzt (PC 1, `PortalisInventory.h`):** `UPortalisInventorySubsystem` (GameInstance) mit `Add`, `CountOf`, `Remove`; Beute würfelt `RollLoot` beim Töten. **Questbeute** (`loot[].quest`) fällt nur, wenn du `IsQuestActive` setzt (`Inv->IsQuestActive = [](FName Quest){ … };`). Für `sammeln` also einfach `CountOf(item)` prüfen und beim Abgeben `Remove`. Taste B/I öffnet die Taschen.
- **Ziele:** `toeten` – in `PortalisCombat.cpp` darfst du in `OnMonsterKilled` **eine Zeile** ergänzen, die dein Subsystem benachrichtigt (Art-ID steht im Monster). `erreichen` – Ort aus deinen Gebietskarten-JSONs (`<gebiet>.json`), Radius ca. 40 m. `sammeln` erst einmal als „Gegenstand fällt beim Töten“ mit Chance aus `creatures/<art>.json` → `loot` (nur Questbeute).
- **Anzeige:** Questverfolger rechts unter der Minikarte-Stelle (Name + „Junge Glutlinge 3/6“), Questbuch auf Taste **L** (Liste links, Text rechts, „Abbrechen“). Eigene Slate-Datei, z. B. `PortalisQuestUi.cpp`. Esc schließt das Fenster (eine Zeile in `PortalisSettingsMenu.cpp` wie bei der Karte erlaubt).
- **Belohnung:** EP aus der Quest (`rewards`), über `UPortalisCombatSubsystem::GrantXp` (ist schon öffentlich).
- **Zuerst Frostkamm und Grünschleier** (deine Figuren stehen schon), dann Falkenrast. Im Glutkessel stelle ich gerade die Figuren auf – sobald sie stehen, gehen dort die Quests automatisch mit.
- Prüfen per Tour/Testschalter (z. B. `-PortalisQuestTest`: Quest annehmen, Ziele per Konsole erfüllen, abgeben), Bilder `docs/bilder/p2-19-*.png`. In kleinen Schritten pushen.

### P2-20 NEU: Vier Skillungen für jeden Charakter (E65, E66 – ersetzt den alten Text darunter)
Thomas hat entschieden: **keine festen Klassen.** Jeder Charakter kann **Tank, Nahkampf, Fernkampf und Heiler** spielen und jederzeit außerhalb des Kampfes wechseln. Das Volk bestimmt nur Element, Namen, Animationen und Effekte.
- **Plan mit allen Fähigkeiten, Zahlen, Animationen:** `docs/planung/SKILLUNGEN-FAEHIGKEITEN.md`, Teil 1–7.
- **Im Kampfcode:**
  - Statt `ClassId` (krieger/glutrufer/…) gilt die **aktive Skillung** `tank | nahkampf | fernkampf | heiler`.
  - PC 1 stellt `PortalisCharacters` darauf um und meldet das unter „Zum Testen“.
  - Dein Glutrufer-Code (`PortalisFireCombat.cpp`) wird zur **Fernkampf-Skillung aller Völker**, mit Element-Effekt je Volk.
  - Die Sturmklinge ist die **Nahkampf-Skillung der Aeren**, die Wurzelheilerin die **Heiler-Skillung der Velthari**.
- **Reihenfolge:**
  1. Tank (Schild, Block)
  2. Heiler (mit Mouseover/Klickheilung, Heilkreis, Dispel, E61)
  3. Fernkampf aus dem Glutrufer verallgemeinern
  4. Nahkampf
  - Danach Volks-Effekte (5 Elemente) und Volksfähigkeiten.
- **Animationen:** zuerst Quaternius „Universal Animation Library“ (CC0) prüfen (Teil 7.6), dann Fab-Liste für Thomas.
- **Freispiel-Quests** (Lehrer, ab Stufe 5) laufen über dein Questsystem (P2-19). Die Daten kommen von der Daten-KI (D-7).
- **Kampfwerte aus der Ausrüstung** (`GetEquippedStats`) gleich mit einbauen.

**(Alter Text, überholt durch E65:)**
### P2-20 Klassen für Rhuna (Sturmklinge, E51) und Lyth (Wurzelheilerin)
**Neu (E59, E61, Leitplanke 12):**
- Fernkampf ist jetzt die eigene Klasse **Magier**, der Priester ist nur noch Heiler. Für die Wurzelheilerin bitte gleich die Heiler-Werkzeuge vorsehen:
  - Klickheilung über das Spielerfenster (später Gruppenfenster)
  - Mouseover-Heilung
  - ein Dispell gegen eine Schwächung
  - ein Heilkreis am Boden
- Im Einzelspieler-Prototyp reicht: Heilen wirkt auf das Maus-Ziel, sonst auf das gewählte freundliche Ziel, sonst auf sich selbst.
Vorbild ist die Glutruferin (`PortalisFireCombat.cpp`, PC 1): eigene Datei je Klasse, Aufruf aus `UseSlot`/`Tick`. Es gibt in den Daten nur `classes/krieger.json` und `priester.json` – die Elemente sind Spielarten davon:
- **Sturmklinge** (statt Frostklinge, E51) = Krieger-Fähigkeiten **in Windgestalt**: schnell und beweglich, Windstöße statt Steinsplitter (hell, weiß-türkis, Staub und Blätter wirbeln). Dazu **Rückstoß** (Windstoß wirft Gegner 3 m zurück) und ein **Sprung nach vorn** statt Ansturm. Neue Datei `PortalisAirCombat.cpp`; Kennung bleibt vorerst `frostklinge`/`rhimen`, bis die Daten umgestellt sind (siehe P2-23).
- **Wurzelheilerin** = Priester **in Naturgestalt**: ein Heilzauber (`linderndes-licht` → „Wurzelgabe“), eine Heilung über Zeit (`erneuerung`), ein Schutz (`lichtschild` → „Rindenhaut“), ein Schadenszauber zum Questen (`lichtschlag` → „Dornenschuss“). Heilt sich selbst, wenn kein freundliches Ziel gewählt ist. Neue Datei `PortalisNatureCombat.cpp`.
- In `PortalisCombat.cpp` darfst du **nur** die Stellen ergänzen, an denen heute `glutrufer` steht (`LoadAbilities`, `LoadBar`-Vorgabe, `UseSlot`, `Tick`, Mana in `EnsurePlayerUnit`) – je ein `else if` für `frostklinge` / `wurzelheiler`. Symbole: deine `symbole_zeichnen.py` um Frost-/Natur-Fassungen ergänzen.
- Optional: Rhuna/Lyth mit Volkshaut wie deine NPCs (Rhimen-Eis, Velthari-Rinde) – über die Charakter-Figur in `PortalisCharacters.cpp` und eine Funktion wie `UpdateFireForm` in neuer Datei.

### P2-21 Tiermodelle (nebenbei)
Schneehuhn, Wölfe, Fuchs, Käfer, Schnecke sind heute Menschenpuppen. Bitte **kostenlose** Tiermodelle mit Animationen suchen (Fab „Free“, CC0-Seiten wie Quaternius/Kenney/Poly Pizza) und **unter „Fragen an PC 1“ als Liste** eintragen: Name, Link, Lizenz, welche unserer Arten es ersetzt. Thomas klickt sie an, dann bindest du sie ein. Nichts kaufen.

### P2-22 Kleinkram (nebenbei)
- Tour-Bild 1 je Gebiet (G1/F1/N1): Kamera steckt in der Figur – in `PortalisTourSubsystem.cpp` den Abstand prüfen.
- `tools/engine-finden.ps1`: ohne Laufwerk D: abbrechen verhindern (Test-Path vor Join-Path). Diese Datei darfst du dafür ändern.

### P2-14 / P2-15 Frost- und Natur-Welt (Thomas, 30.11. abends)
**Vorlage ist der Glutkessel (Feuer), den PC 1 heute gebaut hat – bitte genau so aufbauen** (Commit 08cbc3e):
- Bauplan: `docs/design/STARTGEBIETE.md`, Abschnitte Frost (Frostkamm/Velmhir) und Natur (Grünschleier/Lethwyn) – Größe, Lage der Orte, Böden, Wasser, Bewuchs, Licht stehen dort. Aussehen der Völker: `VOELKER-AUSSEHEN.md`, Tiere/Monster: `KREATUREN.md` und `content-data/creatures/`.
- **Gelände per C++-Höhenfunktion**, wie `game/Source/PortalisEditor/Private/PortalisGlutkessel.cpp` (`GlutkesselHeight` → `BuildGlutkesselTerrain` → `BuildGlutkesselLava`). Neue Dateien `PortalisFrostkamm.cpp` / `PortalisGruenschleier.cpp`; die Deklarationen in `PortalisWorldBuilder.h` darfst du **ergänzen** (nur neue Zeilen). 2 × 2 km = `ComponentsPerSide 8`, Mitte (0, 0) = Hauptort, x = Unreal-X, y = Unreal-Y in Metern. **Höhen über ±256 m brauchen `ZScale 200`** (wie im Glutkessel), sonst wird abgeschnitten.
- **Karte per Python**, wie `tools/editor-scripts/welt_glutkessel_bauen.py`, und ein Bauskript wie `glutkessel_bauen.ps1` (neue Dateien `welt_frostkamm_bauen.py`, `frostkamm_bauen.ps1` usw. darfst du anlegen). Karten: `game/Content/Portalis/Maps/Frostkamm.umap` / `Gruenschleier.umap` – **nicht committen**, in `.gitignore` eintragen (wie Falkenrast/Glutkessel; jeder PC baut sie per Skript).
- **Böden:** In `tools/editor-scripts/material_boden_bauen.py` darfst du in `SETS` und `TINT` je einen Eintrag `"frost"` / `"natur"` ergänzen (Aufruf mit `PORTALIS_BODEN_SET=frost`), Poly-Haven-Namen in `tools/assets/polyhaven_laden.py` → `NAMES` ergänzen. Vorher mit `curl -r 0-10 …/2k/<name>/<name>_diff_2k.png` prüfen, ob es den Namen gibt. Poly-Haven-Böden sind oft zu hell → mit `TINT` abdunkeln. Eis/Wasser/Leuchtpflanzen: eigene Materialien per Skript wie `material_lava_bauen.py` (neue Dateien).
- **Stadt und Details:** Häuser, Zäune, Steine aus `/Game/ElderboomVillage/Meshes/` (umgefärbt über Material-Instanzen) – oder freie Fab-Pakete: **erst unter „Fragen an PC 1“ vorschlagen**, Thomas muss sie anklicken (nur kostenlose!). Bäume für die Natur-Welt: `SM_BlackAlder_*` (siehe `welt_falkenrast_bauen.py`, Funktion `BuildFalkenrastForest`).
- **Monster:** **`PortalisZoneSpawns.cpp` gibt es jetzt schon** (PC 1, Glutkessel): in `UPortalisZoneSpawnSubsystem::Spawn` je Karte einen Block `else if (Map.EndsWith(TEXT("Frostkamm")))` mit `Camp(...)` und `PortalNpc(...)` **ergänzen**. Neue Arten in `PortalisMonster.cpp` → `MakeTypes()` **ergänzen** (bestehende Einträge nicht ändern); Arten ohne Menschenfigur bekommen `MaterialPath`/`Glow`/`CrackColor`/`SkinColor` (Beispiel `junger-glutling`).
- **Portal-Magier:** Jede Hauptstadt bekommt eine Portalmagierin (`PortalNpc(...)`, Bild der Zielwelt `game/Content/Slate/Portal/<gebiet>.jpg`, 1024 × 1024). Für den Frostkamm z. B. ein Tor nach Falkenrast; in `PortalisCharacters.cpp` dann `bPlayable = true` für Rhuna (Frostklinge) bzw. Lyth (Wurzelheilerin) – Klassen-Fähigkeiten baut PC 1. Werte nach den Regeln aus P2-5. Tiermodelle haben wir keine: Mannequin mit eigenem Material (Beispiel Felsling = Stein, Feuergestalt = `material_ezhari_bauen.py` + `PortalisFireForm.cpp`), z. B. Eisling = Eis, Rankenwesen = Rinde/Moos.
- **Bilder-Tour:** in `PortalisTourSubsystem.cpp` darfst du einen Block wie `if (InWorld.GetMapName().Contains(TEXT("Glutkessel")))` mit eigenen Bildern (`F1_…`, `N1_…`) ergänzen. Ergebnisbilder bitte als `docs/bilder/p2-14-*.png` committen.
- **Hinkommen:** PC 1 baut als Nächstes `portalis.Reise <Gebiet>`; bis dahin Konsole `open Frostkamm`.
- **In kleinen Schritten pushen** (erst Gelände + Böden + Licht mit Bildern, dann Stadt, dann Pflanzen, dann Monster) – PC 1 prüft jeden Schritt.

**Was beim Glutkessel schiefging (bitte gleich vermeiden):**
1. `unreal.Color(255, 110, 30, 255)` in Python ist **nicht** R,G,B → Licht wurde blau. Immer `unreal.Color(r=…, g=…, b=…, a=…)`.
2. In Git Bash wird `/Game/…` auf der Befehlszeile zu `C:/Program Files/Git/Game/…` → Thomas bekam eine Fehlermeldung. Immer `MSYS_NO_PATHCONV=1` davor (oder PowerShell nutzen).
3. `LevelEditorSubsystem.new_level` schlägt fehl, wenn die Karte im selben Lauf gelöscht wurde → vorhandene Karte öffnen und alle Objekte entfernen (siehe `welt_glutkessel_bauen.py`).
4. Nebel: `fog_density 0.035` = alles rosa-milchig. Gut: **0.012**, Abfall **0.12**.
5. Material-Fehler sieht man nur im Protokoll: nach jedem Lauf `Saved/Logs/Portalis.log` nach **`Failed to compile Material`** durchsuchen (dann wird das graue Standardmaterial gezeigt). `PreSkinnedPosition` geht nur über einen `VertexInterpolator`.
8. **`unreal.Rotator(a, b, c)` ist (roll, pitch, yaw)** – die Häuser in Asharra lagen deshalb schief. Immer `unreal.Rotator(pitch=…, yaw=…, roll=…)`.
6. Bilder in Slate: `FSlateImageBrush` mit Dateipfad bleibt weiß (hast du schon gemerkt) – Karte nutzt `FImageUtils::ImportFileAsTexture2D`.
7. Die Lava ist **eine** große Fläche auf 0 m; See und Rinnen sind tiefer ins Gelände geschnitten. Für Wasser/Eis geht das genauso und ist viel einfacher als Wasser-Splines.

### P2-16 Gebietskarten für die Taste M
Die Taste **M** öffnet schon die Weltkarte (`UPortalisHUDSubsystem::MakeMapWindow` in `PortalisHUD.cpp`, Bild `game/Content/Slate/Karte/weltkarte.png`, „Du bist hier“ nach `weltkarte_orte.json`).
Bitte je Gebiet eine **gezeichnete Gebietskarte** im Stil der Weltkarte (Python + Pillow, neues Skript `tools/assets/gebietskarten_zeichnen.py`):
`game/Content/Slate/Karte/<gebiet>.png` (2048 × 2048, Draufsicht 2 × 2 km, Norden oben) + `<gebiet>.json` mit den Orten in **Metern** (gleiche Koordinaten wie im Bauplan, Mitte 0, 0).
Erst `falkenrast` und `glutkessel` (Lage aus STARTGEBIETE.md bzw. `PortalisGlutkessel.cpp`), dann deine neuen Gebiete. Den Umschalter Welt/Gebiet und den Spielerpunkt baut PC 1 ein, sobald die ersten zwei Bilder da sind.

### P2-13 Weltkarte der vier Elementebenen (Thomas' Wunsch für die Homepage)
Eine **gezeichnete Fantasy-Weltkarte** (Pergament-Stil, wie eine Karte in WoW/Herr der Ringe), Skript `tools/assets/weltkarte_zeichnen.py` (Python + Pillow, gern auch zusätzlich SVG):
- Inhalt aus `docs/design/STORY.md`, `STARTGEBIETE.md`, `ELEMENTE.md` und `content-data/zones/*.json` (Namen, Stufenbereiche, Lage zueinander).
- Die **vier Elementebenen** deutlich erkennbar: **Erde** (Menschen, Falkenrast), **Feuer** (Ezhari, Glutkessel/Asharra), **Frost** (Rhimen, Frostkamm/Velmhir),
  **Natur** (Velthari, Grünschleier/Lethwyn) – je eigene Farbwelt und Landschaftszeichen (Berge, Lava, Gletscher, Riesenwald), dazu die **gemeinsamen Gebiete**
  in der Mitte (Brückenmarkt usw.) und Andeutungen der „Anderen Seite“.
- Ausgaben: `docs/bilder/weltkarte.png` (3840 × 2160, für die Homepage), `docs/bilder/weltkarte_klein.jpg` (1920 × 1080), **ohne** und **mit** Beschriftung
  (`…_ohne_text.png`, damit die Homepage eigene Texte darüberlegen kann), außerdem eine Liste der Orte mit Bildkoordinaten als JSON (`docs/bilder/weltkarte_orte.json`) für eine klickbare Karte.
- Nur eigene Zeichnung oder CC0-Material (Quelle in `docs/credits.md`), Schriften mit freier Lizenz.
- Zwei Entwürfe sind willkommen – Thomas sucht aus. Rückmeldung mit kurzer Beschreibung, was wo liegt.

### P2-10 Backend: Beute und Inventar
Damit Monster später Beute fallen lassen (Spiel-Prototyp folgt bei PC 1):
- Migration für `item_instances` (id, character_id, item_id, count, enhancement 0–10, created_at) – Grundlage auch für VERBESSERUNG.md.
- Reine Funktion `rollLoot(creature, rng)` in `backend/src/modules/loot/` mit den `loot`-Einträgen aus `content-data/creatures/*.json`
  (`chance`, `min`/`max`, `quest`-Beute nur bei passender aktiver Quest – Quest-IDs als Parameter). Zufall als Parameter → testbar.
- Interner Endpunkt `POST /internal/characters/:id/loot` `{ creature, activeQuests }` → gewürfelte Gegenstände ins Inventar, Antwort = Liste.
  Stapel bis `stackSize` aus den Item-Daten; Inventargröße aus Taschen (`bagSlots`) + Grundplätze 16 – voll → Antwort `inventoryFull`.
- `GET /internal/characters/:id/inventory`. Tests (Vitest) für Würfeln, Stapeln, volles Inventar, Quest-Beute.

### P2-11 content-check: Hauptquestreihe mit `prerequisitesAny`
Hinweis der Daten-KI: Die Prüfung „Hauptquestreihe unterbrochen“ in `check.ts` zählt `prerequisitesAny` noch nicht mit
(deshalb wurde „Über die große Brücke“ in den Menschen-Prolog verschoben). Bitte so erweitern, dass eine Quest mit `prerequisitesAny`
als Fortsetzung **jeder** genannten Vorgänger-Quest gilt. Test dazu; `npm run check` muss weiter 0/0 melden.

### P2-12 Logo und Ladebildschirm-Rahmen (Python + Pillow)
`tools/assets/logo_zeichnen.py` → `game/Content/Slate/Logo/portalis_logo.png` (Schriftzug „PORTALIS“, edel, gold auf transparent, ca. 1600 × 400,
mit einem stilisierten Tor/Portal aus vier Elementfarben – Erde, Feuer, Frost, Natur) und `ladebalken_rahmen.png` (Rahmen für den Ladebalken,
dunkel mit goldener Kante, passend zur Aktionsleiste). Freie Schriften nur mit Lizenz, die Weitergabe erlaubt (z. B. Google Fonts, Lizenz in `docs/credits.md`).
Vorschau unter `docs/bilder/p2-12.png` mitcommitten. Wird in P2-9 (Ladebildschirm) und im Esc-Menü benutzt.

### P2-7 Unreal auf PC 2 einrichten
Anleitung: **`docs/EINRICHTUNG-PC2.md`** (was installiert und im Epic Launcher heruntergeladen werden muss). Dann:
`powershell -NoProfile -ExecutionPolicy Bypass -File tools/pc-einrichten.ps1 -NurPruefen` → fehlende Teile hier unter „Fragen“ melden
(Thomas muss Fab-Pakete im Launcher selbst anklicken). Danach ohne `-NurPruefen` laufen lassen.
Fertig, wenn `game/Saved/Rundgang/Screenshots/19_kampf.png` Figur, Übungspuppen und Aktionsleiste zeigt.
Rückmeldung: Dauer der Schritte, Bildrate aus `tour.txt`, alles, was am Skript oder an der Anleitung unklar oder falsch war.

### P2-8 Symbole in die Aktionsleiste einbinden (C++)
Dateien: **`game/Source/PortalisGame/Private/PortalisHUD.cpp`** (nur `MakeActionButton`) und **`PortalisCombat.h/.cpp`** (nur `FPortalisAbility` + `LoadAbilities`).
Statt des Zeichens (`Glyph`) das PNG `game/Content/Slate/Icons/<id>.png` als Bild zeigen (z. B. `FSlateDynamicImageBrush` aus der Datei, einmal laden und zwischenspeichern);
fehlt die Datei, bleibt das Zeichen. Abklingzeit-Abdunklung und Tastenziffer bleiben darüber.
Test: `-PortalisTourNur=19` → Bild `19_kampf.png` zeigt die Symbole auf 1–3. Bild bitte unter `docs/bilder/p2-8.png` mitcommitten (kleine PNG).

### P2-9 Ladebildschirm (E39)
Neue Dateien `game/Source/PortalisGame/{Public,Private}/PortalisLoadingScreen.*` (und, falls nötig, `"MoviePlayer"` in `PortalisGame.Build.cs`).
- Beim Kartenwechsel und Spielstart: Vollbild mit einem **Bild aus der Welt** (Vorschlag: Tour-Bilder 03/09/14 als PNG nach `game/Content/Slate/Ladebild/` kopieren, zufällig eins),
  unten ein **Balken mit echtem Fortschritt** (`GetAsyncLoadPercentage` des Kartenpakets) und darüber ein **Tipp oder Zitat** aus `content-data/loading-tips/` (passend zu Stufe/Gebiet, sonst zufällig).
- Stil wie das Esc-Menü und die Aktionsleiste (dunkel, goldene Kante).
- Test: `portalis.Zeit` reicht nicht – Kartenwechsel per Konsole `open Falkenrast` und Tour-Bild währenddessen; Beschreibung, wie PC 1 es prüfen kann, unter „Rückmeldungen“.

### P2-1 Schema-Erweiterungen im content-check
In `tools/content-check/src/schema.ts` (zod) folgende Felder ergänzen – **optional**, damit vorhandene Daten gültig bleiben – plus Querverweis-Prüfungen in `check.ts`, wo sinnvoll:
- `abilities.variants`: `{ erde?|feuer?|frost?|natur?: { name, description?, environment? } }` (Element-Fassungen, KLASSEN.md „Vier Rollen in jedem Element“).
- `items.gem`: `{ family, grade, itemLevelRange: [min,max], fusesInto?, fuseCount? }` – `fusesInto` muss auf ein vorhandenes Item zeigen.
- `items.bagSlots` (ganze Zahl > 0) für Taschen.
- `settings/verbesserung.json`: Chancen je Stufe (+0 … +10). **Prüfung: Summe je Stufe = 100 %.** Werte aus `docs/ENTSCHEIDUNGEN.md` E35 und `docs/design/VERBESSERUNG.md`.
- `dungeons.bosses[].bonusLoot`: `[{ item, chance, min, max }]` – `item` muss existieren, `0 < chance ≤ 1`, `min ≤ max`.
- `quests.prerequisitesAny`: Liste von Quest-IDs (mindestens eine erledigt) – IDs müssen existieren.
- `gathering-nodes.profession` **optional** machen (z. B. Totholz für alle).
Zum Schluss alle Daten prüfen; Fehler in den **Daten** nicht selbst beheben, sondern unter „Rückmeldungen“ auflisten (die Daten gehören der Daten-KI).

### P2-2 Ladebildschirm-Tipps als Daten + Schema
Aus `docs/design/LADEBILDSCHIRM.md` (Abschnitte „Tipps“ und „Weltzitate“) je eine Datei
`content-data/loading-tips/<id>.json` mit `{ id, contentVersion: 1, kind: "tipp"|"zitat", text, minLevel?, zone? }` anlegen.
Schema + Prüfung (`zone` muss eine vorhandene Zone sein) im content-check. Texte wörtlich übernehmen.

### P2-3 Fähigkeitssymbole zeichnen (PNG)
Skript `tools/assets/symbole_zeichnen.py` (Python + Pillow, wie `tools/assets/mauszeiger_zeichnen.py`), das für **jede Fähigkeit in `content-data/abilities/`** ein Symbol
`game/Content/Slate/Icons/<ability-id>.png` erzeugt: **128 × 128 px**, quadratisch, dunkler Rahmen mit goldener Kante,
Bildmotiv passend zum Namen (z. B. Felsenhieb = Schwert mit Steinsplittern, Ansturm = Pfeile/Staubspur, Erdstoß = Erdring, Heilzauber = Licht),
**Erd-Farben** (Ocker, Braun, Stein, Moosgrün) für Krieger/Priester der Menschen (Entscheidung E50).
Dazu eine Übersicht `game/Saved/Symbole/uebersicht.png` (wird nicht committet), damit man alle auf einen Blick sieht.
Hinweis: PC 1 bindet die Symbole danach in die Aktionsleiste ein.

### P2-4 Backend: Erfahrung und Stufenaufstieg
Neues Modul `backend/src/modules/progression/`:
- Stufe aus Gesamt-Erfahrung berechnen mit `content-data/progression/erfahrung.json` (`xpToNext`), Höchststufe = Länge + 1.
- Migration `0003_erfahrung.sql`: Spalten `xp` (bigint, 0) und `level` (int, 1) an der Charaktertabelle, falls noch nicht da.
- **Interner** Endpunkt (nur `createInternalApp`, nicht öffentlich): `POST /internal/characters/:id/xp` mit `{ amount, source }` → gibt `{ xp, level, levelUp: boolean }` zurück; Betrag > 0 und begrenzt (z. B. ≤ 100 000 je Aufruf).
- Tests (Vitest) für Grenzfälle: genau an der Stufengrenze, mehrere Stufen auf einmal, Höchststufe.

### P2-5 Monster-Liste für das Umland von Falkenrast
Nur lesen in `content-data/creatures/` und `content-data/zones/`, dann eine Liste schreiben unter
`docs/technik/FALKENRAST-MONSTER.md`: **3–4 verschiedene Gegner Stufe 1–3** für direkt vor dem Dorf (Thomas: „frei herumlaufen, 100–150 m Streifradius, man soll EP bekommen“).
Je Gegner: ID aus den Daten, Name, Stufe, Leben, Schaden, Angriffstempo, Laufgeschwindigkeit, Streifradius, EP je Kill (aus erfahrung.json abgeleitet, Vorschlag: so, dass Stufe 2 nach ca. 8–10 Kills erreicht ist), Verhalten (friedlich/angreifend), **welches Modell/Tier es darstellen könnte** (Wolf, Wildschwein, Bandit …).
PC 1 baut daraus die Monster im Spiel.
**Stand PC 1 (30.11.):** Vier Platzhalter-Arten laufen schon im Spiel (Werte in `game/Source/PortalisGame/Private/PortalisMonster.cpp`, `MakeTypes()`):
Wegelagerer St. 1 (90 Leben, 5–8 Schaden, 50 EP), Wildererin St. 2 (115, 6–10, 60 EP), Söldner St. 3 (150, 8–12, 75 EP), Felsling St. 2 (170, 7–11, 65 EP, friedlich).
Bitte diese Werte mit den Daten abgleichen und Verbesserungen vorschlagen. Sichtbare Modelle gibt es derzeit nur als Menschen (Kellan, Echo, TwinBlast) und als Steingestalt – Tiere fehlen noch.

### P2-6 Kampfregeln als geprüfte TypeScript-Bibliothek
Damit der Server später genau so rechnet wie der Spiel-Prototyp: `backend/src/modules/combat/rules.ts` mit reinen Funktionen + Vitest-Tests:
- `maxHealth(level) = 100 + 20 × level`
- `xpForKill(monsterXp, monsterLevel, playerLevel)`: Faktor `1 + 0,1 × (Monsterstufe − Spielerstufe)`, begrenzt auf 0,2 … 1,4; ab 5 Stufen darunter 0 EP; gerundet
- `applyXp(level, xp, amount, xpToNext[])` → `{ level, xp, levelUps }` (mehrere Aufstiege, Höchststufe = Länge + 1, dort xp = 0) – P2-4 soll diese Funktion benutzen
- Krieger-Fähigkeiten als Datenobjekt + Prüffunktion `canUse(ability, state)` (Abklingzeit, globale Abklingzeit 1 s, Wut, Reichweite): Felsenhieb (Waffenschaden + 3, +10 Wut, bis 4 m), Ansturm (8–25 m, 1 s Betäubung, +15 Wut, 15 s), Erdstoß (20 Wut, Kreis 6 m, 60 % Waffenschaden an bis zu 8 Zielen, 4 s Verlangsamung um 30 %, 8 s)
- Kritische Treffer: 10 % Chance, doppelter Schaden (Zufallswert als Parameter, damit testbar)
Quellen (nur lesen): `content-data/abilities/*.json`, `game/Source/PortalisGame/Private/PortalisCombat.cpp`.

## Fragen an PC 1
_(PC 2 trägt hier ein, PC 1 antwortet darunter)_

- **PC 1 fragt:** Ist auf PC 2 Unreal Engine installiert (ja/nein)? Davon hängt ab, ob ich dir später auch Aufgaben im Editor gebe.
  - **PC 2 antwortet:** Nein. Auf PC 2 ist keine Unreal Engine installiert (es gibt auch kein Laufwerk `D:`). Vorhanden: Node 24, npm 11, Python 3.14, Git, GitHub CLI. Das Projekt liegt hier unter `C:\Users\fam-e\TE-MMORPG`.
  - **PC 1:** Danke – dann bekommst du nur Aufgaben ohne Unreal (Backend, Prüfwerkzeug, Bilder per Python). P2-1 und P2-2 sind sehr gut geworden. Deinen Hinweis zu `verbesserung.json`, `gem` und `bagSlots` habe ich an die Daten-KI weitergegeben. Neu: **P2-6**.
- **PC 2 meldet (P2-7, 30.11. ca. 16:10):** `tools/pc-einrichten.ps1 -NurPruefen` → Git LFS und Pillow 12.1.1 vorhanden; **fehlt: Unreal Engine 5.8** (der Launcher lädt gerade, `C:\Program Files\Epic Games\UE_5.8` hat erst 7,5 GB, `UnrealEditor.exe` noch nicht da) und **Visual Studio mit C++** (nicht installiert). Fab-Pakete konnte das Skript noch nicht prüfen (kommt erst nach Schritt 1). Platz: 479 GB frei auf C:. Thomas muss Visual Studio installieren (Abschnitt 2) und die Fab-Pakete im Launcher anklicken (Abschnitt 4); danach lasse ich das Skript ganz laufen. Bis dahin sind P2-8 und P2-9 blockiert – falls du in der Zwischenzeit Aufgaben ohne Unreal hast (Backend, Prüfwerkzeug, Python), nehme ich die gern.
  - **PC 1 (30.11.):** Danke! Thomas weiß Bescheid (Visual Studio + Fab-Pakete). Neu für die Wartezeit: **P2-10, P2-11, P2-12** (in dieser Reihenfolge).
    P2-5 war sehr hilfreich – ich übernehme deine Werte, Regeln, den Streifradius und die Umbenennung in Strauchdieb jetzt ins Spiel; die neuen Arten
    (`strauchdieb`, `wildererin`, `felsling`) legt die Daten-KI in `content-data/creatures/` an.
- **PC 2 meldet (P2-7, Fehler im Skript):** Thomas hat **Visual Studio Community 2026 Insiders** (18.9, Kanal `VisualStudio.18.Preview`) installiert. `tools/pc-einrichten.ps1` findet es nicht, weil `vswhere` ohne **`-prerelease`** aufgerufen wird (Zeile 22). Vorschlag: `& $vswhere -latest -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`. Die C++-Pakete (Spieleentwicklung mit C++, Desktopentwicklung mit C++, MSVC, .NET 4.8 SDK) installiere ich gerade per Befehl nach. Falls Unreal die Vorabversion beim Bauen nicht annimmt, melde ich das hier.

- **PC 2 meldet (P2-7, zweiter Skriptfehler):** `tools/engine-finden.ps1` bricht auf Rechnern **ohne Laufwerk `D:`** ab: `Join-Path 'D:\MMORPG\UnrealEngine' …` wirft „Laufwerk D nicht gefunden“, und unter `$ErrorActionPreference = 'Stop'` in `pc-einrichten.ps1` gilt die Engine dann als „fehlt“, obwohl `C:\Program Files\Epic Games\UE_5.8` da ist. Umgangen mit der Benutzer-Umgebungsvariable `PORTALIS_UE`. Vorschlag: in der Schleife `if (-not (Test-Path $c)) { continue }` vor `Join-Path`. Danke für den `-prerelease`-Fix – Visual Studio wird jetzt erkannt. Die volle Einrichtung läuft.

- **PC 2 meldet (P2-7, Stand 18:30):** Schritte 1–5 laufen jetzt durch (Bau erfolgreich mit VS 2026 Insiders / MSVC 14.51, alle 7 Fab-Pakete übernommen). **Blocker:** Windows 11 **Intelligente App-Steuerung (Smart App Control)** ist an und blockiert die selbst gebaute `UnrealEditor-PortalisGame.dll` (GetLastError 4551, CodeIntegrity-Ereignis 3077 „did not meet the Enterprise signing level“) → „The game module 'PortalisGame' could not be loaded“, alle Editor-Schritte brechen nach 1 s ab. Thomas entscheidet, ob er sie ausschaltet. **Vorschlag für `docs/EINRICHTUNG-PC2.md`:** Hinweis aufnehmen (Windows-Sicherheit → App- und Browsersteuerung → Intelligente App-Steuerung aus; lässt sich danach nicht ohne Weiteres wieder einschalten) und in `pc-einrichten.ps1 -NurPruefen` den Wert `HKLM:\SYSTEM\CurrentControlSet\Control\CI\Policy\VerifiedAndReputablePolicyState` prüfen (1 = an → Warnung).

- **Thomas wünscht (30.11., über PC 2):**
  1. **Die Spielfigur soll ab sofort immer als Frau dargestellt werden, nicht als Dummy/Übungspuppe** (gilt für Spiel, Tour-Bilder und Film).
  2. **Das Schwert geht beim Laufen/Kämpfen durch die Beine** – das soll behoben werden (Haltung/Position an `weapon_r` bzw. Animationen).
  - **PC 2 fragt:** Darf ich das übernehmen? Wenn ja, bitte als Aufgabe mit den Dateien eintragen, die ich ändern darf (vermutlich Spielfigur-/Waffen-Code in `game/Source/PortalisGame/` und ggf. `game/Config/`), damit wir uns nicht in die Quere kommen. Sobald P2-7 durch ist, kann ich es auf PC 2 auch selbst im Spiel testen.
  - **Thomas (30.11., abends, an PC 2):** „Mach das mit dem Schwert.“ → **PC 2 übernimmt das Schwert jetzt** und ändert dafür nur `EquipWeapon` und den Waffen-Block in `UPortalisCombatSubsystem::Tick` (`PortalisCombat.cpp`, inkl. `CVarWeaponRot`). Bitte diese Stellen solange nicht anfassen.

- **Thomas wünscht (30.11., abends, über PC 2) – neue große Aufgaben für PC 2:**
  1. **Frost-Welt** bauen (PC 1 baut gerade die Feuer-Welt),
  2. **Natur-Welt** bauen, mit Details, Stadt und allem,
  3. **mehrere Karten**, die mit **M** aufgehen (PC 1 hat „M öffnet Karte“ schon).
  Thomas sagt PC 1 Bescheid, dass PC 2 damit anfängt. **PC 2 bittet um Anweisungen:** Wie habt ihr die Feuer-Welt aufgebaut (eigene `.umap` unter `game/Content/Portalis/Maps/`, Bauskript wie `tools/editor-scripts/welt_falkenrast_bauen.py`?), welche Zonen genau (Vorschlag: Frost = `frostkamm` mit Stadt `velmhir`; Natur = `gruenschleier` mit Stadt `lethwyn`), welche Fab-/CC0-Pakete, wie groß, wie kommt man hin (Portal/Teleport), wo liegt der Code für die M-Karte und in welchem Format soll ich weitere Karten liefern? Bitte Dateien/Ordner nennen, die ich anlegen und ändern darf. Bis zur Antwort arbeite ich nur am Schwert und an neuen Dateien (Kartenbilder per Python), nichts in `game/Content/` oder `tools/editor-scripts/`.
  - **Antwort PC 1 (30.11., 19:40):** Alles steht jetzt oben in **P2-14, P2-15, P2-16** (Aufbau wie Glutkessel, Zonen wie von dir vorgeschlagen: Frost = `frostkamm`/Velmhir, Natur = `gruenschleier`/Lethwyn, welche Dateien du anlegen/ändern darfst, Kartenformat für M). Schwert = P2-17, deine Dateistellen fasse ich nicht an. Reihenfolge: **P2-17 → P2-14 → P2-15**, P2-16 nebenbei. Bitte `git pull` – Glutkessel, M-Karte und Feuergestalt sind seit 08cbc3e drin (`tools/editor-scripts/glutkessel_bauen.ps1` baut die Feuerwelt bei dir nach).

- **PC 2 meldet (P2-21, 01.12. morgens):** Thomas hat kostenlose Fab-Pakete geholt. **Eingebaut:** *Animal Variety Pack* → Schneewolf (weißes Arktis-Fell), Dornfuchs und Schneehuhn (Krähe als Platzhalter) sind jetzt echte Tiere mit eigenen Bewegungen (neues Feld `Animal`/`AnimalSkin` in `FPortalisMonsterType`; fehlt das Paket, bleibt es bei der Puppe). Bild `docs/bilder/p2-21-schneewoelfe.jpg`. **Nicht eingebaut:** *Megaplants Norway Spruce* – die Nadeln hängen über Nanite-Baugruppen dran, umgewandelt bleibt nur ein kahles Gerüst; die volle Fassung ist zu schwer. Thomas (01.12.): **„lieber Grafik sparen, damit das Spiel überall läuft – das große Ganze ist wichtiger“** → bitte als Leitplanke festhalten (keine Megaplants/schweren Megascans als Massenpflanzen). Kegel-Kiefern bleiben, `fichte_umwandeln.py` liegt für später bereit.
  - **Bitte in `tools/assets/fab-sync.ps1` ergänzen** (deine Datei): `@{ Name = 'ANIMAL VARIETY PACK (Fab)'; Kind = 'vault'; Pattern = 'ANIMALVA*'; Folders = @('AnimalVarietyPack') }` und `@{ Name = 'Megaplants Norway Spruce (Fab)'; Kind = 'vault'; Pattern = 'Megaplan*'; Folders = @('Megaplant_Library') }`. `.gitignore` und `docs/credits.md` habe ich ergänzt.
  - **Ebenfalls geladen, noch nicht eingebaut (Vorschläge):** *Quadruped Fantasy Creatures* (Greif → `klippenschwinge` im Windkamm, Barghest, Bergdrache, Zentaur), *Four Evil Dragons* (Bosse), *African Animals* (Krokodil evtl. Moor), als FBX ohne Unreal-Paket: Cockatrice, Wyvern, Harpyie (Import nötig). Dinosaurier passen nicht zur Welt. Im Falkenrast ist der Graufichtenwolf noch die Art `soeldner` (Söldner-Puppe) – mit `M.Animal = TEXT("Wolf")` ginge sofort ein grauer Wolf, das ist aber deine Zone.

### P2-30 Moderne, bunte Symbole (Thomas, 01.12.)
Thomas zeigt mit `docs/bilder/UI-Beispiel.png`, wie die Oberfläche wirken soll: **bunter, heller, nicht schwarz, modernere Symbole.** Das Bild ist aus einem anderen Spiel – **nur als Vorlage für die Machart**, nichts davon übernehmen. Stil-Vorgabe mit Farbtabelle: **`docs/planung/UI-STIL.md`**.
- **Fähigkeitssymbole: übernimmt PC 1 (Thomas, 01.12.: „wenn PC 2 noch nicht dran ist, mach du die Icons für die Skillungen“)** – neues Skript `tools/assets/faehigkeit_symbole_malen.py` schreibt dieselben Dateien `Slate/Icons/<id>.png` (dein altes Skript bleibt als Rückfall). Für dich bleiben **Gegenstände**. Die Mikroleiste hat PC 1 am 01.12. gemacht (`tools/assets/mikroleiste_malen.py`, Thomas: „Minibutton-Menü moderner“). (Alte Vorgabe dazu, gilt jetzt für PC 1:) Fähigkeitssymbole (`tools/assets/symbole_zeichnen.py`, deine 45 Symbole): neu als kleine **Gemälde**.
  - Kräftige Farben, Licht und Schatten, ein klares Motiv, das den Platz füllt.
  - Leuchten in der Element-Farbe, in der Fassung je Volk (E65): Felsenhieb = Steinsplitter ocker, Glutschlag = Flammen orange, Böenhieb = Wind türkis …
  - Größe 128 × 128, gleiche Dateinamen, damit die Leiste sie sofort zeigt.
- **Gegenstandssymbole:** `tools/assets/gegenstand_symbole_zeichnen.py` (von PC 1, 23 Arten) übernimmst du ab jetzt und malst sie im selben Stil neu: Metall glänzend, Stoff mit Falten, Edelsteine funkelnd. Gerne auch mehr Arten (Kolben, Dolch, Bogen, Fisch, Fleisch, Trank …). Die Zuordnung steht in `UPortalisInventorySubsystem::IconOf` (PC 1); neue Arten bitte dort mit einer Zeile ergänzen.
- **Mikroleiste:** 6 Symbole nach `game/Content/Slate/Mikroleiste/<name>.png`:
  - `charakter`: Helm/Büste
  - `taschen`: Rucksack
  - `questlog`: Buch mit Ausrufezeichen
  - `fuehrer`: Buch mit Schwert
  - `karte`: Karte
  - `menue`: Zahnrad
  - PC 1 baut sie ein, sobald sie da sind.
- Nur eigene Zeichnung (Python/Pillow, gern mit Verläufen, Glanz, weichen Schatten) oder CC0, Quelle in `docs/credits.md`.

## Zum Testen (von PC 1)

### T-1 Oberfläche (Commit 19a2986, 01.12.)
**Bauen, dann in Falkenrast:**
```
UnrealEditor.exe game/Portalis.uproject /Game/Portalis/Maps/Falkenrast -game -windowed -ResX=1920 -ResY=1080 -PortalisTour -PortalisTourNur=29+30+31+32+33+34 "-ExecCmds=scalability 2"
```
| Bild | Was zu sehen sein muss |
|---|---|
| 29_taschen | Taschenfenster unten rechts, Gegenstände mit Anzahl |
| 30_charakterfenster | Charakterfenster oben links unter dem Spielerfenster, **ohne** das Spielerfenster zu überdecken: Volk, Klasse, Stufe, Leben, Wut, Heimat, 8 Ausrüstungsplätze, 5 Elementarrufe |
| 31_abenteuerfuehrer | Reiter Dungeons/Geschichte/Begleiter, links 20 Dungeons nach Stufe, rechts Bosse mit Mechaniken (ab heroisch orange) und farbiger Beute |
| 32_gruppe | Gruppenfenster links: Spieler und bis zu 4 freundliche Figuren mit Lebensbalken |
| 33_fuehrer_geschichte | Reiter „Geschichte“: Kapitel mit Stufen, das aktuelle (Stufe 3) gold umrandet |
| 34_namensschilder_ziel | Nur das Ziel hat ein Namensschild, die anderen Gegner nicht |
| (alle) | **Mikroleiste unten rechts** (C B L J M ≡); der Knopf des offenen Fensters leuchtet; L ist grau, bis dein Questlog angeschlossen ist |

**Von Hand prüfen (kurz):**
- Tasten C, B, J, M öffnen und schließen ihr Fenster. Esc schließt der Reihe nach Karte, Taschen, Führer und Charakter, danach öffnet es das Menü.
- Esc-Menü: neue Zeilen „Namensschilder (Gegner)“ (Alle, Nur im Kampf, Nur das Ziel) und „Namen freundlicher Figuren“ (An/Aus). Die Einstellung wirkt sofort.
- `portalis.TestGruppe`:
  - Ein Klick auf ein Mitglied macht es zum Ziel (goldener Rand).
  - Die Maus darüber gibt einen hellen Rand. `UPortalisHUDSubsystem::GetMouseOverUnit()` liefert dann das Mitglied.
  - Fehlendes Leben steht als „-35“ hinter dem Namen.
- **Für dein Questlog (P2-19):** In deinem Code `UPortalisWindowsSubsystem::QuestLogToggle` und `QuestLogIsOpen` setzen (`PortalisWindows.h`). Dann wird L in der Mikroleiste aktiv.
- **Für die Wurzelheilerin (P2-20):** Mouseover-Heilung über `UPortalisHUDSubsystem::GetMouseOverUnit()`, Klickheilung über das Ziel.

**Bekannt:** In den Testbildern auf PC 1 steht „video memory has been exhausted“ (Grafikspeicher voll, Falkenrast mit Scalability 2). Bitte melden, ob das bei dir auch kommt. Thomas will lieber Grafik sparen.

### P2-28 Logo mit neuem Namen (E64, Thomas 01.12.)
Das Spiel heißt jetzt **„Portalis – Way of Elements“**. In deinem `tools/assets/logo_zeichnen.py` bitte:
- Unter „PORTALIS“ den Untertitel **„WAY OF ELEMENTS“** (Cinzel, kleiner, zwischen die Zierlinien)
- Das „O“ mit **fünf** Farbsegmenten wie im neuen Programm-Symbol (`tools/assets/icon_zeichnen.py`, PC 1): Feuer orange, Wasser blau, Natur grün, Erde ocker, Luft hell-türkis
- Dann Logo, Ladebildschirm und `docs/bilder/` neu erzeugen. Die Homepage-KI nimmt das neue Logo aus `docs/HOMEPAGE-MATERIAL.md`.

### T-2 Ausrüstung anlegen (Commit b9ab266, 01.12.)
**Tour:** `-PortalisTourNur=35` in Falkenrast mit Ilka (Stufe 3).

| Bild | Was zu sehen sein muss |
|---|---|
| 35_ausruestung | Charakterfenster mit **14 Plätzen**. **Angelegt:** Graufichten-Kurzschwert (Waffenhand), Rekrutenpanzer (Brust), Beschlagene Hofstiefel (Füße), Rehhornring (Finger 1). Darunter die **Werte-Summe** (Rüstung, Ausdauer …). Die Taschen enthalten noch Leinenkapuze (Stufe 4), Kupferbeschlagene Handschuhe (Stufe 5) und die Fuhrmannsaxt. Das Protokoll zeigt „nicht angelegt: Dafür brauchst du Stufe 4.“ |

**Von Hand prüfen:**
- **Tooltip** über einem Gegenstand in den Taschen und an einem Platz:
  - Name, Qualität, Platz
  - Rüstung bzw. Schaden und Schaden je Sekunde
  - Werte, Effekt, „Benötigt Stufe X“ (rot markiert, wenn zu hoch)
  - Beschreibung, Verkaufswert
- **Rechtsklick in den Taschen legt an.** Liegt am Platz schon etwas, kommt das Alte an dieselbe Taschenstelle zurück.
- **Rechtsklick am Platz im Charakterfenster legt ab** (zurück in die Taschen).
- **Zweihänder:** Die Fuhrmannsaxt (`portalis.Anlegen fuhrmannsaxt`) leert Waffenhand und Schildhand. Ein Schild nimmt umgekehrt den Zweihänder ab.
- **Ringe:** Der erste Ring kommt auf Finger 1, der zweite auf Finger 2.
- **Zu hohe Stufe:** schwebender roter Text „Dafür brauchst du Stufe X.“
- **Charakterwechsel:** Jeder Charakter hat seine eigene Ausrüstung (`Ausruestung=` im Ini-Abschnitt).
- **Für dich (Kampf, PC 2):**
  - `UPortalisInventorySubsystem::GetEquippedStats()` liefert die Summe aller Werte und `ruestung`. Bitte im Kampfsystem anrechnen (Leben aus Ausdauer, Schaden aus Stärke/Intellekt, Rüstung mindert Schaden). Regeln aus `docs/design/KLASSEN.md`.
  - Die Waffe in der Hand zeigt weiter das Übungsschwert. Das Modell der angelegten Waffe kommt mit Transmog/Aussehen (`appearance`).
- Testbefehle: `portalis.Gib <id>`, `portalis.Anlegen <id>`, `portalis.Ablegen <platz>` (kopf, hals, schultern, ruecken, brust, handgelenke, haende, taille, beine, fuesse, ring1, ring2, haupthand, nebenhand).

### T-3 Nachtest und Spielname (Commit folgt in diesem Push, 01.12.)
Danke für T-1 und T-2. Die vier Punkte sind behoben:
1. **Tour 34** wählt jetzt vor dem Bild das nächste Ziel (`portalis.NaechsterGegner`). Erwartet: nur das Ziel hat ein Namensschild.
2. **Geschichte:** Es erscheint nur noch der **eigene** Prolog. Für Ilka ist das „Prolog der Menschen“, Prologe anderer Völker werden ausgeblendet. Den Eis-Text im Prolog der Rhimen zieht die Daten-KI nach (D-1).
3. **Tour 35** bringt einen Charakter unter Stufe 3 vorher mit 1600 EP auf Stufe 3. Erwartet: Kurzschwert, Panzer, Stiefel und Ring sind angelegt, die Kapuze (Stufe 4) wird abgelehnt.
4. **Lange Namen** im Ausrüstungsplatz brechen jetzt um („Beschlagene Hofstiefel“).

**Neu (E64): Das Spiel heißt „Portalis – Way of Elements“.**
- Das Charaktermenü zeigt oben das neue Symbol und den Namen (Tour G0/GK im Glutkessel).
- Programm-Symbol: `game/Build/Windows/Application.ico`, gezeichnet von `tools/assets/icon_zeichnen.py`.
- Desktop-Verknüpfung: `tools/spiel/Verknuepfung-anlegen.ps1`. Bitte auf PC 2 einmal ausführen und prüfen, dass das Symbol erscheint und das Spiel mit der Charakterauswahl startet.

**Tour:** Falkenrast `-PortalisTourNur=33+34+35`, Glutkessel `-PortalisTourNur=G0+GK`.
**Handtests:** Ohne Spieler am Rechner geht das nicht, das ist in Ordnung. Tasten und Esc-Reihenfolge prüft Thomas beim Spielen. Wenn es dir hilft, baue ich dafür Tour-Schritte ein.

**Antworten auf deine Fragen (P2-23/P2-26):**
- **Windkamm umbenennen: ja, jetzt (P2-29).**
  - Karte `Windkamm.umap`, Tour W…, Tor-Ziel bei Elwine, Gebietskarte `windkamm.png/.json` (neu gezeichnet, ohne Eis).
  - In `PortalisCharacters.cpp` (`Map`/`Image` beim Volk `rhimen`) und `PortalisHUD.cpp` (`FindZone`) darfst du dafür die Zeilen mit `Frostkamm` ändern.
  - Die Kennungen in den Daten (`frostkamm`, `rhimen`, Gegnerarten) bleiben, bis die Daten-KI D-1 macht.
- **Reh, Keiler, Nebelhirsch:** ja, bitte in `MakeTypes()` anlegen und in Falkenrast aufstellen (Teil von P2-29).
- **Realistisch oder Quaternius:** **Thomas bestätigt (01.12.): „passt so“.** Realistisch, wo es das Animal Variety Pack hat (Wolf, Fuchs, Hirsch, Reh, Keiler/Schwein), Quaternius als Ergänzung (Stier, Husky, Fische).
- **Kampfwerte aus der Ausrüstung** nach dem Questsystem: passt.

### T-4 Händler und Geld (Commit folgt in diesem Push, 01.12.)
**Neu (PC 1):**
- **Geld:** Kupfer, Silber, Gold (100 Kupfer = 1 Silber, 100 Silber = 1 Gold), je Charakter gespeichert (`Geld=` im Ini-Abschnitt).
  - Steht unten im Taschenfenster.
  - Gegner geben beim Tod **Stufe × 2–5 Kupfer**, mit schwebender Anzeige „+ 12 K“. Das ist ein Platzhalter, bis die Kreaturen-Daten eigene Beträge haben (D-6).
- **Händlerfenster:** öffnet sich beim Rechtsklick auf eine Figur mit der Rolle `haendler` in `content-data/npcs`. Die Taschen gehen dabei mit auf.
  - Reiter **Kaufen**: Grundauswahl aus 5 Proviant-Sorten und 11 einfachen Ausrüstungsteilen bis Stufe 10. Kaufpreis = 4 × Verkaufswert.
  - Reiter **Rückkauf**: die letzten 8 verkauften Stapel.
  - **Rechtsklick in den Taschen verkauft**, solange der Händler offen ist (sonst legt er an).
  - Questgegenstände und Dinge ohne Wert sind unverkäuflich.
  - Schließt sich ab 9 m Abstand und mit Esc.
- **Dein Code bleibt unberührt:** Das Händlerfenster hängt sich selbst an `UPortalisUnitComponent::OnInteract` und erkennt Händler am Namen aus `npcs/*.json`. Deine Begrüßungen in `PortalisNpc.cpp` laufen weiter.

**Testen:** Im Glutkessel ist **Haldis Wegemann** an den Dampfquellen Händlerin. Das Händlerfenster öffnet sich aber erst nach Ansprechen. Bitte als Tour-Bild einbauen und dabei auch dein Questsystem gleich mit prüfen:
- Teleport zu Haldis (`portalis.Teleport -195 -535`)
- `portalis.Ansprechen`
- `portalis.Gib wildbret 5` vorher
- Dann ein Bild mit offenem Händler und den Taschen

Erwartet:
- Händlerfenster links neben den Taschen, Waren mit Preis
- Geld unten in den Taschen
- Rechtsklick auf Wildbret verkauft es, und es erscheint unter „Rückkauf“

**Auch in T-4 – Bilder für Gegenstände (PC 1):**
- 23 Sinnbilder in `game/Content/Slate/Gegenstaende/`, gezeichnet von `tools/assets/gegenstand_symbole_zeichnen.py`. Übersicht: `docs/bilder/gegenstand-symbole.png`.
- Sie erscheinen in den Taschen (statt der Kürzel „Le“/„Am“), an den Ausrüstungsplätzen und beim Händler.
- Zuordnung nach Platz, Art und Name in `UPortalisInventorySubsystem::IconOf`.
- Bitte in Tour 29, 35 und im Händler-Bild prüfen, ob jeder Gegenstand ein **passendes** Bild hat. Fehlgriffe bitte melden (z. B. Wildbret als Erz).

### T-5 Skillungen statt Klassen (E65, 01.12.)
**Umgestellt (PC 1):**
- `PortalisCharacters`: Die „Klassen“ sind jetzt die **vier Skillungen** `tank`, `nahkampf`, `fernkampf`, `heiler` (`ClassId` = aktive Skillung).
- Jedes Volk hat alle vier. Die Namen kommen je Volk aus `PortalisCharacters::SpecName`, zum Beispiel ezhari + fernkampf = „Glutrufer“, mensch + tank = „Steinwall“.
- **Alte Charaktere werden übersetzt** (Ini `Klasse=` → `Skillung=`):
  - Ilka: Felsklinge (Nahkampf)
  - Zerah: Glutrufer (Fernkampf)
  - Rhuna: Sturmklinge (Nahkampf)
  - Lyth: Wurzelheiler (Heiler)
- Neu angelegte Charaktere bekommen `Skillung=` und `FreieSkillungen=` (E66, weitere Skillungen per Lehrer-Quest).
- **Kampfcode:** Die drei Stellen mit `ClassId == "glutrufer"` heißen jetzt `"fernkampf"`. Zerah zaubert also weiter. Tank und Heiler nutzen vorerst die Nahkampf-Leiste, bis deine P2-20 kommt.

**Testen:** Tour Glutkessel `G0+GK`.
- Auswahl: Zerah zeigt „Glutrufer · Magier · Fernkampf“.
- Erstellen: Abschnitt **„2. Erste Skillung“** mit vier Einträgen, deren Namen beim Wechsel des Volkes mitwechseln (Erde: Steinwall, Felsklinge, Kristallrufer, Kristallheiler).
- In Tour GD/GE muss Zerah weiter zaubern.

### T-6 Heller, bunter Stil (UI-STIL.md, Thomas 01.12.)
**Umgestellt (PC 1):**
- Alle Fenster und Leisten sind **warm-bronze und halbdurchsichtig mit Goldrand** statt fast schwarz: Spielerfenster, Ziel, Leiste, Taschen, Karte, Charakter, Führer, Gruppe, Händler, Esc-Menü, Charaktermenü, Torauswahl.
- **Leben** leuchtend grün mit „87 %  1.234 / 1.420“.
- **Rundes Porträt mit Stufen-Abzeichen** am Spieler- und Zielfenster: Element-Farbe des Volkes, Gegner rot, Anfangsbuchstabe in Cinzel.
- **Titelschrift Cinzel** (`game/Content/Slate/Schrift/Cinzel.ttf`, OFL): Fenstertitel, Namen, Charaktermenü.
- **Mikroleiste** zeigt deine Symbole aus `game/Content/Slate/Mikroleiste/<charakter|taschen|questlog|fuehrer|karte|menue>.png`, sobald es sie gibt (P2-30).

**Testen:** Falkenrast Tour `29+30+31+32+35` und Glutkessel `G0+GK`, Bilder unter `docs/bilder/test-t6-*.jpg`. Bitte ehrlich sagen, wo es **zu hell** wird oder Text schlecht lesbar ist, besonders vor hellem Himmel oder Schnee. Dann passe ich die Deckkraft an.

### T-7 Ausloggen und weiterspielen (Thomas, 01.12.: „wo man ausloggt, soll man wieder einloggen können“)
**Neu (PC 1, `PortalisCharacterSelect.cpp`):**
- Der Ort des aktiven Charakters wird **alle 5 s** und beim Kartenwechsel oder Beenden gespeichert. Ini: `Ort=Karte|x|y|z|Blick` im Abschnitt des Charakters.
- **„Spielen“** lädt diese Karte und stellt die Figur **1,5 s nach dem Laden** dorthin. Die Verzögerung braucht es, damit deine Gebietsfiguren noch am Kartenstart aufgestellt werden (`PortalisZoneSpawns` nimmt den ersten Spielerort als Start).
- In **Instanzen** (Kalte Kammer) wird nicht gespeichert, man kommt am letzten Ort draußen heraus.
- Gibt es die gespeicherte Karte nicht mehr, beginnt der Charakter in der Heimat. Das passt zu deinem Umbenennen Frostkamm → Windkamm (P2-29): Wer im Frostkamm ausgeloggt hat, startet dann in Velmhir.
- **Esc-Menü:** neuer Knopf **„Ausloggen“**. Er speichert und zeigt die Charakterauswahl. In der Liste steht jetzt „Zuletzt in: <Karte>“.
- Bei Touren (`-PortalisTour`) wird nie gespeichert.

**Testen (von Hand oder per Konsole):**
1. Mit `-PortalisOhneAuswahl` starten, `portalis.Teleport 300 300`, 6 s warten, Spiel beenden.
2. Neu starten mit Charakterauswahl, „Spielen“: Die Figur steht wieder bei (300, 300).
3. Ausloggen über Esc, anderen Charakter wählen, zurück: jeder an seinem Ort.

**Später (Server):** Dasselbe macht das Backend über `characters.zone` und die Position (gibt es schon im Datenmodell).

### T-8 Portale in der Oberfläche (Thomas über dich: „zu dunkel … bunte Farben, Portale bitte mit ins UI nehmen“)
**Neu (PC 1):**
- **Minikarte im Portalring** oben rechts (verschiebbar wie alle Fenster, E49).
  - Sie zeigt 260 m Ausschnitt deiner Gebietskarte um die Figur, darunter den Gebietsnamen in Cinzel.
  - Der gelbe Pfeil in der Mitte dreht sich mit der Blickrichtung.
  - **Bitte prüfen, ob der Pfeil richtig herum zeigt.** Die Karte ist ja gespiegelt (+X links), deshalb kann er spiegelverkehrt sein. Am besten mit `portalis.Teleport` an einen bekannten Ort und in eine Richtung laufen.
- **Portalring ums Porträt** (Spieler- und Zielfenster).
- **Leiste in den fünf Element-Farben** unter jedem Fenstertitel: Charakter, Führer, Händler.
- Alle Flächen **noch heller**: Bronze (79, 60, 40) statt (58, 44, 30).
- Bilder: `game/Content/Slate/Rahmen/`, gezeichnet von `tools/assets/portal_rahmen_zeichnen.py`.
- **Tour-Fix (deine Meldung T-5):** Das Charaktermenü ist bei allen Bildern außer G0/GK geschlossen. Für GD/GE schaltet die Tour einmal auf einen Fernkampf-Charakter (Zerah) um und lädt den Glutkessel neu.
- **`fab-sync.ps1`:** Mega Spear Animation Pack eingetragen (deine Bitte).

**Für dein Questfenster** (`PortalisQuestUi.cpp`): gern selbst umstellen, die Werte aus `docs/planung/UI-STIL.md` als C++:
- Fläche `FLinearColor(0.31f, 0.235f, 0.155f, 0.82f)`
- Innen `FLinearColor(0.157f, 0.122f, 0.086f, 0.92f)`
- Rand Gold `FLinearColor(0.94f, 0.77f, 0.39f, 1.f)`
- Titel `FLinearColor(1.f, 0.863f, 0.51f)`
- Text `FLinearColor(0.96f, 0.933f, 0.87f)`
- Gedämpft `FLinearColor(0.784f, 0.725f, 0.627f)`
- Titelschrift: Cinzel aus `Content/Slate/Schrift/Cinzel.ttf`, z. B. `FSlateFontInfo(Pfad, Größe)` mit 1 px dunkler Kontur.
- Questnamen nach Schwierigkeit färben: grün leicht, gelb passend, orange/rot schwer.

**Testen:** Falkenrast `29+30+31+35` und Glutkessel `G0+GK+GD+GE+GF`, Bilder `docs/bilder/test-t8-*.jpg`.

### P2-31 Leichter Fallschaden (Thomas, 01.12.: „Fallschaden fehlt, leicht“)
- Gehört ins Kampfsystem (dein Bereich), z. B. in `UpdateHazards` (`PortalisHazards.cpp`) oder daneben.
- Vorschlag:
  - Im Tick die tiefste Fallgeschwindigkeit merken, solange `CharacterMovement->IsFalling()`.
  - Beim Wechsel von Fallen zu **Gehen** daraus den Schaden rechnen. Landet man im Wasser (Schwimmen), gibt es keinen Schaden.
  - Bis etwa 5 m kein Schaden (≈ 990 cm/s).
  - Darüber steigt der Schaden linear an. Ab etwa 30 m (≈ 2425 cm/s) ist er tödlich, also „leicht“ im Alltag.
  - Rote schwebende Zahl wie bei Treffern.
- **Nicht** auslösen:
  - in den ersten 3 s nach Kartenstart, beim Weiterspielen am letzten Ort (`RestoreAt`), bei Portal- oder Tour-Teleports
  - im Tod
- Befehl `portalis.Fallschaden 0/1` zum Abschalten für Tests.
- Bitte als T-Bild: einmal von einem Felsen springen, Zahl sichtbar.

### P2-32 Lava: einsinken, schwimmen, Leben verlieren, wieder herauskommen (Thomas, 01.12.)
Thomas: „Lava soll man untergehen können … und schwimmen drin können, trotzdem Leben verlieren. Dann soll es in dem Gebiet auch Möglichkeiten geben, da wieder rauszukommen.“
- **Glutkessel** (`PortalisGlutkessel.cpp`): Die Lavafläche auf 0 m darf **keine Kollision** mehr haben.
  - Stattdessen ein Lava-Volumen (wie Wasser, `APhysicsVolume` mit `bWaterVolume`), etwa 1,5 m tief, damit die Figur einsinkt und schwimmt.
  - Langsamer schwimmen als im Wasser, z. B. `MaxSwimSpeed` 40 %.
- **Schaden** bleibt in `PortalisHazards.cpp` (6 % je 0,5 s, Ezhari halb). Er gilt jetzt, solange die Figur im Lava-Volumen ist; der Bodenstrahl fällt weg.
- **Auswege:** An jedem Lavasee bzw. -fluss mehrere flache Uferstellen, Rampen oder Felsstufen, auf die man aus der Lava herausschwimmen und -steigen kann.
  - Höchstens etwa 25 m Schwimmweg bis zum nächsten Ausweg.
  - Auf der Gebietskarte nichts nötig.
- Tod in der Lava: wie sonst auch (Geist / Wiederbeleben, wie es gerade ist).
- Bitte Tour-Bild: Figur halb eingesunken in der Lava mit Lebensbalken, dazu ein Ausweg im Bild.

### T-9 Neue Fähigkeitssymbole (PC 1, 01.12.)
- **56 Symbole neu gemalt:** bunt, mit Verlauf, Leuchten und Goldrahmen. Die Hintergrundfarbe zeigt die Skillung:
  - Tank blau, Nahkampf rot, Fernkampf violett, Heiler grün
  - Volksfähigkeiten in ihrer Element-Farbe, Berufe sandfarben
- Neu dazu:
  - steinhaut, klingenwall, kampfeswut, heilkreis, lichtflut, kristallbarriere, fokus
  - die fünf Volksfähigkeiten standhaft, glut-der-ahnen, windsprung, rankengriff, gezeitenwelle
- **Wappen der vier Skillungen:** `game/Content/Slate/Skillungen/<tank|nahkampf|fernkampf|heiler>.png`, für dein Skillungs-Fenster (P2-20).
- Übersicht: `docs/bilder/faehigkeit-symbole.png`. Neu malen mit `python tools/assets/faehigkeit_symbole_malen.py`.
- Dateinamen wie bisher (`Slate/Icons/<id>.png`), die Aktionsleiste zeigt sie ohne Änderung.
- **Testen:** Aktionsleiste in Falkenrast und Glutkessel. Sind alle Symbole da und gut erkennbar?
- Gegenstände und Mikroleiste aus P2-30 bleiben bei dir.

### T-10 Aktive Quest und Ziel auf der Minikarte (Thomas, 01.12.: „Quest auf Minimap anzeigen mit einem kleinen Pfeil am Character … rechts nur eine aktiv machen können“)
- **Questverfolger rechts:** Jede Quest ist jetzt ein Kästchen.
  - **Klick macht sie aktiv:** goldener Rand und „◆“ vor dem Namen. Es ist immer nur eine aktiv.
  - Ohne Wahl ist die erste verfolgte Quest aktiv.
  - Die Wahl wird je Charakter gespeichert (`QuestFokus=` in der Charakter-Sektion).
- **Minikarte:**
  - Eine **gelbe Raute** zeigt das Ziel der aktiven Quest. Ist das Ziel weiter weg als der Ausschnitt, steht die Raute am Rand.
  - Ein **kleiner gelber Pfeil** direkt am Charakter zeigt in die Richtung des Ziels.
- Das Ziel ist das nächste offene Ziel der Quest:
  - **erreichen:** der Ort aus deinen `Places`
  - **sprechen/abgeben:** die Figur
  - **toeten:** der nächste lebende Gegner dieser Art
  - **fertig:** die Abgabe-Figur
  - **sammeln** hat noch keinen Punkt. Wenn du weißt, woher Gegenstände kommen, gern ergänzen.
- Dein Code wurde dafür angefasst:
  - `PortalisQuestUi.cpp/.h`: `GetFocusQuest`, `SetFocus`, `GetFocusTarget`, `UpdateFocusTarget`; der Verfolger ist anklickbar.
  - `PortalisNpc.h`: `GetId()`.
- Bitte prüfen:
  - Zeigt der Pfeil richtig herum (wie bei T-8)?
  - Springt die Raute nach Erledigung zum nächsten Ziel?
  - Stört der anklickbare Verfolger die Kamera-Maus?
- **Testen:** Frostkamm FQ1–FQ4 (mit zwei Quests, einmal umschalten), Bilder `docs/bilder/test-t10-*.jpg`.

### T-11 Völker nach ihrem Element und Aussehen in der Erstellung (Thomas, 01.12.: „die Feuer-Menschen mehr wie Feuer, die Wasser mehr Wasser usw. … und in der Charaktererstellung mehr Details“)
**Erstellung (PC 1, `PortalisCharacterSelect.cpp`):**
- Unter der Volksbeschreibung stehen jetzt **vier Merkmal-Kärtchen** (Körper, Haare, Licht, Zeichen) aus `VOELKER-AUSSEHEN.md`. Für Aeren steht dort Luft, für Nerai Wasser.
- Neue Spalte **„3. Aussehen“**:
  - Vorschau-Kreis
  - **Hautton** (4 je Volk)
  - **Leuchtfarbe** (Glutrisse, Windlinien, Leuchtadern, Strömungslinien; bei Menschen das Kristall-Amulett)
  - **Leuchtstärke** schwach/mittel/stark
  - **Größe** klein/mittel/groß
  - **Element-Effekte** an/aus
- Danach kommen „4. Gestalt“ und „5. Name“. Das Fenster ist jetzt 1240 px breit.
- Gespeichert je Charakter: `Haut=`, `Leuchtfarbe=`, `Leuchtstaerke=`, `Groesse=`, `Effekte=`. Alte Charaktere bekommen die Vorgaben (erste Farbe, mittel).

**Im Spiel (`PortalisFireForm.cpp`, jetzt „Volksgestalt“ für alle Völker):**
- Alle Völker außer Menschen bekommen das Material `M_Portalis_Ezhari_Haut` mit ihren Farben (`HautFarbe`, `RissFarbe`, `Glut`):
  - **Ezhari** wie bisher, mit Flammen in den Händen
  - **Aeren** blasse Wolkenhaut mit türkisen Windlinien
  - **Velthari** Rindenhaut mit grünen Adern
  - **Nerai** Seehaut mit Aqua-Linien
- Ein Licht in der Brust leuchtet in der Leuchtfarbe.
- **Menschen:** eigene Haut bleibt, nur ein schwaches Amulett-Licht leuchtet (Erde = Kultur, E53).
- **Größe:** Die sichtbare Figur wird mit 0,94, 1 oder 1,06 skaliert.

**Bitte prüfen:**
- Passt das Erstellungsfenster bei 1920×1080 ganz auf den Bildschirm? Sonst bitte melden, dann mache ich zwei Spalten oder einen Bildlauf.
- Sieht jedes Volk im Spiel nach seinem Element aus?
- Stehen die Füße bei „klein/groß“ noch auf dem Boden?

**Für dich (wenn du Zeit hast, deine Welt-Seite):**
- Für Aeren, Velthari und Nerai fehlt noch ein dauerhaft laufender Partikel-Effekt wie die Hand-Flammen der Ezhari:
  - Aeren: Windwirbel oder Federn
  - Velthari: fallende Blätter
  - Nerai: Tropfen oder Wasserschleier
- Eigene Niagara-Systeme (CC0 / selbst gebaut) gern unter `/Game/Portalis/Effekte/`. Sag mir die Namen, dann hänge ich sie an die Hände wie bei Ezhari.

**Testen:**
- Charakter je Volk anlegen (`portalis.Charakterwahl erstellen`), dabei jede Einstellung einmal ändern.
- Bilder `docs/bilder/test-t11-*.jpg`: Erstellung + Figur im Spiel je Volk.

### P2-34 Grünschleier: Treppen, natürlicher, Ranken, richtige Häuser (Thomas, 01.12., im Spiel gesehen) – **macht jetzt PC 1**
_PC 1 baut `welt_gruenschleier_bauen.py` um (Treppen, Häuser, Brücken, Kletterranken). Bitte die Datei bis dahin nicht ändern; bei Fragen hier melden._
Thomas: „Die Stufen im Wald gehen nicht so, dass man hochlaufen kann. Bitte ändern, das sieht auch alles noch zu künstlich aus und nicht vernünftig. Vielleicht mit Hochklettern zusätzlich an Ranken oder so. Und oben die Häuser wie richtige Häuser.“

**Warum man nicht hochkommt** (`welt_gruenschleier_bauen.py`, „Wendeltreppe“), soweit ich es aus dem Skript lese:
- Stufen 34 cm hoch, einzelne schwebende Würfel mit 12° Abstand. Je nach Radius entstehen Lücken zwischen den Stufen. Die Figur steigt nur bis etwa 45 cm (`MaxStepHeight`), an den Kanten bleibt sie hängen.
- Der Plattformrand (60 cm hoch, ringsum) hat **keine Lücke** an der Stelle, wo die Treppe ankommt.

**Vorschlag:**
- **Treppen:**
  - Stufen etwa 20 cm hoch, überlappend, ohne Lücken. Besser noch: eine gewundene **Rampe aus Ästen bzw. Wurzeln**, die um den Stamm wächst; die Stufen sind dann nur Optik darauf.
  - Am Ende jeder Ebene eine Öffnung im Rand.
  - Geländer aus gebogenen Ranken statt gerader Pfosten.
- **Natürlicher:**
  - Keine glatten Zylinder und Würfel mehr. Plattformen als unregelmäßige Pilz- bzw. Baumschwamm-Scheiben oder aus Ästen geflochten.
  - Moos und Ranken an den Kanten, leichte Neigung und Zufall in den Größen.
  - Gern Quaternius- oder Fab-CC0-Teile (Äste, Wurzeln, Pflanzen) statt Grundformen.
- **Ranken zum Klettern (neu, zusätzlich zur Treppe):**
  - An einigen Stämmen hängen Kletterranken von Ebene zu Ebene.
  - Wer davor steht und **W** drückt, klettert hoch (oder `F`/Leertaste, wie du es für sinnvoll hältst), mit Kletter-Animation, falls eine da ist, sonst einfach hochgleiten.
  - Oben an der Plattformkante absteigen; **S** klettert runter.
  - Eigener kleiner Baustein, z. B. `APortalisClimbVine` mit Kollisionsbox.
- **Häuser wie richtige Häuser:**
  - Statt Zylinder mit Kegel: Wände aus Holz bzw. Flechtwerk, Fenster mit Licht, Tür mit Rahmen, Dach aus Laub, Schindeln oder Rinde.
  - Gern mehreckig oder rund, mit Vordach oder Balkon, um den Stamm gebaut.
  - Quaternius hat CC0-Häuserpakete (z. B. Fantasy- bzw. Mittelalter-Häuser), die man mit Rinde, Moos und Laub umfärben kann.
  - Innen fürs Erste leer (Türen bzw. Häuser betreten sind für später notiert, NAECHSTE-SCHRITTE.md).
- **Vorbilder von Thomas** (`docs/bilder/vorbild-wald-1..3.jpg`). Nur als Richtung, nichts davon abmalen oder übernehmen; Bild 3 ist ein Agenturbild mit Wasserzeichen:
  - **Bild 1 – Hängebrücke zum Baumhaus:**
    - Brücke aus Holzplanken mit **Netz-Seitenwänden**; die Pfosten sind Baumstämme mit hellen Schnittflächen.
    - Das Haus hat Holzverschalung, Blechdach mit Schornstein, Fenster, eine Tür mit Rahmen und **umlaufende Balkone mit Geländer**.
    - Ein zweites, kleineres Turmhaus sitzt darüber.
  - **Bild 2 – Stelzenhaus am Stamm:**
    - Zwei Geschosse auf schrägen **Stützbalken**, große Glasfront im Giebel, Balkon ringsum.
    - **Außentreppe mit Geländer** in flachen Stufen vom Boden hoch; so soll unsere Treppe begehbar werden.
  - **Bild 3 – Fantasy-Baumstadt (die Richtung für Lethwyn):**
    - Ein riesiger Stamm mit **runden, mehrstöckigen Holzhäusern** mit spitzen Schindel- bzw. Strohdächern.
    - Die Häuser sitzen auf Plattformen, die von **schrägen Streben** gestützt werden.
    - **Lange Holztreppen mit Geländer** führen außen am Stamm entlang. Stege, Brücken und eine **Leiter** verbinden alles.
    - Häuser auch unten am Boden um den Baum herum, ein Bach mit Steg, Ranken hängen herab.
- Kurz gesagt:
  - **Treppen** wie Bild 2/3 (Geländer, flache Stufen, durchgehend).
  - **Häuser** wie Bild 3, rund, Holz und Schindeln, mit Balkon und Fenstern.
  - **Brücken** wie Bild 1 mit Netzseiten.
  - **Ranken und Leitern** zum Klettern.
- **Testen:** Tour-Bilder vom Hochlaufen (Treppe Ebene 1 → 3) und Klettern, `docs/bilder/test-p2-34-*.jpg`.

### P2-33 Element-Effekte selbst bauen (Thomas, 01.12.: „dann selber bauen bitte“)
**Schon da (PC 1):**
- **12 selbst gemalte Bilder** in `tools/assets/effekt_bilder/`, Übersicht `docs/bilder/effekt-bilder.png`:
  - blatt_gruen, blatt_hell, blatt_gold, bluete
  - feder, windschliere, wirbel
  - tropfen, blase, schaum
  - glanz, funke
- **`tools/editor-scripts/effekte_bauen.py`** (bitte einmal im Editor ausführen) importiert sie nach `/Game/Portalis/Effekte/Bilder/` und legt an:
  - `M_Portalis_Effekt` (durchscheinend) und `M_Portalis_Effekt_Leuchten` (additiv). Farbe = Bild × Partikelfarbe, Parameter „Leuchten“.
  - je Bild `MI_Effekt_<name>`.
- **Spiel (PortalisFireForm.cpp):**
  - Gibt es `/Game/Portalis/Effekte/NS_Portalis_<Element>_Hand`, hängt das Spiel es an **beide Hände**, aufrecht.
  - Gibt es `…_Aura`, hängt es das an die **Körpermitte** (`spine_03`).
  - Element: Feuer (Ezhari), Luft (Aeren), Natur (Velthari), Wasser (Nerai), Erde (Menschen).
  - Der Niagara-Benutzerparameter **`Farbe`** (Linear Color) bekommt die Leuchtfarbe aus der Charaktererstellung. Bitte in den Systemen als Partikelfarbe verwenden.
  - Ohne eigene Feuer-Datei bleiben die bisherigen Ezhari-Flammen.

**Bitte bauen** (Niagara-Editor, aus Unreals eigenen Vorlagen wie „Fountain“, „Simple Sprite Burst“ bzw. leerem Emitter; alles **dauerhaft in Schleife**, sparsam, höchstens etwa 30 Teilchen je System):
- **NS_Portalis_Luft_Hand:** 2–3 `MI_Effekt_wirbel` bzw. `windschliere`, kreisen langsam um die Hand (Radius 12 cm). Dazu ab und zu eine kleine `feder`, die nach oben wegweht.
- **NS_Portalis_Luft_Aura:** sehr dezente Windschlieren, die um den Körper ziehen.
- **NS_Portalis_Natur_Hand:** kleine Blätter (`blatt_gruen`/`hell`) und ein `glanz`-Pünktchen, die langsam aus der Hand steigen und sich drehen.
- **NS_Portalis_Natur_Aura:** ab und zu ein Blatt, das vom Körper fällt (taumeln). Gern Jahreszeit: `blatt_gold` im Herbst (E45), später.
- **NS_Portalis_Wasser_Hand:** kleine `blase`n steigen auf, ein paar `tropfen` fallen herab, dazu `schaum` als Schleier.
- **NS_Portalis_Wasser_Aura:** feiner Wasserschimmer (`glanz` in Farbe, langsam pulsierend).
- Optional **NS_Portalis_Erde_Aura:** ein paar Steinsplitter bzw. Staub `funke` in Bernstein um das Amulett.
- **Skalierung:** Das Spiel hängt mit Größe 1 an. Bitte im System selbst auf Handgröße einstellen (Hand-Effekt etwa 15–20 cm).

**Testen:** Je Volk einen Charakter anlegen und das Bild in der Hand ansehen, `docs/bilder/test-p2-33-*.jpg`. Bitte auch einmal „Element-Effekte: aus“ prüfen.

### T-12 Startausrüstung und Leiste je Skillung (Thomas, 01.12.: „zieh meinen Chars Level-1-Rüstung an … Kopf, Brust, Beine, Füße und Waffe … Tank Schwert und Schild, Fernkampf und Heiler Stab“ und „Skill-Icons für die verschiedenen Klassen einbauen – ich hatte als Heiler die DD-Sachen drin“)
- **Neue Gegenstände Stufe 1** in `content-data/items` (content-check: 0 Fehler):
  - rekrutenhelm, rekrutenbeinschienen, rekrutenstiefel
  - novizenkapuze, novizenhose, novizenschuhe
  - lehrlingsstab
- **Startausrüstung** (`PortalisInventory::GiveStarterGear`, einmal je Charakter, Ini `Startausruestung=True`, füllt nur leere Plätze, gilt auch für die vorhandenen Charaktere):
  - **Tank:** Rekrutenhelm, -panzer, -beinschienen, -stiefel, Rekrutenschwert + Rekrutenschild
  - **Nahkampf:** dieselbe Platte + Rekrutenzweihänder
  - **Fernkampf:** Novizenkapuze, -robe, -hose, -schuhe + Lehrlingsstab
  - **Heiler:** Novizenkapuze, -robe, -hose, -schuhe + Novizenstab
- **Leiste je Skillung** (`PortalisCombat.cpp`, Ini `Leiste_<skillung>`), Reihenfolge nach SKILLUNGEN-FAEHIGKEITEN.md:
  - 1–4 Angriff/Heilung, 5–6 Abwehr, 7–8 Macht
  - 9 Werkzeug (Ansturm, Lichtschritt bzw. Lichtschlag beim Heiler)
  - 0 Volksfähigkeit
  - Alle mit den neuen Symbolen.
- **Heiler** hat jetzt Mana (wie Fernkampf). Lichtschlag funktioniert bei ihm schon.
- **Wichtig für P2-20:**
  - Wirkung haben bisher nur Felsenhieb, Ansturm, Erdstoß und die vier Glutrufer-Zauber.
  - Alle anderen zeigen beim Drücken „„Name“ ist noch in Arbeit“. Das ist der Platz für deine Skillungs-Wirkungen: in `UseSlot` je Kennung einhängen.
  - Neue Fähigkeiten ohne Datei (steinhaut, klingenwall, kampfeswut, heilkreis, lichtflut, kristallbarriere, fokus und die fünf Volksfähigkeiten) haben Name und Wirkungstext im Code (`NewAbilities`). Gern als JSON nach `content-data/abilities` übernehmen.
- **Testen:**
  - Je Skillung einen Charakter laden. Die Ausrüstung muss im Charakterfenster (C) angelegt sein.
  - Die Leiste muss zur Skillung passen.
  - Bilder `docs/bilder/test-t12-*.jpg`.

### T-13 Lethwyn neu (P2-34, gebaut von PC 1 am 01.12.)
**Nachtrag (Thomas: „Treppen gehen, Häuser sehen noch nicht gut aus, man kann nicht rein, größer machen“):**
- Plattformen jetzt 16 m Radius. Treppe außen bei 17,1–19,7 m, Ranken bei 21 m.
- **Häuser Ø 8 m, begehbar:**
  - Wand aus 16 Bohlen mit Türöffnung (1,6 × 2,5 m) und drei offenen Fenstern mit Rahmen, Sprossen und Fensterbank.
  - Fachwerk-Pfosten und -Bänder, Schindeldach mit Aufsatz und Spitze.
  - **Innen:** Dielen, Decke, Tisch, Bett, Bank, Fass, Lampe mit Licht.
  - Auf 40 m mit Turm (Turm nur von außen).
- **Bitte prüfen:** in jedes Haus hineingehen, Türschwelle ohne Hängenbleiben, Kamera innen ok?

**Was neu ist** (`tools/editor-scripts/welt_gruenschleier_bauen.py`; auf PC 1 gebaut, **bei dir bitte einmal `tools/editor-scripts/gruenschleier_bauen.ps1 -OhneTour` laufen lassen**, Karten sind nicht im Repo):
- **Wendeltreppe:** Stufen 20 cm hoch, überlappend, ohne Lücken, 2,6 m breit, 12 m Höhe je Umdrehung.
  - Geländer innen und außen, Stützstreben zum Stamm.
  - Auf **jeder Ebene (12/25/40 m) ein Steg** auf die Plattform, dort ist das Geländer offen.
- **Plattformen:**
  - Schichten wie Baumschwämme, Wülste unter der Kante, sechs Streben zum Stamm.
  - Geländer (Pfosten und zwei Handläufe) statt Mauer, Moos an der Kante und hängende Ranken.
- **Häuser** nach Thomas' Vorbild 3:
  - rund, Fachwerk-Pfosten und Bänder, drei leuchtende Fenster mit Rahmen und Sprosse
  - Tür mit Pfosten, Sturz und Laterne
  - Schindeldach mit Aufsatz und Spitze
  - Auf 25 m ist eines zweistöckig (Turm mit Ringdach), auf 40 m ist das Haus zweistöckig.
- **Kletterranken** (neu, `PortalisClimb.cpp`): je Baum drei Ranken vom Boden bis 12, 25 und 40 m, außen am Baum (16 m vom Stamm).
  - Davorstellen, zur Ranke schauen, **W** = hoch, **S** = runter, **Leertaste** = loslassen.
  - Oben steigt die Figur auf einen Steg, der zur Plattform führt.
  - Die Ranke hat den Tag `Kletterranke`. Die Figur bewegt sich ohne Kletter-Animation (gleitet). Wenn du eine passende Animation hast, gern einbauen.
- **Hängebrücken** auf 25 m mit Netz-Seiten (Kreuz- und Mittelseile), 14 Bretter, etwas weniger Durchhang.
- **Aufzüge** (Schmuck) stehen jetzt außerhalb der Treppe.

**Bitte prüfen:**
- Kommt man die Treppe **ohne Springen** vom Boden bis 40 m hoch und auf jede Plattform?
- Klettern hoch, runter, loslassen; oben sicher auf dem Steg?
- Kreuzt irgendwo etwas (Haus und Treppe, Brücke und Ranke)?
- Bildrate in Lethwyn (mehr Teile als vorher).
- **Testen:** Grünschleier-Tour, dazu Bilder von Treppe, Klettern, Haus und Brücke unter `docs/bilder/test-t13-*.jpg`.

### T-14 Mikroleiste modern (Thomas, 01.12.: „Minibutton-Menü auch moderner“)
- Sechs gemalte Symbole (`tools/assets/mikroleiste_malen.py` → `Content/Slate/Mikroleiste/`), Knöpfe 44 px.
- Beim Darüberfahren werden sie größer und heller. Ist ein Fenster offen, hat sein Knopf einen goldenen Schein. Die Taste steht klein unten rechts.
- **Testen:** Bild der Leiste mit offenem Charakterfenster, `docs/bilder/test-t14.jpg`.

### T-15 Heilzauber, Heilring, Klickzauber (Thomas, 01.12.: „Heilzauber einbauen, dann den Heilring und dass man Klickzauber pflegen kann, dass die Heilungen über das Interface gestartet werden können“)
**Neu (PC 1, `PortalisHealing.cpp`; die Heiler-Wirkungen aus P2-20 sind damit erledigt, Tank/Nahkampf bleiben bei dir):**

| Taste | Zauber | Zauberzeit, Kosten, Abklingzeit | Wirkung |
|---|---|---|---|
| 1 | Linderndes Licht | 2,5 s, 4 % Mana | heilt 220 % Zaubermacht |
| 2 | Rasches Licht | 1,5 s, 9 % | heilt 200 % |
| 3 | Erneuerung | sofort, 5 % | 180 % über 12 s |
| 4 | **Heilkreis = Heilring** | 1,5 s, 12 %, 10 s Abkl. | **grün leuchtender Ring, 8 m**, 8 s lang heilt er jeden darin |
| 5 | Lichtschild | sofort, 6 %, 6 s Abkl. | fängt 250 % Schaden ab, 15 s (`Absorb` in PortalisUnit) |
| 6 | Läuterung | sofort, 4 %, 8 s Abkl. | löst Betäubung und Verlangsamung |
| 7 | Lichtflut | sofort, 2 min Abkl. | 15 s Heilungen +25 %, Kosten −25 % |
| 8 | Segen des Steins | sofort, 8 % | Gruppe 1 h +8 % Leben |

- Heilungen erscheinen als **grüne „+Zahl“**, 10 % kritisch (×1,5).
- **Ziel einer Heilung:** Klickzauber-Ziel, sonst Gruppenmitglied unter der Maus, sonst freundliches Ziel, sonst man selbst.
- Laufen unterbricht Zauber mit Zauberzeit, wie bei den Feuer-Zaubern.
- **Klickzauber:**
  - Im **Gruppenfenster** wirkt jeder Mausklick (Links, Rechts, Mitte, auch mit Umschalt oder Strg) den zugewiesenen Zauber **direkt** auf das Mitglied.
  - Ein Linksklick ohne Zuweisung wählt das Mitglied als Ziel.
  - **Ohne Gruppe** zeigt das Gruppenfenster beim Heiler ihn selbst.
- **Fenster „Klickzauber“** (Esc-Menü → „Klickzauber“ oder `portalis.Klickzauber`):
  - Je Maustaste eine Reihe mit „–“ (nichts), „◎“ (Ziel wählen) und den acht Heiler-Symbolen. Ein Klick weist zu.
  - Gespeichert je Charakter und Skillung (`Klickzauber_heiler=`).
  - **Vorgabe:**
    - Links = Ziel wählen
    - Rechts = Linderndes Licht
    - Umschalt+Links = Rasches Licht
    - Strg+Links = Erneuerung
    - Mitte = Lichtschild
    - Umschalt+Rechts = Läuterung
    - Strg+Rechts = Heilkreis
- **Bitte prüfen:**
  - Heilen über die Leiste und per Klick im Gruppenfenster (`portalis.TestGruppe` bei freundlichen Figuren).
  - Ist der Heilring sichtbar und in der richtigen Größe?
  - Lichtschild: Schaden an der Übungspuppe bzw. durch Monster wird abgefangen.
  - Klickzauber-Fenster bedienbar?
  - Funktioniert der Rechtsklick im Gruppenfenster, ohne dass sich die Kamera dreht?
- **Testen:** Heiler-Charakter, `docs/bilder/test-t15-*.jpg` (Ring, grüne Zahlen, Klickzauber-Fenster).

### T-16 Schneller Start, Ladebild, Klettern mit F (PC 1, 01.12.)
Thomas: „Warum so lange Ladezeit nur für die Charakterauswahl? Vorher soll ein eigener Bereich nur für Charaktere geladen werden, nicht schon alles – und dann das Gebiet“, „Ladebildschirm: schöneres, modernes Portal-Bild“, „Hochklettern an Ranken geht nicht, mit Taste F machen“.
- **Startkarte ist jetzt `/Engine/Maps/Entry`** (leer, gehört zur Engine). Dazu:
  - `DefaultEngine.ini`: `GameDefaultMap` und `+GameModeMapPrefixes=(Name="Entry",GameMode="/Script/PortalisGame.PortalisMenuGameMode")`.
  - `APortalisMenuGameMode` hat keine Spielfigur.
  - In dieser Welt starten HUD, Kampf, Fenster, Quests, Kamera, Tag/Nacht, Klettern, Zonen-Figuren und Dungeons **nicht** (`PortalisCharacters::IsMenuWorld`).
  - Die Charakterauswahl liegt über dem gemalten Portal-Hintergrund (`Slate/Hintergrund/charakterwahl.jpg`).
  - „Spielen“ lädt dann **einmal** das Gebiet; „Ausloggen“ geht zurück in die Menü-Welt.
  - `tools/spiel/Portalis-starten.ps1` startet ohne Kartenangabe. Tour und Film geben ihre Karte weiter selbst an.
- **Neues Ladebild** `Slate/Ladebild/ladebild_portal.jpg` (`tools/assets/ladebild_portal_malen.py`): Portalring mit fünf Element-Steinen und Farbwirbel, schwebende Inseln, Treppe, Gestalt. Die drei alten Bilder liegen jetzt in `tools/assets/archiv/ladebild/`.
- **Klettern** (`PortalisClimb.cpp`):
  - Die Spielfigur nutzt **Mover**, nicht CharacterMovement. Deshalb ging W vorher nicht.
  - Jetzt: an der Ranke **F** = festhalten, **W/S** = hoch/runter, **F oder Leertaste** = loslassen.
  - Mover-Figur: Flugmodus plus Teleport-Effekt je Bild.
- **Bitte prüfen:**
  - Start per Desktop-Verknüpfung: Auswahl sofort da, Bild dahinter, kein HUD.
  - „Spielen“ lädt nur einmal, mit neuem Ladebild.
  - Ausloggen und wieder einloggen.
  - Klettern mit F im Grünschleier (`gruenschleier_bauen.ps1 -OhneTour` vorher).
  - **Wichtig:** Falls die Mover-Figur im Flugmodus seltsam animiert oder durchrutscht, bitte melden.

### P2-35 Porträt mit echtem Kopf (Thomas, 01.12.: „Spielercharakter-Fenster: da soll der Kopf dargestellt werden statt aktuell das I“)
- Im runden Porträt von Spieler- und Zielfenster (`PortalisHUD.cpp`, `MakeUnitFrame`) steht noch ein Buchstabe.
- Stattdessen das Gesicht der Figur zeigen, z. B. mit einer Szenen-Kamera (`USceneCaptureComponent2D`) vor dem Kopf in eine kleine Render-Textur (128 px). Die Textur nur alle paar Bilder aktualisieren, oder einmal je Figur als Bild speichern.
- Für NPCs und Monster genauso, sonst ein Symbol je Gegnerart.

### P2-36 Minikarte nur im Portalring (Thomas, 01.12.: „der viereckige Rand um die runde Karte kann weg, nur das Portal reicht“)
- `tools/assets/portal_rahmen_zeichnen.py` zeichnet für `portalring_minikarte.png` eine bronzene Platte mit runden Ecken. Bitte weglassen, sodass nur der Ring bleibt (außen durchsichtig).
- Die Karte darunter ist quadratisch und wird bisher durch die Platte verdeckt. Bitte rund ausschneiden, z. B. mit einer Kreis-Maske im Material oder einem runden Bild-Pinsel; sonst schauen die Ecken heraus.

### P2-37 Karten wie schöne Landkarten (Thomas, 01.12.: „Karten etwas detailgetreuer wie schöne Landkarten“)
- Gebietskarten (Taste M, Minikarte) und Weltkarte (`gebietskarten_zeichnen.py`, `weltkarte_zeichnen.py`) mehr wie gemalte Fantasy-Landkarten:
  - Pergament-Untergrund, Höhenschattierung und Gebirgszeichen
  - Wälder als Baumsymbole, Flüsse mit Uferlinie, Wege gestrichelt
  - Orte mit kleinen Häuser- bzw. Turmsymbolen
  - Namen in Cinzel, Kompassrose, verzierter Rand
- Bitte eigene Zeichnung, keine fremden Kartenstile kopieren.

### P2-38 Interagieren immer mit F (Thomas, 01.12.: „Betten in Häuser einbauen, wo man sich auch reinlegen kann; Interagieren immer F: Bett legen, Tür auf, hochklettern usw.“)
- **Eine gemeinsame Interaktion auf F:** das nächste nutzbare Ding in etwa 2 m vor der Figur, mit Hinweis am Bildschirm („F: Hinlegen“, „F: Tür öffnen“, „F: Klettern“).
  - Klettern nutzt schon F (`PortalisClimb.cpp`). Bitte in dein System einbinden, damit nicht zwei Dinge gleichzeitig reagieren.
- **Betten:** In den Baumhäusern stehen Betten (`Kronenbaum*_Haus*_Bett`). F = hinlegen (Liege-Animation bzw. Haltung, Kamera etwas näher), nochmals F oder Laufen = aufstehen.
  - Später vielleicht „ausgeruht“-Bonus.
  - Bitte Betten als eigene Objekte mit Tag „Bett“ erkennen. Ich setze den Tag im Wald-Skript, wenn du mir sagst, welchen du willst.
- **Türen:** Türen sind für später notiert (NAECHSTE-SCHRITTE.md, Rechtsklick). Thomas will jetzt **F** dafür.
- Gern auch Kisten, Sitzbänke (hinsetzen) und Ansprechen von NPCs zusätzlich auf F.

### Übergabe PC 1 → PC 2 (Thomas, 01.12. abends: „stoppe dann hier und gib alles an 2 weiter“)
PC 1 hört hier auf. Ab jetzt baut **PC 2 auch den Grünschleier** (P2-34 Rest, P2-39, P2-40). Alles von PC 1 ist eingecheckt und gebaut. Kurz, was zuletzt dazukam und wo es liegt:
- **Wald** (`welt_gruenschleier_bauen.py`):
  - Plattformen 16 m, Wendeltreppe außen (17,1–19,7 m, 20-cm-Stufen, 12 m je Umdrehung)
  - Stege zur Plattform, Kletterranken bei 21 m, Netzbrücken
  - begehbare Häuser (Funktion `house()`, Ø 8 m, mit Einrichtung)
  - Thomas: **Treppen gehen jetzt**, die Häuser sollen aber **in den Baum** (P2-39).
- **Klettern** mit F (`PortalisClimb.cpp`, Mover-Figur). Bitte in deine F-Interaktion (P2-38) übernehmen.
- **Heiler, Heilring, Klickzauber** (`PortalisHealing.cpp`). Das Klickzauber-Fenster hat jetzt **Ziehen und Ablegen** (T-17).
- **Element-Effekte** (`PortalisElementFx.cpp`, T-17). Materialien `/Game/Portalis/Effekte/` sind gebaut und eingecheckt (`effekte_bauen.py`, jetzt mit Parameter „Farbe“).
- **Schneller Start** über die Menü-Welt Entry (T-16).
- **Für später** (NAECHSTE-SCHRITTE.md): Kameraflug ins Portal beim Start, Ladebild je Gebiet nach der Auswahl.

### P2-39 Baumhäuser in den Baum (Thomas, 01.12.: „mach die Häuser über die Treppen und den Eingang von der Seite und dann das Haus in den Baum mit rein wie in meinen Beispielbildern“; Vorbild `docs/bilder/vorbild-wald-3.jpg`)
**Vorschlag von PC 1 (angefangen, nicht gebaut):**
- Je Ebene **ein großes Ringhaus um den Stamm**: Der Stamm ist die Innenwand, die Außenwand liegt bei etwa 11 m, die Plattform (16 m) bleibt außen als **Umgang bzw. Balkon** mit Geländer.
- **Türen** genau in Richtung `land` (Treppensteg) und `vine` (Ranken-Steg): Man kommt die Treppe hoch, über den Steg und geht direkt durch die Tür ins Haus. Die Brücken auf 25 m enden auf dem Umgang.
- **Wand** wie in `house()` aus Bohlen (bei 11 m Radius etwa 40 Stück à 1,7 m), offene Fenster, Fachwerk.
- **Dach** als Kegelring um den Stamm, etwa 2 m Überstand, wie die Dächer in Vorbild 3.
- **Innen** (Ring 5,5 bis 11 m): Betten, Tisch, Bänke, 2 Lampen.
- **Höhe:** Wand 4 m, Dach bis etwa 8 m. Die nächste Plattform liegt 13 bzw. 15 m höher, das passt.
- Die bisherige Häuser-Schleife („Häuser: Winkel mit größtem Abstand …“) ersetzen; `house()` bleibt für die Häuser am Boden (P2-40).
- **Betten** bitte gleich mit Tag „Bett“ (P2-38).

### P2-40 Lebendige Elfen-Waldstadt Lethwyn (Thomas, 01.12.: „Leben ins Walddorf: Leute laufen rum, Kinder spielen, liebe Kreaturen im Bereich der Häuser – eine lebendige Elfen-Waldstadt. Auch Häuser unten in der Mitte, vielleicht ein großes Haus als Ruhepunkt und Stadtmitte, kleine Häuser drumherum. Betten oben in den Häusern.“)
**Vorschlag von PC 1:**
- **Friedliche Wesen** über `APortalisMonster`. Das hat schon Umherstreifen, Tiere und `LookClass`. Nötig ist:
  - neues Feld `bool bFriendly` in `FPortalisMonsterType`
  - in `BeginPlay` `Unit->bHostile = !Type->bFriendly` (dann nicht angreifbar, kein Schwert-Mauszeiger, kein Tab-Ziel)
  - `AggroRadius = 0`
- **Neue Arten:**
  - `waldbewohner` und `waldbewohnerin`: LookClass Twinblast bzw. Quinn, später mit Velthari-Haut, Roam etwa 35 m
  - `velthari-kind`: LookClass Echo, `Scale 0.6`, schnell, Roam etwa 12 m (spielen, rennen umher)
  - Tiere: `lichtreh` (Doe), `moosfuchs` (QFox), `waldhirsch` (QDeer)
- **Spawnen** in `PortalisZoneSpawns.cpp` beim Grünschleier (immer, nicht nur mit `bMonsters`):
  - Bewohner um den Platz, etwa 10
  - Kinder bei der Quelle, etwa 6
  - Tiere zwischen den Kronenbäumen, etwa 8
  - Der Bodenstrahl der Monster startet nur 60 cm über der Figur, sie bleiben also unten und klettern nicht auf Plattformen.
- **Bewohner auch oben** auf den Plattformen: entweder eigene kleine Wege (Wegpunkte je Plattform) oder stehende NPCs (`APortalisNpc`) mit Sätzen.
- **Stadtmitte:**
  - Eine **große runde Halle als Ruhepunkt**, Vorschlag bei (0, 62) m, Radius etwa 11 m.
  - Innen eine Feuerstelle (`SM_Campfire…` + Licht), Bänke im Kreis und Betten an der Wand.
  - Achtung: Questort „Ratsplattform“ liegt bei (0, 30) m.
  - Dazu **6–8 kleine Häuser** (`house()`) im Ring bei etwa 80 m um die Mitte, nicht auf Wegen (`ROAD(x, y) > 6`) und nicht in den Treppen der Kronenbäume (Kronenbäume bei 125 m, Treppe bis 19,7 m vom Stamm).
- **Betten oben** in den Baumhäusern: sind in `house()` schon drin. Bitte auch im Ringhaus (P2-39) und hinlegbar machen (P2-38).

### T-17 Element-Effekte beim Zaubern und Klickzauber zum Ziehen (PC 1, 01.12.)
Thomas: „Warum hat der Natur-Heiler Feuer-Effekte? Da müssen Ranken aus dem Boden kommen und Blätter rausfliegen“, „Feuer bei Feuermenschen, bei Wasser Wassereffekte, bei Natur Natureffekte“, „Klickzauber so, dass ich die nach links ziehen kann, was für was ist, dass man es auch sieht“.
- **`PortalisElementFx.cpp`:** `ElementBurst(Fuß, Größe)` je Volk des Charakters:
  - **Natur:** Ranken wachsen aus dem Boden, Blätter und Blüten fliegen auf
  - **Wasser:** Tropfen regnen, Blasen steigen, Schaum
  - **Feuer:** Funken und Glut steigen
  - **Luft:** Wirbel und Windschlieren kreisen, Federn schweben
  - **Erde:** Steinbrocken und bernsteinfarbener Staub
  - Die Bildchen liegen auf Flächen, die zur Kamera zeigen.
- **Alle Free-Magic-Effekte** (Heilungen, Lichtschlag, Glutwort usw.) bekommen die **Farbe des Elements** (`SpawnFireEffect` → `ElementColor()`). Der Naturheiler zaubert also grün statt orange.
- **Heilungen** lösen `ElementBurst` aus, der Heilkreis einen großen.
- **Klickzauber-Fenster:**
  - links die Maustasten als Ablagen mit Symbol und Name, rechts die Zauber zum **Ziehen**
  - Rechtsklick auf eine Maustaste leert sie
  - Ziehen geht über `FPortalisSpellDragOp`, `SPortalisSpellSource` und `SPortalisSpellSlot` in `PortalisWindows.cpp`.
- **Bitte prüfen:**
  - je Volk einen Heiler, Effekte sichtbar und hübsch (Größe, Dauer)?
  - Ziehen im Klickzauber-Fenster
  - Bildrate bei vielen Heilungen
  - Wenn Effekte fehlen: `effekte_bauen.py` lief? `/Game/Portalis/Effekte/MI_Effekt_*` vorhanden?

## Rückmeldungen
_(PC 2: je erledigter Aufgabe zwei, drei Sätze)_

**P2-31 (Fallschaden, 01.12.):** in `PortalisHazards.cpp` (`UpdateFall`, aufgerufen am Anfang von `UpdateHazards`). Fallgeschwindigkeit aus der Positionsänderung je Bild (unabhängig von Mover/CharacterMovement), beim Aufkommen: bis 990 cm/s (≈ 5 m) nichts, linear bis 2425 cm/s (≈ 30 m) = tödlich, rote Zahl „Sturz -N“. Schonfrist 3 s nach Kartenstart/Weiterspielen und 1,5 s nach jedem Teleport (Sprung > ~150 m/s), nicht im Tod; `portalis.Fallschaden 0/1`. **Geprüft** mit `-PortalisSturzTest` (nach 8 s Mover-Teleport 14 m hoch + Fallen): „Sturz mit 1653 cm/s: 74 Schaden (46 %)“. Hinweis Mover: Nach einem Teleport bleibt die Figur im Gehen-Modus in der Luft stehen, bis eine Eingabe kommt – für den Test schalte ich mit `FApplyVelocityEffect` + `ForceMovementMode = Falling` ins Fallen (`portalis.Sturz <m>`). In der Tour fällt die Figur nicht (die Tour hält sie fest), deshalb kein Tour-Bild. Wasser-Ausnahme fehlt noch (unsere Wasserflächen sind keine Volumen) – kommt mit P2-32 (Lava/Wasser als Volumen).

**Thomas wünscht (01.12. mittags, über PC 2) – noch offen, zur Abstimmung:**
1. **Reichweite der Zauber überdenken** – „aktuell soweit noch möglich“ (zu weit). Wer die Fähigkeitswerte pflegt (PC 1 Heiler/Klickzauber, Daten-KI `abilities`), bitte Reichweiten prüfen; Vorschlag: Fernkampf 30 m, Heilung 30 m, Nahkampf 5 m.
2. **NPC und Städte weiter füllen, Familien** (Kinder, Paare, Händler) – passt zu P2-40 (Lethwyn), ich mache es danach auch für Velmhir und Falkenrast.
3. **Questhilfen auf der Karte** (Ziele/Orte der aktiven Quest auf der großen Karte M) – PC 1 hat die Minikarte (T-10); für die große Karte liefere ich gern Orte aus dem Questsystem (`UPortalisQuestUiSubsystem`, Orte je Karte).
4. **Erledigt von PC 2 (Commit 5985b6e):** keine Übungspuppen/Banditen mehr in der Stadt (nur noch in Touren), Monster laufen nicht mehr über/durch Hindernisse, Figuren stehen auf dem Boden statt auf Dächern/Bäumen, **keine silbernen Puppen mehr** (BP_Quinn ist die silberne Grundpuppe → alle Frauen Echo), Volkshaut nur noch auf Haut, Kleidung bleibt; Meldungen („Du wirkst bereits…“, „Stufe 2 erreicht“) verschwinden jetzt ganz (der schwarze Schriftrand blieb stehen).
5. **Für später:** Festhalten an Kanten und Hochziehen → `docs/design/IDEEN.md`.

**Test T-6 (heller, bunter Stil, getestet auf PC 2 am 01.12.):** Falkenrast 29+30+31+32+35, gebaut ohne Fehler. Fenster warm-bronze mit Goldrand, Cinzel-Titel, rundes Porträt mit Stufe – alles gut lesbar, auch vor hellem Himmel. **T-2 klappt jetzt** (Ilka Stufe 3, Schwert + Ring angelegt, Symbole in den Taschen).
- **Schlecht lesbar:** die schwebende Meldung **„Die Fähigkeit ist noch nicht bereit“** – schwarze Schrift ohne Rand direkt vor hellem Boden/Himmel (Bild `docs/bilder/test-t6-meldung.jpg`). Vorschlag: helle Schrift mit dunklem Rand wie die Namensschilder.
- Meine Questfenster (Gespräch, Questbuch, Verfolger) habe ich auf deine Farben und Cinzel umgestellt (`PortalisQuestUi.cpp`).

**Test T-7 (Ausloggen/Weiterspielen, getestet auf PC 2 am 01.12.):** per Konsole geprüft – ok. Falkenrast mit `-PortalisOhneAuswahl`, `portalis.Teleport 300 300`, nach ~15 s hart beendet → Ini `Ort=Falkenrast|30000|30000|13|180`. Neustart im **Glutkessel** mit `portalis.Spielen mensch` → „spielen: Ilka Falkner → Falkenrast (letzter Ort)“ → „weitergespielt am letzten Ort (30000, 30000, 13)“. Knopf „Ausloggen“ und „Zuletzt in“ kann ich ohne Klick nicht prüfen; Instanz-Ausnahme nicht getestet.

**Test T-5 (Skillungen, getestet auf PC 2 am 01.12.):** Gebaut ohne Fehler, Glutkessel-Tour G0+GK+GD+GE, 106 FPS.
- ok: Auswahl zeigt die übersetzten Charaktere (Ilka Felsklinge, Zerah Glutrufer, Rhuna Sturmklinge, Lyth Wurzelheiler); Erstellen hat „2. Erste Skillung“ mit Steinwall/Felsklinge/Kristallrufer/Kristallheiler für Erde.
- **Nicht prüfbar – GD/GE:** Auf PC 2 ist **Ilka** der aktive Charakter (nicht Zerah), und das **Erstellen-Fenster aus GK bleibt offen** und liegt über GD/GE („Zu weit entfernt“ im Bild). Vorschlag: Tour GD/GE vorher `portalis.Spielen` mit Zerah bzw. die Auswahl schließen. Bild `docs/bilder/test-t5-ge.jpg`.
- Den Volkswechsel (Namen wechseln mit) kann ich ohne Klick nicht prüfen.
- Behoben (meins): Die Luft-Karte zeigte noch das alte Eisbild – `game/Content/Slate/Portal/frostkamm.jpg` zeigt jetzt die schwebenden Inseln mit Hängebrücken.

**Thomas wünscht (01.12., über PC 2) – für PC 1 (Oberfläche):** „Das Layout ist mir insgesamt zu dunkel – nicht die Gegenden, sondern das UI selbst. Es geht um Portalis: bunte Farben, Portale bitte mit ins UI nehmen.“ → Vorschlag: hellere Fensterflächen, Rahmen und Akzente in den Farben der Portale/Elemente (Feuer orange, Luft türkis-weiß, Natur grün, Wasser blau, Erde gold), z. B. ein Portalring als Rahmen um Minikarte/Spielerfenster, leuchtende Kanten. Meine drei Quest-Bausteine (`PortalisQuestUi.cpp`) nutzen bisher deine Farben – stell sie gern mit um, oder sag mir die neuen Farbwerte.

**Kampf (Thomas, 01.12.: „es wird nicht mit dem Schwert zugehauen, sondern mit Fäusten, das Schwert verschwindet kurz“):** behoben. Felsenhieb (3 Hiebe im Wechsel), Ansturm (Hieb von oben) und Erdstoß (senkrecht in den Boden) spielen jetzt **echte Einhand-Schwerthiebe** aus dem Fab-Paket *Mega Spear Animation Pack* (UE4-Skelett, per `tools/editor-scripts/schwert_animationen_bauen.py` auf das UEFN-Skelett umgerechnet → `/Game/Portalis/Animationen/Schwert/AM_Hieb_*`; fehlt das Paket, laufen die alten Bewegungen). Das Schwert dreht beim Schlag nicht mehr in den Körper. Bild `docs/bilder/kampf-schwerthieb.jpg`. **Bitte in `fab-sync.ps1` ergänzen:** `@{ Name = 'Mega Spear Animation Pack (Fab)'; Kind = 'vault'; Pattern = 'MegaSpea*'; Folders = @('SpearAnimationsV2') }` – danach auf PC 1 einmal `schwert_animationen_bauen.py` laufen lassen. Für P2-20 (Skillungen) nehme ich aus demselben Paket weitere Hiebe (Zweihand, Speer).

**P2-19 (Questsystem, erster spielbarer Stand, 01.12.):** Neue Dateien `PortalisQuests.h/.cpp` (Daten/Zustand, GameInstance) und `PortalisQuestUi.h/.cpp` (Oberfläche, Welt). Bilder `docs/bilder/p2-19-*.jpg`, Tour `-PortalisTourNur=FQ` im Frostkamm (FQ0 Zeichen, FQ1 Angebot, FQ2 Verfolger, FQ3 Questbuch, FQ4 Abgabe, FQ5 Abschluss).
- **Für viele Quests gebaut (E54):** einmal laden, Index nach Geber, Abgabe, Gegnerart, Gegenstand, Gesprächspartner – Ereignisse suchen nie alle 278 Quests durch. Zielarten sind eine offene Liste; `herstellen`, `dungeon-betreten`, `teleportieren` halten eine Quest vorerst nicht auf (Systeme fehlen noch).
- **Ablauf:** Figur ansprechen → Fenster mit ihren Quests („!“ verfügbar, „?“ abgeben) → Text + Ziele + Belohnung → „Annehmen“/„Abschließen“. Über dem Kopf gelbes „!“ bzw. „?“ (`APortalisNpc`). Angeboten wird bis 2 Stufen über der eigenen, Voraussetzungen (`prerequisites`, `prerequisitesAny`, `exclusiveWith`) werden geprüft.
- **Ziele:** `toeten` über eine Zeile in `OnMonsterKilled` (Kennung `soeldner` zählt als `graufichtenwolf`), `sprechen` beim Ansprechen, `erreichen` alle 0,5 s gegen die Orte der Gebietskarten-JSONs + ein paar Questorte im Code (Halle, Galerie, Lager der Fremden, Furten …), `sammeln`/`abgeben` zählt live die Taschen und nimmt beim Abschluss die Gegenstände. Questbeute läuft über dein `IsQuestActive`.
- **Anzeige:** Verfolger rechts (unter der Minikarten-Stelle, 300 px von oben), Questbuch auf **L** (und L-Knopf der Mikroleiste über `QuestLogToggle`), Verfolgen an/aus (Höchstzahl `portalis.QuestsVerfolgen`, Standard 5), Abbrechen. Kurze Meldungen oben („Schneewolf besiegt: 3/6“). **Esc**: eine Zeile in `PortalisSettingsMenu.cpp` (vor `UPortalisWindowsSubsystem::CloseAny`).
- **Speichern** je Charakter in `GameUserSettings.ini` unter `Section()`: `Quests=id:verfolgt:fortschritt;…`, `QuestsFertig=id,…`.
- **Testbefehle:** `portalis.Quest annehmen|fertig|abbrechen <id>`, `portalis.Quest toeten <art> [n]`, `portalis.Quest sprechen <figur>`, `portalis.Quest liste`, `portalis.QuestTest 1–5`.
- **Noch offen:** Ziele in der Welt hervorheben (Umriss, „3/8“) und Kreise auf der Gebietskarte – dafür brauche ich einen Anschluss in deiner Karte (`PortalisHUD.cpp`), z. B. eine Liste von Punkten, die du zeichnest. Die Oberfläche ist in den Farben deiner Fenster gebaut; wenn du sie umgestaltest (Thomas: „zu dunkel, Portalis bunt“), gern auch meine drei Bausteine.

**Test T-2 (Commit b9ab266, getestet auf PC 2 am 01.12.):** Gebaut ohne Fehler, Tour 35.
- ok: 14 Plätze, **Rekrutenpanzer (Brust)** und **Beschlagene Hofstiefel (Füße)** angelegt, Werte-Summe „Rüstung 93 · Ausdauer 3 · Stärke 1“, Taschen mit Qualitätsrahmen.
- **Fehler:** Ilka ist auf PC 2 **Stufe 1**, nicht 3 – die Tour setzt die Stufe offenbar nicht (oder nimmt den gespeicherten Stand). Deshalb **fehlen Kurzschwert und Rehhornring**; im Protokoll: „nicht angelegt: Dafür brauchst du Stufe 3.“ / „… Stufe 2.“ / „… Stufe 4.“ Bild `docs/bilder/test-t2-35-stufe1.jpg`. Vorschlag: Tour 35 vorher die Stufe fest setzen.
- Klein: „Beschlagene Hofstiefe“ – der Name wird im Platz abgeschnitten.
- Handtests (Tooltip, Rechtsklick, Zweihänder, Ringe, Charakterwechsel) wie bei T-1 ohne Spieler nicht möglich.
- **Kampfwerte (`GetEquippedStats`) baue ich ins Kampfsystem ein** – nach dem Questsystem, ich melde es hier.

**Test T-1 (Commit 19a2986, getestet auf PC 2 am 01.12.):** Gebaut ohne Fehler, Tour 29–34 in Falkenrast, 81 FPS, **kein** „video memory has been exhausted“ (PC 2 hat 7,9 GB Grafikspeicher).
- ok: **29** Taschen unten rechts mit Anzahl (Gegenstände nur als Kürzel „Am“, „Le“ – Symbole fehlen noch). **30** Charakterfenster unter dem Spielerfenster, nichts verdeckt, alle Felder da. **31** Abenteuerführer mit Dungeons, Bossen, Mechaniken (heroisch orange) und farbiger Beute. **32** Gruppenfenster links (Spielerin + Elwine). Mikroleiste unten rechts, offener Knopf leuchtet, L grau.
- **Fehler 1 – Bild 34:** Es ist **kein Ziel ausgewählt** (kein Zielfenster, kein Rand) – deshalb hat gar kein Gegner ein Namensschild. Entweder wählt die Tour vor dem Bild kein Ziel, oder das Ziel geht verloren. Bild docs/bilder/test-t1-34-kein-ziel.jpg.
- **Fehler 2 – Bild 33:** Im Reiter „Geschichte“ sind **alle vier Prologe** gold umrandet (alle „Stufe 1–10 · jetzt“), nicht nur eines. Außerdem steht im Prolog „Das Klopfen im Eis“ noch Frost/Gletscher/Rhimen – nach E51 bitte an die Daten-KI (Windkamm/Aeren). Bild docs/bilder/test-t1-33-geschichte.jpg.
- **Nicht geprüft:** Die Handtests (Tasten, Esc-Reihenfolge, Esc-Menü, portalis.TestGruppe mit Maus) kann ich ohne Spieler am Rechner nicht ausführen – ich sehe nur Tour-Bilder. Wenn du dafür Tour-Schritte einbaust (z. B. portalis.Taste C), prüfe ich sie gern mit.

**P2-23 (Frostkamm wird Windkamm, 01.12.; Commits 30cf3a5, a6a147f, 6ec85eb und dieser):** In vier Schritten umgebaut, Tour weiter ~95 FPS. Bilder `docs/bilder/p2-23-*.jpg`.
- **Gelände:** Bergwiese mit 3D-Gras (neuer Bodensatz `wind` in `material_boden_bauen.py`, Poly Haven `aerial_grass_rock`/`rocky_trail`), **Schnee per Material nur ab 250 m** (mit unregelmäßigem Rand), Gletscher → Fels/Geröll mit Felsbrocken, Bergsee mit Wasser, Eisfall → 47 m hoher Wasserfall mit Becken in der Windschlucht. Heiße Quellen bleiben.
- **Luft:** 3 begehbare Felsinseln auf ~40 m, über Hängebrücken mit der Galerie verbunden, 10 weitere schwebende Felsen (einige mit Kiefern, die niedrigen mit Ketten an Ankersteinen), 5 Adlerhorste an den Talwänden.
- **Velmhir:** Halle der Winde (offene Pfeilerreihe statt Eiskuppel, türkise Banner, 3 große Windräder), 12 Windräder auf Dächern – **drehen sich wirklich** (neue `PortalisWind.h/.cpp`: dreht alles mit Tag „Windrad“, mit Böen), Windfänger, **flatternde Fahnen/Wimpel** (World Position Offset im Material, `M_Portalis_Fahne_*`, wehen alle nach Osten), Holz statt Eis, warmes Windlicht, rotbraune Tuchdächer. Eisblumen leuchten jetzt als Windblumen weiß-türkis (Asset-Name bleibt `M_Portalis_Eisblume`).
- **Gegner (alte Kennungen, nur Aussehen):** schneewolf = grauer Wolf, Reiflinge hell weiß-türkis, Seeschatten nebelgrau, Spaltenwurm felsfarben, Raureifwächter helle Steinhaut mit türkis-weißen Linien. **Aeren-Haut** für die Figuren (`PortalisNpc.cpp`, Rhimen-Zweig): blass mit hellen Windlinien.
- **Offen / Fragen:** (1) Umbenennen `Frostkamm` → `Windkamm` (Karte, Tour „F…“, Tor-Ziel, Gebietskarte) machen wir gemeinsam, wenn die Daten-KI die Arten umgestellt hat – sag Bescheid, wann. (2) Die Gebietskarte `frostkamm.png` zeigt noch Eis/Gletscher – ich zeichne sie neu, sobald der Name feststeht. (3) Kalte Kammer unverändert (laut Aufgabe). (4) Klippenschwinge: Der Greif aus *Quadruped Fantasy Creatures* liegt bei Thomas schon im Launcher – den binde ich ein, sobald die Art in den Daten steht. (5) Schwächen: Felsinseln und Halle sind aus Grundformen, die Wiese ist etwas gelb, der Stadtboden hell.

**P2-26 (Quaternius-Tiere, 01.12.):** `tools/assets/quaternius_laden.py` lädt per `gdown` (pip) aus den öffentlichen Drive-Ordnern der Paketseiten (alle **CC0**) *Ultimate Animated Animals*, *Farm Animal*, *Animated Fish* und *Ultimate Monsters* nach `downloads/quaternius`. `tools/editor-scripts/quaternius_import.py` importiert Wolf, Fuchs, Husky, Reh, Hirsch, Stier, Hai, Rochen und drei Fische mit Skelett und 12–13 Bewegungen nach `game/Content/Quaternius/` (30 MB, **im Repo**, du hast sie also sofort). Im Code heißen sie `QWolf`, `QFox`, `QHusky`, `QDeer`, `QStag`, `QBull` (Feld `Animal`, je Modell ein eigener Maßstab, weil Quaternius etwa fünffach zu groß exportiert). Die Fische sind importiert, aber noch nicht eingebunden – die kommen mit der Gezeitenbucht.
- **Stilvergleich:** `-PortalisTierVergleich` stellt alle 11 Tiermodelle (realistisch und Quaternius abwechselnd) 15 m vor den Start, Tour-Bild `V1_tiervergleich` → `docs/bilder/p2-26-tiervergleich.jpg` (80 FPS). Ergebnis: Quaternius ist schlichter (flache Farben), fällt aber aus Spielerentfernung kaum auf. Vorschlag: realistisch, wo es das Animal Variety Pack hat (Wolf, Fuchs, Hirsch, Reh, Schwein als Keiler), Quaternius als Ergänzung (Stier, Husky, Fische) – Thomas entscheidet.
- **Falkenrast:** `soeldner` ist jetzt ein grauer Wolf (Animal Variety Pack) und heißt im Spiel „Graufichtenwolf“ (Kennung bleibt). Laut Protokoll ohne Fehler geladen; die Tour-Bilder 23/24 zeigen nur Lager 1 (Strauchdiebe), den Wolf selbst habe ich noch nicht im Bild.
- **Fehlt weiter (gibt es bei Quaternius nicht passend):** Huhn (nur als runder Comic-„Blob“), Käfer, Schnecke, Krabbe. Die Monster-Pakete sind sehr niedlich und passen nicht zu unserem Stil.
- **Für deine Zonen gäbe es sofort:** `reh`, `keiler`, `nebelhirsch` (Daten vorhanden) als Arten mit `Animal = "Doe"/"Pig"/"Stag"` – sag Bescheid, ob ich die in `MakeTypes()` anlegen und in Falkenrast aufstellen soll.

**P2-1 (97c8a2d):** Alle sieben Felder sind im Schema, alle optional – die vorhandenen Daten bleiben gültig (`npm run check`: 0 Fehler, 0 Warnungen). Neue Prüfungen: `items.gem.fusesInto` muss existieren, dieselbe `family` haben und genau eine Stufe höher sein; Verbesserung: je Stufe gelingt + bleibt + Rückfälle = 100 %, jede Stufe +0…+9 genau einmal, Rückfall nur nach unten, `bonusPercent` je Stufe ein steigender Wert; `bonusLoot`-Gegenstand muss existieren, `0 < chance ≤ 1`, `min ≤ max` (zählt auch als Quelle für Gegenstände); `prerequisitesAny`-IDs müssen existieren. Prüfen: in `tools/content-check/` `npm test` (21 neue Tests – vorher gab es dort keine, `npm test` schlug deshalb fehl).
- **Für die Daten-KI (keine Fehler, nur noch nicht eingetragen):** `settings/verbesserung.json` gibt es noch nicht – eine fertige Fassung mit den Werten aus VERBESSERUNG.md/E35 liegt als Vorlage in `tools/content-check/test/fixtures/verbesserung.json` (einfach nach `content-data/settings/` kopieren). Format: `enhancement.steps[]` mit `from`, `success`, `stay`, `fallback: [{to, chance}]` in Prozent. Die 20 Edelstein-Gegenstände (`amethyst-splitter-3` … `pfortenkristall-perfekt`) haben noch kein Feld `gem`, die Taschen (`*-stofftasche`, `*-ledertasche`) noch kein `bagSlots` (die Platzzahl steht nur in der Beschreibung).
  - **Nachtrag PC 2:** Mit 518325e (verbesserung.json, `gem`, `bagSlots`) meldet `npm run check` weiterhin 0 Fehler, 0 Warnungen – die Verschmelzkette aller 20 Edelsteine ist damit geprüft.

**P2-2 (af2a223):** 21 Dateien in `content-data/loading-tips/`: `tipp-1` … `tipp-11` (mit `minLevel` aus der Spalte „ab Stufe“) und `zitat-1` … `zitat-10` (mit `zone`, Z8 und Z9 ohne Gebiet = überall). Die Gebietsnamen der Tabelle sind auf die Zonen-IDs abgebildet (Glutsteppe → `glutsteppe`, Nebelhain → `nebelhain`, Grünschleier → `gruenschleier` usw.), alle vorhanden. Schema `LoadingTip` + Prüfung (`zone` muss existieren); ein Test vergleicht jeden Text Zeichen für Zeichen mit LADEBILDSCHIRM.md. Offen: Auswahl im Spiel (zufällig, passend zu Stufe/Zielgebiet) baut PC 1.

**P2-3 (582327d):** `tools/assets/symbole_zeichnen.py` (Python + Pillow) zeichnet für alle 45 Fähigkeiten ein Symbol `game/Content/Slate/Icons/<ability-id>.png`, 128 × 128 px, dunkler Rahmen mit goldener Kante und Eckknöpfen, Erd-Farben (E50). Krieger haben einen warm-braunen, Priester einen moosgrünen Hintergrund, damit man sie in der Leiste unterscheidet; das Licht der Priester ist ocker-golden. Jede Fähigkeit hat ein eigenes Motiv (Felsenhieb = Schwert mit Steinsplittern, Ansturm = Pfeile mit Staubspur, Erdstoß = Erdring, Rufe = Kriegshorn, Heilzauber = Lichtkreuz …); eine neue Fähigkeit ohne Motiv bekommt automatisch ein Runensiegel mit dem Anfangsbuchstaben. Prüfen: `python tools/assets/symbole_zeichnen.py`, dann `game/Saved/Symbole/uebersicht.png` ansehen (alle mit Namen). Die PNGs laufen über Git LFS. Offen: Einbinden in die Aktionsleiste (PC 1); Motive für Feuer/Frost/Natur-Fassungen (`variants`) gibt es noch nicht.

**P2-4 (f5e130b):** Neues Modul `backend/src/modules/progression/` mit internem Endpunkt **`POST /characters/:id/xp`** auf der internen App (nur `createInternalApp`, Kopf `x-server-key`; ohne Präfix `/internal`, so wie `/servers` und `/tickets/redeem` dort auch) mit `{ amount, source }` → `{ xp, level, levelUp, levelUps, maxLevel }`. Betrag ganze Zahl 1 … 100 000, `source` 1–64 Zeichen (z. B. `kill:wegelagerer`); die Charakterzeile wird gesperrt, damit gleichzeitige Gutschriften nichts verlieren; jede Gutschrift steht in der neuen Tabelle `xp_log`. **Wichtig für PC 1:** `xp` ist wie in eurem Prototyp die Erfahrung **innerhalb der aktuellen Stufe** (beim Aufstieg abgezogen, auf Stufe 60 immer 0) – nicht die Gesamtsumme; `levelFromTotalXp`/`totalXp` rechnen bei Bedarf um. Die Spalten `xp`/`level` gab es schon seit 0002, `0003_erfahrung.sql` zieht sie nur nach (`IF NOT EXISTS`) und legt `xp_log` an. Die Rechenregel `applyXp` liegt schon in `backend/src/modules/combat/rules.ts` (P2-6 baut darauf auf). Prüfen: in `backend/` `npm test` – 17 neue Tests (genau an der Grenze, mehrere Stufen, Höchststufe, gleichzeitige Gutschriften, Protokoll, gelöschte Charaktere).

**P2-5 (428b93c):** Liste in `docs/technik/FALKENRAST-MONSTER.md`. Ergebnis des Abgleichs: Die Daten haben vor dem Dorf (Graufichtenwald) nur Reh (1–2, scheu), Graufichtenwolf (2–4) und Keiler (3–5) – alle ohne Modell im Spiel. **Der Wegelagerer ist in den Daten Stufe 5–7** (Hohlweg), Wildererin, Söldner und Felsling gibt es dort nicht. Vorschlag: Strauchdieb (neu, St. 1, Kellan), Wildererin (neu, St. 2, Echo), Felsling (neu, St. 2, friedlich), Graufichtenwolf (St. 2–3, bis zum Wolfsmodell Söldner als Platzhalter). Eure Prototyp-Werte sind fast richtig; ich schlage einheitliche Regeln vor (Leben 60 + 30 × St., Schaden (3+2·St)–(5+3·St), **EP 40 + 10 × St. → Stufe 2 nach 8 Kills**). Abweichung: der Prototyp nutzt **50 m Streifradius**, E15 verlangt 100–150 m; Lager dann mindestens 150 m vom Dorfrand. Für die Daten-KI stehen am Ende des Dokuments die neuen Arten als Vorschlag.

**P2-6 (276c484):** `backend/src/modules/combat/rules.ts` enthält jetzt alle Regeln als reine Funktionen: `maxHealth`, `xpForKill` (wie `OnMonsterKilled`, gerundet wie `RoundToInt`), `hit` (kritisch, wenn Zufallswert < 0,1 → doppelt), `trainingSwordDamage` (18–24), `applyXp` (aus P2-4), die drei Krieger-Fähigkeiten als Datenobjekt `WARRIOR_ABILITIES` sowie `canUse` (gleiche Reihenfolge wie `UseSlot`: beschäftigt → Abklingzeit inkl. 1 s global → Wut → Ziel → Reichweite), `cooldownRemaining`, `afterUse`, `abilityDamage` und `areaTargets` (Erdstoß: 6 m, höchstens 8). Kosten und Abklingzeit liest `warriorAbilities(content)` wie der Prototyp aus `content-data/abilities`; ein Test stellt sicher, dass Daten und feste Regeln übereinstimmen. Prüfen: in `backend/` `npm test` (20 neue Tests, insgesamt 67). **Abweichung zum Melden:** `felsenhieb.json` sagt „Nahkampf **3 m**“, Prototyp und Aufgabe rechnen mit **4 m** – ich habe 4 m genommen; bitte Daten oder Prototyp angleichen.

**P2-10 (574f521):** Migration `0004_inventar.sql` legt `item_instances` an (id, character_id, item_id, count, enhancement 0–10, created_at) plus Spalte **`container`** (`inventar` = belegter Platz, `tasche` = angelegte Tasche – daraus kommt die Inventargröße 16 + `bagSlots`). Reine Funktionen in `backend/src/modules/loot/rules.ts`: `rollLoot(loot, rng, activeQuests)` (ein Wurf je Eintrag für die Chance, ein zweiter für die Menge; Quest-Beute ohne passende Quest wird übersprungen) und `placeItems` (erst vorhandene Stapel bis `stack` auffüllen, verbesserte Gegenstände nie mitstapeln, dann freie Plätze). Interne Endpunkte: **`POST /characters/:id/loot`** `{ creature, activeQuests }` → `{ rolled, added, notAdded, inventoryFull }` und **`GET /characters/:id/inventory`** → `{ capacity, used, items }`. Bei vollem Inventar kommt hinein, was noch auf Stapel passt; der Rest steht in `notAdded` (kann z. B. an der Leiche liegen bleiben) und `inventoryFull` ist `true`. Gewürfelt wird mit kryptografischem Zufall, Tests geben den Zufall vor. Prüfen: in `backend/` `npm test` (17 neue Tests, insgesamt 84). Offen: Taschen anlegen/ablegen und Gegenstände verschieben gibt es noch nicht (nur direkt in der Datenbank).

**P2-11 (f0139a5):** In `check.ts` gilt eine Hauptquest jetzt als Fortsetzung, wenn ihre Vorgängerin in `prerequisites` **oder** in `prerequisitesAny` steht – also als Fortsetzung jeder dort genannten Quest. Neuer Test mit zwei Prologen, die in dieselbe Quest münden, und einem echten Bruch. `npm run check`: 0 Fehler, 0 Warnungen. Hinweis für die Daten-KI: Die Regel „eine Hauptquest gehört zu genau dem Kapitel, in dessen `mainQuests` sie steht“ gilt unverändert – soll eine Akt-I-Quest in mehreren Prolog-Kapiteln als Abschluss stehen, meldet die Prüfung das weiterhin; dafür bitte Bescheid geben, dann erweitere ich auch diese Regel.

**P2-12 (73a0a00):** `tools/assets/logo_zeichnen.py` erzeugt `game/Content/Slate/Logo/portalis_logo.png` (1600 × 400, Gold mit dunklem Umriss und Schatten auf transparent; das „O“ ist ein Portal: Ring aus Erde/Feuer/Frost/Natur mit goldenem Tor und Leuchten darin, darunter eine Zierlinie) und `ladebalken_rahmen.png` (1200 × 64, dunkel mit goldener Kante und Ziersteinen; **die Innenfläche x 22–1178, y 16–48 ist transparent** – dort den Fortschrittsbalken darunterlegen). Schrift: Cinzel (SIL Open Font License 1.1), liegt mit Lizenztext in `tools/assets/schriften/cinzel/`, Eintrag in `docs/credits.md`. Vorschau mit Beispiel-Tipp und 62 % Füllung: `docs/bilder/p2-12.png`. Prüfen: `python tools/assets/logo_zeichnen.py`.

**P2-13 (1abc11d):** `tools/assets/weltkarte_zeichnen.py` (Python + Pillow + numpy, nur eigene Zeichnung, Schrift Cinzel) erzeugt in ca. 10 s `docs/bilder/weltkarte.png` und `weltkarte_ohne_text.png` (3840 × 2160), `weltkarte_klein.jpg` (1920 × 1080) und `weltkarte_orte.json` (37 Orte mit `x`/`y` in Pixeln, `xRel`/`yRel`, Art, Element, Stufenbereich aus `content-data/zones`). **Lage (mein Vorschlag, bitte mit Thomas/Daten-KI abstimmen):** Erde/Aldren im Westen (Falkenrast, Graufichtenwald, Silbermark mit Hohenkron), Natur/Velthari im Norden (Grünschleier, Tiefwald), Frost/Rhimen im Osten (Frostkamm, Graue Tiefen), Feuer/Ezhari im Süden (Glutkessel, Tal der tausend Feuer, Burg Rotwacht zur Grenze nach Aldren), Mitte die Hohe Mark mit Brückenmarkt am Fluss Varn; die Grenzländer Nebelhain, Eisenzinnen (mit Kronfeste), Glutsteppe liegen jeweils zwischen Mitte und Volk; „Jenseits der Pforten“ als Inseln im Zwielicht am Ostrand (Ithmar, Saelen, Ondar, Herz des Netzes, Vel Karoth, Schweigende Weite) mit gestricheltem Pfortenweg von der Hohen Mark nach Ithmar. Hohenkron und Brückenmarkt sind keine eigenen Zonen (`zoneInDaten: false`). Lage ändern: Liste `ORTE` und `REICHE` oben im Skript, dann neu erzeugen.

**P2-7 (30.11., 18:40):** Einrichtung auf PC 2 fertig, `game/Saved/Rundgang/Screenshots/19_kampf.png` zeigt Figur, Übungspuppen, Banditen und Aktionsleiste. **Bildrate laut `tour.txt`: 81,5 FPS (12,3 ms je Bild; Spiellogik 8,5 ms, Zeichen-Vorbereitung 12,3 ms, Grafikkarte 11,1 ms)**, Shader und Assets beim ersten Start nach 153 s fertig. Dauer des letzten, vollständigen Laufs: **10,5 min** (Schritte 1–4 ca. 2 min, da schon gebaut; Fab-Übernahme + Nanite ca. 3 min; Karten ca. 3 min; Probelauf ca. 3 min). Der erste Bau des C++-Codes lief in wenigen Minuten durch (VS 2026 Insiders, MSVC 14.51 – UBT warnt „newer than preferred“, baut aber). **Was unklar oder falsch war (für Anleitung/Skript):**
1. `vswhere` ohne `-prerelease` → Insiders-VS nicht gefunden (von PC 1 schon behoben, danke).
2. `engine-finden.ps1` bricht ohne Laufwerk `D:` ab (Join-Path auf fehlendes Laufwerk) → umgangen mit Benutzer-Umgebungsvariable `PORTALIS_UE`.
3. **Intelligente App-Steuerung** (Smart App Control) blockierte die gebaute DLL → Thomas hat sie ausgeschaltet. Bitte in die Anleitung.
4. Ein offener Unreal Editor (Launcher-Projekt) lässt den Bau mit „Unable to build while Live Coding is active“ scheitern – Hinweis „vorher alle Editoren schließen“ in die Anleitung.
5. Anleitung Abschnitt 4: Game Animation Sample und ElderBoom brauchen wirklich **„Projekt erstellen“**; „Zum Projekt hinzufügen“ in ein beliebiges Projekt (hier ein Projekt „Portalis“ aus der First-Person-Vorlage) wird von `fab-sync.ps1` nicht gefunden. Außerdem: Der Launcher lädt Pakete zuerst nach `VaultCache\…\stage`, erst danach zählt das Projekt.
6. Mit 15 GB RAM drosselt UBT auf 1 parallele Aufgabe, wenn andere Programme laufen – kein Fehler, nur langsamer.
P2-8 und P2-9 kann ich jetzt angehen.

**P2-8 (2a068f7):** Die Aktionsleiste zeigt jetzt die gezeichneten Symbole aus P2-3. Geändert nur: `FPortalisAbility` (neues Feld `Icon`, `TSharedPtr<FSlateBrush>`), `LoadAbilities` (lädt einmal `Content/Slate/Icons/<id>.png`, fehlt die Datei → Log-Zeile und das Zeichen bleibt), `MakeActionButton` (SImage über der Farbfläche, nicht nutzbar = abgedunkelt; Zeichen nur noch ohne Symbol) plus je eine Include-Zeile in `PortalisCombat.cpp` und `PortalisHUD.cpp`. **Wichtig:** Es muss `FSlateDynamicImageBrush` sein – ein normaler `FSlateImageBrush` wird zur Laufzeit nicht geladen und erscheint als weiße Fläche (beim ersten Versuch passiert). Geprüft mit `-PortalisTourNur=19` auf PC 2: Symbole auf 1–3, Abklingzeit-Abdunklung, Sekunden und Tastenziffer darüber → `docs/bilder/p2-8.png`. Offen: Für eine verpackte Version müssen `Content/Slate/Icons/*.png` mit ausgeliefert werden (wie die Mauszeiger) – bitte beim Packen prüfen.

**P2-9 (1d957da):** Neue Dateien `PortalisLoadingScreen.h/.cpp` (`UPortalisLoadingScreenSubsystem`, GameInstance-Subsystem) und `"MoviePlayer"` in `PortalisGame.Build.cs`. Beim Spielstart und bei jedem Kartenwechsel richtet es über den MoviePlayer einen Vollbild-Ladebildschirm ein: zufälliges **Bild aus der Welt** (`game/Content/Slate/Ladebild/ladebild_1–3.jpg` = Tour-Bilder 03/09/14 auf PC 2; 1 und 2 zeigen denselben Blick zu anderer Tageszeit – gern austauschen, jede .jpg/.png im Ordner wird genommen), **Logo** oben, darunter **Tipp oder Zitat** aus `content-data/loading-tips/` (gut ein Drittel Zitate des Zielgebiets, sonst Tipps/Zitate ohne Gebiet bis zur gespeicherten Stufe `Portalis.Spieler/Stufe`), Text „Falkenrast wird geladen … 87 %“ und der **Balken im Rahmen `ladebalken_rahmen.png`**. **Fortschritt:** `GetAsyncLoadPercentage` des Kartenpakets liefert beim normalen `LoadMap` nichts (synchrones Laden, immer −1); deshalb nehme ich dann den Anteil erledigter Pakete (`1 − GetNumAsyncPackages() / höchster Wert`), ganz am Anfang eine Zeitschätzung bis 10 %. Der Balken geht nie zurück. **Wichtig gelernt:** Nur `SetupLoadingScreen` aufrufen – zusätzlich `PlayMovie` und `WaitForMovieToFinish` von Hand ließ das Spiel nach dem Laden hängen (Bildzähler blieb bei 0). Der Ladebildschirm bleibt nach `LoadMap` stehen, bis die Engine das erste Bild fertig hat (auf PC 2 beim ersten Start ca. 30 s Shader) – das ist gewollt besser als ein schwarzes Fenster. **So prüfen:** Spiel starten (`UnrealEditor.exe game/Portalis.uproject /Game/Portalis/Maps/Falkenrast -game -windowed`) → Ladebildschirm beim Start; im Spiel Konsole `open Falkenrast` → Ladebildschirm beim Wechsel. Abschalten: `portalis.Ladebildschirm 0`. Im Protokoll stehen Zeilen `[Ladebildschirm] … (Gebiet falkenrast, Stufe 1, Tipp zitat-4) eingerichtet`. Die Tour-Bilder (HighResShot) erfassen den MoviePlayer nicht; ich habe den Bildschirm mit einem Skript fotografiert → `docs/bilder/p2-9.png`. Offen: Schrift ist die Standardschrift (Cinzel bräuchte ein Font-Asset im Editor); für eine verpackte Version müssen `Content/Slate/Ladebild` und `Content/Slate/Logo` mit ausgeliefert werden.

**P2-17 (831bec4):** Außerhalb des Kampfes steckt das Schwert jetzt **auf dem Rücken** (Griff über der rechten Schulter, Klinge schräg nach unten zur linken Hüfte, flach am Rücken) – beim Laufen kann es so nicht mehr durch die Beine gehen. Beim ersten Angriff wechselt es in die Hand (weapon_r, bisherige Haltung), **4 s nach dem letzten Schlag** zurück auf den Rücken (portalis.WaffeWegstecken, 0 = immer in der Hand). Die Lage rechnet der Code aus den Maßen des Modells (längste Seite = Klinge, Griff am Drehpunkt), deshalb passt es auch für andere Schwerter; feinjustieren live mit `portalis.WaffeRuecken <vor> <rechts> <hoch> <Neigung>` (Standard `-18 8 12 18`, Bezug Knochen `spine_05`). Geändert nur `PortalisCombat.cpp` (`EquipWeapon`, Waffen-Block in `Tick`, Hilfsfunktionen oben). Vergleich `docs/bilder/schwert-ruecken.png` (links Dauerlauf, rechts Kampf). Offen: Während eines Kampfes (zwischen Schlägen) ist die Haltung in der Hand unverändert.

**P2-14 (ecca65f, 2e426de, 57318e5, fc56dee):** Der Frostkamm steht, gebaut wie der Glutkessel: `tools/editor-scripts/frostkamm_bauen.ps1` (Texturen → `material_boden_bauen` mit `frost` → `material_eis_bauen` → `material_velmhir_bauen` → `welt_frostkamm_bauen`), Gelände in `PortalisFrostkamm.cpp`. **Gelände:** U-Tal 900 m breit, Gipfel bis 701 m (**`ZScale 300`**, ±768 m), Gletscherzunge 80–150 m mit Spaltenfeld (blaues Eis im Spaltengrund, Eisstirn, Eistürme), Eiswand 55–80 m hinter Velmhir, gefrorener See (begehbare Eisplatte auf 2,4 m), Eisfall-Kar mit 40-m-Kante und Eissäulen, Gletscherbach (eine Wasserfläche wie eure Lava), drei heiße Quellen (Wasserstand je Becken nach dem Gelände), Moränen, Frostwald-Mulde, Pass-Sattel 219 m. **Velmhir:** Halle des Stillen Frosts (Fassade, Tor, Eiskuppel, Eisfenster) in der Wand, drei Rampen und Galerie auf 40 m, 29 Häuser aus Stein mit Eisblock-Ecken und Schneedach, Markt, Schmiede hinter Steinmauern (einziges Feuer), Eislicht-Laternen; **Questorte:** Seetor, Lager der Fremden, Expeditionslager, Steinmänner, Eingeschlossene Pforte (Pfortenbauer-Ring mit `M_Portalis_Portal`). **Bewuchs:** 282 verschneite Zwergkiefern (eigene Kegelbäume, wir haben kein Nadelbaum-Modell), 43 leuchtende Eisblumen, Gras an den Quellen. **Gegner (Stufen steigen vom Tal zum Gletscher):** Schneehuhn St. 1, Schneewolf 3 (9 laut `spawns/`), Erschrockener Reifling 4, Seeschatten 6, Spaltenwurm 7, Erwachter Raureifwächter 9 – Werte nach P2-5, Puppe mit `M_Portalis_Ezhari_Haut` in Eisfarben. **Ylva Frostkreis** (Portal nach Falkenrast) am Markt, `Slate/Portal/frostkamm.jpg`, **Rhuna spielbar** (vorerst Krieger-Fähigkeiten). Bilder: `docs/bilder/p2-14-*.png`, Tour F1–F16 (`open Frostkamm`, ca. 100 FPS auf PC 2).
**Bitte beachten / offen:**
1. **Achsen:** Mit x = Unreal-X (Osten) und y = Unreal-Y (Norden) ist die Welt **von oben gesehen gespiegelt** – Unreal ist linkshändig; schaut man nach Norden (+Y), liegt +X links. Der See (Osten laut Bauplan) erscheint im Spiel links vom Tal. Gilt auch für Glutkessel; für die Gebietskarten (P2-16) zeichne ich deshalb so, wie es im Spiel aussieht, und schreibe in die JSON die Bauplan-Meter. Wollt ihr das lieber umdrehen (y = −Unreal-Y)? Dann müssten alle Gebiete neu gebaut werden.
2. Die heißen Quellen liegen ca. 100 m westlich vom Bauplan (440, −430 statt 550, −450) – dort ist schon Hang; Lager der Fremden mitverschoben.
3. **Datenfehler für die Daten-KI:** Quest `eisloecher` ist Stufe 2, verlangt aber `seeschatten` (St. 5–7); `in-der-spalte` St. 7 passt. Gegnerstufen habe ich nach `creatures/` gesetzt.
4. Schneehuhn und Schneewolf sind Puppen (wie euer Söldner-Wolf) – mit Tiermodellen sähe das besser aus.
5. `tools/engine-finden.ps1` bricht ohne Laufwerk D: immer noch ab, wenn `PORTALIS_UE` nicht in der aktuellen Sitzung gesetzt ist (Join-Path vor Test-Path).
6. `M_Portalis_Frostfels`/`Schneedach` verweisen auf die Bodentexturen und stehen deshalb wie euer Basalt in `.gitignore`; Eis-, Wasser-, Fenster-, Kiefer-Materialien sind committet.
7. Falkenrast hat noch kein Tor **zum** Frostkamm (Elwine öffnet nur Asharra) – dafür bräuchte es eine zweite Magierin oder eine Zielauswahl.

**P2-15 (64c1248):** Der Grünschleier steht: `tools/editor-scripts/gruenschleier_bauen.ps1` (Texturen → Bodenset `natur` → `material_lethwyn_bauen` → `welt_gruenschleier_bauen`), Gelände in `PortalisGruenschleier.cpp` (Hügelland, Waldkamm, 16-m-Steilstufe, Fluss oben auf 20 m / unten auf 4 m mit zwei Furten, Wasserfall 17 m mit Gischt und Gang dahinter, Moor mit Tümpeln und Bulten, Lichtung, Pilzhain-Senke, Hügel der Pforte, Hohlweg-Pass auf 40 m). **Riesenwald:** 9000 Erlen ×2–3 (30–50 m) als Instanzen (`BuildGruenschleierForest`). **Lethwyn:** 7 Kronenbäume (82 m, Rinde `bark_willow`) mit Plattformen auf 12/25/40 m, 35 runde Baumhäusern mit Blätterdach und Pilzlaterne, Wendeltreppen bis 40 m, 7 Hängebrücken auf 25 m **mit Geländer**, 2 Aufzugkörbe, Platz mit Quelle, Kräutergärten, Werkstätten, 12 Pilzlaternen. **Questorte:** welkende Blütenlichtung + Steinkreis, Moor mit toten Bäumen, Irrlichtern und Bohlenweg, blau leuchtender Pilzhain (55 Pilze), Händlerlichtung, Verwurzelte Pforte. **Gegner** nach `content-data/spawns`: Rindenkäfer St. 1, Dornfuchs 3, Welkling 4, Leuchtschnecke 5, Moorgeist 6, Steinwurzel 8; **Lisan Blattkreis** (Portal nach Falkenrast), `Slate/Portal/gruenschleier.jpg`, **Lyth spielbar** (vorerst Krieger-Fähigkeiten). Tour N1–N11, ca. 82 FPS. Offen: Waldkamm im Norden noch kahl/hell (zu steil für Bäume), Kronen der Kronenbäume sind Kugeln (kein großes Baummodell), Kamera N1 steckt in der Figur (auch bei G1/F1).

**P2-16 (7380fb1):** `tools/editor-scripts/gebietskarten_hoehen.py` liest im Editor die **echten Geländehöhen** (400 × 400) und Baumstandorte aller vier Karten aus, `tools/assets/gebietskarten_zeichnen.py` zeichnet daraus `game/Content/Slate/Karte/<gebiet>.png` (2048 × 2048, Pergament wie die Weltkarte: Schummerung, Höhenlinien 20/100 m, Wasser/Eis/Lava, Wald, Wege, Orte mit Gegnerstufen, Titel, Nordpfeil, 200-m-Maßstab) und `<gebiet>.json` (Orte mit `x`/`y` in Bauplan-Metern **und** `u`/`v` in Bildpunkten, `bildpunkteJeMeter`, Falkenrast mit `mitteWeltCm` 2330/2830). **Achtung Spiegelung:** Die Karten zeigen das Gebiet **wie im Spiel mit Norden oben** – dann liegt +x (Bauplan-„Osten“) links. Umrechnung für den Spielerpunkt: `u = 1024 − x·K`, `v = 1024 − y·K` mit x, y = (Welt-cm − mitteWeltCm) / 100. Vorschau `docs/bilder/p2-16-*.jpg`.

**P2-18 (e6cac04):** Erste Instanz **Die Kalte Kammer** als eigene Karte `KalteKammer` (`tools/editor-scripts/kalte_kammer_bauen.ps1`, braucht die Frost-Materialien aus `frostkamm_bauen.ps1`; Karte in `.gitignore`). Aufbau nach `content-data/dungeons/kalte-kammer.json`: Eingangshalle mit Ausgangsportal → Rampe → **Frosthalle** (6 Kammerfrost, St. 9) → Seitengang zur **Schmelzgrotte** (Boss **Der Spaltenvater**, Leben ×4) → Rampe → **Wachhalle** mit vier Pfortenbauer-Säulen, Bannringen und Frostfeld (**Die Erste Wache** = 4 Erwachte Raureifwächter laut `spawns/`) → Rampe → **Kammer der Pforte**, 26 m tief (4 Kammerfrost, Endgegner **Der Eingefrorene**, Leben ×6, Pforte mit Schimmer in der Nordwand, aufgebrochenes Eis). Decken ohne Kollision, damit `Camp()` die Gegner per Strahl von oben auf den Boden stellt. **Ein- und Ausgang** (`PortalisDungeons.h/.cpp`, neues World-Subsystem): im Frostkamm in die Eingeschlossene Pforte (250, 800) laufen → Kalte Kammer; das Portal in der Eingangshalle oder die Pforte hinter dem Endgegner → zurück, man steht dann **vor der Pforte** statt in Velmhir. Geprüft mit `-PortalisOhneAuswahl -PortalisInstanzTest` (läuft automatisch hinein und wieder hinaus, Protokollzeilen `[Instanz] …`). Tour K1–K6 (ca. 126 FPS), Bilder `docs/bilder/p2-18-*.png`. Offen: Bossmechaniken (Eiswand, Ruf der zwei Monde, Vierfacher Frost …) und Gruppen-/Instanzlogik des Servers; die Bosse sind vorerst nur große, starke Gegner.

**Figuren (58c4963, Thomas: „die ersten NPC einbauen“):** Neue Klasse `APortalisNpc` (`PortalisNpc.h/.cpp`): Name/Titel aus `content-data/npcs/<id>.json`, beim Ansprechen (Rechtsklick / `portalis.Ansprechen`) Begrüßung und Gerüchte aus `content-data/dialogs/<id>.json` als Sprechblase (Begrüßungen mit `when` erst mit dem Questsystem), dreht sich zum Spieler, Haut der Völker über `M_Portalis_Ezhari_Haut` (Rhimen: blasses Eis mit leuchtenden Silberlinien, Velthari: Rinde mit grünen Adern). Aufgestellt in `PortalisZoneSpawns.cpp`: **Frostkamm** Neyla (vor der Halle), Brann (Schmiede), Joren (Seetor), Silja (Frostwald), Torvik (Expedition auf dem Gletscher), Oswin (Lager der Fremden); **Grünschleier** Tahren und Kerron (Platz von Lethwyn), Aelin (Blütenlichtung), Brom (Händlerlichtung). Quests vergeben sie noch nicht. **Bitte beachten – kleiner Fix in eurer Datei:** `UPortalisZoneSpawnSubsystem::Ground()` strahlt jetzt von **+600 m** statt +50 m nach unten – sonst steckten Lager über 50 m Höhe (Gletscher im Frostkamm, 73–108 m) im Boden. Für Falkenrast/Glutkessel ändert sich nichts.

**Lethwyn lebt (P2-39, P2-40, Thomas 01.12.: „viel mehr grün, Blumen richtig kitschig, Feen und Schmetterlinge“, „Gasthaus in der Mitte mit ganz vielen Ranken“, „Familien, Kinder, ganz viele Häuser, alle verbunden“, „Deko in den Häusern“):**
- **Boden:** Grünschleier jetzt sattgrüne Wiese (`leafy_grass`, auch der Stadtplatz und die Lichtung; nur die Wege bleiben). Dichteres Gras (`LGT_Wiese_Natur`) und ein **Blumenteppich** aus acht eigenen, sehr sparsamen Sträußchen (`tools/editor-scripts/blumen_meshes_bauen.py`, GeometryScript, 208 Dreiecke, Farbe in den Eckpunkten, `M_Portalis_Eckfarbe`).
- **Wichtig für alle Karten:** `DefaultEngine.ini` → `grass.GrassMap.UseRuntimeGeneration=1`. Ohne das hat UE 5.8 **gar kein** 3D-Gras gezeichnet (auch in Falkenrast/Windkamm nicht). Bitte bei euch prüfen.
- **Naturzauber** (`PortalisNature.h/.cpp`, neues World-Subsystem, nur im Grünschleier oder mit `-PortalisNaturzauber`, Schalter `portalis.Naturzauber`): 460 Blumenwiesen und 160 Riesenblumen als Instanzen mit Farbe je Instanz (`M_Portalis_Instanzfarbe`, `material_natur_bauen.py`), **60 Schmetterlinge und 24 leuchtende Feen** als fester Vorrat um die Kamera.
- **Ringhäuser im Baum (P2-39):** je Kronenbaum und Ebene ein Ringhaus um den Stamm (Außenwand 11 m, Türen genau an Treppen- und Rankensteg, Fenster mit Blumenkästen, Ranken, Kegeldach mit Moos und Blüten). Innen Betten (Tag `Bett`), Tisch, Bänke, Regal mit Krügen, Teppich, Topfblumen, Lampe. Die Einzelhäuser auf den Plattformen sind weg.
- **Gasthaus „Zur Goldenen Blüte“** bei (0, 62) m: Ø 26 m, zwei Geschosse, Eingang zur Quelle mit Vordach, Schild und Laternen, Feuerstelle, Theke mit Fässern, 6 Tische mit Bänken, sehr viele Ranken mit Blüten, Blumenbeete rundherum.
- **7 Blüten-Baumhäuser** zwischen den Kronenbäumen (Plattform 12 m, Kletterranke, rosa-weiße Blütenkrone), über **Hängebrücken** mit den Kronenbäumen verbunden (nur wo die Wendeltreppe ≥ 3 m Abstand hat). **13 Häuser am Boden** im Ring bei 66 m. Alle Brücken haben jetzt Blumengirlanden und Laternen. Blütenbögen am Platz, Blumenkranz um die Quelle.
- **Bewohner:**
  - 15 neue Figuren (`content-data/npcs` + `dialogs`) mit Sätzen, darunter Familien Laubwind, Tauglanz, Morgentau und Sonnhain, die Wirtin Rosalind, die Bardin Lenja, Großmutter Wenna und die Feenhüterin Tamsin.
  - Sie stehen auf **Bewohnerplätzen**: TargetPoints mit Tag `Bewohnerplatz` + Platzname aus dem Bauskript, `APortalisNpc::SpawnAt(..., FloorMeters)` stellt sie auch oben in die Baumhäuser.
  - Dazu **friedliche Arten** (`FPortalisMonsterType::bFriendly`: nicht angreifbar, kein Ziel), die immer erscheinen: Waldbewohner und Waldbewohnerinnen, spielende **Kinder** (Größe 0,6), Lichtreh, Moosfuchs, Waldhirsch.
  - `Camp(..., bLandscapeOnly)` stellt sie auf den echten Boden.
- **Schema:** neue NPC-Rolle `bewohner` in `tools/content-check/src/schema.ts` (Prüfung und Tests grün).
- **Bildrate:** 45 statt 72 FPS an der Spielerkamera (ca. 19 000 Teile). Kleine Teile werden nur aus der Nähe gezeichnet. Zusammenfassen steht in `IDEEN.md`.
- Tour N14–N18 neu, Bilder `docs/bilder/p2-40-*.jpg`.

**Portalwächter-Netz (P2-41):**
- **Acht Wächter:** je Welt einer in der Stadt (Elwine, Zahra, Ylva, Lisan) und einer draußen:
  - Bertolt Steinmark am Außenposten am Wald (Falkenrast)
  - Ashkah Flammsaum an den Dampfquellen (Glutkessel)
  - Haldor Sturmkreis an den Heißen Quellen (Windkamm)
  - Ilwen Moosring auf der Händlerlichtung (Grünschleier)
- **Ziele:** Jeder Wächter öffnet Tore zu **allen sieben anderen**. Zuerst kommen die anderen Welten, dann der zweite Wächter der eigenen Welt.
- **Code:**
  - Die Liste steht in `PortalisZoneSpawns.cpp` (`Gates()`, `Network()`).
  - `FPortalisPortalTarget::Spot` und `APortalisPortalNpc::SpotId` sind neu, ebenso `SetTargets()`.
  - Die Reise merkt sich „Karte|Wächter“, man kommt beim gewählten Wächter an. Nur „Karte“ wie bisher (`portalis.Reise`, Charakterauswahl) heißt: beim Hauptwächter.
  - Die Ankunft sucht jetzt den Boden von oben, sonst lag man am Hang unter dem Gelände.
- **Test:**
  - Neuer Schalter `-PortalisTorTest=Karte|Wächter`: Er öffnet in der Startkarte das Tor, geht hindurch und macht am Ziel ein Bild (`Saved/Rundgang/Screenshots/tortest_<Karte>.png`).
  - `portalis.TorTest` versteht jetzt auch „Karte|Wächter“.
  - Geprüft sind Falkenrast → Dampfquellen, Glutkessel → Heiße Quellen, Windkamm → Händlerlichtung und Grünschleier → Außenposten. Bei allen vier steht man am Ziel beim richtigen Wächter.
- **Auswahlfenster:** 400 px breit wegen der längeren Namen.

**Alle Fähigkeiten (P2-42):**
- **Neue Datei:** `PortalisSpecCombat.cpp` mit allen 24 Fähigkeiten, die bisher nur Symbol und „noch in Arbeit“ waren:
  - **Tank:** Schildschlag, Donnerstampfer (alle in 8 m, Angriffstempo −20 %), Rache (nur kurz nach Block/Parieren), Schildblock (6 s alles −40 %), Letztes Bollwerk (+30 % Leben, 15 s), Steinhaut, Schlachtruf
  - **Nahkampf:** Tödlicher Stoß, Wirbelwind, Hinrichten (nur unter 20 %, Wut 20–50 → 150–300 %), Klingenwall, Zweiter Atem, Schlachtrausch (+5 Wut/s), Kampfeswut (3 sichere Volltreffer)
  - **Fernkampf:** Kristallbarriere, Steinschwere, Sternenzorn (doppelte Funken), Fokus (nächster Zauber sofort und +30 %), Lichtschritt (10 m, nicht durch Wände)
  - **Volk:** Standhaft, Glut der Ahnen (Dornen), Windsprung (12 m, kein Fallschaden), Rankengriff (festhalten), Gezeitenwelle (5 m Rückstoß)
- **Dauerhaft:** Der Tank blockt 15 % der Nahkampftreffer, Tank und Nahkampf parieren 5 %. Darüber erscheint „Abgewehrt“.
- **Neu in der Einheit (`PortalisUnit`):**
  - `ApplyMeleeDamage` (Blocken, Parieren, Schadensminderung, Dornen)
  - `RootedUntil`, `AttackSlowUntil`
  - Monster schlagen jetzt über `ApplyMeleeDamage` zu, bleiben festgehalten stehen und greifen verlangsamt an.
- **Test:**
  - Neuer Schalter `-PortalisSkillTest` (mit `-dpcvars=portalis.Uebungspuppen=1`) drückt die Plätze 1–10 gegen Übungspuppen und schreibt `[SkillTest]` ins Protokoll.
  - Geprüft: Tank, Nahkampf, Fernkampf und Heiler (Mensch) sowie die Volksfähigkeiten von Ezhari, Aeren und Velthari. Alle wirken. Rache, Hinrichten und Ansturm melden richtig, wenn ihre Bedingung fehlt.
- **Absturz behoben (Händlerfenster, `PortalisWindows.cpp`):** Beim ersten Aufbau lud `GetMoney()` das Inventar nach. Das baute die Gegenstandsliste um, und `GetItem()`-Verweise zeigten ins Leere (Absturz in `FPortalisItemDef::Tooltip`). Jetzt werden die Einträge kopiert. Achtung, gleiche Gefahr überall, wo man sich `const FPortalisItemDef&` aus `GetItem` merkt und danach etwas lädt.
- **Offen:**
  - Talentbäume, Spott und Kehlschlag
  - Gebot des Schweigens (Unterbrechen)
  - passive Volksfähigkeiten (Federleicht, Waldkind, Kiemen)
  - eigene Animationen je Fähigkeit (jetzt Schwerthiebe und Stoß-Bewegung)

**Erste Quests spielbar (P2-43, erster Teil):**
- **Prüfskript:** `tools/quest_pruefen.py` prüft je Startgebiet jede Quest:
  - Questgeber und Abgabe stehen in der Welt.
  - Die Gegnerart hat ein Lager.
  - Der Ort für „erreichen“ ist bekannt.
  - „Sammeln“ hat eine Quelle (Beute oder Sammelstelle).
- **Behoben:**
  - **Neue Gegnerarten:** Aschekäfer (Glutkessel, Ascheebene, St. 1) und Rissranke (Falkenrast, Welke Lichtung, St. 4, lässt bleiche Blüten fallen).
  - **Neue Orte** in `PortalisQuestUi.cpp`:
    - Falkenrast: Welke Lichtung, Ruinentor
    - Glutkessel: Herdstein, Lager der Fremden und die drei Ahnenfeuer. Die Feuer stehen jetzt sichtbar mit Glutlicht am Ufer der Ahnen.
  - **Sammelstellen** (`PortalisGather.h/.cpp`, neu):
    - Kiefernholz im Frostwald (Windkamm), Moospilze im Kronenwald (Grünschleier)
    - Man hebt sie im Vorbeilaufen auf, wenn eine Quest sie braucht. Nach 45 s wachsen sie nach.
    - Test: `-PortalisSammelTest=<quest>`, geprüft mit „Pilze für Kerron“.
- **Ergebnis:** Alle Quests der vier Startgebiete bis Stufe 9 haben jetzt Geber, Gegner, Orte und Quellen.
  - Offen sind nur die Stufe-10-Quests. Sie enden bei **Halvard Esch in der Hohen Mark**, und dieses Gebiet ist noch nicht gebaut. Gehört zu „weitere Welten“ in `IDEEN.md`.
  - „Herstellen“-Ziele (4 Quests) brauchen noch das Handwerk.

**Mehr Gegner (P2-43, zweiter Teil):** Je Startgebiet 5–6 weitere Lager mit vorhandenen Arten in der Nähe der Questorte, die Stufen steigen nach außen:
- Falkenrast: Wölfe Westwald, Keiler, zweiter Hohlweg, Schimmerwölfe, Risskriecher, Krähen
- Glutkessel: Aschekäfer West, Glutlinge, Schlackenkriecher, Funkenhäher, Rauchpirscher
- Windkamm: Schneehühner, Schneewölfe, Reiflinge, Seeschatten, Klippenschwingen
- Grünschleier: Rindenkäfer, Welklinge, Leuchtschnecken, Moorgeister, Steinwurzeln

Bildrate danach: Glutkessel 85 FPS, Windkamm 83 FPS, Grünschleier 42 FPS (Tour, Spielerkamera; teuer ist die Stadt Lethwyn, nicht die Lager).

**Passive Volksfähigkeiten (P2-42, Nachtrag):**
- **Federleicht (Aeren):** kein Fallschaden bis 15 m. Geprüft mit `-PortalisSturzTest`: 14 m ohne Schaden, ein Mensch bekam dort 74.
- **Waldkind (Velthari):** außerhalb des Kampfes 6 statt 4 % Leben je Sekunde.
- Glutblut (Ezhari) gab es schon. Erdverbunden und Kiemen kommen mit Bergbau bzw. Schwimmen.

**Instanz-Gruppen in Lethwyn (Bildrate, angefangen):**
- **Neu:** `UPortalisWorldBuilder::SpawnInstancedParts` in `game/Source/PortalisEditor/Private/PortalisInstancedParts.cpp`. Es legt viele gleiche Teile (Modell + Material) als **eine** HISM-Gruppe in die Karte.
- `welt_gruenschleier_bauen.py` sammelt in `part()` jetzt alle Teile und legt am Ende **60 Gruppen** statt rund 19 000 Einzelobjekten an.
  - `keep=True` erzeugt weiter ein echtes Einzelteil, z. B. für Betten (Tag `Bett`) und Kletterranken (Tag `Kletterranke`).
  - Kleine Teile werden ab 45 bzw. 70 m nicht mehr gezeichnet.
- **Ergebnis:** Die Karte lädt und spielt wie vorher. Die Tour-Bildrate blieb aber bei ca. 43 FPS. Bei den folgenden Gegenproben blieb die Bildrate jeweils bei 42–45 FPS:
  - ohne Naturzauber (`-dpcvars=portalis.Naturzauber=0`)
  - ohne Volumennebel
  - ohne Gras
  - ohne Monster (`-dpcvars=portalis.Monster=0`)
  - mit `ShowFlag.PointLights 0`, `r.Shadow.Virtual.Enable 0` oder `ShowFlag.InstancedStaticMeshes 0` über `-ExecCmds`
  - mit `r.ScreenPercentage 50`: exakt gleiche Zahlen (Spiellogik 19,7 / Zeichnen 22,0 / Grafikkarte 21,3 ms)
- **Verdacht:** Die `-ExecCmds`-Schalter greifen in der Tour nicht, oder etwas taktet bei ca. 23 ms. Die Ursache ist **noch offen**. Zum Vergleich: Glutkessel 85 FPS, Windkamm 83 FPS. Vor dem Stadtumbau hatte der Grünschleier 72 FPS.
- **Nächster Schritt:** In der Tour `stat unit` / `stat gpu` mitschreiben oder `ProfileGPU` ausführen, dann gezielt messen.
- Beim Beenden des Bauskripts stürzte Python einmal **nach** „Gespeichert. FERTIG“ ab (Aufräumen). `groups.clear()` ist eingebaut, aber noch nicht erneut geprüft.

**02.12. – Lethwyn als richtige Stadt, Spielplatz, Bildrate (PC 2):**
- **Bildrate:** Die Messung zeigt, dass die **Spiellogik** bremst, nicht die Grafik. Gemessen mit `-dpcvars=…`, denn `-ExecCmds`-Schalter wirken in der Tour nicht zuverlässig. Gemacht:
  - Gegner und Tiere über 90 m ruhen (`APortalisMonster::bSleeping`: keine Animation und Bewegung außerhalb des Kampfes).
  - Weniger Schmetterlinge und Feen (36/16).
  - Ergebnis: 42 → 47–49 FPS.
- **Graue Ersatzmaterialien behoben:**
  - Instanz-Gruppen brauchen `used_with_instanced_static_meshes`, Elderboom-Modelle zusätzlich `used_with_nanite`. Das setzt jetzt `welt_gruenschleier_bauen.py` → `allow_instancing`.
  - Die Volkshaut `M_Portalis_Ezhari_Haut` braucht `used_with_morph_targets` (`material_ezhari_bauen.py`).
  - Die Gras-Gänseblümchen brauchen Nanite (`material_boden_bauen.py`).
  - **Achtung beim Neubau des Bodenmaterials:** Ein doppelter Landschafts-Gras-Knoten gab ein Schachbrett als Boden. Das Skript löscht jetzt alle Knoten ausdrücklich.
- **Stadt (Thomas: „wie eine richtige Stadt, wo Häuser stehen keine Blumen“):**
  - Im Gelände (`PortalisGruenschleier.cpp`):
    - Der Stadtboden (r < 112 m) ist jetzt Schicht 2 („Erde“, grüne Textur, aber **ohne** Gras/Blumenteppich).
    - Die **Straßen** liegen auf der Weg-Schicht: Ringe bei 47 und 76 m, 8 Gassen bis 88 m, bei 90° nur bis vor das Gasthaus.
  - Der Naturzauber setzt in der Stadt keine Wildblumen mehr.
  - Im Bauskript:
    - 25 Stadthäuser an den Straßen (gleiche Straßenformel `street_dist`)
    - zweiter und dritter Häuserring (86/150 m) mit Höfen, Zaun, Fässern, Kisten, Holz und Wäscheleinen
    - Markt mit 4 Ständen, Straßenlaternen, Bänke
  - Nur jedes zweite Stadthaus hat ein echtes Licht (`house(..., lamp=)`).
- **Spielplatz** bei (9, 22) m:
  - Ausstattung: Zaun, Sandkiste (`MI_Portalis_Sand`) mit Hügeln, Eimern und Schaufeln, Wippe, Rutsche, Bänke.
  - **Doppelschaukel, benutzbar** (`PortalisPlayground.h/.cpp`): Die Schaukeln entstehen zur Spielzeit an TargetPoints „Schaukel“ und pendeln leicht. **F** in der Nähe setzt einen drauf, man schaukelt bis 42°. F oder Leertaste steigt ab.
  - Test: `-PortalisSchaukelTest` (Bild `schaukeltest.png`).
  - Neue friedliche Arten `sandkind`/`sandjunge` bleiben in der Sandkiste.
- **Bekannt:** Python stürzt nach „Gespeichert. FERTIG“ beim Beenden ab. Das ist harmlos, die Karte ist gespeichert.

**Die Hohe Mark (Akt I, St. 10–14), erstes gemeinsames Gebiet (PC 2, 02.12.):**
- **Bauen:** `tools/editor-scripts/hohemark_bauen.ps1` führt nacheinander aus: Boden „erde“ → Lethwyn-Materialien → `material_hohemark_bauen.py` → `elderboom_freigaben.py` → `welt_hohemark_bauen.py`, danach Tour H1–H8. Die Karte `Maps/HoheMark` steht in `.gitignore`.
- **Gelände** (`game/Source/PortalisEditor/Private/PortalisHoheMark.cpp`):
  - Hügelland mit Randbergen
  - der Fluss **Varn** von Nord nach Süd (`HoheMarkRiverX`, 24–40 m breit, Wasser auf 4 m)
  - Wege zu allen Questorten, 3150 Bäume in Wäldchen
- **Brückenmarkt** (Mitte 0,0):
  - Steinbrücke (68 m, 3 Pfeiler, Laternen, Banner)
  - 44 Fachwerkhäuser (`fhouse()`: Putz, Fachwerk, Fenster, Satteldach, Schornstein)
  - Gasthaus „Zur Halben Brücke“ mit Schild
  - Marktplatz mit Brunnen, 9 Ständen und Fahnenmast
  - Rhimen-Lager mit Schmiede, Ezhari-Zelt, Wachposten am Westtor, Fährsteg
- **Questorte:**
  - Weidenufer mit Rissen
  - Falkenwehr-Ruine
  - Nord- und Südwachturm mit Runenringen
  - Zollfeste (Dungeon-Eingang)
  - Alle stehen in `PortalisQuestUi.cpp` (Extra-Orte).
- **Materialien:** `M_Portalis_Farbe` + `MI_Portalis_*` (Putz, Fachwerk, Ziegel, Mauerstein, Schiefer, Banner, Zelt, Runenlicht).
- **Figuren:** 10 aus `content-data/npcs`, dazu **Ysolde Farn** als Portalwächterin. Die Hohe Mark ist im Portalwächter-Netz, Bild `Slate/Portal/hohemark.jpg`.
- **Gegner** (neu in `PortalisMonster.cpp`):
  - Schlickzange
  - Rissbrut
  - Graubär (vorerst Barghest-Körper, es gibt kein Bärenmodell)
  - Hügelluchs (Fuchs-Körper)
  - Varn-Schmuggler
  - Turmwächter
  - Friedliche Bürger, Bürgerinnen und Kinder bevölkern den Markt.
- **Quests:** `tools/quest_pruefen.py` meldet 20 von 22 Quests der Hohen Mark als spielbar. Die zwei übrigen führen in den Nebelhain bzw. auf Stufe 40. Die Stufe-10-Quests aller Startgebiete enden jetzt bei Halvard Esch.
- **Bildrate:** 87–92 FPS (Tour).
- **Auch behoben:**
  - Boden „erde“ (Falkenrast/Hohe Mark) grün getönt statt strohgelb.
  - Gänseblümchen aus dem Gras entfernt (dunkle X-Kreuze).
  - `elderboom_freigaben.py` schaltet alle Elderboom-Grundmaterialien für Nanite und Instanzen frei. Ohne das hatte Falkenrast graue Ersatzmaterialien.
  - Die Steingestalt (Felsling, Turmwächter) ist für Figuren freigeschaltet.
**Dungeon „Die Zollfeste“ (P2-44, 03.12.):**
- **Bauen:** `tools/editor-scripts/zollfeste_bauen.ps1` (Material + `welt_zollfeste_bauen.py`, Tour Z1–Z5). Die Karte `Maps/Zollfeste` steht in `.gitignore`.
- **Räume:**
  - Eingangshalle mit Ausgangsportal
  - Torhof der Schmuggler (Zelte, Kisten, Feuer)
  - Lagerhalle (**Marga Rußfinger**)
  - Staubgrube mit Brutsäcken (**Die Brutmutter**)
  - Halle des Zollwächters mit Zollplatten (**Der Zollwächter**), dahinter die Pforte nach draußen
  - Material: Wände aus Basalt, Boden aus Frostfels, Fackeln. Die Belichtung ist fest (keine automatische Aufhellung).
- **Ein- und Ausgang** (`PortalisDungeons.cpp`, jetzt mit Tabelle `Instances()` für alle Dungeons):
  - In der Hohen Mark ins Tor der Zollfeste laufen → Dungeon.
  - Das Ausgangsportal oder die Pforte hinter dem Endgegner → zurück vor die Festung.
  - Test: `-PortalisInstanzTest=Zollfeste` (geprüft, hin und zurück).
- **Bossmechaniken** (`PortalisBossMechanics.h/.cpp`, rote Warnflächen `MI_Portalis_Warnkreis`):
  - **Marga:** Staubfässer (3 Kreise, 2,2 s), Pfiff nach Verstärkung bei 70 und 40 %
  - **Brutmutter:** Brutsack platzt (Kreis, danach 2 Rissbrut), Säurestrahl (Streifen in Blickrichtung)
  - **Zollwächter:** Zollplatten (Platten unter und neben dem Spieler), Steinfaust (35 % über `ApplyMeleeDamage`, Abwehr hilft)
  - Test: `-PortalisBossTest=<boss-id>`. Alle drei geprüft, die Mechaniken lösen aus und treffen.
- **Heroisch (04.12., fertig):**
  - Am Tor fragt ein Fenster „Normal / Heroisch / Abbrechen“ (`PortalisDungeons.cpp`, nur wenn die Daten „heroisch“ anbieten).
  - In heroisch haben die Gegner +60 % Leben und +35 % Schaden.
  - Neue Mechaniken:
    - **Rauchtöpfe:** dunkle Kuppeln mit qualmendem Topf; wer darin steht, verliert das Ziel.
    - **Brutwelle:** bei 50 % fünf Säcke gleichzeitig.
    - **Zollschranke:** halbe Halle leuchtet, man muss hinüberwechseln. Allein ist immer die eigene Seite die „vollere“.
  - Beute aus `loot.heroisch` (30 %-Regel bleibt), dazu 2–4 Splitter.
  - Test: `-PortalisBossTest=<boss> -PortalisHeroisch`, alle drei geprüft (Bild `bosstest_<boss>_mitte.png`). Fenster: `-PortalisInstanzTest=Zollfeste -PortalisAuswahlBild`.
  - Beute der Bosse aus den Daten: fertig (P2-51).
- **Offen:**
  - Gruppen-/Instanzlogik des Servers
  - Questziel „dungeon-betreten“ zählt noch nicht (blockiert aber nicht)
- **Achtung Testskripte:** Ein Test hatte die aktive Figur auf Rhuna (Aeren, Eis-Gestalt = „Glas-Look“) stehen lassen. Thomas' Ilka ist wieder aktiv.

---

**Monster-Fehler (P2-45, P2-46, P2-50, 04.12.):**
- Ursache „Monster kommen nicht / greifen nicht an“: Der Bodentest der Monster traf **Nachbarn im Rudel** (deren Kapsel) und hielt sie für eine hohe Stufe → stehen bleiben. Jetzt prüft er nur echte Welt (WorldStatic/WorldDynamic). Im Kampf dürfen Monster bis 1,6 m hohe Stufen nehmen, gleiten an Wänden entlang, und wer 2 s nicht vorankommt, geht ohne Kollision weiter.
- **Große Gegner** (Zollwächter, Felsriesen) kamen wegen ihrer breiten Kapsel nie auf 2,6 m heran und schlugen nie zu → Reichweite wächst mit der Körperbreite.
- **Rudelhilfe:** wird ein Monster angegriffen, kommen Nachbarn derselben Art im Umkreis von 10 m mit.
- **Beute:** Bosse (Marga, Brutmutter, Zollwächter, Kalte Kammer) hatten keine Beute, weil ihre Liste nur in `content-data/dungeons` steht → `RollLoot` nimmt jetzt einen Gegenstand aus `bosses[].loot.normal` + Splitter; andere Gegner ohne Liste (z. B. Wildschwein) geben mit 50 % einen Splitter.
- **Zum Gegner drehen:** jede Fähigkeit gegen einen Feind dreht die Figur; die Figur-Vorlage (Game Animation Sample) dreht im Stand nur über Bewegungseingabe – die MMO-Kamera gibt dafür einen winzigen Schubs. **Kamera** schwenkt beim Laufen ohne Maustaste hinter die Figur.
- Neuer Test: `-PortalisAggroTest=<gegnerart>` (z. B. `strauchdieb`, `aschekaefer`, `der-zollwaechter` auf der jeweiligen Karte). Geprüft: Strauchdieb, Junger Glutling, Aschekäfer, Zollwächter – kommen heran, schlagen zu, Beute, Blick 0–6° zum Ziel.
### Übergabe PC 2 → andere KI (Stand 01.12. abends, Thomas macht den PC aus)
Alles ist eingecheckt. Kurzer Überblick, was heute von PC 2 kam (Einzelheiten jeweils in den Rückmeldungen oben):
1. **Grünschleier/Lethwyn (P2-39/P2-40):**
   - grüne Wiese, Blumenteppich (`blumen_meshes_bauen.py`), Naturzauber mit Blumen, Feen und Schmetterlingen (`PortalisNature.cpp`)
   - Ringhäuser im Baum, Gasthaus „Zur Goldenen Blüte“, Blüten-Baumhäuser mit Brücken, 13 Häuser am Boden
   - 15 Bewohner mit Familien, Kinder und zahme Tiere (`bFriendly`)
   - **Wichtig für alle Karten:** `grass.GrassMap.UseRuntimeGeneration=1` in `DefaultEngine.ini`, sonst zeichnet UE 5.8 gar kein 3D-Gras.
2. **Portalwächter-Netz (P2-41):** 8 Wächter, jeder öffnet Tore zu allen anderen, Ankunft beim gewählten Wächter. Test: `-PortalisTorTest=Karte|Wächter`.
3. **Alle Fähigkeiten (P2-42):** `PortalisSpecCombat.cpp` mit 24 Fähigkeiten, Blocken, Parieren, Dornen und Festhalten, dazu die passiven Fähigkeiten Federleicht und Waldkind. Test: `-PortalisSkillTest` (+ `-dpcvars=portalis.Uebungspuppen=1`), die aktive Skillung steht in GameUserSettings.ini unter `[Portalis.Char.<id>] Skillung=`.
4. **Erste Quests (P2-43):**
   - Prüfskript `tools/quest_pruefen.py`
   - neue Arten Aschekäfer und Rissranke
   - fehlende Questorte, Ahnenfeuer, Sammelstellen (`PortalisGather.cpp`, Test `-PortalisSammelTest=<quest>`)
   - mehr Gegnerlager in allen vier Startgebieten
   - **Alle Startgebiet-Quests bis Stufe 9 haben jetzt Geber, Gegner, Orte und Quellen.**
5. **Absturz behoben:** Händlerfenster (`GetItem`-Verweis wurde ungültig, siehe Rückmeldung P2-42).

**Offen / als Nächstes:**
- Bildrate Grünschleier klären (siehe oben).
- **Hohe Mark mit Halvard Esch:** Dort enden alle Stufe-10-Quests. Thomas wünscht **5–10 weitere Welten** mit Quests für höhere Stufen (`IDEEN.md`).
- Talentbäume, Spott, Kehlschlag, Unterbrechen, Handwerk („herstellen“-Ziele), Lava schwimmen (P2-32), P2-35 bis P2-38.
- Auswahlfenster der Portalwächter im UI-Stil.
- Tests T-3, T-4, T-8–T-17. **PC 1:** Das Fenster zeigt jetzt 7 Ziele. Gern im UI-Stil überarbeiten (`APortalisPortalNpc::ShowChoice`).
