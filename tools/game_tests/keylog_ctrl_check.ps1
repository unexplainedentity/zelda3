# Starts the game once with zelda3.keylog.ini (LogKeys = 1, no replay keys bound, so the keys
# do nothing in the game), sends Ctrl+1, Ctrl+6, 7, 8, 9, 0, -, =, Backspace and plain 6,
# closes with Alt+F4, then prints the key-log lines the session added to access_speech.log.
param([string]$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path, [string]$Backup)
$ErrorActionPreference = 'Stop'
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class K2 {
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint code, uint type);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern void SwitchToThisWindow(IntPtr h, bool alt);
}
"@
function Down([int]$vk) { [K2]::keybd_event([byte]$vk, [byte][K2]::MapVirtualKey($vk, 0), 0, [UIntPtr]::Zero) }
function Up([int]$vk) { [K2]::keybd_event([byte]$vk, [byte][K2]::MapVirtualKey($vk, 0), 2, [UIntPtr]::Zero) }
function Press([int]$vk, [int]$holdMs = 150) { Down $vk; Start-Sleep -Milliseconds $holdMs; Up $vk }
$log = Join-Path $Repo 'access_speech.log'
$sram = Join-Path $Repo 'saves\sram.dat'
$start = if (Test-Path $log) { (Get-Content $log -Encoding UTF8).Count } else { 0 }
$si = New-Object System.Diagnostics.ProcessStartInfo
$si.FileName = Join-Path $Repo 'build\Release\zelda3.exe'; $si.Arguments = '--config tools\game_tests\configs\zelda3.keylog.ini'
$si.WorkingDirectory = $Repo; $si.UseShellExecute = $false; $si.CreateNoWindow = $true
$p = [System.Diagnostics.Process]::Start($si)
try {
  $h = [IntPtr]::Zero
  for ($w = 0; $w -lt 40 -and $h -eq [IntPtr]::Zero; $w++) { Start-Sleep -Milliseconds 250; $p.Refresh(); $h = $p.MainWindowHandle }
  for ($try = 0; $try -lt 10 -and [K2]::GetForegroundWindow() -ne $h; $try++) { Press 0xA4 30; [void][K2]::SetForegroundWindow($h); if ($try -ge 3) { [K2]::SwitchToThisWindow($h, $true) }; Start-Sleep -Milliseconds 700 }
  if ([K2]::GetForegroundWindow() -ne $h) { throw 'no focus' }
  Start-Sleep -Milliseconds 2500
  $combos = [ordered]@{'1'=0x31;'6'=0x36;'7'=0x37;'8'=0x38;'9'=0x39;'0'=0x30;'-'=0xBD;'='=0xBB;'Backspace'=0x08}
  foreach ($k in $combos.Keys) {
    [void][K2]::SetForegroundWindow($h); Start-Sleep -Milliseconds 200
    Down 0xA2; Start-Sleep -Milliseconds 60; Press $combos[$k]; Up 0xA2
    Start-Sleep -Milliseconds 800
  }
  Press 0x36
  Start-Sleep -Milliseconds 800
  [void][K2]::SetForegroundWindow($h); Start-Sleep -Milliseconds 300
  Down 0xA4; Press 0x73; Up 0xA4
  if (-not $p.WaitForExit(8000)) { Stop-Process $p -Force; 'killed after Alt+F4 did not close it' }
} finally {
  if (-not $p.HasExited) { Stop-Process $p -Force; 'stopped the game' }
  if ($Backup) { Copy-Item $Backup $sram -Force }
}
Get-Content $log -Encoding UTF8 | Select-Object -Skip $start | Where-Object { $_ -match 'key|write guard' }
