# Game over check (2026-12-11): "Game over" with the highlighted option and "n of 3", Down and Up
# with wrapping, and the describe key. Reaches game over as the owner did on 2026-12-09
# (docs/TESTING.md, test status): the chapter 1 replay, in fast-forward until Link enters the
# castle (mode 0x06), then fast-forward off (T), so the replay walks on at normal speed for
# -WalkSec seconds, then the replay stopped (L) and the soldiers left to hit Link. The castle's
# entrance hall has no soldiers: stopped right at the door, Link was never attacked (2026-12-11). No option is chosen: the game is closed at the game-over screen, so nothing is saved
# there. The replay itself saves a new player over saves\sram.dat when it names one, so the save is
# restored from the backup afterwards.
param([Parameter(Mandatory)][string]$OutDir, [Parameter(Mandatory)][string]$Backup,
      [string]$Config = 'tools\game_tests\configs\zelda3.itemsreplay2.ini', [int]$ReplayTimeoutSec = 600,
      [int]$WalkSec = 15)
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
Initialize-TestRun $OutDir
$game = $null
try {
  $game = Start-TestGame $Config
  Start-Sleep -Milliseconds 1500
  $m = Get-LogCount
  Send-Key $Keys.Ch1                       # ReplayRef on plain keys: chapter 1 from power-on
  if (-not (Wait-Log '^mode 0x01 file select' $m 20000 -Note)) {
    Send-Key $Keys.Ch1                     # a press can be lost at the title; try once more
    if (-not (Wait-Log '^mode 0x01 file select' $m 20000 -Note)) { throw 'the replay did not start' }
  }
  Write-TestNote 'replay running (fast-forward)'
  if (-not (Wait-Log '^mode 0x06 entering dungeon' $m ($ReplayTimeoutSec * 1000) -Note)) { throw 'Link did not enter the castle' }
  Send-Key $Keys.ReplayTurbo 60            # fast-forward off
  Write-TestNote "castle entered; fast-forward off; the replay walks on for $WalkSec s"
  Save-GameShot $game (Join-Path $OutDir 'castle.png')
  Start-Sleep -Seconds $WalkSec
  Send-Key $Keys.StopReplay 60             # control back to the player
  Write-TestNote 'replay stopped'
  Save-GameShot $game (Join-Path $OutDir 'stopped.png')

  # Link stands still; the castle's soldiers find him. Every 20 s, a short step up and back.
  $m = Get-LogCount
  $dead = $null
  for ($t = 0; $t -lt 9 -and -not $dead; $t++) {
    $dead = Wait-Log '^mode 0x12 game over' $m 20000 -Note
    if (-not $dead) { Send-Key $Keys.Up 400; Send-Key $Keys.Down 400; Write-TestNote "  still alive after $(($t + 1) * 20) s; stepped up and back" }
  }
  if (-not $dead) { throw 'no game over within 3 minutes' }
  Write-TestNote 'game over (mode 0x12)'

  [void](Invoke-Step 'game-over options appear' 0 '^Game over\. .+, 1 of 3$' 30000)
  Save-GameShot $game (Join-Path $OutDir 'game_over.png')
  [void](Invoke-Step 'Down' $Keys.Down ', 2 of 3$')
  [void](Invoke-Step 'Down' $Keys.Down ', 3 of 3$')
  [void](Invoke-Step 'Down (wraps)' $Keys.Down ', 1 of 3$')
  [void](Invoke-Step 'Up (wraps)' $Keys.Up ', 3 of 3$')
  [void](Invoke-Step 'D re-reads the screen' $Keys.Describe '^Game over\. .+, 3 of 3$')
} catch {
  Write-TestStop "$_"
} finally {
  Complete-TestRun $game $Backup
}
