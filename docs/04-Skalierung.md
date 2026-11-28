# 4. Skalierungskonzept bis 10.000 Spieler

## Kurz gesagt

Wir bauen **keinen** riesigen Server für alle, sondern **viele kleine** Zonenserver, die eine
zentrale Weltverwaltung verteilt. Wachsen heißt dann: mehr Servermaschinen mieten und mehr
Zonenserver starten. Der Programmcode bleibt gleich.

> 10.000 Spieler sind ein **Ziel der Architektur**, keine nachgewiesene Leistung. Jede
> Ausbaustufe wird mit Lasttests gemessen. Alle Zahlen unten sind **Annahmen**, die wir durch
> Messungen ersetzen.

## Die vier Hebel

### 1. Zonen
Die Welt ist in Gebiete geteilt (Stadt, Wald, Gebirge …). Jedes Gebiet ist eine eigene Unreal-Karte
und läuft in einem eigenen Zonenserver-Prozess. Übergänge laufen über Portale, Pässe oder Tore.

### 2. Ebenen (Layering)
Ist ein Gebiet voll (Annahme: ab etwa 100 Spielern), startet die Weltverwaltung eine zweite Kopie
desselben Gebiets. Neue Spieler kommen in die leerere Ebene. **Gruppen und Gildenmitglieder
bleiben dabei zusammen.** Leeren sich Ebenen, werden ihre Spieler beim nächsten Zonenwechsel
zusammengeführt.

### 3. Instanzen
Jeder Besuch in einem Dungeon oder Raid ist ein eigener Zonenserver-Prozess, nur für diese Gruppe.
Der Prozess wird beendet, wenn der Besuch vorbei ist oder niemand mehr aktiv ist.

### 4. Backend in mehreren Kopien
Das Backend hält nichts im Arbeitsspeicher, was nicht verloren gehen darf. Deshalb können mehrere
Kopien hinter einem Lastverteiler laufen. Chatnachrichten zwischen den Kopien verteilt Valkey.

## Grobe Hochrechnung für 10.000 Spieler (Annahmen!)

| Bereich | Annahme | Ergebnis |
|---|---|---|
| Spieler in der offenen Welt | 60 % = 6.000 | bei etwa 100 je Ebene **rund 60 Prozesse** |
| Spieler in Dungeons | 25 % = 2.500 | bei 5 je Gruppe **rund 500 Prozesse** |
| Spieler in Raids | 10 % = 1.000 | bei etwa 25 je Raid **rund 40 Prozesse** |
| Städte/Sonstiges | 5 % | in den Zeilen oben enthalten |

Das sind rund 600 Zonenserver-Prozesse. Braucht ein kleiner Dungeon-Prozess 0,5 bis 1 GB
Arbeitsspeicher (**das müssen wir messen**), kommen mehrere Hundert GB RAM zusammen, verteilt auf
grob 10 bis 30 gemietete Server. **Die Dungeon-Instanzen sind der größte Kostenfaktor.** Diese
Gegenmaßnahmen messen wir und entscheiden dann:
- Dungeon-Karten schlank halten (der Server lädt keine Grafik, nur Kollision und Logik).
- Mehrere kleine Instanzen in einem Prozess. Das ist in Unreal nicht von Haus aus vorgesehen und
  aufwendig, deshalb nur, wenn die Messungen es erzwingen.
- Prozesse vorgewärmt bereithalten, damit ein Dungeon schnell startet.

## Netzwerklast im Zonenserver begrenzen

- **Relevanz:** Jeder Spieler bekommt nur Daten über Dinge in seiner Nähe. Unreal bietet dafür
  die Net Cull Distance und den Replication Graph bzw. das neuere System „Iris“. Wie ausgereift
  Iris in der gewählten Engine-Version ist, prüfen wir.
- **Takt:** Der Server rechnet 20 bis 30 Mal pro Sekunde, nicht 60 Mal oder öfter.
- **Tab-Targeting statt Physikkampf:** Treffer werden nach Regeln berechnet, nicht über
  Kollisionen von Geschossen.
- **Gegner-KI ist nur dort aktiv, wo Spieler sind.**
- **Raids mit 40 Spielern** sind für Unreal machbar, aber der anspruchsvollste Fall (viele
  Effekte und Fähigkeiten gleichzeitig). Dafür gibt es schon in Phase 4 einen eigenen Lasttest.

## Datenbank

