# Replays reference chapters in fast-forward with the diagnostic build, one game per chapter.
# For each: restore saves\sram.dat from the backup, start the game, Ctrl+key, wait for the
# "diag replay ended" note in access_speech.log, close with Alt+F4, restore the save again.
# Writes <OutDir>\chapters.txt: chapter, first and last log line, seconds, outcome.
param([string]$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path, [string]$Exe, [string]$OutDir, [string[]]$Chapters = @('1','2','3','4','5','6','7','8','9','10','11','12','13'),
      [int]$TimeoutSec = 900, [string]$Config = 'tools\game_tests\configs\zelda3.itemsreplay.ini', [string]$Backup, [switch]$PlainKeys)
$ErrorActionPreference = 'Stop'
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class K {
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint code, uint type);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern void SwitchToThisWindow(IntPtr h, bool alt);
}
"@
New-Item -ItemType Directory -Force $OutDir | Out-Null
function Down([int]$vk) { [K]::keybd_event([byte]$vk, [byte][K]::MapVirtualKey($vk, 0), 0, [UIntPtr]::Zero) }
function Up([int]$vk) { [K]::keybd_event([byte]$vk, [byte][K]::MapVirtualKey($vk, 0), 2, [UIntPtr]::Zero) }
function Press([int]$vk, [int]$holdMs = 150) { Down $vk; Start-Sleep -Milliseconds $holdMs; Up $vk }
$record = Join-Path $OutDir 'chapters.txt'
function Note([string]$t) { $l = "{0:HH:mm:ss} $t" -f (Get-Date); $l; Add-Content -Path $record -Value $l -Encoding UTF8 }
$log = Join-Path $Repo 'access_speech.log'
$sram = Join-Path $Repo 'saves\sram.dat'
$keys = @{'1'=0x31;'2'=0x32;'3'=0x33;'4'=0x34;'5'=0x35;'6'=0x36;'7'=0x37;'8'=0x38;'9'=0x39;'10'=0x30;'11'=0xBD;'12'=0xBB;'13'=0x08}
$want = (Get-FileHash $Backup -Algorithm SHA1).Hash

foreach ($ch in $Chapters) {
  Copy-Item $Backup $sram -Force
  $startLines = (Get-Content $log -Encoding UTF8).Count
  $t0 = Get-Date
  # No console window: a console tab in Windows Terminal stalls the launch when the terminal is busy.
  $si = New-Object System.Diagnostics.ProcessStartInfo; $si.FileName = $Exe; $si.Arguments = "--config $Config"
  $si.WorkingDirectory = $Repo; $si.UseShellExecute = $false; $si.CreateNoWindow = $true
  $p = [System.Diagnostics.Process]::Start($si)
  Start-Sleep -Seconds 1
  $h = [IntPtr]::Zero
  for ($w = 0; $w -lt 40 -and $h -eq [IntPtr]::Zero; $w++) { Start-Sleep -Milliseconds 250; $p.Refresh(); $h = $p.MainWindowHandle }
  for ($try = 0; $try -lt 20 -and [K]::GetForegroundWindow() -ne $h; $try++) { Press 0xA4 30; [void][K]::SetForegroundWindow($h); if ($try -ge 3) { [K]::SwitchToThisWindow($h, $true) }; Start-Sleep -Milliseconds 1000 }
  if ([K]::GetForegroundWindow() -ne $h) { Note "chapter $ch : no focus; stopped"; Stop-Process $p; break }
  Start-Sleep -Milliseconds 1500
  $began = $false
  for ($k = 0; $k -lt 4 -and -not $began; $k++) {
    [void][K]::SetForegroundWindow($h); Start-Sleep -Milliseconds 200
    if ($PlainKeys) { Press $keys[$ch] } else { Down 0xA2; Start-Sleep -Milliseconds 60; Press $keys[$ch]; Up 0xA2 }
    for ($w = 0; $w -lt 10 -and -not $began; $w++) {
      Start-Sleep -Milliseconds 500
      $began = [bool]((Get-Content $log -Encoding UTF8 | Select-Object -Skip $startLines) -match '# diag replay running')
    }
  }
  if (-not $began) { Note "chapter $ch : the replay key did not land after 4 tries" }
  $outcome = 'timeout'; $deadline = (Get-Date).AddSeconds($(if ($began) { $TimeoutSec } else { 0 })); $seen = $startLines; $started = $false
  while ((Get-Date) -lt $deadline -and -not $p.HasExited) {
    Start-Sleep -Milliseconds 500
    $all = Get-Content $log -Encoding UTF8
    for ($i = $seen; $i -lt $all.Count; $i++) {
      if ($all[$i] -match '# diag replay running') { $started = $true }
      if ($started -and $all[$i] -match '# diag replay ended') { $outcome = 'ended'; break }
    }
    $seen = $all.Count
    if ($outcome -eq 'ended') { break }
  }
  if ($p.HasExited) { $outcome = "game exited ($($p.ExitCode))" }
  Start-Sleep -Seconds 2
  if (-not $p.HasExited) {
    [void][K]::SetForegroundWindow($h); Start-Sleep -Milliseconds 300
    Down 0xA4; Press 0x73; Up 0xA4
    if (-not $p.WaitForExit(10000)) { Stop-Process $p; $outcome += ', killed' }
  }
  $endLines = (Get-Content $log -Encoding UTF8).Count
  $secs = [int]((Get-Date) - $t0).TotalSeconds
  $saved = if ((Get-FileHash $sram -Algorithm SHA1).Hash -ne $want) { 'save written' } else { 'save unchanged' }
  Copy-Item $Backup $sram -Force
  Note "chapter $ch : lines $($startLines + 1)-$endLines, $secs s, $outcome, $saved (restored)"
}
Note 'done'
