# 1. Technische Gesamtarchitektur

## Kurz gesagt

Das Spiel besteht aus vier großen Teilen:

1. **Spielprogramm (Client)**: läuft beim Spieler, zeigt die Welt und nimmt Eingaben an.
2. **Zonenserver**: rechnen die Spielwelt. Jeder Zonenserver ist für **ein** Gebiet oder **eine**
   Dungeon- bzw. Raid-Instanz zuständig. Davon laufen später viele gleichzeitig.
3. **Backend („Plattform“)**: alles, was über ein Gebiet hinausgeht, also Konten, Login,
   Charakterliste, Speichern, Chat, Gruppen, Gilden und Handel. Dazu gehört auch die
   **Weltverwaltung**, die entscheidet, welcher Spieler auf welchem Zonenserver landet.
4. **Datenspeicher**: PostgreSQL für dauerhafte Daten (Charaktere, Gegenstände, Quests, Gilden) und
   Valkey/Redis für kurzlebige Daten (wer ist online, Einmal-Tickets, Verteilung des Chats).

Der Grundsatz lautet: **Der Server hat immer recht.** Das Spielprogramm schickt nur Wünsche („ich
drücke Taste 3“). Der Server prüft und entscheidet („Zauber trifft, 120 Schaden“). So verhindern
wir Schummeln.

## Übersicht

```
                         ┌──────────────────────────────┐
   Spieler-PC            │  Backend (Plattform)          │
 ┌────────────┐  HTTPS   │  ┌────────┐ ┌──────────────┐  │     ┌─────────────┐
 │  Client    │─────────▶│  │ Login  │ │ Charaktere   │  │────▶│ PostgreSQL  │
 │  (UE5)     │  WebSock.│  └────────┘ └──────────────┘  │     │ (dauerhaft) │
 │            │◀────────▶│  ┌────────┐ ┌──────────────┐  │     └─────────────┘
 │            │  Chat,   │  │ Chat   │ │ Gilden/Grupp.│  │     ┌─────────────┐
 │            │  Gilde   │  └────────┘ └──────────────┘  │────▶│ Valkey      │
 │            │          │  ┌────────┐ ┌──────────────┐  │     │ (kurzlebig) │
 │            │          │  │Handel  │ │Weltverwaltung│  │     └─────────────┘
 │            │          │  └────────┘ └──────┬───────┘  │
 │            │          └─────────────▲──────┼──────────┘
 │            │                        │      │ „starte Instanz“
 │            │   UDP (Spielgeschehen) │      ▼
 │            │◀──────────────┐  intern│  ┌───────────────┐
 └────────────┘               │ (HTTPS)│  │ Host-Agent     │ (je Servermaschine)
                              ▼        │  └──────┬────────┘
                    ┌─────────────────────────────▼───────────────────┐
                    │  Zonenserver (UE5 Dedicated Server, Linux)       │
                    │  [Stadt #1] [Stadt #2] [Wald #1] [Dungeon 4711]  │
                    │  [Raid 88]  ...  (jeweils ein eigener Prozess)   │
                    └──────────────────────────────────────────────────┘
```

## Die Bausteine im Einzelnen

### 1. Client (Unreal Engine 5, Windows)
- Grafik, Ton und Benutzeroberfläche (Questfenster, Inventar, Gildenfenster).
- Steuerung und Kamera. Bewegungen werden **vorhergesagt**, damit sich das Spiel trotz
  Verzögerung im Internet flüssig anfühlt. Der Server korrigiert, wenn nötig.
- Spricht mit dem **Backend** über HTTPS (Login, Charakterliste) und über eine
  WebSocket-Verbindung (Chat, Gilde, Gruppe, also alles, was auch beim Zonenwechsel bestehen
  bleibt).
- Spricht mit dem **Zonenserver** über das Netzwerkprotokoll von Unreal (UDP), und zwar für alles,
  was in der Welt passiert.

