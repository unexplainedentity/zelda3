# The Dark World digging game in the real game (written 2026-12-19): what each dig turned up and on
# which side, and digs that fail (docs/SPEECH_RULES.md, "Digging game"), with the normal build.
# Loads save states made by windowless.ps1 -Program digging_field -Mode saves (-States, its saves
# folder), copied to slots 3 to 5 (F4 to F6) for the run and then removed; it won't overwrite any
# already there. Two parts (-Runs picks them), each one game of about a minute:
#   visit   Talks to the man, pays, digs the hard ground at the gate ("Can't dig here."), walks in,
#           digs one square twice ("Already dug."), then digs and walks to the side said for each
#           treasure until the game says it was picked up, until the time is up. Checks the rupees,
#           H during the game, and that nothing is said about digging afterwards.
#   chance  What chance decides, loading a state again until it comes: a piece of heart, then
#           walking to it, and a treasure turned back, said again with the new side and taken there.
# The save is restored from -Backup.
param([Parameter(Mandatory)][string]$OutDir, [Parameter(Mandatory)][string]$Backup,
      [Parameter(Mandatory)][string]$States, [string]$Runs = 'visit,chance',
      [string]$Config = 'tools\game_tests\configs\zelda3.itemsreplay2.ini')
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
Initialize-TestRun $OutDir
$game = $null; $slots = @()
$LoadVisit = 0x73; $LoadHeart = 0x74; $LoadBounce = 0x75   # F4 to F6: save3.sav to save5.sav
$thing = '(Green rupee|Blue rupee|Red rupee|Small magic jar|Piece of heart)'
$worth = @{ 'Green rupee' = 1; 'Blue rupee' = 5; 'Red rupee' = 20; 'Small magic jar' = 0; 'Piece of heart' = 0 }
$digLine = "^($thing, (left|right)\.|Already dug\.|Can't dig here\.)$"
function Get-Rupees { [int]((Invoke-Step 'R' $Keys.HudRupees '^\d+ rupees?\.$') -replace '\D', '') }
# One dig, about 0.7 s. Returns the line said, or $null for an empty hole.
function Invoke-Dig { $m = Get-LogCount; Send-Key $Keys.Y 80; $hit = Wait-Log $digLine $m 700; Start-Sleep -Milliseconds 250; return $hit }

function Start-Loaded([int]$Vk) {
  $script:game = Start-TestGame $Config
  Start-Sleep -Milliseconds 2500
  $m = Get-LogCount
  Send-Key $Vk 60
  if (-not (Wait-Log '^mode 0x09 ' $m 5000 -Note)) { throw 'the save state did not load' }
  Start-Sleep -Milliseconds 500
}
# Loads a state and digs after a varying wait, until the first line said matches. Returns the line
# count before the dig.
function Invoke-Luck([string]$Label, [int]$Vk, [string]$Expect, [int]$Max) {
  for ($try = 1; $try -le $Max; $try++) {
    Send-Key $Vk 60
    Start-Sleep -Milliseconds (Get-Random -Minimum 700 -Maximum 1250)
    $m = Get-LogCount
    Send-Key $Keys.Y 80
    $hit = Wait-Log $digLine $m 600
    if ($hit -match $Expect) { Write-TestOk "$Label, try $try | $hit"; return $m }
  }
  throw "${Label}: not in $Max tries"
}

