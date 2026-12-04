<#
  Spielt eine Sicherung der Server-Datenbank zurück (Konten, Charaktere, Inventar).

  ACHTUNG: Der aktuelle Stand wird dabei ersetzt. Er wird vorher NICHT gelöscht, sondern umbenannt
  (daten-vorher-<Zeit>), damit nichts verloren geht.

  Ablauf: Server-Fenster schließen → dieses Skript → Server wieder starten.
  Aufruf:  powershell -File tools\server\sicherung-zurueckspielen.ps1                  (neueste Sicherung)
           powershell -File tools\server\sicherung-zurueckspielen.ps1 -Datei <Pfad>     (bestimmte Sicherung)
#>
param([string]$Datei)
$ErrorActionPreference = 'Stop'
$home_  = Join-Path $env:LOCALAPPDATA 'Portalis-Server'
$daten  = Join-Path $home_ 'daten'
$sich   = Join-Path $home_ 'sicherungen'
if (-not $Datei) {
  $Datei = Get-ChildItem $sich -Filter 'portalis-*.tar.gz' -ErrorAction SilentlyContinue | Sort-Object Name | Select-Object -Last 1 -ExpandProperty FullName
}
if (-not $Datei -or -not (Test-Path $Datei)) { throw "Keine Sicherung gefunden ($sich)." }
if (Get-NetTCPConnection -LocalPort 8080 -State Listen -ErrorAction SilentlyContinue) { throw 'Der Server läuft noch. Bitte erst das Server-Fenster schließen.' }

if (Test-Path $daten) {
  $alt = "$daten-vorher-$(Get-Date -Format 'yyyy-MM-dd_HHmm')"
  Rename-Item $daten (Split-Path $alt -Leaf)
  Write-Host "Bisheriger Stand aufgehoben: $alt"
}
$root = Resolve-Path (Join-Path $PSScriptRoot '..\..')
Push-Location (Join-Path $root 'backend')
try {
  $js = @"
import { PGlite } from '@electric-sql/pglite';
import { readFileSync } from 'node:fs';
const pg = new PGlite(process.argv[2], { loadDataDir: new Blob([readFileSync(process.argv[3])]) });
await pg.waitReady;
const r = await pg.query('SELECT count(*)::int AS n FROM accounts');
console.log('Zurückgespielt: ' + r.rows[0].n + ' Konten');
await pg.close();
"@
  # im backend-Ordner ausführen, damit Node die Datenbank-Bibliothek findet
  $skript = Join-Path (Get-Location) '.zurueck.mjs'
  [IO.File]::WriteAllText($skript, $js)
  try { node $skript $daten $Datei } finally { Remove-Item $skript -ErrorAction SilentlyContinue }
} finally { Pop-Location }
Write-Host "Fertig. Jetzt den Server wieder starten (tools\server\server-starten.ps1)."
