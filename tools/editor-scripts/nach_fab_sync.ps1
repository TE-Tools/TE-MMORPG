<#
  Nach tools/assets/fab-sync.ps1 ausführen: Die gespiegelten Fab-Ordner sind dann wieder im Originalzustand.
  Setzt Nanite für Gebäude an und für Pflanzen aus (gegen „pumpende“ Bäume).
  Aufruf: powershell -NoProfile -ExecutionPolicy Bypass -File tools/editor-scripts/nach_fab_sync.ps1
#>
$ErrorActionPreference = 'Stop'
$ue      = & (Join-Path $PSScriptRoot '..\engine-finden.ps1')
$game    = Resolve-Path (Join-Path $PSScriptRoot '..\..\game')
$project = Join-Path $game 'Portalis.uproject'
$saved   = Join-Path $game 'Saved\Rundgang'
New-Item -ItemType Directory -Force $saved | Out-Null
foreach ($s in 'nanite_aktivieren.py', 'nanite_pflanzen_aus.py') {
  Write-Host "== $s"
  & "$ue\UnrealEditor-Cmd.exe" $project -run=pythonscript "-script=$PSScriptRoot\$s" -unattended -nosplash -nopause *> "$saved\nach_fab_sync_editor.log"
}
Get-Content "$saved\nanite_pflanzen.log" -Encoding UTF8 | Select-Object -Last 1
