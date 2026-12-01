<#
  Legt auf dem Desktop die Verknüpfung „Portalis - Way of Elements“ mit dem Portalis-Symbol an (E64).
  Symbol: tools/spiel/portalis.ico (gezeichnet von tools/assets/icon_zeichnen.py).
  Aufruf: powershell -NoProfile -ExecutionPolicy Bypass -File tools/spiel/Verknuepfung-anlegen.ps1
#>
$desktop = [Environment]::GetFolderPath('Desktop')
$lnk     = Join-Path $desktop 'Portalis - Way of Elements.lnk'
$script  = Join-Path $PSScriptRoot 'Portalis-starten.ps1'
$icon    = Join-Path $PSScriptRoot 'portalis.ico'

$shell = New-Object -ComObject WScript.Shell
$s = $shell.CreateShortcut($lnk)
$s.TargetPath       = "$env:SystemRoot\System32\WindowsPowerShell\v1.0\powershell.exe"
$s.Arguments        = "-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File `"$script`""
$s.WorkingDirectory = Split-Path $script
$s.IconLocation     = "$icon,0"
$s.Description      = 'Portalis – Way of Elements'
$s.Save()
Write-Host "Verknüpfung angelegt: $lnk"
