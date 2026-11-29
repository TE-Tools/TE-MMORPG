<#
  Kopiert die Fab-Pakete aus ihren Launcher-Projekten in game/Content.
  Diese Dateien kommen NICHT ins Git-Repo (zu groß, Fab-Lizenz erlaubt keine Weitergabe der Rohdateien),
  deshalb stehen die Zielordner in .gitignore. Nach einem frischen Klon einfach erneut ausführen.

  Aufruf:  powershell -NoProfile -ExecutionPolicy Bypass -File tools/assets/fab-sync.ps1
#>
$ErrorActionPreference = 'Stop'
$root    = Resolve-Path (Join-Path $PSScriptRoot '..\..')
$content = Join-Path $root 'game\Content'

# Quelle => Liste der Ordner unter Content, die übernommen werden (Pfade bleiben gleich, damit Verweise stimmen)
$packs = @(
  @{ Name = 'Game Animation Sample (Epic Games, 5.8)'
     Source = 'D:\Program Files (x86)\Epic Games\GameAnimationSample\Content'
     Folders = @('Audio','Blueprints','Characters','Input','IsolatedExamples','Levels','MetaHumans','Misc','Movies','Widgets') },
  @{ Name = 'ElderBoom Hollow (Fab, 5.7)'
     Source = 'D:\MMORPG\FabStaging\ElderBoomHollowMassiveMed\Content'
     Folders = @('ElderboomVillage') },
  @{ Name = 'Free Melee Weapon Pack (Fab, Tesseract Assets)'
     Source = 'D:\MMORPG\UnrealEngine\VaultCache\FreeMelef0be547e6d81V1\data\Content'
     Folders = @('FreeMeleeWeaps') },
  @{ Name = 'Free Magic Niagara (Fab)'
     Source = 'D:\MMORPG\UnrealEngine\VaultCache\Untitled2892f7e2bf55V1\data\Content'
     Folders = @('Free_Magic') },
  @{ Name = 'Niagara Slash (Fab)'
     Source = 'D:\MMORPG\UnrealEngine\VaultCache\Niagaraae0db8fd09ac9V1\data\Content'
     Folders = @('Knife_light') },
  @{ Name = 'MagicCircle VFX (Fab)'
     Source = 'D:\MMORPG\UnrealEngine\VaultCache\Demonsla6f0b86b971dbV1\data\Content'
     Folders = @('Demonslayer_Akaza') },
  @{ Name = 'Dynamic Falling & Rolling Animation Pack (Fab)'
     Source = 'D:\MMORPG\UnrealEngine\VaultCache\DynamicFd83acc14d01cV1\data\Content'
     Folders = @('DynamicFalling') }
)

foreach ($p in $packs) {
  if (-not (Test-Path $p.Source)) { Write-Warning "Fehlt: $($p.Name) unter $($p.Source) – im Epic Launcher aus der Fab-Bibliothek neu anlegen."; continue }
  Write-Host "== $($p.Name)"
  foreach ($f in $p.Folders) {
    $src = Join-Path $p.Source $f
    if (-not (Test-Path $src)) { Write-Warning "  Ordner fehlt in der Quelle: $f"; continue }
    $dst = Join-Path $content $f
    # /MIR spiegelt, /NFL /NDL /NJH /NJS /NP halten die Ausgabe kurz
    robocopy $src $dst /MIR /NFL /NDL /NJH /NJS /NP /R:1 /W:1 | Out-Null
    if ($LASTEXITCODE -ge 8) { throw "robocopy-Fehler bei $f (Code $LASTEXITCODE)" }
    Write-Host "  $f übernommen"
  }
}
Write-Host "Fertig. Achtung: Gespiegelte Ordner sind wieder im Originalzustand – danach tools/editor-scripts/nach_fab_sync.ps1 ausführen (Nanite-Einstellungen)."
