<#
  Kopiert die Fab-Pakete in game/Content.
  Diese Dateien kommen NICHT ins Git-Repo (zu groß, Fab-Lizenz erlaubt keine Weitergabe der Rohdateien),
  deshalb stehen die Zielordner in .gitignore. Nach einem frischen Klon einfach erneut ausführen.

  Die Pakete werden automatisch gesucht:
   - Projekt-Pakete (Game Animation Sample, ElderBoom): in -ProjectDirs (Standard: übliche Launcher-Orte)
   - Bibliotheks-Pakete (Waffen, Effekte, Rollen): im Download-Zwischenspeicher des Launchers (-VaultCache)
  Aufruf:  powershell -NoProfile -ExecutionPolicy Bypass -File tools/assets/fab-sync.ps1 [-VaultCache <Ordner>] [-ProjectDirs <Ordner>,<Ordner>] [-Only <Ordnername>,...]
  Beispiel nur neue Pakete:  ... -Only FreeMeleeWeaps,Free_Magic
#>
param(
  [string[]]$VaultCache = @('D:\MMORPG\UnrealEngine\VaultCache', 'C:\ProgramData\Epic\EpicGamesLauncher\VaultCache'),
  [string[]]$ProjectDirs = @('D:\Program Files (x86)\Epic Games', 'C:\Program Files\Epic Games', 'C:\Program Files (x86)\Epic Games',
                             'D:\MMORPG\FabStaging', "$env:USERPROFILE\Documents\Unreal Projects"),
  [string[]]$Only = @()
)
$ErrorActionPreference = 'Stop'
$root    = Resolve-Path (Join-Path $PSScriptRoot '..\..')
$content = Join-Path $root 'game\Content'

# Kind 'project': Ordnername-Muster des Launcher-Projekts; Kind 'vault': Muster im VaultCache (Ordner …V1\data\Content)
$packs = @(
  @{ Name = 'Game Animation Sample (Epic Games, 5.8)'; Kind = 'project'; Pattern = 'GameAnimationSample*'
     Folders = @('Audio','Blueprints','Characters','Input','IsolatedExamples','Levels','MetaHumans','Misc','Movies','Widgets') },
  @{ Name = 'ElderBoom Hollow (Fab, 5.7)'; Kind = 'project'; Pattern = 'ElderBoom*'
     Folders = @('ElderboomVillage') },
  @{ Name = 'Free Melee Weapon Pack (Fab)'; Kind = 'vault'; Pattern = 'FreeMele*'; Folders = @('FreeMeleeWeaps') },
  @{ Name = 'Free Magic Niagara (Fab)'; Kind = 'vault'; Pattern = '*'; Folders = @('Free_Magic') },
  @{ Name = 'Niagara Slash (Fab)'; Kind = 'vault'; Pattern = 'Niagara*'; Folders = @('Knife_light') },
  @{ Name = 'MagicCircle VFX (Fab)'; Kind = 'vault'; Pattern = 'Demonsla*'; Folders = @('Demonslayer_Akaza') },
  @{ Name = 'Dynamic Falling & Rolling Animation Pack (Fab)'; Kind = 'vault'; Pattern = 'DynamicF*'; Folders = @('DynamicFalling') },
  @{ Name = 'ANIMAL VARIETY PACK (Fab)'; Kind = 'vault'; Pattern = 'ANIMALVA*'; Folders = @('AnimalVarietyPack') },
  @{ Name = 'Megaplants Norway Spruce (Fab)'; Kind = 'vault'; Pattern = 'Megaplan*'; Folders = @('Megaplant_Library') },
  @{ Name = 'Mega Spear Animation Pack (Fab)'; Kind = 'vault'; Pattern = 'MegaSpea*'; Folders = @('SpearAnimationsV2') }
)

function Find-Source($pack) {
  $first = $pack.Folders[0]
  if ($pack.Kind -eq 'vault') {
    foreach ($v in $VaultCache) {
      if (-not (Test-Path $v)) { continue }
      foreach ($d in Get-ChildItem $v -Directory -Filter $pack.Pattern -ErrorAction SilentlyContinue) {
        $c = Join-Path $d.FullName 'data\Content'
        if (Test-Path (Join-Path $c $first)) { return $c }
      }
    }
    # Fallback: Paket wurde im Launcher „zum Projekt hinzugefügt“ (z. B. zum Game-Animation-Sample-Projekt)
    foreach ($p in $ProjectDirs) {
      if (-not (Test-Path $p)) { continue }
      foreach ($d in Get-ChildItem $p -Directory -ErrorAction SilentlyContinue) {
        $c = Join-Path $d.FullName 'Content'
        if (Test-Path (Join-Path $c $first)) { return $c }
      }
    }
  } else {
    foreach ($p in $ProjectDirs) {
      if (-not (Test-Path $p)) { continue }
      foreach ($d in Get-ChildItem $p -Directory -Filter $pack.Pattern -ErrorAction SilentlyContinue) {
        $c = Join-Path $d.FullName 'Content'
        if (Test-Path (Join-Path $c $first)) { return $c }
      }
    }
  }
  return $null
}

$missing = 0
foreach ($p in $packs) {
  $folders = if ($Only.Count -gt 0) { @($p.Folders | Where-Object { $Only -contains $_ }) } else { $p.Folders }
  if ($folders.Count -eq 0) { continue }
  $src = Find-Source $p
  if (-not $src) {
    Write-Warning "Fehlt: $($p.Name) – im Epic Launcher aus der Fab-Bibliothek herunterladen (siehe docs/EINRICHTUNG-PC2.md)."
    $missing++
    continue
  }
  Write-Host "== $($p.Name)  ($src)"
  foreach ($f in $folders) {
    $from = Join-Path $src $f
    if (-not (Test-Path $from)) { Write-Warning "  Ordner fehlt in der Quelle: $f"; continue }
    # /MIR spiegelt, /NFL /NDL /NJH /NJS /NP halten die Ausgabe kurz
    robocopy $from (Join-Path $content $f) /MIR /NFL /NDL /NJH /NJS /NP /R:1 /W:1 | Out-Null
    if ($LASTEXITCODE -ge 8) { throw "robocopy-Fehler bei $f (Code $LASTEXITCODE)" }
    Write-Host "  $f übernommen"
  }
}
Write-Host "Fertig ($missing Pakete fehlen). Danach tools/editor-scripts/nach_fab_sync.ps1 ausführen (Nanite-Einstellungen der Dorf-Modelle)."
