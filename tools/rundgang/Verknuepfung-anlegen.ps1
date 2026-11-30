<#
  Legt auf dem Desktop die Verknüpfung „Portalis – Rundgang“ an.
#>
$desktop = [Environment]::GetFolderPath('Desktop')
$lnk     = Join-Path $desktop 'Portalis – Rundgang.lnk'
$script  = Join-Path $PSScriptRoot 'Rundgang-starten.ps1'
$icon    = Join-Path (& (Join-Path $PSScriptRoot '..\engine-finden.ps1')) 'UnrealEditor.exe'

$shell = New-Object -ComObject WScript.Shell
$s = $shell.CreateShortcut($lnk)
$s.TargetPath       = "$env:SystemRoot\System32\WindowsPowerShell\v1.0\powershell.exe"
$s.Arguments        = "-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File `"$script`""
$s.WorkingDirectory = Split-Path $script
$s.IconLocation     = "$icon,0"
$s.Description      = 'Portalis – Erster Rundgang durch Falkenrast'
$s.Save()
Write-Host "Verknüpfung angelegt: $lnk"