### 2. Zonenserver (Unreal Engine 5 Dedicated Server, Linux, ohne Grafik)
- **Gleicher Programmcode wie der Client**, nur als Server gebaut. Das ist eine Stärke von Unreal.
- Rechnet Bewegung, Kampf, Gegner-KI, Beute, Questfortschritt, NPC-Dialoge und Portale.
- Ein Prozess ist genau eine Zone (z. B. „Stadt“) oder eine Instanz (z. B. „Dungeon für Gruppe 4711“).
- Wird ein Gebiet voll, startet die Weltverwaltung eine **zweite Ebene** desselben Gebiets.
  Spieler merken davon kaum etwas, und Gruppenmitglieder landen immer auf derselben Ebene.
- Lädt beim Betreten den Charakterstand vom Backend und speichert regelmäßig zurück.

### 3. Backend („Plattform“, TypeScript/Node)
Das Backend ist ein **modularer Monolith**: ein einziges Programm mit sauber getrennten Modulen.
Das ist einfacher zu entwickeln und zu betreiben als viele kleine Einzeldienste. Bekommt ein Modul
später allein zu viel Last, lässt es sich herauslösen.

| Modul | Aufgabe |
|---|---|
| `auth` | Konten, Login, Passwörter (Argon2), Sitzungen, Sperren |
| `characters` | Charaktere anlegen/löschen, laden/speichern, Rasse-Klasse-Regeln prüfen |
| `world` | **Weltverwaltung:** welche Zonenserver laufen, wer wohin kommt, Instanzen starten, Ebenen, Einmal-Tickets für den Zonenwechsel |
| `chat` | Kanäle: Gruppe, Gilde, Flüstern, Handel, Zone; Filter, Stummschalten |
| `groups` | Gruppen und Raids, Rollen (Tank/Heiler/Schaden) |
| `guilds` | Gilden, Ränge, Rechte, Gildenbank, Kalender, Raidplanung, Gildenfortschritt |
| `economy` | Post, Auktionshaus, Handel zwischen Spielern, Buchführung jeder Gegenstandsbewegung |
| `conquest` | PvP-Gebiete, Burgen und ihre Besitzer, Herausforderungen zur Burgschlacht, Termine, Ergebnisse (nach dem MVP) |
| `admin` | Werkzeuge für Spielleiter: Spieler finden, sperren, Gegenstände zurückgeben |

Es gibt zwei getrennte Schnittstellen:
- **Öffentliche API** für Clients (nur mit Anmeldung als Spieler).
- **Interne API** für Zonenserver und Host-Agenten (nur mit Server-Schlüssel, aus dem Internet
  nicht erreichbar).

### 4. Host-Agent
Der Host-Agent ist ein kleines Programm auf jeder Servermaschine. Er startet und beendet
Zonenserver-Prozesse auf Anweisung der Weltverwaltung und meldet, wie ausgelastet die Maschine ist.
Später kann ein Standardwerkzeug diesen Teil übernehmen (Agones auf Kubernetes), ohne dass sich
am Rest etwas ändert.

### 5. Datenspeicher
- **PostgreSQL** ist die einzige „Wahrheit“ für dauerhafte Daten. Jede wertvolle Bewegung
  (Handel, Post, Gildenbank, Auktionshaus) läuft als **Datenbank-Transaktion**: Sie passiert
  entweder vollständig oder gar nicht. So entstehen keine verdoppelten Gegenstände.
- **Valkey** (eine freie, kompatible Abspaltung von Redis) hält den Online-Status, Einmal-Tickets
  (60 Sekunden gültig), die Verteilung von Chatnachrichten zwischen mehreren Kopien des Backends und
  den Herzschlag der Zonenserver. Geht hier etwas verloren, ist das ärgerlich, aber kein Datenverlust.

### 6. Beobachtung (Monitoring & Logging)
Prometheus sammelt Messwerte, Grafana zeigt Diagramme, Loki sammelt Protokolle. Diese Messwerte
zeichnen wir von Anfang an auf: Spieler je Zonenserver, Takt des Servers (Ticks pro Sekunde),
Netzwerkdaten je Spieler, Antwortzeiten des Backends und Auslastung der Datenbank.