try {
  foreach ($n in 3, 4, 5) {
    $to = Join-Path (Get-RepoRoot) "saves\save$n.sav"
    if (Test-Path $to) { throw "saves\save$n.sav exists already; move it first" }
    Copy-Item (Join-Path $States "save$n.sav") $to
    $slots += $to
  }
  foreach ($r in ($Runs -split ',')) {
    switch ($r) {
      'visit' {
        Start-Loaded $LoadVisit
        $before = Get-Rupees
        Send-Key $Keys.Up 400
        $all = Get-LogCount
        Send-Key $Keys.A
        if (-not (Wait-Log '^mode 0x0E ' $all 2000 -Note)) { throw 'A in front of the man opened no message' }
        Start-Sleep -Milliseconds 1200
        $start = $null
        for ($i = 0; $i -lt 16 -and -not $start; $i++) { Send-Key $Keys.A; $start = Wait-Log '^Timer: 29\.$' $all 1200 }
        if (-not $start) { throw 'the game did not start' }
        $clock = [System.Diagnostics.Stopwatch]::StartNew()
        Write-TestOk "paid and started | $start"

        $hit = Invoke-Dig
        if ($hit -ne "Can't dig here.") { throw "digging at the gate said '$hit'" }
        Write-TestOk "at the gate | $hit"
        Send-Key $Keys.Right 270; Send-Key $Keys.Up 1200
        $got = 0; $tried = 0; $empty = 0; $won = 0; $dugTwice = $false
        $way = $Keys.Left
        while ($clock.ElapsedMilliseconds -lt 24500) {
          $hit = Invoke-Dig
          if (-not $hit -and -not $dugTwice) {
            $hit = Invoke-Dig
            if ($hit -ne 'Already dug.') { throw "digging the same hole again said '$hit'" }
            Write-TestOk "the same hole again | $hit"
            Save-GameShot $game (Join-Path $OutDir 'already_dug.png')
            $dugTwice = $true
          } elseif (-not $hit) {
            $empty++
          } elseif ($hit -match "^$thing, (left|right)\.$") {
            $name = $Matches[1]; $tried++
            if ($tried -eq 1) { Save-GameShot $game (Join-Path $OutDir 'treasure.png') }
            Start-Sleep -Milliseconds 250
            # The last side said: it is corrected if the treasure is turned back.
            $last = @(Get-SpokenSince ((Get-LogCount) - 6) | Where-Object { $_ -match "^$name, (left|right)\.$" }) | Select-Object -Last 1
            $side = if ($last -match 'left') { $Keys.Left } else { $Keys.Right }
            $m = Get-LogCount
            Send-KeyDown $side
            $taken = Wait-Log "^$name(, (?!left|right).*)?$" $m 1800   # pickups.c: "Red rupee", no full stop
            Send-KeyUp $side
            if ($taken) { $got++; $won += $worth[$name]; Write-TestOk "$last walked that way | $taken" }
            else { Write-TestNote "$last not taken in 1.8 s of walking that way" }
            $way = if ($side -eq $Keys.Left) { $Keys.Right } else { $Keys.Left }
            continue
          }
          Send-Key $way 260                                # to the next square
        }
        Write-TestNote "treasures $tried, taken $got; empty holes $empty"
        if ($got -lt 2) { throw 'fewer than two treasures were taken' }
        [void](Invoke-Step 'H' $Keys.HudLife '^Timer: \d+\. Life: ')
        if (-not (Wait-Log '^mode 0x0E ' $all 12000 -Note)) { throw 'the game did not end' }
        $end = $null
        for ($i = 0; $i -lt 60 -and -not $end; $i++) { Start-Sleep -Milliseconds 200; $end = Get-NotesSince $all | Select-Object -Last 1 | Where-Object { $_ -match '^mode 0x0E ' } }
        if (-not $end) { throw 'no message when the time was up' }
        Write-TestOk 'time up | the man''s message'
        Start-Sleep -Seconds 2
        $m = Get-LogCount
        for ($i = 0; $i -lt 8; $i++) { Send-Key $Keys.A; if (Wait-Log '^mode 0x09 ' $m 700 -Note) { break } }
        Start-Sleep -Seconds 2
        $after = Get-Rupees
        if (Get-SpokenSince $m | Where-Object { $_ -match $digLine }) { throw 'something was said about digging after the end' }
        if ($after -lt $before - 80 + $won) { throw "rupees: $before, then $after, though $won were picked up" }
        Write-TestOk "rupees | $before, then $after after paying 80 and picking up at least $won"
      }
      'chance' {
        Start-Loaded $LoadHeart
        [void](Invoke-Luck 'a piece of heart' $LoadHeart '^Piece of heart, right\.$' 45)
        Start-Sleep -Milliseconds 1400
        Save-GameShot $game (Join-Path $OutDir 'heart.png')
        $m = Get-LogCount
        Send-KeyDown $Keys.Right
        $box = Wait-Log '^mode 0x0E ' $m 3000 -Note     # its message, which the game shows
        Send-KeyUp $Keys.Right
        if (-not $box) { throw 'walking right did not reach the piece of heart' }
        Write-TestOk 'walked right | the piece of heart was taken, and the game showed its message'
        Start-Sleep -Milliseconds 800

        $m = Invoke-Luck 'a treasure that is turned back' $LoadBounce "^$thing, right\.$" 25
        $back = Wait-Log "^$thing, left\.$" $m 2500
        if (-not $back) { throw 'the new side was not said' }
        $name = $back -replace ', left\.$', ''
        Write-TestOk "turned back | $back"
        Save-GameShot $game (Join-Path $OutDir 'turned_back.png')
        $m = Get-LogCount
        Send-KeyDown $Keys.Left
        $taken = Wait-Log "^$name$" $m 1800
        Send-KeyUp $Keys.Left
        if (-not $taken) { throw "walking left did not take the $name" }
        Write-TestOk "walked left | $taken"
      }
      default { throw "no steps for '$r'" }
    }
    $from = $game.LogStart
    Stop-TestGame $game
    Get-NotesSince $from | Where-Object { $_ -match '^write guard: checked' } | ForEach-Object { Write-TestNote $_ }
    $game = $null
  }
} catch {
  Write-TestStop "$_"
  if ($game) { Save-GameShot $game (Join-Path $OutDir 'stopped.png') }
} finally {
  Complete-TestRun $game $Backup
  foreach ($f in $slots) { Remove-Item $f -Force }
}
