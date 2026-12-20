# ItemSwitchLR check (2026-12-11): with [Features] ItemSwitchLR = 1 and Verbosity 2
# (configs\zelda3.items2.ini), the item menu names the button before each item and gives the row
# and column ("X button, Hookshot, row 1, column 3"); an empty button is "Not assigned", with no
# place; holding Y with a direction moves the Y item ("Moved to row 3, column 2").
# Keys (docs/KEYS.md): S = X, C = L, A = Y. Loads reference chapter 3, which owns 8 items.
# The X and L choices and the grid order live in RAM only, and nothing is saved.
param([Parameter(Mandatory)][string]$OutDir, [Parameter(Mandatory)][string]$Backup,
      [string]$Config = 'tools\game_tests\configs\zelda3.items2.ini')
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
Initialize-TestRun $OutDir
$game = $null
$place = ', row \d, column \d'
try {
  $game = Start-TestGame $Config
  Start-Sleep -Seconds 2
  $m = Get-LogCount
  Send-Key $Keys.Ch3
  if (-not (Wait-Log '^mode 0x0[79] ' $m 8000 -Note)) { throw 'chapter 3 did not load' }
  Start-Sleep -Seconds 2

  [void](Invoke-Step 'Start opens the menu' $Keys.Start "^Items\. Y button, .+$place\..* Hold X, L or R" 5000)
  [void](Invoke-Step 'hold X' $Keys.X '^X button, Not assigned$' -Hold)
  [void](Invoke-Step 'X held, Right gives X an item' $Keys.Right "^X button, .+$place$")
  [void](Invoke-Step 'X held, Right again' $Keys.Right "^X button, .+$place$")
  [void](Invoke-Step 'release X' $Keys.X "^Y button, .+$place$" -Release)
  [void](Invoke-Step 'hold L' $Keys.L '^L button, Not assigned$' -Hold)
  [void](Invoke-Step 'L held, Down gives L an item' $Keys.Down "^L button, .+$place$")
  [void](Invoke-Step 'release L' $Keys.L "^Y button, .+$place$" -Release)
  [void](Invoke-Step 'hold X again: it kept its item' $Keys.X "^X button, .+$place$" -Hold)
  [void](Invoke-Step 'release X' $Keys.X "^Y button, .+$place$" -Release)
  Send-KeyDown $Keys.Y; Start-Sleep -Milliseconds 300
  try { [void](Invoke-Step 'Y held, Right moves the Y item' $Keys.Right '^Moved to row \d, column \d$') }
  finally { Send-KeyUp $Keys.Y }
  [void](Invoke-Step 'D reads the item at its new place' $Keys.Describe "^Items\. Y button, .+$place\. ")
  Send-Key $Keys.Start; Start-Sleep -Seconds 2
} catch {
  Write-TestStop "$_"
} finally {
  foreach ($k in $Keys.X, $Keys.L, $Keys.Y) { Send-KeyUp $k }
  Complete-TestRun $game $Backup
}
