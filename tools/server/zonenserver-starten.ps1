<#
  Startet die Gebiets-Server (Zonenserver, E69) auf diesem PC – dort spielen alle zusammen.

  Jedes Gebiet (Karte) ist ein eigenes Programm: die Unreal Engine im Server-Betrieb, ohne Fenster.
  Es meldet sich beim Portalis-Server an (der muss laufen: server-starten.ps1). Spieler, die im Launcher auf
  „Spielen“ drücken, landen automatisch auf dem Server ihres Gebiets. Läuft für ein Gebiet keiner,
  spielt man dort allein wie bisher.

  Jedes Gebiet braucht etwa 2–3 GB Arbeitsspeicher. Darum startet standardmäßig nur Falkenrast.

  Aufruf:
    powershell -File tools\server\zonenserver-starten.ps1                               Falkenrast starten
    powershell -File tools\server\zonenserver-starten.ps1 -Karten Falkenrast,Glutkessel mehrere Gebiete
    powershell -File tools\server\zonenserver-starten.ps1 -Autostart                    zusätzlich bei jeder Windows-Anmeldung
    powershell -File tools\server\zonenserver-starten.ps1 -AutostartAus                 Autostart entfernen
    powershell -File tools\server\zonenserver-starten.ps1 -Stopp                        alle Gebiets-Server beenden

  Ports: 7777, 7778, … (UDP) – in der Firewall freigeben mit firewall-freigeben.ps1, im Router weiterleiten (SERVER-VON-AUSSEN.md).
  Protokolle: %LocalAppData%\Portalis-Server\protokolle\gebiet-<Karte>.log
#>
param(
  [string[]]$Karten = @('Falkenrast'),
  [switch]$Autostart, [switch]$AutostartAus, [switch]$Stopp,
  [string]$Engine = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe',
  # Interne Schnittstelle des Portalis-Servers. Linux-Server im Heimnetz: -Backend http://192.168.0.200:8081
  # (Schlüssel vorher mit tools\server\serverschluessel-holen.ps1 übernehmen)
  [string]$Backend = $(if ($env:PORTALIS_INTERN) { $env:PORTALIS_INTERN } else { 'http://127.0.0.1:8081' })
)
$ErrorActionPreference = 'Stop'
$root    = Resolve-Path (Join-Path $PSScriptRoot '..\..')
$project = Join-Path $root 'game\Portalis.uproject'
$home_   = Join-Path $env:LOCALAPPDATA 'Portalis-Server'
$envFile = Join-Path $home_ 'server.env'
$logs    = Join-Path $home_ 'protokolle'
$task    = 'Portalis-Gebiete'
New-Item -ItemType Directory -Force $home_, $logs | Out-Null
# Mehrere Karten auch als „Falkenrast,Glutkessel“ in einem Wort (Aufgabenplanung)
$Karten = @($Karten | ForEach-Object { $_ -split ',' } | ForEach-Object { $_.Trim() } | Where-Object { $_ })

function Get-Gebiete {
  Get-CimInstance Win32_Process -Filter "Name = 'UnrealEditor.exe'" |
    Where-Object { $_.CommandLine -like '*-PortalisZone=*' }
}

if ($Stopp) {
  $g = @(Get-Gebiete)
  foreach ($p in $g) { Stop-Process -Id $p.ProcessId -Force -ErrorAction SilentlyContinue }
  Write-Host "$($g.Count) Gebiets-Server beendet."
  return
}
if ($AutostartAus) {
  Unregister-ScheduledTask -TaskName $task -Confirm:$false -ErrorAction SilentlyContinue
  Write-Host 'Autostart der Gebiete entfernt.'
  return
}
if ($Autostart) {
  $action  = New-ScheduledTaskAction -Execute 'powershell.exe' `
             -Argument "-NoProfile -ExecutionPolicy Bypass -WindowStyle Minimized -File `"$PSCommandPath`" -Karten $($Karten -join ',') -Backend $Backend"
  $trigger = New-ScheduledTaskTrigger -AtLogOn -User $env:USERNAME
  $trigger.Delay = 'PT1M'   # eine Minute nach der Anmeldung: der Portalis-Server soll zuerst laufen
  $set     = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit 0
  Register-ScheduledTask -TaskName $task -Action $action -Trigger $trigger -Settings $set -Force | Out-Null
  Write-Host "Autostart eingerichtet: $($Karten -join ', ') starten bei jeder Anmeldung an Windows."
}

