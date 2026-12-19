# Shops (written 2026-12-19): the list on each visit and the line for each item Link reaches
# (docs/SPEECH_RULES.md, "Shops"), in three real shops that the chapter replays walk into, with the
# normal build. In each the replay is stopped and the script walks Link to the items. -Runs picks
# them: potion (chapter 2), the potion shop, where it also takes the bag of powder, which is free;
# kakariko (chapter 2), where it also steps away and back, buys the bombs (50 rupees), leaves and
# comes back in; dark (chapter 6), a Dark World shop; bombs (chapter 12), the bomb shop with the
# red bomb. Saves a picture in each, to check the items and prices by eye.
# A replay is turned to normal speed at the door, found by counting "mode 0x06 entering dungeon"
# notes, because in fast-forward a shop visit is over in a few hundredths of a second. The other
# shops are checked without the game by shops_harness.c. Replays save over saves\sram.dat, so it
# is restored. About two minutes.
param([Parameter(Mandatory)][string]$OutDir, [Parameter(Mandatory)][string]$Backup,
      [string]$Runs = 'potion,kakariko,dark,bombs', [string]$Config = 'tools\game_tests\configs\zelda3.itemsreplay2.ini')
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
Initialize-TestRun $OutDir
$game = $null
$log = Join-Path (Get-RepoRoot) 'access_speech.log'
$item = '^(Red potion|Heart|10 bombs|Blue Shield|Bombs|Red bomb|Green potion|Blue potion|Bag), (\d+ rupees|no price shown)\.$'

