<#
  Baut den Dungeon „Die Zollfeste“ (Hohe Mark, St. 14, P2-44). Braucht die Materialien der Hohen Mark
  (hohemark_bauen.ps1 einmal ausgeführt) und die Grünschleier-/Glutkessel-/Frost-Materialien (Holz, Basalt, Frostfels).
  Aufruf: powershell -NoProfile -ExecutionPolicy Bypass -File tools/editor-scripts/zollfeste_bauen.ps1 [-OhneTour]
#>
param([switch]$OhneTour)
$ErrorActionPreference = 'Stop'
$ue      = & (Join-Path $PSScriptRoot '..\engine-finden.ps1')
$game    = Resolve-Path (Join-Path $PSScriptRoot '..\..\game')
$project = Join-Path $game 'Portalis.uproject'
$saved   = Join-Path $game 'Saved\Rundgang'
New-Item -ItemType Directory -Force $saved | Out-Null
foreach ($s in 'material_hohemark_bauen', 'welt_zollfeste_bauen') {
  & "$ue\UnrealEditor-Cmd.exe" $project -run=pythonscript "-script=$PSScriptRoot\$s.py" -unattended -nosplash -nopause *> "$saved\${s}_editor.log"
}
Get-Content "$saved\zollfeste_bauen.log" -Encoding UTF8
if (-not (Select-String -Path "$saved\zollfeste_bauen.log" -Pattern 'FERTIG' -Quiet)) { throw 'Bau fehlgeschlagen' }
if (-not $OhneTour) {
  Remove-Item "$saved\Screenshots\Z*" -ErrorAction SilentlyContinue
  & "$ue\UnrealEditor.exe" $project /Game/Portalis/Maps/Zollfeste -game -windowed -ResX=1920 -ResY=1080 -nosplash -PortalisTour -PortalisTourNur=Z "-ExecCmds=scalability 2" | Out-Null
  Get-Content "$saved\tour.txt" -Encoding UTF8 | Select-String 'Bildrate|fertig|WARN'
}