## Ablauf: Vom Login bis in die Welt

1. Client → Backend: Login mit Benutzername und Passwort. Der Client erhält ein kurzlebiges **Zugangstoken**.
2. Client → Backend: Charakterliste. Der Spieler wählt einen Charakter und klickt „Welt betreten“.
3. Die Weltverwaltung im Backend sucht den passenden Zonenserver (oder lässt einen starten) und
   erstellt ein **Einmal-Ticket**.
4. Der Client verbindet sich mit Adresse und Ticket zum Zonenserver.
5. Der Zonenserver fragt das Backend „Ist dieses Ticket gültig?“ und bekommt den Charakterstand.
6. Der Spieler ist in der Welt.

## Ablauf: Zonenwechsel und Portale

Wechselt ein Spieler das Gebiet (Portal, Dungeon-Eingang, Magier-Teleport), speichert der alte
Zonenserver den Stand. Die Weltverwaltung stellt ein neues Ticket für den Ziel-Zonenserver aus,
und der Client reist dorthin. **Die Portal-Animation überdeckt die Ladezeit.**

> Das magische Reisesystem ist hier nicht nur eine Spielidee, sondern auch die **technische
> Lösung** für Gebietsgrenzen. Eine nahtlose Welt über viele Server hinweg ist extrem aufwendig;
> daran sind schon große Firmen gescheitert. Portale, Risse und Teleport-Magier geben den
> Übergängen einen Sinn in der Spielwelt.

## Speichern: Was wird wann gesichert?

| Was | Wann | Wie |
|---|---|---|
| Position, Lebenspunkte, Abklingzeiten | alle 60 s, beim Zonenwechsel, beim Ausloggen | Zonenserver → Backend |
| Questfortschritt | bei jedem abgeschlossenen Schritt | Zonenserver → Backend |
| Neue Beute | sofort | Backend vergibt eine eindeutige Gegenstands-ID |
| Handel, Post, Auktionshaus, Gildenbank | sofort, als Transaktion | nur im Backend |
| Gold | größere Änderungen sofort, kleine mit dem 60-s-Speichern | Buchführung im Backend |

Stürzt ein Zonenserver ab, verliert ein Spieler höchstens die letzten Sekunden an Bewegung. Einen
gehandelten oder erbeuteten Gegenstand verliert er nie.

## Spielinhalte als Textdaten

Rassen, Klassen, Fähigkeiten, Gegenstände, NPCs, Quests, Portale und Dungeons beschreiben wir als
**Textdateien** (JSON) im Ordner `content-data/`. Sie werden nicht von Hand im Editor
zusammengeklickt. Das hat vier Gründe:

- Die KI kann die Dateien direkt schreiben und ändern, und Git zeigt jede Änderung.
- Ein Prüfprogramm findet Fehler, bevor gespielt wird (z. B. eine Quest, die auf einen nicht
  vorhandenen NPC verweist).
- Backend und Spiel lesen **dieselben** Daten.
- **Chronik-System (Abschnitt 13 des Auftrags):** Jede Datei trägt eine Inhaltsversion. So können
  wir später alte Raids mit den damaligen Werten und Fähigkeiten wieder spielbar machen. Das
  geht nur, wenn wir die alten Stände von Anfang an aufbewahren.

Ein Importwerkzeug überträgt die Daten in Unreal-Tabellen (DataTables/DataAssets).

## Geschichte als Teil der Daten

Das Spiel erzählt vom ersten bis zum letzten Level eine durchgehende Geschichte
(siehe [design/STORY.md](design/STORY.md)). Technisch heißt das:

- `content-data/story/` beschreibt **Akte und Kapitel**: Stufenbereich, Gebiete, Hauptquestreihe,
  Dungeon als Höhepunkt, Hinweise auf die große Frage.
- Jede Quest verweist auf ihr Kapitel. Das **Prüfwerkzeug** meldet Quests ohne Kapitel, Lücken in
  der Hauptquestreihe und Gebiete, deren Quests nicht genug Erfahrung für ihren Stufenbereich bringen.
