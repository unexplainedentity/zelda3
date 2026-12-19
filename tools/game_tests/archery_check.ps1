# The Dark World archery game in the real game (written 2026-12-19): what each shot is said to have
# hit, and the shots left on the B key (docs/SPEECH_RULES.md, "Archery game"), with the normal
# build. Loads two save states made by windowless.ps1 -Program archery_room -Mode saves (-States, its
# saves folder),
# copied to slots 1 and 2 (F2 and F3) for the run and then removed. It won't overwrite a save state
# already there. Four parts (-Runs picks them):
#   visit  Walks into the house, talks to the man, pays, shoots right, left, down and up, then out
#          through the door; B before, during and after; nothing said for Y with no shots left; then
#          a second game, up to its five shots.
#   aimed  Five hits in a row at the rehearsed moments, and the rupees before and after.
#   misses A hand, and then the curtain behind the targets, each at a rehearsed moment.
#   quick  Y pressed as fast as possible until the shots are gone: five results, none lost. The game
#          allows one arrow in the air at a time (AncillaAdd_CheckForPresence, src/ancilla.c), so
#          presses before it lands do nothing and use no shot.
# The save is restored from -Backup. About two minutes.
param([Parameter(Mandatory)][string]$OutDir, [Parameter(Mandatory)][string]$Backup,
      [Parameter(Mandatory)][string]$States, [string]$Runs = 'visit,aimed,misses,quick',
      [string]$Config = 'tools\game_tests\configs\zelda3.itemsreplay2.ini')
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
Initialize-TestRun $OutDir
$game = $null
$slots = @{}
$LoadOutside = 0x71; $LoadGame = 0x72   # F2, F3: save1.sav, save2.sav
$result = '^(\d+ rupees\.|Missed, (hand|curtain|left wall|right wall|bottom wall|door)\.)$'

function Get-Results([int]$From) { @(Get-SpokenSince $From | Where-Object { $_ -match $result }) }
function Get-Rupees { [int]((Invoke-Step 'R' $Keys.HudRupees '^\d+ rupees?\.$') -replace '\D', '') }
# Faces a way with a tap, shoots, and checks the one line said.
function Invoke-Shot([string]$Label, [int]$Way, [string]$Expect) {
  if ($Way) { Send-Key $Way 50; Start-Sleep -Milliseconds 150 }
  $m = Get-LogCount
  Send-Key $Keys.Y 80
  $hit = Wait-Log $result $m 2500
  if (-not $hit) { throw "${Label}: nothing was said" }
  if ($hit -notmatch $Expect) { throw "${Label}: expected /$Expect/, said '$hit'" }
  Write-TestOk "$Label | $hit"
  Start-Sleep -Milliseconds 300
  return $hit
}
# From beside the man: A through his messages until B gives five shots. While a message is open
# the shots aren't drawn, so B must not give them.
function Start-Archery([string]$Label) {
  $m = Get-LogCount
  Send-Key $Keys.A
  if (-not (Wait-Log '^mode 0x0E ' $m 2000 -Note)) { throw "${Label}: A beside the man opened no message" }
  Start-Sleep -Milliseconds 1500
  [void](Invoke-Step "$Label, B while he talks" $Keys.HudAmmo '^\d+ bombs?, \d+ arrows?\.$')
  for ($i = 0; $i -lt 14; $i++) {
    Send-Key $Keys.A
    Start-Sleep -Milliseconds 900
    $m = Get-LogCount
    Send-Key $Keys.HudAmmo
    $hit = Wait-Log '^5 shots left\. \d+ bombs?, \d+ arrows?\.$' $m 800
    if ($hit) { Write-TestOk "$Label, B | $hit"; Start-Sleep -Milliseconds 800; return }
  }
  throw "${Label}: B never gave five shots"
}
function Start-Loaded([int]$Vk, [string]$Mode) {
  $script:game = Start-TestGame $Config
  Start-Sleep -Milliseconds 2500
  $m = Get-LogCount
  Send-Key $Vk 60
  if (-not (Wait-Log "^mode $Mode " $m 5000 -Note)) { throw 'the save state did not load' }
}

