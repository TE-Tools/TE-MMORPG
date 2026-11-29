<#
  Baut die Karte „Falkenrast“ komplett neu (Gelände, Wasser, …) und macht danach die Bilder-Tour.
  Aufruf: powershell -NoProfile -ExecutionPolicy Bypass -File tools/editor-scripts/falkenrast_neu_bauen.ps1 [-OhneTour]
#>
param([switch]$OhneTour)
$ErrorActionPreference = 'Stop'
$ue      = 'D:\MMORPG\UnrealEngine\Engine\Binaries\Win64'
$project = 'D:\MMORPG\TE-MMORPG\game\Portalis.uproject'
$saved   = 'D:\MMORPG\TE-MMORPG\game\Saved\Rundgang'
$maps    = 'D:\MMORPG\TE-MMORPG\game\Content\Portalis\Maps'

Remove-Item "$maps\Falkenrast.umap", "$maps\Falkenrast_BuiltData.uasset", "$maps\_Leer.umap" -ErrorAction SilentlyContinue
Remove-Item "D:\MMORPG\TE-MMORPG\game\Content\__ExternalActors__\Portalis\Maps\Falkenrast", "D:\MMORPG\TE-MMORPG\game\Content\__ExternalObjects__\Portalis\Maps\Falkenrast" -Recurse -ErrorAction SilentlyContinue

& "$ue\UnrealEditor-Cmd.exe" $project -run=pythonscript "-script=$PSScriptRoot\welt_falkenrast_bauen.py" -unattended -nosplash -nopause *> "$saved\falkenrast_bauen_editor.log"
Get-Content "$saved\falkenrast_bauen.log" -Encoding UTF8
if (-not (Select-String -Path "$saved\falkenrast_bauen.log" -Pattern 'FERTIG' -Quiet)) { throw 'Bau fehlgeschlagen' }

if (-not $OhneTour) {
  Remove-Item "$saved\Screenshots", "$saved\tour.txt" -Recurse -ErrorAction SilentlyContinue
  & "$ue\UnrealEditor.exe" $project /Game/Portalis/Maps/Falkenrast -game -windowed -ResX=1920 -ResY=1080 -nosplash -PortalisTour "-ExecCmds=scalability 2" | Out-Null
  Get-Content "$saved\tour.txt" -Encoding UTF8 | Select-String 'Bildrate|davon|fertig|WARN'
}
