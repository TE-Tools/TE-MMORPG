<#
  Holt den Zonenserver-Schlüssel (PORTALIS_SERVER_KEY) vom Linux-Server und trägt ihn in
  %LocalAppData%\Portalis-Server\server.env ein – ohne ihn anzuzeigen. Danach können die Gebiets-Server auf diesem
  PC sich beim Linux-Server anmelden:  zonenserver-starten.ps1 -Backend http://192.168.0.200:8081

  Aufruf (in einem eigenen PowerShell-Fenster, fragt einmal nach Thomas' Server-Passwort für sudo):
    powershell -File tools\server\serverschluessel-holen.ps1
  Voraussetzung: Schlüssel ~/.ssh/portalis_admin, Eintrag „Host portalis“ in ~/.ssh/config (siehe WAS-LAEUFT-WO.md).
#>
param([string]$Ziel = 'portalis')
$ErrorActionPreference = 'Stop'
$home_ = Join-Path $env:LOCALAPPDATA 'Portalis-Server'
$f = Join-Path $home_ 'server.env'
New-Item -ItemType Directory -Force $home_ | Out-Null

Write-Host 'Verbinde mit dem Server … (gleich wird das Server-Passwort für sudo abgefragt)'
$zeilen = ssh -t $Ziel "sudo grep '^PORTALIS_SERVER_KEY=' /etc/portalis/server.env"
$neu = @($zeilen | Where-Object { $_ -match '^PORTALIS_SERVER_KEY=\S{32,}' } | ForEach-Object { $_.Trim() })
if ($neu.Count -ne 1) { throw 'Schlüssel nicht erhalten (Passwort falsch oder Server nicht erreichbar?). server.env bleibt unverändert.' }

$alt = if (Test-Path $f) { @(Get-Content $f | Where-Object { $_ -notmatch '^PORTALIS_SERVER_KEY=' }) } else { @() }
if (Test-Path $f) { Copy-Item $f "$f.vorher" -Force }   # vorige Fassung bleibt als server.env.vorher liegen
@($alt) + $neu | Set-Content $f -Encoding UTF8
Write-Host "Fertig: Schlüssel vom Server in $f übernommen (vorige Datei: server.env.vorher)."
