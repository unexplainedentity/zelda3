# Spawn select check (2026-12-11): the choice of where to start, shown when a player with story
# progress 2 or more is loaded (src/misc.c:580, module 27, Module1B_SpawnSelect). Checks its
# "n of m", and that the describe key re-reads it with the option the cursor is on.
#
# Route: load reference chapter 3 (LoadRef; a saved state carries its own save memory,
# src/zelda_rtl.c:373), Select, "Save and Quit" (the second option), which saves and returns to
# file select; then load the first player in use. Saving writes saves\sram.dat, so the save is
# restored from the backup afterwards.
param([Parameter(Mandatory)][string]$OutDir, [Parameter(Mandatory)][string]$Backup,
      [string]$Config = 'tools\game_tests\configs\zelda3.items.ini')
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
Initialize-TestRun $OutDir
$game = $null
try {
  $game = Start-TestGame $Config
  Start-Sleep -Seconds 2
  $m = Get-LogCount
  Send-Key $Keys.Ch3
  if (-not (Wait-Log '^mode 0x0[79] ' $m 8000 -Note)) { throw 'chapter 3 did not load' }
  Start-Sleep -Seconds 2

  [void](Invoke-Step 'Select opens the save menu' $Keys.Select ', 1 of 2$' 4000)
  [void](Invoke-Step 'Down to the second option' $Keys.Down ', 2 of 2$')
  $m = Get-LogCount
  Send-Key $Keys.A                          # Save and Quit
  if (-not (Wait-Log '^mode 0x17 save and quit' $m 5000 -Note)) { throw 'Save and Quit did not start' }
  # Save and Quit ends in module 0 (Death_Func31, src/attract.c:631): file select, or the title first.
  $fs = Wait-Log '^(File select\..*, \d of 5|A Link to the Past\. Press Start\.)$' $m 20000
  if ($fs -match '^A Link to the Past') { $m = Get-LogCount; Send-Key $Keys.Start; $fs = Wait-Log '^File select\..*, \d of 5$' $m 8000 }
  if (-not $fs) { throw 'file select did not appear after saving' }
  Write-TestOk "back at file select | $fs"

  # Move to the first player in use (at most 5 moves), then load it.
  $cur = $fs
  for ($i = 0; $i -lt 5 -and $cur -notmatch '(^|\. )Slot \d, (?!empty).+, \d of 5$'; $i++) { $cur = Invoke-Step 'Down' $Keys.Down ', \d of 5$' }
  if ($cur -notmatch 'Slot \d, (?!empty)') { throw 'no player in use' }
  $m = Get-LogCount
  Send-Key $Keys.A
  if (-not (Wait-Log '^mode 0x1B spawn select' $m 10000 -Note)) { throw 'spawn select did not appear (that player may have no story progress)' }
  $first = Wait-Log ', 1 of [23]$' $m 6000
  if (-not $first) { throw 'spawn select said no "1 of n"' }
  Write-TestOk "spawn select | $first"
  $n = [int]($first -replace '^.*, 1 of (\d)$', '$1')
  # The mod speaks the message when it loads, but the game moves the cursor only once the text has
  # printed (seen 2026-12-11: Down 0.15 s after it appeared did nothing), so wait as a player would.
  Start-Sleep -Seconds 3
  Save-GameShot $game (Join-Path $OutDir 'spawn_select.png')
  [void](Invoke-Step 'Down' $Keys.Down ", 2 of $n`$")
  [void](Invoke-Step 'D re-reads it with the option the cursor is on' $Keys.Describe ", 2 of $n`$")
  [void](Invoke-Step 'Up' $Keys.Up ", 1 of $n`$")
  $m = Get-LogCount
  Send-Key $Keys.A                          # start at the first place offered
  if (Wait-Log '^mode 0x0[79] ' $m 10000 -Note) { Write-TestOk 'the game started at the first place offered' }
  else { Write-TestNote 'note: no play mode within 10 s of choosing' }
} catch {
  Write-TestStop "$_"
} finally {
  Complete-TestRun $game $Backup
}
