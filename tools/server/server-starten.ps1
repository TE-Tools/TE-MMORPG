<#
  Startet den Portalis-Server auf diesem PC (E60: Thomas' PC ist der Server).

  - Geheime Schlüssel: werden beim ersten Start zufällig erzeugt und in
    %LocalAppData%\Portalis-Server\server.env gespeichert (NICHT im Repo, nicht weitergeben).
  - Konten und Spielstände: %LocalAppData%\Portalis-Server\daten (getrennt von den Testdaten der Entwicklung).
  - Protokolle: %LocalAppData%\Portalis-Server\protokolle\server-<Datum>.log
  - Stürzt der Server ab, startet er nach 10 Sekunden neu.

  Aufruf:
    powershell -File tools\server\server-starten.ps1               Server starten (Fenster offen lassen)
    powershell -File tools\server\server-starten.ps1 -Autostart    zusätzlich: bei jeder Windows-Anmeldung automatisch starten
    powershell -File tools\server\server-starten.ps1 -AutostartAus Autostart wieder entfernen
#>
param([switch]$Autostart, [switch]$AutostartAus)
$ErrorActionPreference = 'Stop'
$root    = Resolve-Path (Join-Path $PSScriptRoot '..\..')
$backend = Join-Path $root 'backend'
$home_   = Join-Path $env:LOCALAPPDATA 'Portalis-Server'
$envFile = Join-Path $home_ 'server.env'
$logs    = Join-Path $home_ 'protokolle'
$task    = 'Portalis-Server'
New-Item -ItemType Directory -Force $home_, $logs | Out-Null

if ($AutostartAus) {
  Unregister-ScheduledTask -TaskName $task -Confirm:$false -ErrorAction SilentlyContinue
  Write-Host 'Autostart entfernt.'
  return
}
if ($Autostart) {
  $action  = New-ScheduledTaskAction -Execute 'powershell.exe' `
             -Argument "-NoProfile -ExecutionPolicy Bypass -WindowStyle Minimized -File `"$PSCommandPath`""
  $trigger = New-ScheduledTaskTrigger -AtLogOn -User $env:USERNAME
  $set     = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit 0
  Register-ScheduledTask -TaskName $task -Action $action -Trigger $trigger -Settings $set -Force | Out-Null
  Write-Host 'Autostart eingerichtet: der Server startet bei jeder Anmeldung an Windows.'
}

# Geheime Schlüssel einmalig erzeugen
if (-not (Test-Path $envFile)) {
  $rng = [System.Security.Cryptography.RandomNumberGenerator]::Create()
  $hex = { $b = New-Object byte[] 48; $rng.GetBytes($b); ($b | ForEach-Object { $_.ToString('x2') }) -join '' }
  @(
    '# Portalis-Server: geheime Schlüssel. Nicht weitergeben, nicht ins Repo.',
    "PORTALIS_JWT_SECRET=$(& $hex)",
    "PORTALIS_SERVER_KEY=$(& $hex)"
  ) | Set-Content -Path $envFile -Encoding UTF8
  Write-Host "Neue geheime Schlüssel angelegt: $envFile"
}
foreach ($line in Get-Content $envFile) {
  if ($line -match '^\s*([A-Z_]+)=(.*)$') { Set-Item "env:$($Matches[1])" $Matches[2].Trim() }
}
$env:NODE_ENV = 'production'
if (-not $env:PORTALIS_DATA_DIR) { $env:PORTALIS_DATA_DIR = Join-Path $home_ 'daten' }

if (-not (Test-Path (Join-Path $backend 'node_modules'))) {
  Write-Host 'Installiere Server-Bausteine (einmalig) …'
  Push-Location $backend; npm install --no-audit --no-fund; Pop-Location
}

Write-Host 'Portalis-Server läuft. Dieses Fenster offen lassen (schließen = Server aus).'
while ($true) {
  $log = Join-Path $logs ("server-{0}.log" -f (Get-Date -Format 'yyyy-MM-dd'))
  Push-Location $backend
  try { & npx tsx src/main.ts 2>&1 | Tee-Object -FilePath $log -Append } finally { Pop-Location }
  Write-Host "$(Get-Date -Format 'HH:mm:ss') Server beendet (Code $LASTEXITCODE) – Neustart in 10 Sekunden. Strg+C zum Beenden."
  Start-Sleep 10
}
