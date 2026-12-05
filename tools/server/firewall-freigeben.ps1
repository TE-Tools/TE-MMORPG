<#
  Erlaubt anderen Rechnern, den Portalis-Server auf diesem PC zu erreichen (Windows-Firewall):
    - TCP 8080        Anmeldung, Neuigkeiten, Herunterladen (Launcher)
    - UDP 7777–7786   Spielwelt: die Gebiets-Server (zonenserver-starten.ps1), damit man zusammen spielt
  Braucht Administratorrechte: Windows fragt einmal „Möchten Sie zulassen …?“ → Ja.
  Rückgängig:  powershell -File tools\server\firewall-freigeben.ps1 -Entfernen
#>
param([switch]$Entfernen, [int]$Port = 8080)
$name  = 'Portalis-Server (TCP ' + $Port + ')'
$welt  = 'Portalis-Gebiete (UDP 7777-7786)'
$admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $admin) {
  $arg = "-NoProfile -ExecutionPolicy Bypass -File `"$PSCommandPath`" -Port $Port" + $(if ($Entfernen) { ' -Entfernen' } else { '' })
  Start-Process powershell.exe -Verb RunAs -ArgumentList $arg -Wait
  return
}
Remove-NetFirewallRule -DisplayName $name -ErrorAction SilentlyContinue
Remove-NetFirewallRule -DisplayName $welt -ErrorAction SilentlyContinue
if ($Entfernen) { Write-Host "Freigaben entfernt: $name, $welt"; Start-Sleep 3; return }
New-NetFirewallRule -DisplayName $name -Direction Inbound -Protocol TCP -LocalPort $Port -Action Allow -Profile Any | Out-Null
New-NetFirewallRule -DisplayName $welt -Direction Inbound -Protocol UDP -LocalPort '7777-7786' -Action Allow -Profile Any | Out-Null
Write-Host "Freigegeben: $name und $welt"
Start-Sleep 3
