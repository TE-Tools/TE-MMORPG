# Server auf Thomas' PC – erreichbar machen (Stand 04.12.2026)

Der Server läuft auf Thomas' PC (`tools/server/server-starten.ps1`). Damit andere spielen können,
muss er **erreichbar** sein – erst im eigenen Netz, dann aus dem Internet.

## Stufe 1: im eigenen Haus (WLAN/Netzwerk)

1. Firewall öffnen (einmalig, Windows fragt nach „Ja“):
   `powershell -File tools\server\firewall-freigeben.ps1`
2. Adresse dieses PCs im Heimnetz (Stand heute): **192.168.0.128** (Kabel) bzw. **192.168.0.42** (WLAN).
   Im Launcher eines anderen PCs: „Server ändern“ → `192.168.0.128:8080`.
3. Damit sich die Adresse nicht ändert: im Router diesem PC „immer dieselbe IP-Adresse“ geben
   (Routermenü, meist unter Heimnetz/Netzwerk → Geräte). Router-Oberfläche: im Browser `http://192.168.0.1`.

## Stufe 2: aus dem Internet

Drei Dinge sind nötig:

1. **Portfreigabe im Router:** von außen TCP-Port 8080 auf 192.168.0.128:8080 weiterleiten.
   Später (Mehrspieler) kommt ein UDP-Port für den Spielserver dazu.
2. **Feste Adresse:** Die Internet-Adresse zu Hause ändert sich meist täglich. Ein kostenloser
   DynDNS-Dienst (viele Router haben das eingebaut) gibt einen festen Namen wie `name.ddns.net`.
   Diese Adresse kommt in `server.txt` neben den Launcher.
3. **Prüfen, ob der Anschluss das kann:** Manche Kabel- und Glasfaseranschlüsse haben keine eigene
   IPv4-Adresse („DS-Lite“). Dann geht eine Portfreigabe von außen **nicht**. Erkennbar daran, dass die
   Internet-Adresse im Router anders ist als die, die eine Webseite wie „Wie ist meine IP“ zeigt.
   Ausweg ohne Kosten: ein kostenloser Tunnel-Dienst, der eine öffentliche Adresse durchreicht
   (Auswahl wird geprüft, wenn es so weit ist – auch für UDP).

**Dafür braucht die KI Thomas' Hilfe:** Router-Modell und Zugang (Thomas klickt, die KI sagt genau, wo).
Wird erst gemacht, wenn das Spiel Mehrspieler kann – vorher reicht Stufe 1 zum Testen.

## Sicherheit

- Von außen erreichbar ist nur Port 8080 (Konten, Neuigkeiten, Spieldateien). Die interne Schnittstelle
  (8081) lauscht nur auf diesem PC selbst.
- Passwörter werden nur als Prüfwert (argon2) gespeichert; Anmeldeversuche sind begrenzt.
- Noch ohne https: siehe `LAUNCHER.md`, „Noch offen“.
- Geheime Schlüssel: `%LocalAppData%\Portalis-Server\server.env` – nie weitergeben.
- Konten und Spielstände: `%LocalAppData%\Portalis-Server\daten` – regelmäßig sichern (kommt als Skript).