- Der **Story-Fortschritt** jedes Charakters wird gespeichert (Tabelle `story_progress`: erledigte
  Kapitel, getroffene Entscheidungen).
- **Fraktionen als Daten:** Die Beziehung zwischen zwei Völkern (feindlich, neutral, verbündet)
  steht in `content-data/factions/` und trägt eine Inhaltsversion. Zum Start sind alle vier
  Völker untereinander feindlich. Ein Bündnis in einer Erweiterung ist dann eine Datenänderung,
  kein Umbau. Gruppen, Gilden, Chat, Handel und Auktionshaus fragen immer diese Beziehung ab,
  statt fest „gleiches Volk“ zu prüfen. Das Chronik-System nutzt die Beziehungen von damals.
  Zum Start gilt (Thomas): Reden, Handeln und gemeinsame Dungeons sind trotz Feindschaft erlaubt;
  angreifen kann man sich nur in **PvP-Gebieten** (Eigenschaft der Zone in `content-data/zones/`).
- **Phasing:** Derselbe Ort kann je nach Fortschritt anders aussehen (z. B. Außenposten vor und
  nach der Rettung der Expedition). Der Zonenserver blendet je Spieler die passenden NPCs und
  Objekte ein.

## Kampf und Fähigkeiten

- **Gameplay Ability System (GAS)** von Unreal: ein fertiges, in Fortnite erprobtes System für
  Fähigkeiten, Werte (Leben, Mana, Stärke …), Stärkungen und Schwächungen und Abklingzeiten, mit
  eingebauter Vorhersage fürs Netzwerk. Das spart Monate.
- **Kampf mit Zielauswahl (Tab-Targeting) und Bewegungselementen**, wie bei klassischen MMORPGs.
  Er belastet den Server deutlich weniger als reiner Actionkampf, bei dem die Physik über Treffer
  entscheidet. Das ist wichtig für viele Spieler und große Raids.
- **Bossmechaniken beschreiben wir als Daten** (Phasen, Fähigkeiten, Gefahrenzonen). Jede
  Gefahrenzone wird als Datensatz angekündigt. Das brauchen wir später für die
  **Anhänger-NPCs**: Sie können dann allgemein auf „hier wird es gefährlich“ reagieren, und wir
  müssen nicht jeden Boss einzeln für sie programmieren.
- **Schwierigkeitsgrad und Gruppengröße** schalten Bausteine von Mechaniken an oder ab
  (z. B. „Heroisch: zusätzliche Fähigkeit X“ oder „ab 20 Spielern ist ein zweiter Tankwechsel
  nötig“), statt nur Zahlen zu erhöhen.

## Leitplanken aus der Planung vom 01.12.2026

Quelle: [planung/PLANUNG-2026-12-01.md](planung/PLANUNG-2026-12-01.md) und [planung/PLANUNG-2026-12-01-TEIL2.md](planung/PLANUNG-2026-12-01-TEIL2.md), dazu die Entscheidungen E54–E61.
Diese Punkte gelten **ab sofort für jede neue Technik**, auch wenn das Spielsystem selbst erst später gebaut wird.
Wer etwas baut, das einen dieser Punkte berührt, richtet es gleich so aus, damit später nichts umgebaut werden muss.

### 1. Quests in großer Menge (tausende)
- **Eine Datei je Quest** bleibt (`content-data/quests/`). Beim Laden entsteht ein **Index**: Quests nach Geber, Abgabe, Gebiet, Kapitel und nach Zielen (Gegnerart, Gegenstand, Ort). Das Spiel sucht nie alle Quests der Reihe nach durch.
- Der Client lädt nur die Quests des aktuellen Gebiets und die eigenen aktiven Quests. Der **Server** entscheidet über Annahme, Fortschritt und Abschluss.
- **Zielarten sind erweiterbar.** Eine Liste mit einer Funktion je Art: `toeten`, `sammeln`, `erreichen`, `sprechen`, `benutzen`, `minispiel`. Neue Arten kommen ohne Umbau hinzu.
- Der Fortschritt liegt **je Ziel** (Zähler) in `quest_progress`.
- **Verfolgen und Abwählen** gehören zum Zustand jeder Quest (`tracked`). Eine Obergrenze verfolgter Quests ist eine Einstellung.
- **Hervorheben in der Welt:** Nur Ziele **verfolgter** Quests leuchten, als Umriss an Gegner und Gegenstand. Dazu kommt die Anzeige „3/8“.
- **Kartenhinweise** stammen aus den Daten: Ort des Ziels oder Lager aus `spawns/`, als Kreis auf der Gebietskarte (Taste M). Es gibt keine fest gesetzten Marker.

