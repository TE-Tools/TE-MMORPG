<#
  Freigabe einer neuen Spielfassung für den Launcher (E60).

  1. Packt das Spiel (Unreal BuildCookRun, Ziel „Portalis“, Development – Protokolle bleiben an).
  2. Legt content-data daneben (das Spiel liest seine Daten aus <Projektordner>\..\content-data).
  3. Schreibt manifest.json (jede Datei mit Größe und Prüfsumme).
  4. Tauscht release\current gegen die neue Fassung. Die vorige bleibt als release\vorher liegen
     (die davor wird ersetzt – sie lässt sich jederzeit neu bauen).

  Der laufende Server (backend) merkt die neue manifest.json von selbst; die Launcher laden nur geänderte Dateien.

  Aufruf:   powershell -File tools\release\freigabe.ps1            (packen + freigeben, dauert lange)
            powershell -File tools\release\freigabe.ps1 -NurDaten  (nur content-data erneuern, ohne neu zu packen)
            powershell -File tools\release\freigabe.ps1 -NurHochladen  (nur release\current auf den Linux-Server laden)
#>
param([switch]$NurDaten, [switch]$NurHochladen)
$ErrorActionPreference = 'Stop'
$root    = Resolve-Path (Join-Path $PSScriptRoot '..\..')
$project = Join-Path $root 'game\Portalis.uproject'
$release = Join-Path $root 'release'
$neu     = Join-Path $release 'neu'
$current = Join-Path $release 'current'
$vorher  = Join-Path $release 'vorher'
$version = Get-Date -Format 'yyyy.MM.dd-HHmm'
New-Item -ItemType Directory -Force $release | Out-Null
if (Test-Path $neu) { Remove-Item -Recurse -Force $neu }

# Auf den Linux-Server hochladen (WAS-LAEUFT-WO.md vom Server-Stick, Teil 2). Erst in <fassung>.upload, dann umbenennen
# und die Verknüpfung „current“ in einem Schritt umlegen – Spieler sehen nie eine halbe Fassung. Ist der Server nicht
# erreichbar oder fehlt der Schlüssel, bleibt es bei der Freigabe hier auf diesem PC.
function Send-ZumServer {
  $serverIp = if ($env:PORTALIS_SERVER_IP) { $env:PORTALIS_SERVER_IP } else { '192.168.0.200' }
  $schluessel = Join-Path $env:USERPROFILE '.ssh\portalis_deploy'
  if (-not ((Test-Path $schluessel) -and (Test-NetConnection $serverIp -Port 22 -WarningAction SilentlyContinue).TcpTestSucceeded)) {
    Write-Host "Server $serverIp nicht erreichbar oder kein Schlüssel – nur hier freigegeben."
    return
  }
  Write-Host "Lade Fassung $version auf den Server $serverIp hoch …"
  $lokal = (Resolve-Path $current).Path -replace '\\', '/'
  $basis = '/var/lib/portalis/release'
  # sftp übernimmt die Windows-Rechte (nur Eigentümer) – der Dienst „portalis“ muss aber lesen dürfen: danach
  # jeden Ordner auf 755 und jede Datei auf 644 setzen (eine Zeile je Eintrag, läuft in derselben Verbindung)
  $ziel = "$basis/fassungen/$version.upload"
  $wurzel = (Resolve-Path $current).Path
  $rechte = @("chmod 755 `"$ziel`"") + @(Get-ChildItem $wurzel -Recurse | ForEach-Object {
    $rel = $_.FullName.Substring($wurzel.Length).TrimStart('\') -replace '\\', '/'
    if ($_.PSIsContainer) { "chmod 755 `"$ziel/$rel`"" } else { "chmod 644 `"$ziel/$rel`"" }
  })
  $batch = @"
put -r "$lokal" "$ziel"
$($rechte -join "`n")
rename "$ziel" "$basis/fassungen/$version"
-rm "$basis/current.neu"
ln -s "$basis/fassungen/$version" "$basis/current.neu"
rename "$basis/current.neu" "$basis/current"
"@
  $datei = New-TemporaryFile
  Set-Content -Path $datei -Value $batch -Encoding ascii
  sftp -q -b $datei -i $schluessel -o StrictHostKeyChecking=accept-new "portalis-deploy@$serverIp"
  $ok = $LASTEXITCODE -eq 0
  Remove-Item $datei
  if ($ok) { Write-Host "Server: Fassung $version ist aktiv (http://${serverIp}:8080/launcher/info)" }
  else { Write-Warning 'Hochladen auf den Server fehlgeschlagen – die Freigabe hier auf diesem PC gilt trotzdem.' }
}

if ($NurHochladen) {
  $version = (Get-Content (Join-Path $current 'manifest.json') -Raw | ConvertFrom-Json).version
  Send-ZumServer
  return
}

