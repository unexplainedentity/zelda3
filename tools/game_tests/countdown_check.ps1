# Countdowns (written 2026-12-19): replays chapter 7, which plays the digging game, and chapter 12,
# which sets down the super bomb, in fast-forward with the normal build, and checks that the mod said
# the countdown's numbers in order (docs/SPEECH_RULES.md, "Countdowns"). One game per chapter, each
# closed once the numbers have been said. Replays save over saves\sram.dat, so the save is restored
# after each game. In fast-forward the numbers come far faster than in play.
param([Parameter(Mandatory)][string]$OutDir, [Parameter(Mandatory)][string]$Backup,
      [int]$TimeoutSec = 180, [string]$Config = 'tools\game_tests\configs\zelda3.itemsreplay2.ini')
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
Initialize-TestRun $OutDir
$game = $null
$runs = @(
  @{ Chapter = 7;  Name = 'digging game'; Expect = 'Timer: 29\. 20\. 10\. 5\.' },
  @{ Chapter = 12; Name = 'super bomb';   Expect = 'Timer: 3\. 2\. 1\.(?! Timer stopped)' }
)
# The mod's countdown lines since line From, in order, as one line of text.
function Get-Countdown([int]$From) {
  @(Get-SpokenSince $From | Where-Object { $_ -match '^(Timer: \d+\.|Timer stopped\.|\d+\.)$' }) -join ' '
}
try {
  foreach ($r in $runs) {
    $game = Start-TestGame $Config
    Start-Sleep -Milliseconds 1500
    $m = Get-LogCount
    Send-Key $Keys["Ch$($r.Chapter)"]
    if (-not (Wait-Log '^mode 0x0[79] ' $m 15000 -Note)) {
      Send-Key $Keys["Ch$($r.Chapter)"]   # a press can be lost at the title
      if (-not (Wait-Log '^mode 0x0[79] ' $m 15000 -Note)) { throw "chapter $($r.Chapter) replay did not start" }
    }
    Write-TestNote "chapter $($r.Chapter) replaying (fast-forward), waiting for the $($r.Name)"
    $said = ''
    for ($t = 0; $t -lt $TimeoutSec -and $said -notmatch $r.Expect; $t++) { Start-Sleep -Seconds 1; $said = Get-Countdown $m }
    Start-Sleep -Seconds 2
    $said = Get-Countdown $m
    if ($said -notmatch $r.Expect) { throw "$($r.Name): expected /$($r.Expect)/, countdown lines: '$said'" }
    Write-TestOk "$($r.Name) | $said"
    Stop-TestGame $game
    $game = $null
    Copy-Item $Backup (Join-Path (Get-RepoRoot) 'saves\sram.dat') -Force
  }
} catch {
  Write-TestStop "$_"
} finally {
  Complete-TestRun $game $Backup
}
