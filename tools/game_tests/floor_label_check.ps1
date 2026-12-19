# Floor label (written 2026-12-19): replays a chapter with the normal build and checks the dungeon
# floor labels the mod speaks, "1F", "B1" (docs/SPEECH_RULES.md, "Floor label"). After the first
# one it turns fast-forward off (T), so the next comes at normal speed, and saves a picture of it
# (<OutDir>\label.png; the label is drawn under the hearts for about 3 seconds). Then it goes back
# to fast-forward for the rest. Stairs and falls move one floor at a time, so two labels in a row
# may differ by more than one floor only if Link went in through another entrance between them:
# those are listed to look at, not failed. Replays save over saves\sram.dat, so it is restored.
param([Parameter(Mandatory)][string]$OutDir, [Parameter(Mandatory)][string]$Backup,
      [int]$Chapter = 1, [int]$SlowTimeoutSec = 180, [int]$RestSec = 30,
      [string]$Config = 'tools\game_tests\configs\zelda3.itemsreplay2.ini')
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
Initialize-TestRun $OutDir
$game = $null
$label = '^(\d{1,2}F|B\d)\.$'
function Get-FloorNumber([string]$s) { if ($s -match '^B(\d)') { -[int]$Matches[1] } else { [int]($s -replace '\D', '') - 1 } }
try {
  $game = Start-TestGame $Config
  Start-Sleep -Milliseconds 1500
  $m = Get-LogCount
  Send-Key $Keys["Ch$Chapter"]
  if (-not (Wait-Log '^mode 0x0[79] ' $m 15000 -Note)) {
    Send-Key $Keys["Ch$Chapter"]   # a press can be lost at the title
    if (-not (Wait-Log '^mode 0x0[79] ' $m 15000 -Note)) { throw "chapter $Chapter replay did not start" }
  }
  Write-TestNote "chapter $Chapter replaying (fast-forward)"
  if (-not (Wait-Log $label $m 60000)) { throw 'no floor label was spoken' }
  Send-Key $Keys.ReplayTurbo
  Start-Sleep -Milliseconds 300
  $slow = Get-LogCount
  Write-TestNote 'fast-forward off, waiting for the next label'
  $hit = Wait-Log $label $slow ($SlowTimeoutSec * 1000)
  if (-not $hit) { throw "no label at normal speed within $SlowTimeoutSec s" }
  Start-Sleep -Milliseconds 700   # the new room fades in under the label
  Save-GameShot $game (Join-Path $OutDir 'label.png')
  Write-TestOk "at normal speed | $hit (picture saved)"
  Send-Key $Keys.ReplayTurbo
  Start-Sleep -Seconds $RestSec
  $all = @(Get-SpokenSince $m | Where-Object { $_ -match $label })
  Write-TestOk "chapter $Chapter labels, in order | $($all -join ' ')"
  for ($i = 1; $i -lt $all.Count; $i++) {
    if ([Math]::Abs((Get-FloorNumber $all[$i]) - (Get-FloorNumber $all[$i - 1])) -gt 1) { Write-TestNote "look at: $($all[$i - 1]) then $($all[$i])" }
  }
} catch {
  Write-TestStop "$_"
} finally {
  Complete-TestRun $game $Backup
}
