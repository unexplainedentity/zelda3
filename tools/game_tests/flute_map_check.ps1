# Flute map (written 2026-12-19): loads a reference chapter that ends in the Dark World with the
# flute, steps out of the doorway, uses the Magic Mirror to reach the Light World, plays the flute
# and checks the map (docs/SPEECH_RULES.md, "Flute map"): the opening line with where Link is, Right
# through all eight and round to 1, Left and Up to 8, Down to 1, D, and a HUD key ("Status not
# shown."). Then it flies to number 4, checks that Link is outdoors there, and plays the flute again:
# "You" must now be the house south of the castle. The mirror sends Link
# back if the Light World spot is blocked, so it tries each chapter in -Chapters until one works.
# Saves a picture of the map at each number (<OutDir>\map_N.png), one after landing and one of the
# map opened there.
param([Parameter(Mandatory)][string]$OutDir, [Parameter(Mandatory)][string]$Backup,
      [string]$Chapters = '7,10,9,11', [string]$Config = 'tools\game_tests\configs\zelda3.items.ini')
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
Initialize-TestRun $OutDir
$game = $null
$spots = 'mountain', 'house south of the mountain', 'village', 'house south of the castle',
         'grass, far east', 'desert', 'swamp', 'lake'
function Get-SpotPattern([int]$N) { "^$N, $($spots[$N - 1])\.$" }
# Opens the item menu, moves Right to the named item, and closes the menu with it on the Y button.
function Select-Item([string]$Name) {
  $said = Invoke-Step "menu for $Name" $Keys.Start '^Items\. ' 5000
  for ($i = 0; $i -lt 21 -and $said -notmatch "^(Items\. )?$Name, row"; $i++) {
    $said = Invoke-Step "Right" $Keys.Right ', row \d, column \d' 2500
  }
  if ($said -notmatch "^(Items\. )?$Name, row") { throw "$Name is not in the menu" }
  Send-Key $Keys.Start; Start-Sleep -Seconds 2
  [void](Invoke-Step "I ($Name)" $Keys.HudItem "^$Name\.$")
}
try {
  $game = Start-TestGame $Config
  Start-Sleep -Seconds 2
  $inLight = $false
  foreach ($c in ($Chapters -split ',' | ForEach-Object { [int]$_ })) {
    if (-not (Test-GameFocus $game)) { throw 'the game window lost focus' }
    Send-Key $Keys["Ch$c"]; Start-Sleep -Seconds 4
    Select-Item 'Magic Mirror'
    Send-Key $Keys.Down 900               # out of the doorway, where the mirror is refused
    Send-Key $Keys.Y                      # the mirror
    Start-Sleep -Seconds 11
    $where = Invoke-Step "chapter $c, after the mirror" $Keys.Describe '^Outdoors' 3000
    if ($where -eq 'Outdoors.') { $inLight = $true; break }
    Write-TestNote "chapter ${c}: still in the Dark World, trying the next chapter"
  }
  if (-not $inLight) { throw 'no chapter reached the Light World' }
  Select-Item 'Flute'
  $m = Get-LogCount
  Send-Key $Keys.Y
  $hit = Wait-Log '^Map\. ' $m 20000
  if ($hit -notmatch '^Map\. You: ([a-z, ]+)\. 1, mountain\.$') { throw "opening line: '$hit'" }
  $you = $Matches[1]
  if ($c -eq 7 -and $you -ne 'swamp') { throw "chapter 7 ends by the swamp, not '$you'" }
  Write-TestOk "map opens | $hit"
  Start-Sleep -Milliseconds 500
  Save-GameShot $game (Join-Path $OutDir 'map_1.png')
  foreach ($n in 2..8) {
    [void](Invoke-Step "Right to $n" $Keys.Right (Get-SpotPattern $n))
    Save-GameShot $game (Join-Path $OutDir "map_$n.png")
  }
  [void](Invoke-Step 'Right wraps to 1' $Keys.Right (Get-SpotPattern 1))
  [void](Invoke-Step 'Left wraps to 8' $Keys.Left (Get-SpotPattern 8))
  [void](Invoke-Step 'Down wraps to 1' $Keys.Down (Get-SpotPattern 1))
  [void](Invoke-Step 'Up wraps to 8' $Keys.Up (Get-SpotPattern 8))
  [void](Invoke-Step 'H on the map' $Keys.HudLife '^Status not shown\.$')
  [void](Invoke-Step 'D on the map' $Keys.Describe "^Map\. 8, lake\. You: $you\.$")
  foreach ($n in 7..4) { [void](Invoke-Step "Left to $n" $Keys.Left (Get-SpotPattern $n)) }
  $m = Get-LogCount
  Send-Key $Keys.A                        # fly
  if (-not (Wait-Log '^mode 0x09 ' $m 10000 -Note)) { throw 'the map did not close' }
  Start-Sleep -Seconds 6                  # the bird sets Link down
  $extra = @(Get-SpokenSince $m)
  if ($extra.Count) { Write-TestNote "spoken while flying: $($extra.Count) line(s)" }
  [void](Invoke-Step 'D after landing' $Keys.Describe '^Outdoors\.$')
  Save-GameShot $game (Join-Path $OutDir 'landed_4.png')
  $m = Get-LogCount
  Send-Key $Keys.Y                        # the flute again, from the landing spot
  $hit = Wait-Log '^Map\. ' $m 20000
  if ($hit -notmatch '^Map\. You: house south of the castle\. 1, mountain\.$') { throw "opening line at 4: '$hit'" }
  Write-TestOk "map opens again at 4 | $hit"
  Start-Sleep -Milliseconds 500
  Save-GameShot $game (Join-Path $OutDir 'map_from_4.png')
} catch {
  Write-TestStop "$_"
  if ($game) { Save-GameShot $game (Join-Path $OutDir 'stopped.png') }
} finally {
  Complete-TestRun $game $Backup
}
