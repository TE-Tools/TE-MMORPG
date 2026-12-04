<#
  Neu laden im laufenden Spiel (P2-48, Thomas 04.12.): Das Spiel bleibt offen, Thomas bleibt im Spiel.
    -Code : geänderte C++-Dateien per Live Coding einbauen (nur Inhalt von Funktionen; neue Felder in .h-Dateien
            brauchen weiter einen Neustart). Danach beim nächsten Neustart normal bauen.
  Ohne Schalter: nur Daten aus content-data (Quests, Gegenstände) neu einlesen.
  Im Spiel geht dasselbe mit F5.
  Aufruf: powershell -NoProfile -ExecutionPolicy Bypass -File tools/spiel/neuladen.ps1 [-Code]
#>
param([switch]$Code)
$flag = Join-Path $PSScriptRoot '..\..\game\Saved\Neuladen.txt'
Set-Content -Path $flag -Value ($(if ($Code) { 'daten code' } else { 'daten' })) -Encoding UTF8
Write-Host 'Signal gesetzt - das Spiel lädt innerhalb einer Sekunde neu.'