<#
  Baut das Feuer-Startgebiet „Der Glutkessel“ (Ezhari) komplett: Texturen laden, Boden-, Lava- und Ezhari-Material,
  Karte mit Krater, Asharra-Plateau, Lava, Licht. Danach Bilder-Tour (Bilder G1–G9 in game/Saved/Rundgang/Screenshots).
  Aufruf: powershell -NoProfile -ExecutionPolicy Bypass -File tools/editor-scripts/glutkessel_bauen.ps1 [-OhneTour]
  Vorlage für Frost- und Naturgebiet (siehe docs/AUFGABEN-PC2.md, P2-14/P2-15).
#>
param([switch]$OhneTour)
$ErrorActionPreference = 'Stop'
$ue      = & (Join-Path $PSScriptRoot '..\engine-finden.ps1')
$game    = Resolve-Path (Join-Path $PSScriptRoot '..\..\game')
$project = Join-Path $game 'Portalis.uproject'
$saved   = Join-Path $game 'Saved\Rundgang'
New-Item -ItemType Directory -Force $saved | Out-Null

python (Join-Path $PSScriptRoot '..\assets\polyhaven_laden.py')
$env:PORTALIS_BODEN_SET = 'glut'
foreach ($s in 'material_boden_bauen', 'material_lava_bauen', 'material_ezhari_bauen', 'material_portal_bauen', 'material_asharra_bauen', 'welt_glutkessel_bauen') {
  & "$ue\UnrealEditor-Cmd.exe" $project -run=pythonscript "-script=$PSScriptRoot\$s.py" -unattended -nosplash -nopause *> "$saved\${s}_editor.log"
}
Remove-Item Env:\PORTALIS_BODEN_SET
Get-Content "$saved\glutkessel_bauen.log" -Encoding UTF8
if (-not (Select-String -Path "$saved\glutkessel_bauen.log" -Pattern 'FERTIG' -Quiet)) { throw 'Bau fehlgeschlagen' }

if (-not $OhneTour) {
  Remove-Item "$saved\Screenshots\G*" -ErrorAction SilentlyContinue
  & "$ue\UnrealEditor.exe" $project /Game/Portalis/Maps/Glutkessel -game -windowed -ResX=1920 -ResY=1080 -nosplash -PortalisTour "-ExecCmds=scalability 2" | Out-Null
  Get-Content "$saved\tour.txt" -Encoding UTF8 | Select-String 'Bildrate|fertig|WARN'
}
