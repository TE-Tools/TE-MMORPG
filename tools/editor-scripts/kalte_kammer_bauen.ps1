<#
  Baut die erste Instanz „Die Kalte Kammer“ (Prolog-Dungeon der Rhimen). Braucht die Frost-Materialien –
  deshalb vorher einmal frostkamm_bauen.ps1 (oder es läuft hier mit, wenn -MitMaterial angegeben ist).
  Hinein: im Frostkamm in die Eingeschlossene Pforte laufen (oder Konsole: open KalteKammer).
  Aufruf: powershell -NoProfile -ExecutionPolicy Bypass -File tools/editor-scripts/kalte_kammer_bauen.ps1 [-MitMaterial] [-OhneTour]
  Aufgabe P2-18 (PC 2).
#>
param([switch]$MitMaterial, [switch]$OhneTour)
$ErrorActionPreference = 'Stop'
$ue      = & (Join-Path $PSScriptRoot '..\engine-finden.ps1')
$game    = Resolve-Path (Join-Path $PSScriptRoot '..\..\game')
$project = Join-Path $game 'Portalis.uproject'
$saved   = Join-Path $game 'Saved\Rundgang'
New-Item -ItemType Directory -Force $saved | Out-Null

$scripts = @('welt_kalte_kammer_bauen')
if ($MitMaterial) {
  python (Join-Path $PSScriptRoot '..\assets\polyhaven_laden.py')
  $env:PORTALIS_BODEN_SET = 'frost'
  $scripts = @('material_boden_bauen', 'material_eis_bauen', 'material_velmhir_bauen') + $scripts
}
foreach ($s in $scripts) {
  & "$ue\UnrealEditor-Cmd.exe" $project -run=pythonscript "-script=$PSScriptRoot\$s.py" -unattended -nosplash -nopause *> "$saved\${s}_editor.log"
}
Remove-Item Env:\PORTALIS_BODEN_SET -ErrorAction SilentlyContinue
Get-Content "$saved\kalte_kammer_bauen.log" -Encoding UTF8
if (-not (Select-String -Path "$saved\kalte_kammer_bauen.log" -Pattern 'FERTIG' -Quiet)) { throw 'Bau fehlgeschlagen' }

if (-not $OhneTour) {
  Remove-Item "$saved\Screenshots\K*" -ErrorAction SilentlyContinue
  & "$ue\UnrealEditor.exe" $project /Game/Portalis/Maps/KalteKammer -game -windowed -ResX=1920 -ResY=1080 -nosplash -PortalisTour "-ExecCmds=scalability 2" | Out-Null
  Get-Content "$saved\tour.txt" -Encoding UTF8 | Select-String 'Bildrate|fertig|WARN'
}
