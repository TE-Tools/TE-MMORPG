<#
  Startet „Portalis – Way of Elements“ (E64): Spielmodus mit Charakterauswahl, ohne Login und Server (Prototyp).
  Wird von der Desktop-Verknüpfung „Portalis - Way of Elements“ aufgerufen (tools/spiel/Verknuepfung-anlegen.ps1).
  Später ersetzt der Portalis-Launcher (E60) dieses Skript: Login, Updates, News – und eine echte Spiel-.exe.

  Steuerung wie in WoW (E38): W/S laufen, A/D drehen, Q/E seitwärts, rechte Maustaste umsehen,
  1–0 Fähigkeiten, Tab Ziel, Rechtsklick ansprechen. C Charakter, B Taschen, J Abenteuerführer, M Karte, Esc Menü.
#>
$ErrorActionPreference = 'Stop'
$editor  = Join-Path (& (Join-Path $PSScriptRoot '..\engine-finden.ps1')) 'UnrealEditor.exe'
$project = Join-Path (Resolve-Path (Join-Path $PSScriptRoot '..\..\game')) 'Portalis.uproject'
# Startkarte Falkenrast: die Charakterauswahl lädt danach die Heimat des gewählten Charakters
# Ohne Kartenangabe: Startkarte ist die leere Menü-Welt mit der Charakterauswahl, das Gebiet lädt erst nach „Spielen“
& $editor $project -game -windowed -ResX=1920 -ResY=1080 -nosplash "-ExecCmds=scalability 2"