# Follows the log from its end, reading only what is added, so that a note is seen within about
# 10 ms: in fast-forward that is already a second or so of play.
$script:tail = $null; $script:doors = 0
function Open-Tail {
  if ($script:tail) { $script:tail.Dispose() }
  $fs = New-Object System.IO.FileStream($log, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, [System.IO.FileShare]::ReadWrite)
  [void]$fs.Seek(0, [System.IO.SeekOrigin]::End)
  $script:tail = New-Object System.IO.StreamReader($fs, [System.Text.Encoding]::UTF8)
  $script:doors = 0
}
function Wait-Door([int]$Count, [int]$TimeoutSec = 180) {
  $until = (Get-Date).AddSeconds($TimeoutSec)
  while ((Get-Date) -lt $until) {
    while ($null -ne ($l = $script:tail.ReadLine())) { if ($l -match '# mode 0x06 ') { $script:doors++ } }
    if ($script:doors -ge $Count) { return $true }
    Start-Sleep -Milliseconds 5
  }
  return $false
}
function Start-Chapter([int]$Chapter) {
  $script:game = Start-TestGame $Config
  Start-Sleep -Milliseconds 1500
  Open-Tail
  $m = Get-LogCount
  Send-Key $Keys["Ch$Chapter"]
  if (-not (Wait-Log '^mode 0x0[79] ' $m 15000 -Note)) {
    Send-Key $Keys["Ch$Chapter"]   # a press can be lost at the title
    if (-not (Wait-Log '^mode 0x0[79] ' $m 15000 -Note)) { throw "chapter $Chapter replay did not start" }
  }
  Write-TestNote "chapter $Chapter replaying (fast-forward)"
}
# Waits for the Nth door in fast-forward, goes to normal speed, and waits for the shop's list.
function Enter-Shop([string]$Label, [int]$Door, [string]$List) {
  if (-not (Wait-Door $Door)) { throw "${Label}: door $Door not reached" }
  Send-Key $Keys.ReplayTurbo 60
  $m = [Math]::Max(0, (Get-LogCount) - 40)
  $hit = Wait-Log $List $m 60000
  if (-not $hit) { throw "${Label}: the list was not said" }
  Write-TestOk "$Label, list | $hit"
}
# Short steps in one direction until an item line matching Pattern is said.
function Step-Until([string]$Label, [int]$Vk, [string]$Pattern, [int]$HoldMs = 120, [int]$Max = 14) {
  $m = Get-LogCount
  for ($i = 0; $i -lt $Max; $i++) {
    Send-Key $Vk $HoldMs
    $hit = Wait-Log $Pattern $m 400
    if ($hit) { Write-TestOk "$Label | $hit"; Start-Sleep -Milliseconds 300; return $hit }
  }
  $other = @(Get-SpokenSince $m | Where-Object { $_ -match $item }) -join ' / '
  throw "${Label}: expected /$Pattern/ within $Max steps; item lines: '$other'"
}
function Get-Rupees { [int]((Invoke-Step 'R' $Keys.HudRupees '^\d+ rupees?\.$') -replace '\D', '') }
# Closes a message: A until the game is back in the room.
function Close-Box {
  for ($i = 0; $i -lt 12; $i++) {
    $m = Get-LogCount
    Send-Key $Keys.A
    if (Wait-Log '^mode 0x07 ' $m 900 -Note) { return }
  }
  throw 'the message did not close'
}
try {
  foreach ($r in ($Runs -split ',')) {
    $chapter = @{ potion = 2; kakariko = 2; dark = 6; bombs = 12 }[$r]
    if (-not $chapter) { throw "no shop steps for '$r'" }
    Start-Chapter $chapter
    switch ($r) {
      'potion' {
        Enter-Shop 'potion shop' 7 '^Red potion, 120 rupees\. Green potion, 60 rupees\. Blue potion, 160 rupees\. Bag beside the shopkeeper, no price shown\.$'
        Send-Key $Keys.StopReplay 60
        Start-Sleep -Milliseconds 300
        Save-GameShot $game (Join-Path $OutDir 'potion.png')
        # The bag is a step right of the door and up.
        $m = Get-LogCount; $hit = $null
        foreach ($vk in @($Keys.Right, $Keys.Right) + @($Keys.Up) * 12) {
          Send-Key $vk 120
          if ($hit = Wait-Log '^Bag, no price shown\.$' $m 400) { break }
        }
        if (-not $hit) { throw 'the bag was not reached' }
        Write-TestOk "to the bag | $hit"
        $before = Get-Rupees
        $m = Get-LogCount
        Send-Key $Keys.A
        if (-not (Wait-Log '^mode 0x0E ' $m 8000 -Note)) { throw 'A beside the bag opened no message' }
        Start-Sleep -Seconds 2
        Close-Box
        Start-Sleep -Seconds 1
        $extra = @(Get-SpokenSince $m | Where-Object { $_ -match $item })
        if ($extra.Count) { throw "an item was said after taking the bag: $($extra -join ' / ')" }
        $after = Get-Rupees
        if ($after -ne $before) { throw "the bag cost $($before - $after) rupees" }
        Write-TestOk "took the bag | $before rupees, then $after; nothing more said"
        Save-GameShot $game (Join-Path $OutDir 'potion_taken.png')
        Send-Key $Keys.Left 200; Start-Sleep -Milliseconds 300
        [void](Step-Until 'up to the green pot' $Keys.Up '^Green potion, 60 rupees\.$' 100 20)
        [void](Step-Until 'left' $Keys.Left '^Red potion, 120 rupees\.$')
        [void](Step-Until 'right' $Keys.Right '^Green potion, 60 rupees\.$')
        [void](Step-Until 'right' $Keys.Right '^Blue potion, 160 rupees\.$')
      }
      'kakariko' {
        $list = '^Red potion, 150 rupees\. Heart, 10 rupees\. 10 bombs, 50 rupees\.$'
        Enter-Shop 'Kakariko' 9 $list
        Send-Key $Keys.StopReplay 60
        Start-Sleep -Milliseconds 300
        Save-GameShot $game (Join-Path $OutDir 'kakariko.png')
        Send-Key $Keys.Down 350; Start-Sleep -Milliseconds 300
        [void](Step-Until 'up to the row' $Keys.Up $item)
        [void](Step-Until 'left' $Keys.Left '^Red potion, 150 rupees\.$')
        [void](Step-Until 'right' $Keys.Right '^Heart, 10 rupees\.$')
        [void](Step-Until 'right' $Keys.Right '^10 bombs, 50 rupees\.$')
        Send-Key $Keys.Down 500; Start-Sleep -Milliseconds 300
        [void](Step-Until 'away and back' $Keys.Up '^10 bombs, 50 rupees\.$')
        $before = Get-Rupees
        $m = Get-LogCount
        Send-Key $Keys.A
        if (-not (Wait-Log '^mode 0x0E ' $m 3000 -Note)) { throw 'A beside the bombs opened no message' }
        Start-Sleep -Seconds 2
        Close-Box
        Start-Sleep -Seconds 1
        $extra = @(Get-SpokenSince $m | Where-Object { $_ -match $item })
        $after = Get-Rupees
        Save-GameShot $game (Join-Path $OutDir 'kakariko_bought.png')
        if ($after -ne $before - 50) { throw "the bombs cost $($before - $after) rupees, not 50" }
        if ($extra.Count) { throw "an item was said after buying: $($extra -join ' / ')" }
        Write-TestOk "bought the bombs | $before rupees, then $after; nothing more said"
        [void](Step-Until 'left, past the empty place' $Keys.Left '^Heart, 10 rupees\.$')
        $m = Get-LogCount
        $out = $null                      # the door is below the heart; Link is up to 20 pixels right of it
        for ($i = 0; $i -lt 8 -and -not $out; $i++) {
          Send-KeyDown $Keys.Down
          $out = Wait-Log '^mode 0x09 ' $m 1600 -Note
          Send-KeyUp $Keys.Down
          if (-not $out) { Send-Key $Keys.Left 60 }
        }
        if (-not $out) { throw 'Link did not leave the shop' }
        Start-Sleep -Seconds 1
        $m = Get-LogCount
        Send-KeyDown $Keys.Up
        $in = Wait-Log '^mode 0x0E ' $m 12000 -Note     # the shopkeeper's greeting
        Send-KeyUp $Keys.Up
        if (-not $in) { throw 'no greeting on coming back in' }
        if (Get-SpokenSince $m | Where-Object { $_ -match $list }) { throw 'the list was said before the greeting closed' }
        Start-Sleep -Seconds 2
        Close-Box
        $hit = Wait-Log $list $m 3000
        if (-not $hit) { throw 'no list on the second visit' }
        Write-TestOk "second visit, restocked | $hit"
      }
      'dark' {
        Enter-Shop 'Dark World shop' 1 '^Red potion, 150 rupees\. Blue Shield, 50 rupees\. 10 bombs, 50 rupees\.$'
        Send-Key $Keys.StopReplay 60
        Start-Sleep -Milliseconds 300
        Save-GameShot $game (Join-Path $OutDir 'dark_world.png')
        Send-Key $Keys.Down 350; Start-Sleep -Milliseconds 300
        [void](Step-Until 'up to the row' $Keys.Up $item)
        [void](Step-Until 'left' $Keys.Left '^Red potion, 150 rupees\.$')
        [void](Step-Until 'right' $Keys.Right '^Blue Shield, 50 rupees\.$')
        [void](Step-Until 'right' $Keys.Right '^10 bombs, 50 rupees\.$')
      }
      'bombs' {
        Enter-Shop 'bomb shop' 1 '^Red bomb, bombs, no prices shown\.$'
        Send-Key $Keys.StopReplay 60
        Start-Sleep -Milliseconds 300
        Save-GameShot $game (Join-Path $OutDir 'bomb_shop.png')
        [void](Step-Until 'up to the pile' $Keys.Up '^Bombs, no price shown\.$' 120 25)
        [void](Step-Until 'left' $Keys.Left '^Red bomb, no price shown\.$')
      }
    }
    Stop-TestGame $game
    $game = $null
    Copy-Item $Backup (Join-Path (Get-RepoRoot) 'saves\sram.dat') -Force
  }
} catch {
  Write-TestStop "$_"
  if ($game) { Save-GameShot $game (Join-Path $OutDir 'stopped.png') }
} finally {
  if ($script:tail) { $script:tail.Dispose() }
  Complete-TestRun $game $Backup
}
