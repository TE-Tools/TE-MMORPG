# Kreaturen und Gegner – lebendiges Verhalten

> Wunsch Thomas (28.11.2026): Monster sollen nicht immer dieselben Wege gehen. Sie haben einen
> festen Ort, an dem sie erscheinen, laufen dann aber frei in einem Umkreis von etwa
> **100–150 Metern** herum, damit es **nicht gescriptet** aussieht. Das gilt für die offene Welt
> und für Dungeons.

## Grundidee

Jede Kreatur hat ein **Zuhause** (Erscheinungsort) und einen **Streifradius**. Innerhalb dieses
Kreises entscheidet sie selbst, was sie als Nächstes tut. Es gibt also keine festen Wege, die
sich ständig wiederholen.

## Verhalten

| Baustein | Beispiel |
|---|---|
| **Frei umherstreifen** | Sucht sich zufällig ein erreichbares Ziel im Radius (Standard 100–150 m), geht dorthin, bleibt eine zufällige Zeit, sucht ein neues Ziel. Geschwindigkeit und Pausen schwanken leicht. |
| **Tätigkeiten** | Grasen, schnüffeln, sitzen, schlafen, Wache stehen, trinken am Wasser, sich umsehen. Welche Tätigkeiten es gibt, hängt von der Art ab. |
| **Rudel und Gruppen** | Wölfe ziehen als Rudel mit einem Leittier, die anderen folgen locker versetzt. Banditen sitzen am Lagerfeuer und gehen zu zweit Streife. |
| **Charakter der Art** | **scheu** (flieht, wenn Spieler nahe kommen), **neutral** (greift nur an, wenn angegriffen), **revierhaft** (warnt erst, greift dann an), **aggressiv**. |
| **Tageszeit und Wetter** | Wölfe sind nachts aktiver; bei Regen suchen manche Tiere Schutz unter Bäumen; Untote erscheinen nur nachts. Das nutzt das Wettersystem. |
| **Rückkehr („Leine“)** | Wird eine Kreatur zu weit von ihrem Zuhause weggelockt, gibt sie auf, läuft zurück und heilt sich. So kann man Gegner nicht quer durch die Welt ziehen. |

## Dungeons

Auch in Dungeons streifen Gegner frei umher, aber mit **kleinerem Radius**, den der Dungeon für
jede Gruppe einzeln festlegt. Grund: Eine Gruppe muss planen können, welche Gegner sie angreift.
Ziehen zufällig immer wieder Gegner in einen laufenden Kampf, fühlt sich das unfair an. Deshalb
gibt es in Dungeons zusätzlich ein paar **Wanderer**, die bewusst größere Runden laufen und für die
Gruppe eine Herausforderung sind.

## Als Daten beschrieben

Jeder Erscheinungsort steht in `content-data/` (Zone, Position, Art, Anzahl, Radius,
Verhaltensprofil, Tageszeit). Die KI-Logik selbst ist allgemein in C++ (StateTree/Behavior Tree
von Unreal) und für alle Arten gleich; die Arten unterscheiden sich nur durch ihre Daten.

## Leistung (wichtig für viele Spieler)

- Kreaturen **ohne Spieler in der Nähe** schlafen ein und rechnen nichts. Kommt ein Spieler in die
  Nähe, wachen sie an einer plausiblen Stelle in ihrem Radius auf.
- Die Entscheidungen werden nur in Abständen getroffen (z. B. alle paar Sekunden), nicht in jedem
  Takt des Servers.
- Der Server schickt den Clients nur das Ziel und die Bewegung. Die flüssige Animation rechnet
  der Client selbst.
