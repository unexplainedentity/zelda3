# Item-menu sweep (first used 2026-12-09 as item_menu_all.ps1): for each reference chapter given,
# load it (LoadRef), open the item menu, press End, then walk Right through every owned item, and
# Down through every bottle on the first bottle met. Checks that each item is said with its row and
# column, that a bottle change is said without them, and that End includes "Do, A button".
# With -Shots, saves a picture of the menu at each step (<OutDir>\chNN_*.png).
# Chapter 13 loads into the credits, so it has no menu.
param([Parameter(Mandatory)][string]$OutDir, [Parameter(Mandatory)][string]$Backup,
      [string]$Chapters = '1,2,3,4,5,6,7,8,9,10,11,12', [switch]$Shots,
      [string]$Config = 'tools\game_tests\configs\zelda3.items.ini')
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
Initialize-TestRun $OutDir
$game = $null
$item = ', row \d, column \d(\. Up and down change bottle)?$'
function Shot([string]$Name) { if ($Shots) { Start-Sleep -Milliseconds 500; Save-GameShot $game (Join-Path $OutDir "$Name.png") } }
try {
  $game = Start-TestGame $Config
  Start-Sleep -Seconds 2
  foreach ($c in ($Chapters -split ',' | ForEach-Object { [int]$_ })) {
    $tag = 'ch{0:D2}' -f $c
    if (-not (Test-GameFocus $game)) { throw 'the game window lost focus' }
    $m = Get-LogCount
    Send-Key $Keys["Ch$c"]
    # From the title the load is noted as a mode change; between chapters the game stays in play.
    [void](Wait-Log '^mode 0x0[79] ' $m 2500 -Note)
    Start-Sleep -Seconds 2
    $open = Invoke-Step "$tag Start" $Keys.Start "^Items\. .+$($item -replace '\$$', '')\.$" 5000
    Shot "${tag}_open"
    [void](Invoke-Step "$tag End" $Keys.End "^Items\. .+, row \d, column \d\. .*Do, A button: .+\.$" 3000)
    $first = $open -replace '^Items\. ', '' -replace '\. Up and down change bottle\.?$', '' -replace '\.$', ''
    $bottles = $false
    for ($i = 1; $i -le 21; $i++) {
      $said = Invoke-Step "$tag Right $i" $Keys.Right $item 2000
      Shot ("${tag}_i{0:D2}" -f $i)
      if (-not $bottles -and $said -match 'bottle \d of (\d), row') {
        $bottles = $true
        $n = [int]$Matches[1]
        for ($b = 2; $b -le $n; $b++) {   # each other bottle, said without row and column
          [void](Invoke-Step "$tag bottle Down" $Keys.Down "bottle \d of $n`$" 2000)
          Shot ("${tag}_i{0:D2}_b$b" -f $i)
        }
      }
      if (($said -replace '\. Up and down change bottle$', '') -eq $first) { break }
    }
    Send-Key $Keys.Start; Start-Sleep -Seconds 2
  }
} catch {
  Write-TestStop "$_"
} finally {
  Complete-TestRun $game $Backup
}
