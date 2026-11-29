<#
  Nach tools/assets/fab-sync.ps1 ausführen: Die gespiegelten Fab-Ordner sind dann wieder im Originalzustand.
  Setzt Nanite für Gebäude an und für Pflanzen aus (gegen „pumpende“ Bäume).
  Aufruf: powershell -NoProfile -ExecutionPolicy Bypass -File tools/editor-scripts/nach_fab_sync.ps1
#>
$ErrorActionPreference = 'Stop'
$ue      = 'D:\MMORPG\UnrealEngine\Engine\Binaries\Win64'
$project = 'D:\MMORPG\TE-MMORPG\game\Portalis.uproject'
$saved   = 'D:\MMORPG\TE-MMORPG\game\Saved\Rundgang'
foreach ($s in 'nanite_aktivieren.py', 'nanite_pflanzen_aus.py') {
  Write-Host "== $s"
  & "$ue\UnrealEditor-Cmd.exe" $project -run=pythonscript "-script=$PSScriptRoot\$s" -unattended -nosplash -nopause *> "$saved\nach_fab_sync_editor.log"
}
Get-Content "$saved\nanite_pflanzen.log" -Encoding UTF8 | Select-Object -Last 1
