<#
  Macht Pressebilder für Homepage und Werbung: ausgewählte Tour-Ansichten in Grafikstufe „Episch“ (3),
  gesammelt in game/Saved/Presse/ (PNG 1920 × 1080, mit und ohne Oberfläche je nach Bild).
  Aufruf: powershell -NoProfile -ExecutionPolicy Bypass -File tools/film/pressebilder.ps1 [-Grafik 3]
#>
param([int]$Grafik = 3)
$ErrorActionPreference = 'Stop'
$ue      = & (Join-Path $PSScriptRoot '..\engine-finden.ps1')
$game    = Resolve-Path (Join-Path $PSScriptRoot '..\..\game')
$project = Join-Path $game 'Portalis.uproject'
$shots   = Join-Path $game 'Saved\Rundgang\Screenshots'
$presse  = Join-Path $game 'Saved\Presse'
New-Item -ItemType Directory -Force $presse | Out-Null
Remove-Item $shots -Recurse -ErrorAction SilentlyContinue

# Dorf aus der Luft, Tageszeiten, weite Landschaft, Fluss/See, Kampf, Monsterlager, Stufenaufstieg
& (Join-Path $ue 'UnrealEditor.exe') $project /Game/Portalis/Maps/Falkenrast -game -windowed -ResX=1920 -ResY=1080 -nosplash `
  -PortalisTour -PortalisTourNur=03+09+10+11+13+14+15+16+19+22+23+25 "-ExecCmds=scalability $Grafik" | Out-Null

$names = @{ '03' = 'Falkenrast_von_oben'; '09' = 'Mittag'; '10' = 'Abendlicht'; '11' = 'Nacht'; '13' = 'Weites_Land';
            '14' = 'Blick_zum_Fluss'; '15' = 'Blick_zum_See'; '16' = 'Am_Fluss'; '19' = 'Kampf_Erdstoss'; '22' = 'Schwerthieb';
            '23' = 'Monsterlager'; '25' = 'Stufenaufstieg' }
foreach ($f in Get-ChildItem $shots -Filter '*.png') {
  $key = $f.Name.Substring(0, 2)
  if ($names.ContainsKey($key)) { Copy-Item $f.FullName (Join-Path $presse ("Portalis_{0}_{1}.png" -f $key, $names[$key])) -Force }
}
Get-ChildItem $presse | Select-Object Name, @{n = 'MB'; e = { [math]::Round($_.Length / 1MB, 1) } } | Format-Table -AutoSize
