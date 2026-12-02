<#
  Baut die Hohe Mark (Akt I, Stufe 10–14) komplett: Texturen, Boden (Set „erde“), Holz-/Wasser-Materialien (Lethwyn),
  Farben der Menschenstadt, Freigaben der Elderboom-Materialien, Karte. Danach Bilder-Tour H1–H8.
  Aufruf: powershell -NoProfile -ExecutionPolicy Bypass -File tools/editor-scripts/hohemark_bauen.ps1 [-OhneTour]
  PC 2, 02.12.2026.
#>
param([switch]$OhneTour)
$ErrorActionPreference = 'Stop'
$ue      = & (Join-Path $PSScriptRoot '..\engine-finden.ps1')
$game    = Resolve-Path (Join-Path $PSScriptRoot '..\..\game')
$project = Join-Path $game 'Portalis.uproject'
$saved   = Join-Path $game 'Saved\Rundgang'
New-Item -ItemType Directory -Force $saved | Out-Null

python (Join-Path $PSScriptRoot '..\assets\polyhaven_laden.py')
$env:PORTALIS_BODEN_SET = 'erde'
foreach ($s in 'material_boden_bauen', 'material_lethwyn_bauen', 'material_hohemark_bauen', 'elderboom_freigaben', 'welt_hohemark_bauen') {
  & "$ue\UnrealEditor-Cmd.exe" $project -run=pythonscript "-script=$PSScriptRoot\$s.py" -unattended -nosplash -nopause *> "$saved\${s}_editor.log"
}
Remove-Item Env:\PORTALIS_BODEN_SET
Get-Content "$saved\hohemark_bauen.log" -Encoding UTF8
if (-not (Select-String -Path "$saved\hohemark_bauen.log" -Pattern 'FERTIG' -Quiet)) { throw 'Bau fehlgeschlagen' }

if (-not $OhneTour) {
  Remove-Item "$saved\Screenshots\H*" -ErrorAction SilentlyContinue
  & "$ue\UnrealEditor.exe" $project /Game/Portalis/Maps/HoheMark -game -windowed -ResX=1920 -ResY=1080 -nosplash -PortalisTour -PortalisTourNur=H "-ExecCmds=scalability 2" | Out-Null
  Get-Content "$saved\tour.txt" -Encoding UTF8 | Select-String 'Bildrate|fertig|WARN'
}
