<#
  Startet den „Ersten Rundgang“: Portalis im Spielmodus, ohne Login und Server.
  Wird von der Desktop-Verknüpfung „Portalis – Rundgang“ aufgerufen.

  Steuerung (Game Animation Sample): W A S D laufen, Maus umsehen, Leertaste springen,
  Umschalt gedrückt halten = rennen, Esc = Menü, Alt+F4 = beenden.
  Grafik: Stufe „Hoch“ (auf der RTX 2060 Super gemessen: ca. 56 Bilder/s; „Maximum“ nur ca. 20).
  Vollbild: Alt+Enter.
#>
$ErrorActionPreference = 'Stop'
$editor  = Join-Path (& (Join-Path $PSScriptRoot '..\engine-finden.ps1')) 'UnrealEditor.exe'
$project = Join-Path (Resolve-Path (Join-Path $PSScriptRoot '..\..\game')) 'Portalis.uproject'
$map     = '/Game/Portalis/Maps/Rundgang_Falkenrast'

& $editor $project $map -game -windowed -ResX=1920 -ResY=1080 -nosplash "-ExecCmds=scalability 2"
