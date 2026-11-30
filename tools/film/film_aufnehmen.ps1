<#
  Nimmt den 30-Sekunden-Werbefilm auf (Kamerafahrt in Falkenrast, siehe PortalisFilmSubsystem) und baut die Videos.
  Feste Bildrate (-benchmark -fps=30): Jedes Bild ist genau 1/30 s Filmzeit, egal wie schnell der Rechner ist.
  Aufruf: powershell -NoProfile -ExecutionPolicy Bypass -File tools/film/film_aufnehmen.ps1 [-Grafik 3]
  Ergebnis: game/Saved/Film/Portalis_30s_16x9.mp4 und Portalis_30s_9x16.mp4
#>
param([int]$Grafik = 3)
$ErrorActionPreference = 'Stop'
$ue      = & (Join-Path $PSScriptRoot '..\engine-finden.ps1')
$game    = Resolve-Path (Join-Path $PSScriptRoot '..\..\game')
$project = Join-Path $game 'Portalis.uproject'
$film    = Join-Path $game 'Saved\Film'
New-Item -ItemType Directory -Force $film | Out-Null
Get-ChildItem $film -Filter 'frame_*.png' | Remove-Item

& (Join-Path $ue 'UnrealEditor.exe') $project /Game/Portalis/Maps/Falkenrast -game -windowed -ResX=1920 -ResY=1080 -nosplash `
  -PortalisFilm -benchmark -fps=30 -NoVerifyGC "-ExecCmds=scalability $Grafik" | Out-Null
$n = (Get-ChildItem $film -Filter 'frame_*.png').Count
Write-Host "$n Bilder aufgenommen"
python (Join-Path $PSScriptRoot 'film_bauen.py')
