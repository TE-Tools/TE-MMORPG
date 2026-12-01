<#
  Baut das Frost-Startgebiet „Der Frostkamm“ (Rhimen) komplett: Texturen laden, Boden-, Eis- und Wassermaterial,
  Karte mit Gletschertal, Velmhir, See, Eisfall, Licht. Danach Bilder-Tour (Bilder F1–F9 in game/Saved/Rundgang/Screenshots).
  Aufruf: powershell -NoProfile -ExecutionPolicy Bypass -File tools/editor-scripts/frostkamm_bauen.ps1 [-OhneTour]
  Aufgabe P2-14 (PC 2), Aufbau wie glutkessel_bauen.ps1.
#>
param([switch]$OhneTour)
$ErrorActionPreference = 'Stop'
$ue      = & (Join-Path $PSScriptRoot '..\engine-finden.ps1')
$game    = Resolve-Path (Join-Path $PSScriptRoot '..\..\game')
$project = Join-Path $game 'Portalis.uproject'
$saved   = Join-Path $game 'Saved\Rundgang'
New-Item -ItemType Directory -Force $saved | Out-Null

python (Join-Path $PSScriptRoot '..\assets\polyhaven_laden.py')
$env:PORTALIS_BODEN_SET = 'wind'   # P2-23: Windkamm (Bergwiese, Schnee nur oben)
foreach ($s in 'material_boden_bauen', 'material_eis_bauen', 'material_velmhir_bauen', 'welt_frostkamm_bauen') {
  & "$ue\UnrealEditor-Cmd.exe" $project -run=pythonscript "-script=$PSScriptRoot\$s.py" -unattended -nosplash -nopause *> "$saved\${s}_editor.log"
}
Remove-Item Env:\PORTALIS_BODEN_SET
Get-Content "$saved\frostkamm_bauen.log" -Encoding UTF8
if (-not (Select-String -Path "$saved\frostkamm_bauen.log" -Pattern 'FERTIG' -Quiet)) { throw 'Bau fehlgeschlagen' }

if (-not $OhneTour) {
  Remove-Item "$saved\Screenshots\F*" -ErrorAction SilentlyContinue
  & "$ue\UnrealEditor.exe" $project /Game/Portalis/Maps/Frostkamm -game -windowed -ResX=1920 -ResY=1080 -nosplash -PortalisTour "-ExecCmds=scalability 2" | Out-Null
  Get-Content "$saved\tour.txt" -Encoding UTF8 | Select-String 'Bildrate|fertig|WARN'
}
