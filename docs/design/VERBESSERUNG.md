# Gegenstände verbessern +1 bis +10 (E35) – Entwurf 1, 29.11.2026

> **Status:** Regeln und Chancen von Thomas festgelegt (E35, +9 → +10 bestätigt). Edelsteinnamen,
> Dropraten, Boni und Kosten sind ein Vorschlag von mmorpg-2a. Gegenstände: [BEUTE.md](BEUTE.md).

## Grundsatz

Jede **Waffe** und jedes **Rüstungsteil** lässt sich mit Edelsteinen von +0 bis höchstens **+10**
verbessern. Bis +3 ist das sicher, danach wird es ein Wagnis. So hat jeder schnell ein kleines
Erfolgserlebnis, und ein Gegenstand mit +10 bleibt etwas Besonderes.

**Würfel nur auf dem Server, jede Verbesserung wird protokolliert** (E35).

## Edelsteine je Gegenstandsstufe

Jede Spanne von Gegenstandsstufen braucht ihre eigene Edelsteinart. Ein Stein passt nur zu
Gegenständen seiner Spanne.

| Gegenstandsstufe | Edelstein | Woher er stammt (Welt) | Wo er fällt |
|---|---|---|---|
| 1–15 | **Amethyst** | Violetter Stein aus den Hügeln von Aldren | Prolog, Hohe Mark |
| 16–30 | **Rissquarz** | Blauer Quarz, der an den Rändern der Risse wächst | Akt I |
| 31–45 | **Sternsaphir** | Stein mit einem Stern im Inneren, die Sternwacht schleift ihn | Akt II |
| 46–60 | **Glasherz** | Lebendes Glas aus Saelen | Akt III, Akt IV (offene Gebiete) |
| 61–75 | **Pfortenkristall** | Splitter aus dem Herz des Netzes | **nur** Endgame-Dungeons, Raids, Weltbosse |

Spätere Erweiterungen bekommen je 15 Stufen eine neue Art.

## Splitter verschmelzen

| Aus | wird | Gelingt |
|---|---|---|
| 5 × Splitter Stufe 3 | 1 × Splitter Stufe 2 | immer |
| 5 × Splitter Stufe 2 | 1 × Splitter Stufe 1 | immer |
| 5 × Splitter Stufe 1 | 1 × **perfekter Stein** | immer |

Ein perfekter Stein entspricht also **125 Splittern der Stufe 3**. Verschmelzen geht überall im
Inventar, kostet nichts und dauert 1 Sekunde.

**Daten:** Je Edelstein vier Gegenstände, z. B. `amethyst-splitter-3`, `amethyst-splitter-2`,
`amethyst-splitter-1`, `amethyst-perfekt` (20 Gegenstände in `content-data/items`).

## Verbessern

Ein Versuch kostet **einen perfekten Stein** der passenden Art und etwas Kupfer (unten). Danach würfelt
der Server:

| Von → nach | Gelingt | Bleibt gleich | Fällt zurück |
|---|---|---|---|
| +0 → +1, +1 → +2, +2 → +3 | **100 %** | – | – |
| +3 → +4 | **75 %** | 20 % | 5 % **auf +0** |
| +4 → +5 bis +8 → +9 | **80 %** | – | 20 % **eine Stufe** zurück |
| +9 → +10 | **75 %** | – | 20 % **auf +8**, 5 % **auf +0** |
| +10 | Höchststufe | | |

Der Gegenstand selbst geht **nie verloren**, nur die Stufe kann sinken.

**Wie viele perfekte Steine braucht man im Durchschnitt?** (ausgerechnet mit den Chancen oben)

| Ziel | +3 | +4 | +5 | +6 | +7 | +8 | +9 | +10 |
|---|---|---|---|---|---|---|---|---|
| Steine ab +0 | 3 | 4,5 | 6,2 | 7,8 | 9,5 | 11,2 | 12,8 | **15,5** |

Mit Pech sind es deutlich mehr. Das ist gewollt: +10 ist ein Ziel für Wochen, nicht für einen Abend.

**Kosten in Kupfer** je Versuch: Gegenstandsstufe × (Zielstufe)² × 2. Beispiel Stufe 10 auf +4:
10 × 16 × 2 = 320 Kupfer. Stufe 60 auf +10: 60 × 100 × 2 = 12.000 Kupfer (1,2 Gold).

## Was die Verbesserung bringt

Jede Stufe erhöht die **Grundwerte** des Gegenstands (Rüstung, Waffenschaden und die Hauptwerte
wie Stärke, Intellekt, Ausdauer). Nebenwerte (Wucht, Eile) bleiben gleich, damit nichts ausufert.

| Stufe | +1 | +2 | +3 | +4 | +5 | +6 | +7 | +8 | +9 | +10 |
|---|---|---|---|---|---|---|---|---|---|---|
| Bonus auf die Grundwerte | 3 % | 6 % | 9 % | 13 % | 17 % | 21 % | 26 % | 31 % | 37 % | **45 %** |

**Sichtbar:** ab +4 ein schwaches Schimmern, ab +7 ein Leuchten in der Farbe des Edelsteins
(violett, blau, sternblau, gläsern, weiß-golden), bei +10 eine leichte Aura mit kleinen Funken. Die
Stufe steht im Namen: „Rekrutenklinge +7“.

**Ausgleich:** Ein Gegenstand +10 ist etwa so stark wie ein Gegenstand +0 zwei Spannen (ca. 10
Gegenstandsstufen) höher. Neue Beute bleibt also wichtig; die Verbesserung lohnt sich vor allem für
Raidbeute und Lieblingsstücke.

## Wo die Splitter herkommen