# Adresse, unter der Spieler diese Gebiete erreichen: Läuft der Portalis-Server auf diesem PC, reicht * (= seine Adresse).
# Läuft er woanders (Linux-Server), die Heimnetz-Adresse dieses PCs auf dem Weg zum Server melden.
$backendHost = ([Uri]$Backend).Host
$adresse = '*'
if ($backendHost -notin @('127.0.0.1', 'localhost')) {
  $adresse = (Find-NetRoute -RemoteIPAddress $backendHost -ErrorAction Stop | Where-Object IPAddress | Select-Object -First 1).IPAddress
  if (-not $adresse) { throw "Keine Netzwerk-Verbindung zu $backendHost gefunden." }
}

if (-not (Test-Path $Engine)) { throw "Unreal Engine nicht gefunden: $Engine" }
if (-not (Test-Path $envFile)) { throw 'Zuerst den Portalis-Server einmal starten (server-starten.ps1) – er legt die Schlüssel an.' }
foreach ($line in Get-Content $envFile) {
  if ($line -match '^\s*(PORTALIS_SERVER_KEY)=(.*)$') { $env:PORTALIS_SERVER_KEY = $Matches[2].Trim() }
}

# Jede Karte bekommt einen festen Port (Reihenfolge der Liste)
$plan = @{}
for ($i = 0; $i -lt $Karten.Count; $i++) { $plan[$Karten[$i]] = 7777 + $i }

function Start-Gebiet([string]$Karte, [int]$Port) {
  $zone = $Karte.ToLower()
  $log  = Join-Path $logs "gebiet-$Karte.log"
  $args_ = @(
    "`"$project`"",
    "/Game/Portalis/Maps/$Karte`?game=/Game/Blueprints/GM_Sandbox.GM_Sandbox_C",
    '-server', '-nosteam', '-unattended', '-nosplash', "-port=$Port",
    "-PortalisZone=$zone", "-PortalisAdresse=$adresse", "-PortalisIntern=$Backend",
    "`"-abslog=$log`""
  )
  $p = Start-Process -FilePath $Engine -ArgumentList $args_ -WindowStyle Hidden -PassThru
  Write-Host "$(Get-Date -Format 'HH:mm:ss') Gebiet $Karte gestartet (Port $Port, Protokoll $log)"
  return $p
}

$laufend = @{}
foreach ($k in $Karten) {
  $schon = Get-Gebiete | Where-Object { $_.CommandLine -like "*-PortalisZone=$($k.ToLower()) *" -or $_.CommandLine -like "*-PortalisZone=$($k.ToLower())" }
  if ($schon) { Write-Host "Gebiet $k läuft schon."; $laufend[$k] = Get-Process -Id @($schon)[0].ProcessId; continue }
  $laufend[$k] = Start-Gebiet $k $plan[$k]
}
Write-Host "Backend: $Backend - Spieler erreichen die Gebiete unter $adresse"
Write-Host 'Gebiets-Server laufen. Dieses Fenster offen lassen – es startet abgestürzte Gebiete neu.'
Write-Host 'Beenden: Fenster schließen und  powershell -File tools\server\zonenserver-starten.ps1 -Stopp'
while ($true) {
  Start-Sleep 15
  foreach ($k in $Karten) {
    if ($laufend[$k].HasExited) {
      Write-Host "$(Get-Date -Format 'HH:mm:ss') Gebiet $k ist beendet (Code $($laufend[$k].ExitCode)) – starte neu."
      $laufend[$k] = Start-Gebiet $k $plan[$k]
    }
  }
}
