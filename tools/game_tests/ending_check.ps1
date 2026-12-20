# The ending in the real game (written 2026-12-20), with the normal build at normal speed: the
# captions, the credits, "Quest History", "The End", and D, H and Home in each
# (docs/SPEECH_RULES.md, "The ending"). Loads save states made by windowless.ps1 -Program
# ending_text -Mode saves (-States, its saves folder), copied to slots 3 to 5 (F4 to F6) for the
# run and then removed; it won't overwrite any already there. About two and a half minutes. No
# keys are needed but the ones it presses: nothing in the ending reads the buttons.
#   F4  the start of the first scene    F5  the end of the last scene    F6  before "Quest History"
# Saves a picture at each stage (<OutDir>\*.png). Their text is the game's: keep them out of the
# repo. The ending saves the game, so the save is restored from -Backup.
param([Parameter(Mandatory)][string]$OutDir, [Parameter(Mandatory)][string]$Backup,
      [Parameter(Mandatory)][string]$States,
      [string]$Config = 'tools\game_tests\configs\zelda3.items.ini')
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
Initialize-TestRun $OutDir
$game = $null; $slots = @()
$LoadScenes = 0x73; $LoadLastScene = 0x74; $LoadQuest = 0x75   # F4 to F6: save3.sav to save5.sav
$notShown = '^Status not shown\.$'
function Shot([string]$Name) { Save-GameShot $game (Join-Path $OutDir "$Name.png") }
# The next line the mod says by itself, after line From.
function Wait-Line([string]$Label, [string]$Expect, [int]$From, [int]$TimeoutMs) {
  $hit = Wait-Log $Expect $From $TimeoutMs
  if (-not $hit) { throw "${Label}: not said in $($TimeoutMs / 1000) s" }
  Write-TestOk "$Label | $hit"
  return $hit
}
try {
  foreach ($n in 3, 4, 5) {
    $to = Join-Path (Get-RepoRoot) "saves\save$n.sav"
    if (Test-Path $to) { throw "saves\save$n.sav exists already; move it first" }
    Copy-Item (Join-Path $States "save$n.sav") $to
    $slots += $to
  }
  $game = Start-TestGame $Config
  Start-Sleep -Milliseconds 2500

  # The first two scenes.
  $m = Get-LogCount
  Send-Key $LoadScenes 60
  $caption = Wait-Line 'first caption' '^[A-Z][a-z ]+\. Hyrule Castle\.$' $m 5000
  Start-Sleep -Seconds 4
  Shot 'scene1'
  [void](Invoke-Step 'D' $Keys.Describe "^$([regex]::Escape($caption))$")
  [void](Invoke-Step 'H' $Keys.HudLife $notShown)
  [void](Invoke-Step 'Home' $Keys.Home $notShown)
  [void](Wait-Line 'second caption' '^[A-Z][a-z ]+\. Sanctuary\.$' $m 15000)

  # The last scene, then the first names.
  $m = Get-LogCount
  Send-Key $LoadLastScene 60
  [void](Wait-Line 'last caption' '^And the Master Sword .*!$' $m 5000)
  Start-Sleep -Seconds 1
  Shot 'scene16'
  [void](Wait-Line 'first heading' '^Executive producer\.$' $m 20000)
  $m = Get-LogCount
  [void](Wait-Line 'its name' '^[A-Z][a-z]+ [A-Z][a-z]+\.$' $m 4000)
  Start-Sleep -Seconds 8
  Shot 'credits'
  $m = Get-LogCount
  [void](Invoke-Step 'D' $Keys.Describe '^Executive producer\. [^.]+\. Producer\. [^.]+\.( Director\.)?$')
  [void](Invoke-Step 'H' $Keys.HudLife $notShown)
  [void](Wait-Line 'the next line after D' '^(Director|[A-Z][a-z]+ [A-Z][a-z]+)\.$' $m 6000)

  # "Quest History" to the end.
  $m = Get-LogCount
  Send-Key $LoadQuest 60
  [void](Wait-Line 'title' '^Quest History\.$' $m 12000)
  [void](Wait-Line 'column headings' '^Location, Games\.$' $m 4000)
  [void](Wait-Line 'first place' '^Castle of Hyrule, \d+\.$' $m 4000)
  Start-Sleep -Seconds 9
  Shot 'quest_history'
  [void](Invoke-Step 'D' $Keys.Describe '^Quest History\. Location, Games\. Castle of Hyrule, \d+\. ')
  [void](Wait-Line 'last place' "^Level 8, Ganon's Tower, \d+\.$" $m 25000)
  [void](Wait-Line 'total' '^Total games played, \d+\.$' $m 12000)
  $places = @(Get-SpokenSince $m | Where-Object { $_ -match '^[^.]+, \d+\.$' -and $_ -notmatch '^Total' })
  if ($places.Count -ne 13) { throw "$($places.Count) places were said, not 13" }
  Write-TestOk "places | $($places.Count)"
  [void](Wait-Line 'the end' '^The End\.$' $m 16000)
  Start-Sleep -Seconds 4
  Shot 'the_end'
  [void](Invoke-Step 'D' $Keys.Describe '^Total games played, \d+\. The End\.$')
  $m = Get-LogCount
  Start-Sleep -Seconds 5
  if (@(Get-SpokenSince $m).Count) { throw 'something was said after the end' }
  Write-TestOk 'nothing more said'
} catch {
  Write-TestStop "$_"
} finally {
  Complete-TestRun $game $Backup
  foreach ($f in $slots) { Remove-Item $f -Force }
}
