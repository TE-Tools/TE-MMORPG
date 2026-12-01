# MMORPG „Portalis – Way of Elements“ (E64)

Auftraggeber: Thomas (kein Entwickler). Antworten nur auf Deutsch, ganze Sätze, wenig Fachjargon.

Zuerst lesen: `README.md`, dann `docs/01` bis `docs/08` und `docs/ENTSCHEIDUNGEN.md`.
**Planung (Projektleitung):** `docs/planung/` – vor jeder neuen Technik die **Leitplanken** in `docs/01-Gesamtarchitektur.md` beachten (Quests in großer Menge, Ruf nur Kosmetik, Transmog getrennt von Werten, Fenster als Bausteine, NPC-Tagespläne als Daten).

**Zweiter PC (seit 30.11.2026):** Wer auf **PC 2** arbeitet, holt seine Aufgaben aus **`docs/AUFGABEN-PC2.md`**
(Ablauf, erlaubte Bereiche, Rückmeldungen und Fragen stehen dort). Die Engine-KI auf PC 1 verteilt die Aufgaben dort.

**Thomas macht nichts Technisches selbst.** Die KI bedient Unreal Engine 5 komplett über Kommandozeile,
Python im Editor (`UnrealEditor-Cmd … -run=pythonscript`) und Screenshots. Budget 0 €: nur kostenlose
Werkzeuge, Grafik nur CC0/frei (jede Fremddatei in `docs/credits.md`). Engine liegt in `D:\MMORPG\UnrealEngine`.

## Regeln
- Projekt liegt in `D:\MMORPG\TE-MMORPG`. Nie nach OneDrive verschieben. `D:\MMORPG\RunesOfMagic` und `D:\MMORPG\aion` nicht anfassen.
- Hat nichts mit dem Dragon-Lords-Addon oder der Website zu tun (`G:\OneDrive\Addons`); dort nichts ändern.
- Server entscheidet alles Wichtige; Client schickt nur Wünsche.
- Spiellogik in C++, Inhalte als JSON in `content-data/`, Blueprints nur für Aussehen.
- Keine fremden Marken/Namen/Grafiken (WoW, Stargate usw.).
- Keine Messergebnisse oder Funktionen behaupten, die nicht belegt sind. Lasttests mit Protokoll in `docs/betrieb/lasttests/`.
- Neue Ideen nach `docs/design/IDEEN.md`, nicht direkt in den MVP-Umfang.
- Entscheidungen in `docs/ENTSCHEIDUNGEN.md` festhalten.
- **Dauerfreigabe (Thomas, 28.11.2026):** fertige, getestete Schritte ohne Rückfrage committen, pushen und
  deployen. Ausnahme: alles, was Geld kostet (Budget 0 €), und Löschen von Daten – dafür weiterhin fragen.
  Keine Geheimnisse (`.env`) ins Repo.
  Commit-Nachrichten auf Deutsch.
