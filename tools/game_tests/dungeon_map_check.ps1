# The dungeon map (written 2026-12-20): loads reference chapter 1, which starts in the Sanctuary, and
# checks the map's opening line, the overview (M), the cursor's room in full (D), the arrows and a
# second press past "Not shown.", the floor keys (Page Up and Page Down, and C and V, the bumpers'
# keys), a HUD key ("Status not shown."), closing it, and that the arrows walk Link again afterwards.
# The lines come from windowless.ps1 -Program dungeon_map_floors -Mode game, which also checks every
# floor of every map. Wording: docs/SPEECH_RULES.md, "Dungeon map". Saves a picture of each floor.
# About a minute.
param([Parameter(Mandatory)][string]$OutDir, [Parameter(Mandatory)][string]$Backup,
      [string]$Config = 'tools\game_tests\configs\zelda3.items.ini')
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
Initialize-TestRun $OutDir
$game = $null
$opening = '^Map\. 1F\. Center\. Tall, in the middle\. You, north\. Openings: south\.$'
try {
  $game = Start-TestGame $Config
  Start-Sleep -Seconds 2
  Send-Key $Keys.Ch1; Start-Sleep -Seconds 4
  [void](Invoke-Step 'S opens the map' $Keys.X $opening 6000)
  Save-GameShot $game (Join-Path $OutDir 'map_1F.png')
  [void](Invoke-Step 'M, the overview' $Keys.MapOverview '^3 floors, 2F to B1\. You are on 1F, center\. Stairs: upper, center; bottom, right, 2 of them\. B1\. Stairs: upper, center; lower, right\.$')
  [void](Invoke-Step 'D, the room in full' $Keys.Describe '^1F\. Center\. Tall room, in the middle\. Explored\. You are here, north\. Openings: south, in the middle\.$')
  [void](Invoke-Step 'Up' $Keys.Up '^No opening\. Upper\. Wide, south half\. Openings: north\.$')
  [void](Invoke-Step 'Down' $Keys.Down '^No opening\. Center\. Tall, in the middle\. You, north\. Openings: south\.$')
  [void](Invoke-Step 'Down, where nothing is drawn' $Keys.Down '^Not shown\.$')
  [void](Invoke-Step 'Left, no rooms' $Keys.Left '^No rooms west\.$')
  [void](Invoke-Step 'Down again, after Left: a first press' $Keys.Down '^Not shown\.$')
  [void](Invoke-Step 'D between the two presses' $Keys.Describe '^1F\. Center\. ')
  [void](Invoke-Step 'Down, the second press' $Keys.Down '^Beyond\. Bottom, right\. Wide, north half\. 2 stairs\. No openings\.$')
  [void](Invoke-Step 'Left, back to the Sanctuary' $Keys.Left '^No opening\. Center\. Tall, in the middle\. You, north\. Openings: south\.$')
  [void](Invoke-Step 'Right' $Keys.Right '^No opening\. Bottom, right\. Wide, north half\. 2 stairs\. No openings\.$')
  [void](Invoke-Step 'Page Up to 2F' $Keys.FloorUp '^2F\. Bottom, right\. Large\. Stairs\. Openings: south\.$')
  Start-Sleep -Seconds 1
  Save-GameShot $game (Join-Path $OutDir 'map_2F.png')
  [void](Invoke-Step 'Page Up at the top' $Keys.FloorUp '^No floor above\.$')
  [void](Invoke-Step 'Page Down to 1F' $Keys.FloorDown '^1F\. Bottom, right\. Wide, north half\. 2 stairs\. No openings\.$')
  [void](Invoke-Step 'Page Down to B1' $Keys.FloorDown '^B1\. Lower, right\. Wide, in the middle\. Stairs\. Openings: north\.$')
  Start-Sleep -Seconds 1
  Save-GameShot $game (Join-Path $OutDir 'map_B1.png')
  [void](Invoke-Step 'Page Down at the bottom' $Keys.FloorDown '^No floor below\.$')
  [void](Invoke-Step 'V, the right bumper, to 1F' $Keys.R '^1F\. ')
  [void](Invoke-Step 'C, the left bumper, to B1' $Keys.L '^B1\. ')
  [void](Invoke-Step 'H on the map' $Keys.HudLife '^Status not shown\.$')
  $m = Get-LogCount
  Send-Key $Keys.X
  if (-not (Wait-Log '^mode 0x07 ' $m 6000 -Note)) { throw 'the map did not close' }
  Start-Sleep -Seconds 1
  if (@(Get-SpokenSince $m).Count) { throw 'something was said while closing the map' }
  Write-TestOk 'S closes the map, nothing said'
  $m = Get-LogCount
  foreach ($vk in $Keys.MapOverview, $Keys.FloorUp, $Keys.FloorDown) { Send-Key $vk; Start-Sleep -Milliseconds 300 }
  if (@(Get-SpokenSince $m).Count) { throw 'a map key spoke with the map closed' }
  Write-TestOk 'M, Page Up and Page Down say nothing off the map'
  [void](Invoke-Step 'D in play' $Keys.Describe '^Indoors\.$')
  Send-Key $Keys.Down 2700               # Link walks south into the middle third of his room
  [void](Invoke-Step 'S opens it again, Link has moved' $Keys.X '^Map\. 1F\. Center\. Tall, in the middle\. You, middle\. Openings: south\.$' 6000)
  Send-Key $Keys.X; Start-Sleep -Seconds 2
} catch {
  Write-TestStop "$_"
  if ($game) { Save-GameShot $game (Join-Path $OutDir 'stopped.png') }
} finally {
  Complete-TestRun $game $Backup
}
