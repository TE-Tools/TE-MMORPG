# Nächste Schritte (Stand 01.12.2026, früh)

**Erledigt am 01.12. (PC 1, „Grund weiter bauen“):** PC 2s Frostkamm, Grünschleier, Gebietskarten, Kalte Kammer und Figuren eingespielt und gebaut.
**Elwine fragt nach dem Ziel** (Asharra, Velmhir, Lethwyn; `APortalisPortalNpc::AddTarget`, Auswahlfenster). **Echter Gang durchs Tor geprüft**
(`portalis.TorTest Frostkamm`, Tour 28: Falkenrast → Frostkamm, Ankunft bei Ylva). **Taste M = Gebietskarte** mit mitlaufendem Punkt, Umschalter Gebiet/Welt
(`PortalisHUD.cpp`, Bild + JSON von P2-16). **Glutkessel:** Feuer auf Herdstein und Schalen, 37 Glutblumen-Büschel, Obsidianhain (70 Nadeln),
Dampfquellen mit Lager der Fremden, **Lava verbrennt** (6 %/0,5 s, Ezhari halb; `PortalisHazards.cpp`), **7 Figuren in Asharra** (Ezhari-Haut).
Bilder: `docs/bilder/pc1-*.jpg`. Neue Aufgaben für PC 2: P2-19 Quests, P2-20 Frostklinge/Wurzelheilerin, P2-21 Tiermodelle, P2-22 Kleinkram.

**Offen (PC 1):** Lavafläche hat doch Kollision (man läuft darauf – so gelassen, Schaden greift); Obsidian wirkt im Glutdunst braun;
die Glutkessel-Häuser sind noch einfache Formen; Dampf über den Quellen fehlt (kein passender Effekt); Quests im Glutkessel kommen mit P2-19.


**Erledigt am 30.11. abends:** Feuerwelt **Glutkessel** (Krater, Lava, Asharra mit 41 Kuppelhäusern, Halle, Herdstein, Feuerschalen, Basaltbrocken;
`tools/editor-scripts/glutkessel_bauen.ps1`), **Gegner** Junger Glutling und Schlackenkriecher (`PortalisZoneSpawns.cpp`),
**Reisen per Portal** (Elwine in Falkenrast ↔ Zahra in Asharra, Rechtsklick → Tor 30 s offen, Zielwelt schimmert darin; `PortalisPortal.cpp`, Konsole `portalis.Reise`),
**Weltkarte auf M**, **Charakterauswahl beim Start** (Erde-Kriegerin Ilka, Feuer-Glutruferin Zerah; Frost/Natur vorbereitet; `PortalisCharacters.cpp`, `PortalisCharacterSelect.cpp`),
**Glutruferin** (Fernkampf: Lichtschlag, Glutwort, Lichtlanze, Strahl des Urteils, Zauberleiste, Funken, Mana; `PortalisFireCombat.cpp`).

**Bestätigt (E65/E66):** vier Skillungen statt Klassen, Freispielen per Quest → `docs/planung/SKILLUNGEN-FAEHIGKEITEN.md`. PC 1 baut die Oberfläche (Erstellung mit erster Skillung, Wechsel, Zauberbuch, Talentbaum, Ausrüstungssätze).

**Offen für PC 1 (Planung Teil 2, E56–E61):**
- **Gilden-Nachbarschaft und Gilden-Dungeon:** Regeln bestätigt (E63), Endboss gibt nur Baumaterial. Gebaut wird später (nach Questsystem und Gruppen-/Servertechnik).
- **Launcher** (Login, Updates nur geänderter Dateien, News): Ort für Updates bei 0 € mit Thomas klären.

**Für später vorgemerkt (Thomas, 01.12.: Start-Ablauf mit Portal):**
- **Erster Ladebildschirm bis zur Charakterauswahl** ist das neue Portal-Bild (`ladebild_portal_malen.py`). Im Portal soll aber **die Welt von oben** zu sehen sein: die Weltkarte der fünf Elementebenen als Blick durch das Portal.
- **Ist alles geladen,** fliegt die Kamera **in das Portal hinein**, dann erscheint die Charakterauswahl.
- **Nach der Auswahl** zeigt der Ladebildschirm **das Gebiet als Bild**, in dem man sich gerade einloggt: das Bild aus `Slate/Portal/<gebiet>.jpg` bzw. ein eigenes Ladebild je Gebiet, statt des Portals.
- **Hinweis:** Teilweise vorbereitet. Die Menü-Welt lädt schon getrennt vom Gebiet; das Ladebild je Gebiet und der Kameraflug fehlen noch.

**Für später vorgemerkt (Thomas, 01.12.: „festhalten“):**
- **Türen und betretbare Häuser (E25):**
  - **Bedienung:** früher Rechtsklick geplant, **jetzt F** (Thomas, 01.12.: „Interagieren immer F: Bett legen, Tür auf, hochklettern“), siehe AUFGABEN-PC2 P2-38.
  - **Mauszeiger:** Über einer Tür wird er zur Hand.
  - **Die Tür** schwingt auf und schließt nach einigen Sekunden von selbst.
  - **Innenräume ohne Ladezeit:** zuerst Gasthaus und Schmiede in Falkenrast, dann je ein Haus in Asharra, Velmhir und Lethwyn. Große Anlagen wie Keller oder Burgen dürfen eigene Instanzen sein.
  - **Einrichtung:** Tische, Bänke, Fässer, Feuerstelle und Licht aus dem ElderboomVillage-Paket.
  - **Stand heute:** Alle Häuser sind nur Außenhüllen, keine Tür lässt sich öffnen.