### 2. Zeitabhängige Alltagsaufträge
- Sie sind **eigene Daten** (Vorschlag `content-data/daily/`): Pool je Region, Zeitfenster (z. B. 3 h), Gewicht für die Zufallsauswahl.
- **Auswahl und Zeitfenster rechnet der Server** aus Serverzeit und Region. Für alle Spieler einer Region ist das Angebot also gleich. Verpasste Aufträge laufen ohne Strafe ab.
- Minispiele (Kochen in der richtigen Reihenfolge, Vorlesen …) sind **eigene kleine Oberflächen-Bausteine**. Sie hängen an der Zielart `minispiel` mit einer Kennung. Der Server prüft nur das Ergebnis.
- Belohnung: Erfahrung und **Ruf**.

### 3. Ruf (fünf Elementarrufe, E55) – nur Kosmetik
- Es gibt fünf Werte je Charakter: Feuer, Luft, Natur, Erde, Wasser (Tabelle `character_reputation`). Jeder wird unabhängig gesteigert.
- **Harte Regel, vom Prüfwerkzeug erzwungen:** Rufbelohnungen dürfen nur Transmog-Aussehen, Housing, Deko, Titel, Wappen und Flaggen sein. Sie dürfen nie Werte, Fähigkeiten oder stärkere Ausrüstung bringen. `content-check` meldet jeden Verstoß als Fehler.
- **Wappen/Flaggen der fünf Höfe** (Feuerhof, Windhof, Naturhof, Erdhof, Wasserhof): Das sind Bilddateien. **Vorlagen liefert Thomas.** Nichts selbst erfinden.

### 4. Transmog: Aussehen getrennt von Werten
- **Jeder Ausrüstungsgegenstand bekommt eine Aussehen-Kennung** (`appearance`), getrennt von seinen Werten. Die Figur zeigt das Aussehen, die Werte kommen immer vom echten Gegenstand.
- Freigeschaltete Aussehen sammeln sich in `appearance_collection`. Die gewählte Darstellung je Platz steht in `character_appearance`.
- Das Prototyp-Inventar (PC 1, `PortalisInventory`, nur `id:anzahl`) ist ein Zwischenstand. Endgültig zählt `item_instances` im Backend (P2-10). Dort braucht jeder Gegenstand eine eigene ID, damit Verbesserung und Transmog ihn auseinanderhalten.

### 5. Oberfläche: Fenster als Bausteine, Mikroleiste
- **Jedes Fenster ist ein eigener Baustein mit Kennung**: Questlog, Charakter, Taschen, Karte, Abenteuerführer, Gruppe/Schlachtzug, Pets.
- Die Bausteine lassen sich verschieben und ein- oder ausblenden (E49). Die Einstellungen werden je Spieler gespeichert.
- Die **Mikroleiste** öffnet nur Bausteine. Sie enthält keine eigene Logik.
- **Gegneranzeigen sind einstellbar.** Wichtiges bleibt aber immer sichtbar: Zauber des Ziels, Questmarkierung, Gefahr.
- **Gruppen- und Schlachtzugsfenster** bekommen ihre Daten vom Server (Leben, Mana, Schwächungen, eingehende Heilung). Daraus entsteht die Heilungsanzeige.

