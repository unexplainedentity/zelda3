# Menus check (first run 2026-12-11): file select "n of 5"; the copy list's count with slot 2
# empty; the empty item menu ("No items."); row and column in the item menu (chapter 3); "Do, A
# button" from the describe key; the Select menu's "1 of 2" and the describe key there.
#
# Needs a test save with slots 1 and 3 in use, slot 1 owning no items, and slot 2 empty:
#   python -I tools/game_tests/make_copy_test_save.py saves/sram.dat tmp/sram-test-copy.dat
# Never confirms anything but Cancel and Continue; stops at the first step that doesn't match.
param([Parameter(Mandatory)][string]$OutDir, [Parameter(Mandatory)][string]$TestSave,
      [Parameter(Mandatory)][string]$Backup, [string]$Config = 'tools\game_tests\configs\zelda3.items.ini')
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
Initialize-TestRun $OutDir
Copy-Item $TestSave (Join-Path (Get-RepoRoot) 'saves\sram.dat') -Force
$game = $null
try {
  $game = Start-TestGame $Config
  Start-Sleep -Seconds 3

  # File select, 5 entries. Enter skips the intro, then leaves the title; never pressed at file select.
  $fs = $null
  for ($i = 0; $i -lt 10 -and -not $fs; $i++) {
    $fs = Get-SpokenSince $game.LogStart | Where-Object { $_ -match '^File select\..*, 1 of 5$' } | Select-Object -Last 1
    if ($fs) { break }
    $m = Get-LogCount; Send-Key $Keys.Start
    $fs = Wait-Log '^File select\..*, 1 of 5$' $m 4000
  }
  if (-not $fs) { throw 'file select not reached' }
  Write-TestOk "file select | $fs"
  [void](Invoke-Step 'Down' $Keys.Down '^Slot 2, empty, 2 of 5$')
  [void](Invoke-Step 'Down' $Keys.Down '^Slot 3, .*, 3 of 5$')
  [void](Invoke-Step 'Down' $Keys.Down '^Copy player, 4 of 5$')
  [void](Invoke-Step 'Down' $Keys.Down '^Erase player, 5 of 5$')
  [void](Invoke-Step 'Down (wraps)' $Keys.Down '^Slot 1, .*, 1 of 5$')
  [void](Invoke-Step 'Up (wraps)' $Keys.Up '^Erase player, 5 of 5$')
  [void](Invoke-Step 'Up' $Keys.Up '^Copy player, 4 of 5$')

  # Copy list: slot 1, slot 3, Cancel. Only Cancel is confirmed.
  [void](Invoke-Step 'A on Copy player' $Keys.A '^Copy player\. Which player do you want to copy\? Slot 1, .*, 1 of 3$' 4000)
  [void](Invoke-Step 'Down (skips slot 2)' $Keys.Down '^Slot 3, .*, 2 of 3$')
  [void](Invoke-Step 'Down' $Keys.Down '^Cancel, 3 of 3$')
  $back = Invoke-Step 'A on Cancel' $Keys.A '^File select\..*, \d of 5$' 4000
  for ($i = 0; $i -lt 4 -and $back -notmatch 'Slot 1, .*, 1 of 5$'; $i++) { $back = Invoke-Step 'Up to slot 1' $Keys.Up ', \d of 5$' }

  # Slot 1 has no items: page through the opening message, then Start.
  Send-Key $Keys.A; Start-Sleep -Seconds 4
  $opened = $null
  for ($try = 0; $try -lt 6 -and -not $opened; $try++) {
    $m0 = Get-LogCount
    for ($i = 0; $i -lt 6; $i++) { Send-Key $Keys.A; Start-Sleep -Milliseconds 900 }
    Write-TestNote "  dialogue: $(@(Get-SpokenSince $m0).Count) lines spoken while paging (not printed)"
    Start-Sleep -Seconds 2
    $m = Get-LogCount; Send-Key $Keys.Start
    $opened = Wait-Log '^No items\.$' $m 4000
  }
  if (-not $opened) { throw 'the empty item menu did not open' }
  Write-TestOk "Start, no items | $opened"
  [void](Invoke-Step 'D, empty menu' $Keys.Describe '^Items\. No items\. .*Do, A button: ' 3000)
  Send-Key $Keys.Start; Start-Sleep -Seconds 2

  # Chapter 3: items with row and column, a bottle change without them, "Do, A button".
  Send-Key $Keys.Ch3; Start-Sleep -Seconds 3
  $open = Invoke-Step 'Start, chapter 3' $Keys.Start '^Items\. .+, row \d, column \d(\. Up and down change bottle)?\.$' 5000
  $first = $open -replace '^Items\. ', '' -replace '\. Up and down change bottle\.?$', '' -replace '\.$', ''
  $bottle = $false
  for ($i = 0; $i -lt 20; $i++) {
    $said = Invoke-Step "Right $i" $Keys.Right ', row \d, column \d(\. Up and down change bottle)?$' 2000
    if (-not $bottle -and $said -match 'bottle \d of \d, row \d, column \d\. Up and down change bottle$') {
      $bottle = $true
      [void](Invoke-Step 'Down on the bottle (no row)' $Keys.Down 'bottle \d of \d$' 2000)
    }
    if (($said -replace '\. Up and down change bottle$', '') -eq $first) { break }
  }
  [void](Invoke-Step 'D, describe' $Keys.Describe '^Items\. .+, row \d, column \d\. .*Do, A button: .+\.$' 3000)
  Send-Key $Keys.Start; Start-Sleep -Seconds 2

  # Select menu: a dialogue choice.
  [void](Invoke-Step 'Select opens the save menu' $Keys.Select ', 1 of 2$' 4000)
  [void](Invoke-Step 'Down' $Keys.Down ', 2 of 2$')
  [void](Invoke-Step 'D reads the option the cursor is on' $Keys.Describe ', 2 of 2$')
  [void](Invoke-Step 'Up' $Keys.Up ', 1 of 2$')
  Send-Key $Keys.A; Start-Sleep -Seconds 2   # the first option continues
} catch {
  Write-TestStop "$_"
} finally {
  Complete-TestRun $game $Backup
}
