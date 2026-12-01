<#
  Findet die Unreal Engine auf diesem Rechner und gibt den Ordner ...\Engine\Binaries\Win64 zurück.
  Reihenfolge: Umgebungsvariable PORTALIS_UE (Engine-Hauptordner), dann PC 1 (Quellcode-Engine), dann Launcher-Engine 5.8.
  Benutzung in anderen Skripten:  $ue = & "$PSScriptRoot\..\engine-finden.ps1"
#>
$candidates = @()
if ($env:PORTALIS_UE) { $candidates += $env:PORTALIS_UE }
$candidates += 'D:\MMORPG\UnrealEngine', 'C:\Program Files\Epic Games\UE_5.8', 'D:\Program Files\Epic Games\UE_5.8',
               'D:\Program Files (x86)\Epic Games\UE_5.8', 'D:\Epic Games\UE_5.8'
foreach ($c in $candidates) {
  # Ohne Laufwerk D: (PC 2) darf die Suche nicht abbrechen: Pfade als Text zusammensetzen, erst dann prüfen (P2-22)
  $bin = "$($c.TrimEnd('\'))\Engine\Binaries\Win64"
  if (Test-Path -LiteralPath "$bin\UnrealEditor-Cmd.exe" -ErrorAction SilentlyContinue) { return $bin }
}
throw 'Unreal Engine nicht gefunden. Umgebungsvariable PORTALIS_UE auf den Engine-Ordner setzen (z. B. C:\Program Files\Epic Games\UE_5.8).'