Anfangs häufig, später selten (E35). Stand der Daten (`creatures/*.json`, Feld `loot`):

| Gegner | Splitter Stufe 3 | Stufe 2 | Stufe 1 |
|---|---|---|---|
| Offene Welt, Stufe 1–15 (Amethyst) | 30 %, 1–2 Stück | 3 % | – |
| Offene Welt, Stufe 16–30 (Rissquarz) | 25 %, 1–2 | 2,5 % | – |
| Offene Welt, Stufe 31–45 (Sternsaphir) | 20 %, 1–2 | 2 % | – |
| Offene Welt, Stufe 46–60 (Glasherz) | 15 %, 1 | 1,5 % | – |
| Gegner in **Dungeons** | ×1,5 | 6 % | 0,5 % |
| Gegner in **Raids** | ×1,5 | 10 % | 2 % |
| Raidgegner Stufe 59–60 | dazu Pfortenkristall 30 %, 1–2 | Pfortenkristall 5 % | – |
| **Bosse** (Vorschlag, braucht Schema) | – | – | Dungeonboss 50 % ein Splitter Stufe 1; Raidboss 25 % ein **perfekter Stein** |
| **Weltbosse** (später) | – | – | sicher 1–2 Splitter Stufe 1, 10 % ein perfekter Stein |

Scheue Tiere (Reh, Rebhuhn …) lassen keine Splitter fallen.

**Rechnung für das Gefühl:** In der offenen Welt bringt ein Gegner der Stufe 1–15 im Schnitt etwa
0,6 Splitter Stufe 3 (Stufe-2-Splitter mitgerechnet). Ein perfekter Amethyst braucht also rund
**200 Gegner**. Bei Glasherz (Stufe 46–60) sind es rund **550**. Dungeons und Bosse sind deutlich
schneller.

**Handel:** Splitter und Steine sind handelbar. Das macht sie zu einer Währung zwischen Spielern
und gibt Sammlern einen Grund, alte Gebiete zu besuchen.

## Wo man verbessert

- Bei einem **Steinsetzer** in jedem Hauptort (Falkenrast, Asharra, Velmhir, Lethwyn) und an den
  Posten des Bundes der Brücke. Das Fenster zeigt Gegenstand, Stein, Kosten und die **Chancen in
  Prozent**, bevor man bestätigt.
- Ab +4 muss man den Versuch zweimal bestätigen („Wagnis: Der Gegenstand kann auf +0 fallen“).

## Protokoll (Server)

Jeder Versuch wird gespeichert: Zeit, Charakter, Gegenstand (Instanz), Stufe vorher, Stufe nachher,
verbrauchter Stein, Kosten, Würfelergebnis. So lassen sich Beschwerden prüfen und Fehler finden.

## Schema-Wünsche (an mmorpg-01)

1. `items`: optional `gem` { `family` (amethyst …), `grade` (3, 2, 1, 0 = perfekt),
   `itemLevelRange` [von, bis], `fusesInto` (ID des nächsthöheren Gegenstands), `fuseCount` (5) }.
   Prüfung: `fusesInto` existiert und hat dieselbe `family`, eine Stufe höher.
2. `settings/verbesserung.json`: Chancentabelle je Stufe (gelingt / bleibt / zurück um n / auf 0),
   Bonustabelle (Prozent je Stufe), Kostenformel, Höchststufe 10, Edelsteinart je Spanne.
   Prüfung: Chancen je Zeile ergeben 100 %.
3. `dungeons.bosses[]`: optional `bonusLoot` [{ `item`, `chance`, `min`, `max` }] (zusätzlich zur
   Ausrüstungsbeute, für Splitter und Steine).
4. Später `world-bosses/` (Weltbosse) mit Beute.
5. Backend: `item_instances.enhancement` (0–10) und eine Protokolltabelle `enhancement_log`.

## Schutzrunen (E44)

Die **Verzauberung** stellt Schutzrunen her, je eine für jede Edelsteinspanne. Eine Rune wird
zusammen mit dem Stein eingesetzt und bei jedem Versuch verbraucht. Sie verhindert nur den Fall
auf +0:

| Versuch | ohne Rune | mit Rune |
|---|---|---|
| +3 → +4 misslingt (5 %) | fällt auf +0 | bleibt auf +3 |
| +9 → +10 misslingt (5 %) | fällt auf +0 | fällt auf +8 |
| alle anderen Fehlschläge | wie oben | wie ohne Rune |

| Rune | für Stufe | Verzauberung | Zutaten | Lehrer |
|---|---|---|---|---|
| Schutzrune I | 1–15 | 45 | 3 Rissstaub, 2 Amethystsplitter (Stufe 2) | Elwine Sternhold |
| Schutzrune II | 16–30 | 100 | 8 Rissstaub, 2 Rissquarzsplitter (Stufe 2) | Ottilie Brand |
| Schutzrune III | 31–45 | 150 | 4 Moorlichtstaub, 2 Sternsaphirsplitter (Stufe 2) | Hedda Grat |
| Schutzrune IV | 46–60 | 220 | 4 Leerenstaub, 2 Glasherzsplitter (Stufe 2) | Ilse Brückner |
| Schutzrune V | 61–75 | 280 | 3 Asche der alten Welt, 2 Netzstaub, 2 Pfortenkristallsplitter (Stufe 2) | Siegelschmied Thorn |

Daten: `items/schutzrune-*`, `recipes/schutzrune-*`.

## Von Thomas entschieden (E44, 29.11.2026)

Schutzrune ja (von einem Beruf hergestellt), Edelsteinnamen bestätigt, +10 = +45 % Grundwerte.
