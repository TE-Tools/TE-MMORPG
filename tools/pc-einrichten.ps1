<#
  Richtet einen weiteren Rechner (z. B. PC 2) vom frischen Git-Klon bis zum laufenden Spiel ein.
  Jeder Schritt prüft zuerst, ob er nötig ist; bei fehlenden Voraussetzungen bricht das Skript mit einer klaren Meldung ab.
  Anleitung und Download-Liste: docs/EINRICHTUNG-PC2.md

  Aufruf:  powershell -NoProfile -ExecutionPolicy Bypass -File tools/pc-einrichten.ps1 [-NurPruefen] [-OhneWelt]
#>
param([switch]$NurPruefen, [switch]$OhneWelt)
$ErrorActionPreference = 'Stop'
$repo    = Resolve-Path (Join-Path $PSScriptRoot '..')
$game    = Join-Path $repo 'game'
$project = Join-Path $game 'Portalis.uproject'
$saved   = Join-Path $game 'Saved\Rundgang'
New-Item -ItemType Directory -Force $saved | Out-Null
$fehler = @()

function Schritt($text) { Write-Host ''; Write-Host "== $text" -ForegroundColor Cyan }

Schritt '1. Voraussetzungen'
try { $ue = & (Join-Path $PSScriptRoot 'engine-finden.ps1'); Write-Host "Unreal Engine: $ue" } catch { $fehler += 'Unreal Engine 5.8 fehlt (Epic Games Launcher → Unreal Engine → Bibliothek → 5.8 installieren).' }
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = if (Test-Path $vswhere) { & $vswhere -latest -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath } else { $null }
if ($vs) { Write-Host "Visual Studio (C++): $vs" } else { $fehler += 'Visual Studio mit C++ fehlt (siehe docs/EINRICHTUNG-PC2.md, Abschnitt 2).' }
if (Get-Command git-lfs -ErrorAction SilentlyContinue) { Write-Host 'Git LFS: vorhanden' } else { $fehler += 'Git LFS fehlt (https://git-lfs.com, danach: git lfs install).' }
$pil = & python -c "import PIL; print(PIL.__version__)" 2>$null
if ($pil) { Write-Host "Python + Pillow: $pil" } else { $fehler += 'Python-Paket Pillow fehlt (python -m pip install pillow).' }
if ($fehler) { $fehler | ForEach-Object { Write-Warning $_ }; throw 'Bitte zuerst die fehlenden Programme installieren.' }
if ($NurPruefen) { Write-Host 'Alle Voraussetzungen vorhanden.'; return }

Schritt '2. Große Dateien aus Git LFS holen'
git -C $repo lfs pull

Schritt '3. Bodentexturen von Poly Haven (CC0)'
python (Join-Path $PSScriptRoot 'assets\polyhaven_laden.py')

Schritt '4. Spiel-Code bauen (dauert beim ersten Mal 5–15 Minuten)'
$build = Join-Path (Split-Path (Split-Path $ue)) 'Build\BatchFiles\Build.bat'
& $build PortalisEditor Win64 Development "-Project=$project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw 'Bau fehlgeschlagen – Ausgabe oben prüfen.' }

Schritt '5. Fab-Pakete übernehmen'
$sync = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'assets\fab-sync.ps1') 2>&1
$sync | ForEach-Object { Write-Host $_ }
if ($sync -match 'Fehlt:') { throw 'Es fehlen Fab-Pakete – in docs/EINRICHTUNG-PC2.md, Abschnitt 4, stehen alle mit Link. Danach dieses Skript erneut starten.' }
& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'editor-scripts\nach_fab_sync.ps1')

if (-not $OhneWelt) {
  Schritt '6. Karten und Bodenmaterial erzeugen'
  foreach ($s in 'rundgang_bauen.py', 'material_boden_bauen.py') {
    Write-Host "  $s"
    & (Join-Path $ue 'UnrealEditor-Cmd.exe') $project -run=pythonscript "-script=$(Join-Path $PSScriptRoot "editor-scripts\$s")" -unattended -nosplash -nopause *> (Join-Path $saved "einrichten_$s.log")
  }
  & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'editor-scripts\falkenrast_neu_bauen.ps1') -OhneTour

  Schritt '7. Probestart mit Kampf-Bild'
  Remove-Item (Join-Path $saved 'tour.txt') -ErrorAction SilentlyContinue
  & (Join-Path $ue 'UnrealEditor.exe') $project /Game/Portalis/Maps/Falkenrast -game -windowed -ResX=1920 -ResY=1080 -nosplash -PortalisTour -PortalisTourNur=19 "-ExecCmds=scalability 2" | Out-Null
  Get-Content (Join-Path $saved 'tour.txt') -Encoding UTF8
  Write-Host "Bild: $(Join-Path $saved 'Screenshots\19_kampf.png')"
}
Write-Host ''
Write-Host 'Einrichtung fertig.' -ForegroundColor Green
