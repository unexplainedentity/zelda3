# Pickups check (2026-12-11): replays reference chapters in fast-forward with a diagnostic build
# that notes each counter gain (diag_extra_counters.py), then pairs every pickup the mod spoke with
# the gain the game made for it (pickups_analyze.py). One game per chapter, each closed when the
# replay ends ("# diag replay ended", from make_diag_build.py). Replays name a player and save over
# saves\sram.dat, so the save is restored after each game.
#
# Make the diagnostic build first (outside the repo's own sources, under tmp\):
#   python -I tools/game_tests/make_diag_build.py . tmp/diag-pickups
#   python -I tools/game_tests/diag_extra_counters.py tmp/diag-pickups/diag-src
#   python -I tools/game_tests/diag_extra_receive.py tmp/diag-pickups/diag-src   (items received)
#   then the cmake commands in make_diag_build.py's header, building tmp/diag-pickups/diag-build.
param([Parameter(Mandatory)][string]$OutDir, [Parameter(Mandatory)][string]$Backup,
      [Parameter(Mandatory)][string]$Exe, [string]$Chapters = '2,3', [int]$TimeoutSec = 900,
      [string]$Config = 'tools\game_tests\configs\zelda3.itemsreplay2.ini')
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
Initialize-TestRun $OutDir
$runStart = Get-LogCount
$game = $null
try {
  foreach ($c in ($Chapters -split ',' | ForEach-Object { [int]$_ })) {
    $game = Start-TestGame $Config $Exe
    Start-Sleep -Milliseconds 1500
    $m = Get-LogCount
    Send-Key $Keys["Ch$c"]                 # ReplayRef on plain keys
    if (-not (Wait-Log '^diag replay running' $m 15000 -Note)) {
      Send-Key $Keys["Ch$c"]               # a press can be lost at the title
      if (-not (Wait-Log '^diag replay running' $m 15000 -Note)) { throw "chapter $c replay did not start" }
    }
    Write-TestNote "chapter $c replaying (fast-forward)"
    if (-not (Wait-Log '^diag replay ended' $m ($TimeoutSec * 1000) -Note)) { throw "chapter $c replay did not end within $TimeoutSec s" }
    $n = @(Get-SpokenSince $m | Where-Object { $_ -match '^(Heart|Green rupee|Blue rupee|Red rupee|\d+ rupees|\d+ bombs?|\d+ arrows?|Small magic jar|Large magic jar|Faerie|Small key)' }).Count
    Write-TestOk "chapter $c replay ended; $n pickup lines spoken"
    Stop-TestGame $game
    $game = $null
    Copy-Item $Backup (Join-Path (Get-RepoRoot) 'saves\sram.dat') -Force
  }
} catch {
  Write-TestStop "$_"
} finally {
  Complete-TestRun $game $Backup
}

# Pair the pickups with the counter gains, over everything this run logged.
$py = Join-Path $env:LOCALAPPDATA 'Programs\Python\Python312\python.exe'
if (-not (Test-Path $py)) { $py = 'python' }
$report = & $py -I (Join-Path $PSScriptRoot 'pickups_analyze.py') (Join-Path (Get-RepoRoot) 'access_speech.log') $runStart
$report | ForEach-Object { Write-TestNote $_ }
Get-NotesSince $runStart | Where-Object { $_ -match '^write guard: checked' } | ForEach-Object { Write-TestNote "each game: $_" }
Write-TestNote $(if ($LASTEXITCODE -eq 0) { 'pickups analysis: every spoken pickup matched, and none looks missed' } else { 'pickups analysis: SOME PICKUPS UNMATCHED OR POSSIBLY MISSED' })
