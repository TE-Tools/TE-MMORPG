# Nächste Schritte (Stand 30.11.2026, Abend)

**Erledigt am 30.11. abends:** Feuerwelt **Glutkessel** (Krater, Lava, Asharra mit 41 Kuppelhäusern, Halle, Herdstein, Feuerschalen, Basaltbrocken;
`tools/editor-scripts/glutkessel_bauen.ps1`), **Gegner** Junger Glutling und Schlackenkriecher (`PortalisZoneSpawns.cpp`),
**Reisen per Portal** (Elwine in Falkenrast ↔ Zahra in Asharra, Rechtsklick → Tor 30 s offen, Zielwelt schimmert darin; `PortalisPortal.cpp`, Konsole `portalis.Reise`),
**Weltkarte auf M**, **Charakterauswahl beim Start** (Erde-Kriegerin Ilka, Feuer-Glutruferin Zerah; Frost/Natur vorbereitet; `PortalisCharacters.cpp`, `PortalisCharacterSelect.cpp`),
**Glutruferin** (Fernkampf: Lichtschlag, Glutwort, Lichtlanze, Strahl des Urteils, Zauberleiste, Funken, Mana; `PortalisFireCombat.cpp`).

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