try {
  foreach ($n in 1, 2) {
    $to = Join-Path (Get-RepoRoot) "saves\save$n.sav"
    if (Test-Path $to) { throw "saves\save$n.sav exists already; move it first" }
    Copy-Item (Join-Path $States "save$n.sav") $to
    $slots[$n] = $to
  }
  $aim = @(Get-Content (Join-Path $States 'aim.txt') | ForEach-Object { [int]$_ })

  foreach ($r in ($Runs -split ',')) {
    switch ($r) {
      'visit' {
        Start-Loaded $LoadOutside '0x09'
        Start-Sleep -Milliseconds 500
        $m = Get-LogCount
        Send-KeyDown $Keys.Up
        $in = Wait-Log '^mode 0x07 ' $m 8000 -Note
        Start-Sleep -Milliseconds 2500              # in, and up to the counter
        Send-KeyUp $Keys.Up
        if (-not $in) { throw 'Link did not get into the house' }
        Send-Key $Keys.Right 1500                   # along it, until the man stops him
        Start-Sleep -Milliseconds 300
        [void](Invoke-Step 'B before paying' $Keys.HudAmmo '^\d+ bombs?, \d+ arrows?\.$')
        $before = Get-Rupees
        Start-Archery 'first game'
        Save-GameShot $game (Join-Path $OutDir 'five_shots.png')
        $won = 0
        # Link still faces the man, on the right, so the first shot needs no turn.
        [void](Invoke-Shot 'as he stands after talking' 0 '^Missed, right wall\.$')
        [void](Invoke-Step 'B' $Keys.HudAmmo '^4 shots left\. \d+ bombs?, \d+ arrows?\.$')
        Save-GameShot $game (Join-Path $OutDir 'four_shots.png')
        [void](Invoke-Shot 'left' $Keys.Left '^Missed, left wall\.$')
        [void](Invoke-Shot 'down' $Keys.Down '^Missed, bottom wall\.$')
        $up = Invoke-Shot 'up' $Keys.Up '^(Missed, (hand|curtain)|4 rupees)\.$'
        if ($up -match '^(\d+) rupees') { $won += [int]$Matches[1] }
        [void](Invoke-Step 'B' $Keys.HudAmmo '^1 shot left\. \d+ bombs?, \d+ arrows?\.$')
        Send-Key $Keys.Left 480                     # in line with the door, about 44 pixels
        $door = Invoke-Shot 'down, in line with the door' $Keys.Down '^Missed, (door|bottom wall)\.$'
        [void](Invoke-Step 'B' $Keys.HudAmmo '^No shots left\. \d+ bombs?, \d+ arrows?\.$')
        Save-GameShot $game (Join-Path $OutDir 'no_shots.png')
        $m = Get-LogCount
        Send-Key $Keys.Y 80
        Start-Sleep -Milliseconds 1800
        $extra = @(Get-SpokenSince $m)
        if ($extra.Count) { throw "Y with no shots left: $($extra.Count) lines were said" }
        Write-TestOk 'Y with no shots left | nothing said'
        Start-Sleep -Milliseconds 1500
        Send-Key $Keys.Up 800; Send-Key $Keys.Right 1500
        Start-Sleep -Milliseconds 300
        Start-Archery 'second game'
        # If the first try at the door met the wall beside it, try again from a little further on.
        $door2 = $door
        Send-Key $Keys.Left 440
        for ($i = 0; $i -lt 5 -and $door2 -notmatch 'door'; $i++) {
          $door2 = Invoke-Shot 'down, in line with the door' $Keys.Down '^Missed, (door|bottom wall)\.$'
          Send-Key $Keys.Left 60
        }
        if ($door2 -notmatch 'door') { throw 'no shot went out through the door' }
        Start-Sleep -Milliseconds 1000
        $after = Get-Rupees
        if ($after -ne $before - 40 + $won) { throw "rupees: $before, then $after after two games and $won won" }
        Write-TestOk "rupees | $before, then $after after paying twice and winning $won"
      }
      'aimed' {
        # The presses are timed from the one that loads the save state; a frame is 1000/60 ms.
        $want = '4 rupees. 8 rupees. 16 rupees. 32 rupees. 64 rupees.'
        $done = $false
        Start-Loaded $LoadGame '0x07'
        for ($try = 1; $try -le 3 -and -not $done; $try++) {
          $clock = [System.Diagnostics.Stopwatch]::StartNew()
          $m = Get-LogCount
          $t0 = $clock.ElapsedMilliseconds
          Send-Key $LoadGame 60
          Start-Sleep -Milliseconds 700
          $before = Get-Rupees
          $m = Get-LogCount
          for ($i = 0; $i -lt 5; $i++) {
            $at = $t0 + [int]($aim[$i] * 1000 / 60)
            while ($clock.ElapsedMilliseconds -lt $at) { Start-Sleep -Milliseconds 1 }
            Send-Key $Keys.Y 80
            if ($i -in 0, 2, 4) { Start-Sleep -Milliseconds 800; Save-GameShot $game (Join-Path $OutDir "hit_$($i + 1).png") }
          }
          Start-Sleep -Milliseconds 2500
          $said = (Get-Results $m) -join ' '
          $after = Get-Rupees
          $sum = 0; [regex]::Matches($said, '(\d+) rupees') | ForEach-Object { $sum += [int]$_.Groups[1].Value }
          if ($after -ne $before + $sum) { throw "said '$said', but the rupees went from $before to $after" }
          if ($said -eq $want) { $done = $true; Write-TestOk "five hits in a row, try $try | $said | $before rupees, then $after" }
          else { Write-TestNote "try $try missed the planned moments: $said | $before rupees, then $after, which matches" }
        }
        if (-not $done) { throw 'no try gave five hits in a row' }
        [void](Invoke-Step 'B' $Keys.HudAmmo '^No shots left\. ')
      }
      'misses' {
        Start-Loaded $LoadGame '0x07'
        foreach ($i in 5, 6) {
          $expect = @{ 5 = 'Missed, hand.'; 6 = 'Missed, curtain.' }[$i]
          $done = $false
          for ($try = 1; $try -le 3 -and -not $done; $try++) {
            $clock = [System.Diagnostics.Stopwatch]::StartNew()
            Send-Key $LoadGame 60
            $m = Get-LogCount
            $at = [int]($aim[$i] * 1000 / 60)
            while ($clock.ElapsedMilliseconds -lt $at) { Start-Sleep -Milliseconds 1 }
            Send-Key $Keys.Y 80
            $hit = Wait-Log $result $m 2500
            if ($hit -eq $expect) { $done = $true; Write-TestOk "planned miss, try $try | $hit" }
            else { Write-TestNote "try $try missed the planned moment: '$hit'" }
            if ($done) { Save-GameShot $game (Join-Path $OutDir "miss_$i.png") }
          }
          if (-not $done) { throw "no try gave '$expect'" }
        }
      }
      'quick' {
        Start-Loaded $LoadGame '0x07'
        Start-Sleep -Milliseconds 700
        $before = Get-Rupees
        $m = Get-LogCount
        for ($i = 0; $i -lt 22; $i++) { Send-Key $Keys.Y 60; Start-Sleep -Milliseconds 160 }
        Start-Sleep -Milliseconds 2500
        [void](Invoke-Step 'B' $Keys.HudAmmo '^No shots left\. ')
        $all = Get-Results $m
        if ($all.Count -ne 5) { throw "the five shots gave $($all.Count) results: $($all -join ' ')" }
        $after = Get-Rupees
        $sum = 0; [regex]::Matches(($all -join ' '), '(\d+) rupees') | ForEach-Object { $sum += [int]$_.Groups[1].Value }
        if ($after -ne $before + $sum) { throw "said '$($all -join ' ')', but the rupees went from $before to $after" }
        Write-TestOk "five quick shots | $($all -join ' ') | $before rupees, then $after"
      }
      default { throw "no steps for '$r'" }
    }
    Get-NotesSince $game.LogStart | Where-Object { $_ -match '^write guard: checked' } | ForEach-Object { Write-TestNote $_ }
    Stop-TestGame $game
    Get-NotesSince $game.LogStart | Where-Object { $_ -match '^write guard' } | Select-Object -Last 1 | ForEach-Object { Write-TestNote $_ }
    $game = $null
  }
} catch {
  Write-TestStop "$_"
  if ($game) { Save-GameShot $game (Join-Path $OutDir 'stopped.png') }
} finally {
  Complete-TestRun $game $Backup
  foreach ($f in $slots.Values) { Remove-Item $f -Force }
}
