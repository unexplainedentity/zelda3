# The flute map in each of its 42 places, in the real game (written 2026-12-20): loads a save state
# with Link standing there, plays the flute with Y, and checks that the opening line says the place
# and that D says it again (docs/SPEECH_RULES.md, "Flute map"), with the normal build. The states
# come from windowless.ps1 -Program flute_map_places -Mode saves (-States, its saves folder). Each is
# copied in turn to slot 3 (F4), and the copy is removed at the end; it won't overwrite one already
# there. Goes on after a place that is wrong, so that one run covers them all. Saves two pictures of
# each place: <OutDir>\<number>_screen.png, Link standing there, and <number>_map.png, the map.
# -Only picks places by number, for example '101,118'. -ListenMs is the time each opening line is left
# to be heard before D; with the default the run takes about 8 minutes. The save is restored from
# -Backup.
param([Parameter(Mandatory)][string]$OutDir, [Parameter(Mandatory)][string]$Backup,
      [Parameter(Mandatory)][string]$States, [string]$Only = '', [int]$ListenMs = 4500,
      [string]$Config = 'tools\game_tests\configs\zelda3.items.ini')
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
Initialize-TestRun $OutDir
$LoadPlace = 0x73   # F4: save3.sav
$game = $null; $wrong = @(); $done = 0
$slot = Join-Path (Get-RepoRoot) 'saves\save3.sav'
$mine = $false
$places = Get-Content (Join-Path $States 'places.txt') | ForEach-Object {
  $n, $words, $there = $_ -split '\|'; [pscustomobject]@{ N = $n; Words = $words; There = $there } }
if ($Only) { $places = $places | Where-Object { ($Only -split ',') -contains $_.N } }
try {
  if (Test-Path $slot) { throw 'saves\save3.sav exists already; move it first' }
  $mine = $true
  Copy-Item (Join-Path $States "save$($places[0].N).sav") $slot
  $game = Start-TestGame $Config
  Start-Sleep -Milliseconds 2500
  foreach ($p in $places) {
    if (-not (Test-GameFocus $game)) { throw 'the game window lost focus' }
    Copy-Item (Join-Path $States "save$($p.N).sav") $slot -Force
    $m = Get-LogCount
    Send-Key $LoadPlace 60
    if (-not (Wait-Log '^mode 0x09 ' $m 5000 -Note)) { throw "$($p.Words): the save state did not load" }
    Start-Sleep -Milliseconds 700
    Save-GameShot $game (Join-Path $OutDir "$($p.N)_screen.png")
    $m = Get-LogCount
    Send-Key $Keys.Y                      # the flute
    $hit = Wait-Log '^Map\. ' $m 15000
    if (-not $hit) { throw "$($p.Words): the map did not open" }
    Start-Sleep -Milliseconds $ListenMs
    Save-GameShot $game (Join-Path $OutDir "$($p.N)_map.png")
    $m = Get-LogCount
    Send-Key $Keys.Describe
    $d = Wait-Log '^Map\. ' $m 3000
    $done++
    if ($hit -eq "Map. You: $($p.Words). 1, mountain." -and $d -eq "Map. 1, mountain. You: $($p.Words).") {
      Write-TestOk "$($p.N), $($p.There) | $hit"
    } else {
      $wrong += $p.Words
      Write-TestNote "WRONG $($p.N), $($p.There) | wanted: $($p.Words) | opening: $hit | D: $d"
    }
    Start-Sleep -Milliseconds 1200        # D is heard while the next place loads
  }
  if ($wrong.Count) { throw "$($wrong.Count) of $done places wrong: $($wrong -join '; ')" }
  Write-TestNote "all $done places right"
} catch {
  Write-TestStop "$_"
  if ($game) { Save-GameShot $game (Join-Path $OutDir 'stopped.png') }
} finally {
  if ($mine -and (Test-Path $slot)) { Remove-Item $slot -Confirm:$false }
  Complete-TestRun $game $Backup
}
