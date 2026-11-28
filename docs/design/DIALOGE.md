# Dialoge: Begrüßungen und Gerüchte (Vorschlag, 28.11.2026)

> **Status:** Formatvorschlag von mmorpg-2a (Quests & Story). Das Schema in
> `tools/content-check/src/schema.ts` baut mmorpg-01 nach. Bis dahin liegen die Texte in
> [`dialoge/`](dialoge/), eine Datei je NPC, und können unverändert nach `content-data/dialogs/`
> verschoben werden.

## Wozu

Falkenrast soll lebendig wirken. Wer einen NPC anspricht, bekommt nicht immer denselben Satz,
sondern eine **Begrüßung** und, wenn er nachfragt, ein **Gerücht**. Beides ändert sich mit dem
Fortschritt des Spielers: Nach „Der Händler im Hohlweg“ freut sich Hanne, dass Ottmar wieder da
ist, vorher macht sie sich Sorgen. So erzählt die Stadt die Geschichte mit, ohne lange Texttafeln
(Grundsatz aus [STORY.md](STORY.md)).

Questtexte (Annahme, Abschluss) bleiben in den Quests. Dialoge sind nur das „Drumherum“.

## Format

```json
{
  "id": "hanne-grauhut",
  "contentVersion": 1,
  "npc": "hanne-grauhut",
  "greetings": [
    { "text": "Komm rein, mach die Tür zu, es zieht." },
    { "text": "Na, wieder da?", "when": { "after": ["leere-toepfe"] } },
    { "text": "So spät noch unterwegs?", "when": { "time": "nacht" } }
  ],
  "rumors": [
    { "text": "Ottmar hätte schon vor zwei Wochen kommen sollen.", "when": { "before": ["der-haendler-im-hohlweg"] } }
  ]
}
```

| Feld | Bedeutung |
|---|---|
| `id` | Gleich der NPC-ID (eine Dialogdatei je NPC). |
| `npc` | Verweis auf `content-data/npcs`. Muss es geben. |
| `greetings` | Mindestens eine Begrüßung **ohne** Bedingung, damit nie nichts kommt. |
| `rumors` | Gerüchte, beliebig viele, dürfen leer sein. |
| `text` | Ein bis drei kurze Sätze. Keine Questziele darin verraten. |
| `when.after` | Alle genannten Quests sind abgeschlossen. |
| `when.before` | Keine der genannten Quests ist abgeschlossen. |
| `when.time` | `"tag"` oder `"nacht"` (gleiche Werte wie `activity` bei Kreaturen). |
| *(später)* `when.race`, `when.faction` | Für Akt I, wenn Spieler anderer Völker dieselben NPCs treffen. |

**Auswahlregel (Vorschlag):** Aus allen Einträgen, deren Bedingungen erfüllt sind, gewinnt der
mit den **meisten** Bedingungen (der genaueste). Gibt es mehrere gleich genaue, wird zufällig
gewählt. Bei Gerüchten wird zufällig aus allen passenden gewählt, das zuletzt gehörte möglichst
nicht doppelt.

**Prüfungen, die `npm run check` dazu machen sollte:**
- NPC und alle Quests in `after`/`before` gibt es.
- Jede Datei hat mindestens eine Begrüßung ohne `when`.
- Eine Quest steht nicht gleichzeitig in `after` und `before` desselben Eintrags.
- Warnung: NPC mit Rolle `questgeber`, `wirt` oder `haendler` ohne Dialogdatei.

## Stand

Für alle 9 NPCs des Prologs gibt es Texte (insgesamt 24 Begrüßungen, 30 Gerüchte). Die Gerüchte
legen bewusst **Fäden für Akt I**:

| Faden | Wer erwähnt ihn | Wohin er führt |
|---|---|---|
| Durgen an der Grenze, Hohe Mark | Rudger Falk | Akt I, Kapitel 1 |
| Kharun-Händler, Bund der Brücke | Ottmar Rehbein | Akt I, Kapitel 1 (Brückenmarkt) |
| Velthari-Lied von den Steintüren | Fenna Lautwind | Akt I, Kapitel 2 |
| „Sie schlossen die Tür und blieben dahinter“ | Mira Holler | große Frage (Siegel) |
| Aldrics fremde Schrift, „kein Mensch kann sie lesen“ | Elwine Sternhold | Akt I, Einstieg |
