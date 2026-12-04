# Launcher und Server auf Thomas' PC (E60, Stand 04.12.2026)

Ziel: Thomas' PC ist der Server. Mitspieler bekommen nur den **Portalis-Launcher** (eine kleine Datei,
ca. 250 KB). Der Launcher meldet sie an, zeigt Neuigkeiten, lädt das Spiel herunter, hält es aktuell
(nur geänderte Dateien) und startet es.

## Die drei Teile

| Teil | Wo | Was es tut |
|---|---|---|
| Server | `backend/` (Port 8080) | Konten, Neuigkeiten, Spielfassung, Dateien zum Herunterladen (`/launcher/info`, `/news`, `/manifest`, `/files/…`) |
| Freigabe | `tools/release/freigabe.ps1` | packt das Spiel nach `release/current`, legt `content-data` dazu, schreibt `manifest.json` (Größe und Prüfsumme jeder Datei) |
| Launcher | `launcher/` (C#, .NET Framework 4.8 – auf jedem Windows 10/11 vorhanden) | Anmelden/Registrieren, Neuigkeiten, Wartungssperre, Aktualisieren, Spielen |

## Neue Spielfassung freigeben

```
powershell -File tools\release\freigabe.ps1            # packt neu (dauert lange)
powershell -File tools\release\freigabe.ps1 -NurDaten  # nur Inhalte (Quests, Gegenstände …) erneuern
```

Der laufende Server merkt die neue Fassung von selbst. Die vorige liegt als `release/vorher` daneben.
`release/` ist nicht im Repo (zu groß).

## Neuigkeiten und Wartung

In `content-data/launcher/news.json`. Arten: `news`, `patch`, `wartung`, `event`.
Eine Meldung der Art `wartung` mit `"active": true` sperrt im Launcher den Knopf „Spielen“
(der Launcher fragt jede Minute nach).

## Launcher weitergeben

- Datei: `launcher/bin/Release/Portalis-Launcher.exe` (bauen: `dotnet build -c Release` im Ordner `launcher`).
- Daneben eine Datei `server.txt` mit der Serveradresse legen, z. B. `meinname.ddns.net:8080`.
  Ohne die Datei nimmt der Launcher `localhost:8080`; ändern geht auch im Launcher („Server ändern“).
- Das Spiel landet bei Mitspielern in `%LocalAppData%\Portalis\Spiel`, die Einstellungen in `%AppData%\Portalis`.
  Die Anmeldung bleibt gespeichert, verschlüsselt mit dem Windows-Konto (DPAPI).

## Packliste (wichtig beim Packen)

Der Code lädt viele Modelle, Tiere und Effekte per Pfad. Die kennt der Packer nur über die Packliste
`/Game/Portalis/Packen/DA_Packliste` – `freigabe.ps1` erneuert sie vor jedem Packen (`tools/release/dynamische_assets.py`).
Kaputte Animationen ohne Skelett (Barghest MANE/TAIL) bleiben draußen, sonst stürzt das Packen ab.
Neue Pfade im Code werden automatisch erkannt; neue Ordner mit zusammengesetzten Namen in `FOLDERS` eintragen.

## Was der Launcher dem Spiel mitgibt

- Startargumente `-PortalisServer=http://adresse:8080 -PortalisKonto=<Name>`
- Umgebungsvariable `PORTALIS_TOKEN` (Zugangsschlüssel, gilt 15 Minuten).
- Das Spiel (`PortalisOnline`) holt damit die **Charakterliste vom Server**; Anlegen und Löschen laufen über den Server.
  Stufe, Taschen usw. liegen noch auf dem Rechner des Spielers (nächster Schritt).

Getestet 04.12.: Launcher → Anmelden → 3,2 GB installiert → Spiel zeigt Server-Charakter; im gepackten Spiel online angelegt (201) und gelöscht (204).

## Getestet (04.12.2026, PC 2)

Mit einer Test-Fassung (3 Dateien) und dem echten Server auf diesem PC, Fenster automatisch bedient:
Registrieren, Anmelden, Installieren, Starten; Fassung 2 mit geänderter, entfernter und neuer Datei –
nur die geänderte und die neue wurden geladen, die entfernte gelöscht, die unveränderte nicht angefasst;
Neustart meldet automatisch an; Wartung sperrt „Spielen“; Abmelden löscht die gespeicherte Anmeldung.

## Noch offen

1. ~~Server dauerhaft starten~~ – erledigt: `tools/server/server-starten.ps1`, Autostart bei Windows-Anmeldung, eigene Schlüssel, tägliche Sicherung.
2. Von außen erreichbar: Portfreigabe 8080 im Router und eine kostenlose feste Adresse (DynDNS). Schritt-für-Schritt-Anleitung für Thomas folgt.
3. Downloads laufen noch über http (ohne Verschlüsselung). Die Prüfsummen schützen vor kaputten Dateien, nicht vor Angreifern im selben Netz. Später https.
4. Mehrspieler: Spieler sehen sich (Zonenserver, Server-Roadmap Stufe 1, Schritte 3–5).
5. Launcher-Paket zum Weitergeben: `release/Portalis-Launcher.zip` (Launcher, `server.txt`, LIESMICH).
