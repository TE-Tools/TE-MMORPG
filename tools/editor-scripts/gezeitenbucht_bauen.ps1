<#
  Baut die Gezeitenbucht (Wasser-Startgebiet der Nerai, Stufe 1–8, Aufgabe P2-24) komplett:
  Texturen laden, Boden (Set „kueste“), Holz-/Flusswasser (Lethwyn), Farbmaterial (Hohe Mark), Materialien der Bucht
  (Muschelkalk, Treibholz, Riffstein, Meer mit Gischt, Farben), Freigaben der Elderboom-Materialien, Karte.
  Danach Bilder-Tour M1–M16 (Bilder in game/Saved/Rundgang/Screenshots).
  Aufruf: powershell -NoProfile -ExecutionPolicy Bypass -File tools/editor-scripts/gezeitenbucht_bauen.ps1 [-OhneTour]
  PC 2, 05.12.2026.
#>
param([switch]$OhneTour)
$ErrorActionPreference = 'Stop'
$ue      = & (Join-Path $PSScriptRoot '..\engine-finden.ps1')
$game    = Resolve-Path (Join-Path $PSScriptRoot '..\..\game')
$project = Join-Path $game 'Portalis.uproject'
$saved   = Join-Path $game 'Saved\Rundgang'
New-Item -ItemType Directory -Force $saved | Out-Null

python (Join-Path $PSScriptRoot '..\assets\polyhaven_laden.py')
$env:PORTALIS_BODEN_SET = 'kueste'
foreach ($s in 'material_boden_bauen', 'material_lethwyn_bauen', 'material_hohemark_bauen', 'material_gezeitenbucht_bauen', 'elderboom_freigaben', 'welt_gezeitenbucht_bauen') {
  & "$ue\UnrealEditor-Cmd.exe" $project -run=pythonscript "-script=$PSScriptRoot\$s.py" -unattended -nosplash -nopause *> "$saved\${s}_editor.log"
}
Remove-Item Env:\PORTALIS_BODEN_SET
Get-Content "$saved\material_gezeitenbucht.log" -Encoding UTF8 -ErrorAction SilentlyContinue | Select-Object -Last 3
Get-Content "$saved\gezeitenbucht_bauen.log" -Encoding UTF8
if (-not (Select-String -Path "$saved\gezeitenbucht_bauen.log" -Pattern 'FERTIG' -Quiet)) { throw 'Bau fehlgeschlagen' }

if (-not $OhneTour) {
  Remove-Item "$saved\Screenshots\M*" -ErrorAction SilentlyContinue
  & "$ue\UnrealEditor.exe" $project /Game/Portalis/Maps/Gezeitenbucht -game -windowed -ResX=1920 -ResY=1080 -nosplash -PortalisTour -PortalisTourNur=M "-ExecCmds=scalability 2" | Out-Null
  Get-Content "$saved\tour.txt" -Encoding UTF8 | Select-String 'Bildrate|fertig|WARN'
}
