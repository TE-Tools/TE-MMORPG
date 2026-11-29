<#
  Startet den „Ersten Rundgang“: Portalis im Spielmodus, ohne Login und Server.
  Wird von der Desktop-Verknüpfung „Portalis – Rundgang“ aufgerufen.

  Steuerung (Game Animation Sample): W A S D laufen, Maus umsehen, Leertaste springen,
  Umschalt gedrückt halten = rennen, Esc = Menü, Alt+F4 = beenden.
  Grafik: Stufe „Hoch“ (auf der RTX 2060 Super gemessen: ca. 56 Bilder/s; „Maximum“ nur ca. 20).
  Vollbild: Alt+Enter.
#>
$ErrorActionPreference = 'Stop'
$editor  = 'D:\MMORPG\UnrealEngine\Engine\Binaries\Win64\UnrealEditor.exe'
$project = 'D:\MMORPG\TE-MMORPG\game\Portalis.uproject'
$map     = '/Game/Portalis/Maps/Rundgang_Falkenrast'

if (-not (Test-Path $editor)) { throw "Die Engine ist noch nicht fertig gebaut: $editor fehlt." }

& $editor $project $map -game -windowed -ResX=1920 -ResY=1080 -nosplash "-ExecCmds=scalability 2"