### 6. Abenteuerführer und Pets: aus vorhandenen Daten
- Der Abenteuerführer **erzeugt seine Seiten aus `content-data/`**:
  - Dungeons und Bosse mit Mechaniken (schon Daten, siehe „Kampf und Fähigkeiten“)
  - Beutetabellen der Gegner
  - Story-Fortschritt aus `story_progress`
- Es gibt keine doppelt gepflegten Texte. Bilder entstehen per Tour-Screenshot.
- **Pets** sind eigene Daten (`content-data/pets/`), gesammelt in `pet_collection`. Die Pet-Seite ist ein Baustein des Führers.

### 7. Belebte Regionen: Tagesabläufe als Daten
- **NPCs bekommen einen Tagesplan in ihren Daten**: Uhrzeit, Ort und Tätigkeit, z. B. Markt, Schmiede, Gasthaus, Schlafen. Gesteuert wird er über die Tageszeit (Tag-Nacht-System) und das Wetter.
- Begegnungen zwischen NPCs werden als Paare oder Gruppen mit Ort und Zeit beschrieben, etwa Gespräch oder gemeinsame Arbeit.
- Eine erste einfache Fassung darf es im Client geben. Später rechnet das der Zonenserver und schickt nur Position und Tätigkeit.

### 8. Homepage-Aufnahmen
- Bilder und kurze Videos für die Homepage gibt es **nur auf Anfrage von Thomas**. Dafür gibt es die Werkzeuge in `tools/film/`. Es gibt keine automatische oder wiederkehrende Aufnahme.

### 9. Gilden-Nachbarschaft und Gilden-Dungeon (E56, E57)
- **Zwei eigene Instanz-Arten** je Gilde: `zones.kind = guild_neighborhood` (dauerhaft, eine je Gilde) und `guild_dungeon` (aus einem Entwurf erzeugt, Gruppe betritt eine frische Kopie). Beide startet der Zonenserver nur bei Bedarf und beendet sie, wenn niemand mehr drin ist.
- **Nachbarschaft:** Gelände und Gebäude kommen aus **festen Bauplätzen** mit vorgefertigten Gebäuden (kein freies Bauen, damit Leistung und Kollision beherrschbar bleiben). Das Thema (fünf Höfe) ist ein Satz Materialien und Gebäude-Varianten, deshalb ist ein Wechsel einfach.
- **Gilden-Dungeon als Daten:** Der Entwurf ist ein Raster aus Bausteinen (Raum, Gang, Treppe, Tor) mit Thema, Gegnergruppen aus der Monsterbibliothek (`content-data/creatures/`) und einem Boss aus der Liste der 3–4 Gildenbosse. Er wird als JSON gespeichert.
  - **Der Server prüft jeden Entwurf:** Größe, Anzahl Gegner, Wege vom Eingang zum Boss, Schwierigkeit.
  - Nur vorhandene Mechaniken lassen sich auswählen und einstellen.
- **Vorschläge und Freigabe:** Mitglieder reichen Entwürfe ein (`guild_dungeon_drafts`). Rang mit Recht „Dungeon verwalten“ setzt einen aktiv (Grenze 1, als Einstellung erweiterbar).
- **Öffentlich/privat** je Ziel getrennt. **Suche über Gildennamen** über einen Index im Backend.
- **Schutz:** Namen und Texte durchlaufen denselben Filter wie Charakternamen. Gemeldete Entwürfe können Spielleiter sperren (`audit_log`).

### 10. Stufenanpassung und Stufen-Raids (E58)
- **Nur nach unten:** Beim Betreten einer Instanz mit Stufengrenze rechnet der Server Werte und Gegenstandsstufe auf die Grenze herunter. Fähigkeiten über der Grenze werden gesperrt.
- Die echten Werte bleiben gespeichert, die Anpassung ist nur ein Zustand der Instanz.
- Die Stufengrenze ist ein **Datenfeld der Zone/des Dungeons** (`levelCap`, `minLevel`). Die beiden Stufen-Raids sind damit reine Daten.