**Für später vorgemerkt (Thomas, 30.11.):**
- **Feuergestalt mit mehr Feuer:** Die Ezhari sollen nicht nur „Lavahaut“ haben, sondern **leicht von Feuer umgeben** sein (Flammenkamm statt Haaren,
  Funken/Glut um Hände und Schultern, Hitzeflimmern) – erst wenn der Grund (Welten, Gegner, Quests) weiter steht. Der erste Versuch mit
  `NS_Free_Magic_Aura` war ein einmaliger Feuerstoß (abgeschaltet in `PortalisFireForm.cpp`, `bFlameCrest`); dafür braucht es einen eigenen, dauerhaft brennenden Effekt.
- Frostklinge (Frost-Nahkampf) und Wurzelheilerin (Natur-Heiler) spielbar machen, sobald PC 2 Frostkamm und Grünschleier gebaut hat.


**Erledigt am 30.11.:** Erd-Effekte (E50), Auswahlkreis + eigene Mauszeiger, Schwert + Angriffsanimationen, Bandit (Kellan),
**Monster vor dem Dorf** (Strauchdieb, Wildererin, Felsling, Söldner als Wolf-Platzhalter; Werte nach P2-5), **EP, Stufenaufstieg, Tod/Wiederbelebung**,
**PC 2 eingebunden** (docs/AUFGABEN-PC2.md, tools/pc-einrichten.ps1), **Werbefilm-Aufnahme** (tools/film/) und **Pressebilder** (tools/film/pressebilder.ps1).

**Offen / als Nächstes:**
- Homepage: Es gibt noch keine Spiel-Homepage im Repo – Thomas fragen, wo sie liegen soll; Bilder/Film/Weltkarte (P2-13) sind die Bausteine.
- Beute im Spiel anzeigen (Backend P2-10 ist fertig) und Inventar-Fenster.
- Banditen/Monster: Treffer-Reaktionen verfeinern, echte Tiermodelle (Wolf, Keiler, Reh) – kostenlose Fab-Pakete suchen.
- Boden Falkenrast zu blass (beige), Häuser betretbar (E46), drei weitere Startgebiete.
- PC 2: P2-7 (Unreal), dann P2-8 Symbole in der Leiste, P2-9 Ladebildschirm.

## Rückmeldung von Thomas zum ersten Kampftest
- „Sehr guter Anfang.“
- **Menschen = Erde (E50):** Erdstoß und Co. dürfen nicht nach Feuer/Frost aussehen. Der Zauberkreis (MagicCircle/Akaza) und Free-Magic-Effekte sind farblich falsch → Erd-Effekte bauen bzw. Farben umstellen (braun/ocker, Staub, Steinsplitter, Bodenriss).
- **Fadenkreuz/Zielmarkierung verbessern:** schöneren Mauszeiger (Schwert über Gegnern, Sprechblase über NPCs), Auswahlkreis am Boden unter dem Ziel statt nur Pfeil.
- **Figur hat keine Waffe und keine Angriffsanimation:** Schwert aus FreeMeleeWeaps an die Hand (Socket hand_r), einfache Schlag-/Stoß-Animation selbst bauen oder Montage; Rollen aus DynamicFalling für Ausweichen.
- **Übungspuppe durch Menschen ersetzen:** Mannequin/MetaHuman als Gegner (z. B. „Banditen“), später echte Monster.
- **Danach (Thomas' Wunsch):** 3–4 verschiedene Monster frei laufend direkt vor dem Dorf, die Erfahrung (EP) geben – Schritt für Schritt, jeweils testbar.

## Stand Technik (fertig, getestet)
- WoW-Steuerung (E38) in `PortalisMMOCamera.cpp`: eigene Tastenbelegung statt IMC_Sandbox, Bewegung per InjectInputForAction (IA_Move muss gemappt sein → Gamepad_Left2D).
- Kampf `PortalisCombat.cpp`: Tab/Linksklick anvisieren, Esc abwählen, Leiste 1–0, Felsenhieb/Ansturm/Erdstoß, Wut, Übungspuppen (`PortalisUnit.cpp`).
- Oberfläche `PortalisHUD.cpp`: Aktionsleiste, Spieler-/Zielfenster, Namensschilder, Kampfzahlen, Bearbeitungsmodus (Esc-Menü → „Oberfläche anpassen“).
- Tour: `-PortalisTourNur=19+20` für schnelle Tests.

## Offen von der Daten-KI (mmorpg-1f)
- Schema-Wünsche: abilities.variants {erde|feuer|frost|natur}, items.gem, settings/verbesserung.json, dungeons.bosses[].bonusLoot, items.bagSlots, quests.prerequisitesAny, gathering-nodes.profession optional, content-data/loading-tips.
- Weiterhin offen: Ladebildschirm (E39), drei neue Startgebiete bauen, Boden Falkenrast (zu blass), Häuser/Türen (E46), Figurgröße prüfen.
