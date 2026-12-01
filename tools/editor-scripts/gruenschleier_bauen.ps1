<#
  Baut das Natur-Startgebiet „Der Grünschleier“ (Velthari) komplett: Texturen laden, Boden- und Lethwyn-Materialien,
  Karte mit Hügelland, Riesenwald, Fluss, Wasserfall, Moor, Lethwyn (Baumhäuser). Danach Bilder-Tour (N1–N…).
  Aufruf: powershell -NoProfile -ExecutionPolicy Bypass -File tools/editor-scripts/gruenschleier_bauen.ps1 [-OhneTour]
  Aufgabe P2-15 (PC 2), Aufbau wie glutkessel_bauen.ps1 / frostkamm_bauen.ps1.
#>
param([switch]$OhneTour)
$ErrorActionPreference = 'Stop'
$ue      = & (Join-Path $PSScriptRoot '..\engine-finden.ps1')
$game    = Resolve-Path (Join-Path $PSScriptRoot '..\..\game')
$project = Join-Path $game 'Portalis.uproject'
$saved   = Join-Path $game 'Saved\Rundgang'
New-Item -ItemType Directory -Force $saved | Out-Null

python (Join-Path $PSScriptRoot '..\assets\polyhaven_laden.py')
$env:PORTALIS_BODEN_SET = 'natur'
foreach ($s in 'blumen_meshes_bauen', 'material_boden_bauen', 'material_lethwyn_bauen', 'material_natur_bauen', 'welt_gruenschleier_bauen') {
  & "$ue\UnrealEditor-Cmd.exe" $project -run=pythonscript "-script=$PSScriptRoot\$s.py" -unattended -nosplash -nopause *> "$saved\${s}_editor.log"
}
Remove-Item Env:\PORTALIS_BODEN_SET
Get-Content "$saved\gruenschleier_bauen.log" -Encoding UTF8
if (-not (Select-String -Path "$saved\gruenschleier_bauen.log" -Pattern 'FERTIG' -Quiet)) { throw 'Bau fehlgeschlagen' }

if (-not $OhneTour) {
  Remove-Item "$saved\Screenshots\N*" -ErrorAction SilentlyContinue
  & "$ue\UnrealEditor.exe" $project /Game/Portalis/Maps/Gruenschleier -game -windowed -ResX=1920 -ResY=1080 -nosplash -PortalisTour "-ExecCmds=scalability 2" | Out-Null
  Get-Content "$saved\tour.txt" -Encoding UTF8 | Select-String 'Bildrate|fertig|WARN'
}