### 11. Launcher und Updates (E60)
- **Eigenes kleines Programm.** Login gegen das Backend (`/auth`), danach startet es das Spiel mit einem **kurzlebigen Spiel-Ticket** (kein Passwort an das Spiel). Das Spiel öffnet direkt das Charaktermenü.
- **Updates über ein Verzeichnis (Manifest)** aller Dateien mit Prüfsumme. Geladen werden nur Dateien mit anderer Prüfsumme, also nur geänderte Dateien. Spielinhalte in mehrere kleine Pakete (Chunks) aufteilen, damit ein kleines Update auch klein bleibt.
- **Ablage bei 0 € Budget:** zuerst GitHub Releases. Vor dem ersten Einsatz mit Thomas klären.
- **News** als Daten (JSON), gepflegt von den Entwicklern, angezeigt in Launcher und Homepage.

### 12. Heilen und Gruppenfenster (E61)
- **Fähigkeiten haben ein Zielverhalten:** aktuelles Ziel, Maus-Ziel (Mouseover), Ziel per Klick ins Gruppenfenster, Bodenfläche (Heilkreis).
- **Gruppenfenster sind klickbar.** Ein Klick wirkt die eingestellte Fähigkeit auf das Mitglied.
- **Schwächungen tragen eine Art** (Gift, Fluch, Magie …). Dispellen entfernt passende Arten, das Gruppenfenster zeigt sie farbig.

## Grobes Datenbankmodell (erster Entwurf)

| Tabelle | Inhalt |
|---|---|
| `accounts` | Konto, E-Mail, Passwort-Hash, Status |
| `sessions` | Anmeldungen, Erneuerungstokens |
| `characters` | Name, Rasse, Klasse, Stufe, Aussehen, aktuelle Zone/Position |
| `character_stats` | Erfahrung, Gold, Ruf bei Fraktionen, freigeschaltete Portale |
| `item_instances` | **jeder** Gegenstand mit eindeutiger ID, Besitzer (Charakter/Gildenbank/Post/Auktion), Platz |
| `item_ledger` | Buchführung: welcher Gegenstand wann von wem zu wem (Schutz gegen Verdopplung, Hilfe beim Support) |
| `quest_progress` | Quest, Schritt, Zähler, Entscheidungen |
| `story_progress` | erledigte Kapitel, Story-Entscheidungen, gesammelte Chronik-Hinweise |
| `guilds`, `guild_ranks`, `guild_members` | Gilde, Ränge mit Rechten, Mitglieder |
| `guild_bank_items`, `guild_bank_log` | Gildenbank und Protokoll |
| `guild_events`, `guild_event_signups` | Kalender und Raidanmeldungen |
| `guild_progress` | Gildenstufe, Erfolge, Herausforderungen |
| `mail`, `auction_listings` | Post und Auktionshaus |
| `achievements`, `titles` | Erfolge und Titel |
| `instance_lockouts` | Wer hat welchen Boss diese Woche schon besiegt |
| `castles`, `castle_challenges`, `castle_battles` | Burgen, welches Volk sie hält, Herausforderungen, Schlachten und Ergebnisse |
| `audit_log` | Aktionen von Spielleitern, Sperren |
| `character_reputation` | fünf Elementarrufe je Charakter (nur Kosmetik, E55) |
| `appearance_collection`, `character_appearance` | Transmog: freigeschaltete Aussehen und gewählte Darstellung je Platz |
| `daily_quest_state` | angenommene/erledigte Alltagsaufträge mit Zeitfenster |
| `pet_collection` | gesammelte Pets |
| `ui_layout` | Fensterlage und Anzeige-Einstellungen je Spieler (E49) |
| `guild_neighborhoods`, `guild_buildings` | Nachbarschaft je Gilde: Thema, öffentlich/privat, Gebäude auf Bauplätzen (E56) |
| `guild_dungeons`, `guild_dungeon_drafts` | Gilden-Dungeon-Entwürfe (JSON), Vorschläge der Mitglieder, aktiver Dungeon, öffentlich/privat (E57) |
| `launcher_news` | News, Patchnotes, Wartungen, Events für Launcher und Homepage (E60) |