if ($NurDaten) {
  if (-not (Test-Path (Join-Path $current 'Portalis.exe'))) { throw 'Noch keine gepackte Fassung in release\current – erst ohne -NurDaten aufrufen.' }
  Write-Host 'Kopiere bisherige Fassung …'
  robocopy $current $neu /E /NFL /NDL /NJH /NJS /NP | Out-Null
} else {
  $ue  = Split-Path (Split-Path (Split-Path (& (Join-Path $PSScriptRoot '..\engine-finden.ps1'))))
  $uat = Join-Path $ue 'Engine\Build\BatchFiles\RunUAT.bat'
  $maps = 'Falkenrast','Frostkamm','Glutkessel','Gruenschleier','HoheMark','KalteKammer','Zollfeste','Gezeitenbucht' |
          ForEach-Object { "/Game/Portalis/Maps/$_" }
  # Packliste für Assets, die der Code per Pfad lädt (lässt kaputte Animationen aus)
  Write-Host 'Erneuere Packliste (dynamisch geladene Assets) …'
  & (Join-Path $ue 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe') $project -run=pythonscript `
      "-script=$(Join-Path $PSScriptRoot 'dynamische_assets.py')" -unattended -nosplash -nopause *> (Join-Path $root 'game\Saved\Logs\dynamische_assets_editor.log')
  Get-Content (Join-Path $root 'game\Saved\Logs\dynamische_assets.log') -Encoding UTF8 -ErrorAction SilentlyContinue | Select-Object -Last 1
  # Aufteilung in mehrere Pakete (P2-63): große Fremd-Pakete getrennt von den eigenen Inhalten
  Write-Host 'Teile das Spiel in Pakete ein …'
  & (Join-Path $ue 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe') $project -run=pythonscript `
      "-script=$(Join-Path $PSScriptRoot 'pakete_einteilen.py')" -unattended -nosplash -nopause *> (Join-Path $root 'game\Saved\Logs\pakete_einteilen_editor.log')
  if (-not (Select-String -Path (Join-Path $root 'game\Saved\Logs\pakete_einteilen.log') -Pattern 'FERTIG' -Quiet -ErrorAction SilentlyContinue)) {
    throw 'Paket-Einteilung fehlgeschlagen (game\Saved\Logs\pakete_einteilen_editor.log).'
  }
  $archiv = Join-Path $release 'packen'
  if (Test-Path $archiv) { Remove-Item -Recurse -Force $archiv }
  Write-Host "Packe Portalis $version (das dauert) …"
  & $uat BuildCookRun "-project=$project" -noP4 -platform=Win64 -clientconfig=Development `
      -build -cook -stage -pak -archive "-archivedirectory=$archiv" "-map=$($maps -join '+')" `
      -unattended -utf8output -nocompileeditor
  if ($LASTEXITCODE -ne 0) { throw "Packen fehlgeschlagen (Code $LASTEXITCODE). Protokoll: $ue\Engine\Programs\AutomationTool\Saved\Logs" }
  Move-Item (Join-Path $archiv 'Windows') $neu
  Remove-Item -Recurse -Force $archiv
}

Write-Host 'Lege content-data dazu …'
$daten = Join-Path $neu 'content-data'
if (Test-Path $daten) { Remove-Item -Recurse -Force $daten }
robocopy (Join-Path $root 'content-data') $daten /E /NFL /NDL /NJH /NJS /NP /XD launcher | Out-Null
if ($LASTEXITCODE -ge 8) { throw "Kopieren von content-data fehlgeschlagen (robocopy $LASTEXITCODE)" }

# Microsoft-C++-Laufzeit mitliefern: der Launcher installiert sie selbst, wenn sie fehlt oder zu alt ist (UE 5.8 braucht 14.50+)
$ueRoot = Split-Path (Split-Path (Split-Path (& (Join-Path $PSScriptRoot '..\engine-finden.ps1'))))
$redist = Join-Path $ueRoot 'Engine\Extras\Redist\en-us\vc_redist.x64.exe'
if (-not (Test-Path $redist)) { throw "vc_redist.x64.exe nicht gefunden: $redist" }
New-Item -ItemType Directory -Force (Join-Path $neu 'Voraussetzungen') | Out-Null
Copy-Item $redist (Join-Path $neu 'Voraussetzungen\vc_redist.x64.exe') -Force

# Fehlersuch-Dateien (.pdb, ~380 MB) brauchen Spieler nicht – nicht mit ausliefern
Get-ChildItem $neu -Recurse -Filter *.pdb | Remove-Item -Force

& node (Join-Path $PSScriptRoot 'manifest.mjs') $neu $version 'Portalis.exe'
if ($LASTEXITCODE -ne 0) { throw 'manifest.json konnte nicht erstellt werden.' }

if (Test-Path $vorher) { Remove-Item -Recurse -Force $vorher }
$getauscht = $false
if (Test-Path $current) {
  # Der laufende Server hält release\current offen – Umbenennen klappt dann nicht. Dann Inhalt spiegeln.
  try { Rename-Item $current 'vorher' -ErrorAction Stop }
  catch {
    Write-Host 'release\current ist in Benutzung – spiegle den Inhalt statt umzubenennen …'
    robocopy $current $vorher /E /NFL /NDL /NJH /NJS /NP | Out-Null
    robocopy $neu $current /MIR /NFL /NDL /NJH /NJS /NP | Out-Null
    if ($LASTEXITCODE -ge 8) { throw "Spiegeln nach release\current fehlgeschlagen (robocopy $LASTEXITCODE)" }
    Remove-Item -Recurse -Force $neu
    $getauscht = $true
  }
}
if (-not $getauscht) { Rename-Item $neu 'current' }
Write-Host "Freigegeben: Fassung $version in $current"
Send-ZumServer
