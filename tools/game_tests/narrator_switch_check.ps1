# Narrator watch check (2026-12-11), without real Narrator: a stand-in process named Narrator.exe
# (a copy of cmd.exe waiting on its input) is started and stopped while the game runs with
# SpeechBackend = narrator (configs\zelda3.narrator.ini). The mod finds Narrator by process name
# only, so this checks the watch thread and the switching both ways:
#   no Narrator at start: "Narrator is not running." and the automatic choice;
#   stand-in started: the mod moves to Narrator (Prism's UIA backend);
#   stand-in stopped: the mod moves back to the automatic choice.
# The stand-in makes no sound; what the UIA backend says goes nowhere unless a screen reader
# picks up UI Automation notifications. Real Narrator, and auto choosing it when no other screen
# reader runs, are tested by ear (docs/TESTING.md). Run with no real Narrator running.
param([Parameter(Mandatory)][string]$OutDir, [Parameter(Mandatory)][string]$Backup,
      [string]$Config = 'tools\game_tests\configs\zelda3.narrator.ini')
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
Initialize-TestRun $OutDir
if (Get-Process -Name Narrator -ErrorAction SilentlyContinue) { throw 'Narrator.exe is already running; close it first' }

$fakeDir = Join-Path (Get-RepoRoot) 'tmp\fake-narrator'
New-Item -ItemType Directory -Force $fakeDir | Out-Null
$fakeExe = Join-Path $fakeDir 'Narrator.exe'
Copy-Item (Join-Path $env:SystemRoot 'System32\cmd.exe') $fakeExe -Force
$script:fake = $null
function Start-FakeNarrator {
  $si = New-Object System.Diagnostics.ProcessStartInfo
  $si.FileName = $fakeExe; $si.Arguments = '/q /k'
  $si.UseShellExecute = $false; $si.CreateNoWindow = $true; $si.RedirectStandardInput = $true
  $si.RedirectStandardOutput = $true   # keeps its prompt out of the results
  $script:fake = [System.Diagnostics.Process]::Start($si)   # waits on its input until stopped
}
function Stop-FakeNarrator { if ($script:fake -and -not $script:fake.HasExited) { $script:fake.Kill(); [void]$script:fake.WaitForExit(3000) } }

$game = $null
try {
  $game = Start-TestGame $Config
  $ready = Wait-Log '^Zelda 3 access ready, .+\. Narrator is not running\.$' $game.LogStart 8000
  if (-not $ready) { throw 'start-up did not say "Narrator is not running."' }
  Write-TestOk "start-up without Narrator | $ready"
  $first = Wait-Log '^speech backend: ' $game.LogStart 1000 -Note
  if ($first -match '^speech backend: Narrator') { throw "started on Narrator without it running: $first" }
  Write-TestOk "fallback backend | $first"

  $m = Get-LogCount
  Start-FakeNarrator
  $on = Wait-Log '^speech backend: Narrator \(Prism.s UIA\)' $m 5000 -Note
  if (-not $on) { throw 'did not move to Narrator within 5 s of it starting' }
  Write-TestOk "stand-in Narrator started | $on"
  Start-Sleep -Seconds 2

  $m = Get-LogCount
  Stop-FakeNarrator
  $off = Wait-Log '^speech backend: (?!Narrator)' $m 5000 -Note
  if (-not $off) { throw 'did not leave Narrator within 5 s of it stopping' }
  Write-TestOk "stand-in Narrator stopped | $off"
  $why = Wait-Log '^Narrator is not running\.$' $m 1000 -Note
  if ($why) { Write-TestOk "note | $why" }
} catch {
  Write-TestStop "$_"
} finally {
  Stop-FakeNarrator
  Complete-TestRun $game $Backup
}
