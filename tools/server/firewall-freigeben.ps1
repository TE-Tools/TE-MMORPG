<#
  Erlaubt anderen Rechnern, den Portalis-Server auf diesem PC zu erreichen (Windows-Firewall, TCP-Port 8080).
  Braucht Administratorrechte: Windows fragt einmal „Möchten Sie zulassen …?“ → Ja.
  Rückgängig:  powershell -File tools\server\firewall-freigeben.ps1 -Entfernen
#>
param([switch]$Entfernen, [int]$Port = 8080)
$name = 'Portalis-Server (TCP ' + $Port + ')'
$admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $admin) {
  $arg = "-NoProfile -ExecutionPolicy Bypass -File `"$PSCommandPath`" -Port $Port" + $(if ($Entfernen) { ' -Entfernen' } else { '' })
  Start-Process powershell.exe -Verb RunAs -ArgumentList $arg -Wait
  return
}
Remove-NetFirewallRule -DisplayName $name -ErrorAction SilentlyContinue
if ($Entfernen) { Write-Host "Freigabe entfernt: $name"; Start-Sleep 3; return }
New-NetFirewallRule -DisplayName $name -Direction Inbound -Protocol TCP -LocalPort $Port -Action Allow -Profile Any | Out-Null
Write-Host "Freigegeben: $name"
Start-Sleep 3