- 10.000 Spieler erzeugen geschätzt einige Hundert Schreibvorgänge pro Sekunde. Das schafft
  **ein** gut eingerichteter PostgreSQL-Server.
- Ausgebaut wird in dieser Reihenfolge und nur, wenn Messungen es verlangen: bessere Indizes,
  dann eine Lese-Kopie (Replica) für Auswertungen, dann große Protokolltabellen nach Monaten
  aufteilen. Daten auf mehrere Datenbanken verteilen wir erst ganz zuletzt.
- **Sicherung:** Die Änderungsprotokolle werden laufend gesichert (WAL-Archivierung, z. B. mit
  pgBackRest), dazu kommt jede Nacht eine Vollsicherung an einem zweiten Ort. Die Wiederherstellung
  **proben** wir regelmäßig, statt nur anzunehmen, dass sie klappt.

## Burgschlachten – der schwerste Fall

Bei einer Burgschlacht kämpfen viele Spieler auf engem Raum, mit vielen Fähigkeiten gleichzeitig.
Für einen einzelnen Zonenserver ist das die größte Last im ganzen Spiel. Deshalb:
- Burgschlachten laufen als **eigene Instanz zu einem festen Termin** (Herausforderung → Termin →
  Schlacht), nicht spontan in der offenen Welt.
- Es gibt eine **Obergrenze** je Seite, die wir durch Lasttests festlegen (Start z. B. 40 gegen 40,
  dann schrittweise mehr, wenn die Messungen es erlauben).
- Effekte, die nur gut aussehen, werden in großen Schlachten auf dem Client vereinfacht; der Server
  rechnet nur, was für die Regeln zählt.

## Ausfallsicherheit

| Was fällt aus | Folge | Gegenmaßnahme |
|---|---|---|
| Ein Zonenserver | Spieler dieser Zone werden getrennt und verlieren höchstens Sekunden | Weltverwaltung startet neu, Spieler kehren an die zuletzt gespeicherte Position zurück |
| Eine Servermaschine | Mehrere Zonen betroffen | Weltverwaltung startet die Zonen auf anderen Maschinen |
| Eine Kopie des Backends | keine Folge | Lastverteiler schickt die Anfragen an andere Kopien |
| Valkey | kurzer Ausfall von Chat und Login | Neustart; nichts Dauerhaftes betroffen |
| PostgreSQL | Spiel steht | Sicherung und Ersatz-Server (Replica); Zonenserver halten Speichervorgänge kurz zurück |

## Schutz vor Manipulation

- Der Server entscheidet alles Wichtige: Schaden, Beute, Bewegung (Unreal prüft Bewegungen auf
  dem Server), Questfortschritt und Handel.
- Plausibilitätsprüfungen erkennen zu schnelle Bewegung, unmögliche Abfolgen von Fähigkeiten und
  verdächtige Goldmengen. Sie schreiben ins Protokoll und geben den Spielleitern einen Hinweis.
- Eindeutige Gegenstands-IDs und die Buchführung sorgen dafür, dass verdoppelte Gegenstände auffallen.
- Das Backend begrenzt die Zahl der Anfragen (Rate Limits). Einmal-Tickets gelten nur 60 Sekunden.
- Die internen Schnittstellen sind aus dem Internet nicht erreichbar.
- Gegen Überlastungsangriffe (DDoS) wählen wir Hoster mit eingebautem Schutz.

## Lasttests – so belegen wir jede Stufe

Ein **Test-Bot** ist ein Client ohne Grafik. Er loggt sich ein, läuft herum, greift Gegner an,
chattet und wechselt die Zone. Wir starten viele davon und messen.

| Stufe | Ziel | Erfolgreich, wenn … |
|---|---|---|
| 20 | MVP | 2 Stunden stabil, keine Datenfehler |
| 100 | ein Zonenserver voll | Takt des Servers bleibt über 20/s, Verzögerung unter 150 ms |
| 500 | mehrere Zonen, Ebenen und Instanzen | Zonenwechsel unter 10 s, Antwort des Backends unter 200 ms |
| 1.000 | mehrere Maschinen | der Ausfall einer Maschine wird automatisch aufgefangen |
| 2.500 / 5.000 / 10.000 | Ausbau | jeweils neue Messung, Engpässe beheben, dann nächste Stufe |

Die Ergebnisse halten wir in `docs/betrieb/lasttests/` fest, mit Datum, Aufbau und Messwerten.
Eine Stufe gilt erst als erreicht, wenn es dafür ein Messprotokoll gibt.
