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

## Was der Launcher dem Spiel mitgibt

- Startargumente `-PortalisServer=http://adresse:8080 -PortalisKonto=<Name>`
- Umgebungsvariable `PORTALIS_TOKEN` (Zugangsschlüssel, gilt kurz). **Das Spiel nutzt beides noch nicht** –
  das kommt mit dem Mehrspieler-Schritt.

## Getestet (04.12.2026, PC 2)

Mit einer Test-Fassung (3 Dateien) und dem echten Server auf diesem PC, Fenster automatisch bedient:
Registrieren, Anmelden, Installieren, Starten; Fassung 2 mit geänderter, entfernter und neuer Datei –
nur die geänderte und die neue wurden geladen, die entfernte gelöscht, die unveränderte nicht angefasst;
Neustart meldet automatisch an; Wartung sperrt „Spielen“; Abmelden löscht die gespeicherte Anmeldung.

## Noch offen

1. Server dauerhaft starten, wenn der PC an ist (Autostart), mit festen Schlüsseln (`PORTALIS_JWT_SECRET`, nicht im Repo).
2. Von außen erreichbar: Portfreigabe 8080 im Router und eine kostenlose feste Adresse (DynDNS). Schritt-für-Schritt-Anleitung für Thomas folgt.
3. Downloads laufen noch über http (ohne Verschlüsselung). Die Prüfsummen schützen vor kaputten Dateien, nicht vor Angreifern im selben Netz. Später https.
4. Spiel liest die Anmeldung und verbindet sich mit dem Server (Mehrspieler).
