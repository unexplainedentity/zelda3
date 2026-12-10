# Replays a reference chapter with the diagnostic copy (make_diag_build.py plus the scratch
# diag_extra_receive.py notes) and takes a burst of pictures of the game window when Link receives
# a given item ("# diag receive 0xII"). Fast-forward is turned off (T) when SlowAt appears, e.g. on
# entering the item's room. Prints only diag notes and this script's own lines, never dialogue text.
param([string]$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path, [string]$OutDir, [string]$Tag, [string]$ChapterKey, [string]$Pattern, [string]$SlowAt = '',
      [int]$TimeoutSec = 540, [string]$Config = 'tools\game_tests\configs\zelda3.itemsreplay2.ini', [string]$Exe, [int]$Shots = 10, [int]$ShotGapMs = 120, [string]$StopAt = '')
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public struct RECT6 { public int L, T, R, B; }
public struct POINT6 { public int X, Y; }
public static class K6 {
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint code, uint type);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern void SwitchToThisWindow(IntPtr h, bool alt);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT6 r);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT6 p);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern short GetAsyncKeyState(int vk);
}
"@
[void][K6]::SetProcessDPIAware()
New-Item -ItemType Directory -Force $OutDir | Out-Null
function Down([int]$vk) { [K6]::keybd_event([byte]$vk, [byte][K6]::MapVirtualKey($vk, 0), 0, [UIntPtr]::Zero) }
function Up([int]$vk) { [K6]::keybd_event([byte]$vk, [byte][K6]::MapVirtualKey($vk, 0), 2, [UIntPtr]::Zero) }
function Press([int]$vk, [int]$holdMs = 150) { Down $vk; Start-Sleep -Milliseconds $holdMs; Up $vk }
$record = Join-Path $OutDir 'shots.txt'
function Note([string]$t) { $l = "{0:HH:mm:ss.fff} $t" -f (Get-Date); $l; Add-Content -Path $record -Value $l -Encoding UTF8 }
$log = Join-Path $Repo 'access_speech.log'
function Shot([IntPtr]$h, [string]$name) {
  $r = New-Object RECT6; [void][K6]::GetClientRect($h, [ref]$r)
  $pt = New-Object POINT6; [void][K6]::ClientToScreen($h, [ref]$pt)
  $bmp = New-Object System.Drawing.Bitmap ($r.R - $r.L), ($r.B - $r.T)
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen($pt.X, $pt.Y, 0, 0, $bmp.Size)
  $bmp.Save((Join-Path $OutDir "$name.png"), [System.Drawing.Imaging.ImageFormat]::Png)
  $g.Dispose(); $bmp.Dispose()
}
$keys = @{'1'=0x31;'2'=0x32;'3'=0x33;'4'=0x34;'5'=0x35;'6'=0x36;'7'=0x37;'8'=0x38;'9'=0x39;'0'=0x30;'-'=0xBD;'='=0xBB;'Backspace'=0x08}
$startLines = (Get-Content $log -Encoding UTF8).Count
$startBytes = (Get-Item $log).Length

$si = New-Object System.Diagnostics.ProcessStartInfo; $si.FileName = $Exe; $si.Arguments = "--config $Config"
$si.WorkingDirectory = $Repo; $si.UseShellExecute = $false; $si.CreateNoWindow = $true
$p = [System.Diagnostics.Process]::Start($si)
try {
  $h = [IntPtr]::Zero
  for ($w = 0; $w -lt 40 -and $h -eq [IntPtr]::Zero; $w++) { Start-Sleep -Milliseconds 250; $p.Refresh(); $h = $p.MainWindowHandle }
  for ($try = 0; $try -lt 20 -and [K6]::GetForegroundWindow() -ne $h; $try++) {
    Press 0xA4 30; [void][K6]::SetForegroundWindow($h); if ($try -ge 3) { [K6]::SwitchToThisWindow($h, $true) }; Start-Sleep -Milliseconds 1000
  }
  Start-Sleep -Milliseconds 1500
  if ([K6]::GetForegroundWindow() -ne $h) { throw 'game window does not have focus' }
  foreach ($mk in 0xA0,0xA1,0xA2,0xA3,0xA4,0xA5) { if ([K6]::GetAsyncKeyState($mk) -band 0x8000) { Up $mk } }
  Note "$Tag focus ok; replay chapter key $ChapterKey"
  # Read only what the game appends from here on, so a note is seen within a frame or two.
  $fs = New-Object System.IO.FileStream($log, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, [System.IO.FileShare]::ReadWrite)
  [void]$fs.Seek($startBytes, [System.IO.SeekOrigin]::Begin)
  $reader = New-Object System.IO.StreamReader($fs, [System.Text.Encoding]::UTF8)
  $pending = ''; $slowed = $false
  Press $keys[$ChapterKey]
  $started = $false
  for ($again = 0; $again -lt 4 -and -not $started; $again++) {
    for ($w = 0; $w -lt 80 -and -not $started; $w++) {
      Start-Sleep -Milliseconds 50
      $pending += $reader.ReadToEnd()
      $started = $pending -match '# diag replay running'
    }
    if (-not $started -and $again -lt 3) { Note "$Tag replay not started; pressing again"; [void][K6]::SetForegroundWindow($h); Press $keys[$ChapterKey] }
  }
  if (-not $started) { throw 'replay never started' }
  # SlowAt 'start': fast-forward off as soon as the replay runs.
  if ($SlowAt -eq 'start') { Press 0x54 60; $slowed = $true; Note "$Tag fast-forward off (T) at the start" }
  $deadline = (Get-Date).AddSeconds($TimeoutSec); $result = 'timeout'
  while ((Get-Date) -lt $deadline -and $result -eq 'timeout') {
    $pending += $reader.ReadToEnd()
    $parts = $pending -split "`n"
    $pending = $parts[-1]
    for ($i = 0; $i -lt $parts.Count - 1; $i++) {
      $line = $parts[$i].TrimEnd("`r")
      if ($SlowAt -and -not $slowed -and $line -match $SlowAt) { Press 0x54 60; $slowed = $true; Note "$Tag fast-forward off (T) at: $($line -replace '^\S+\s+', '')" }
      if ($line -match $Pattern) {
        # Take pictures until Shots is reached or, with StopAt, until 3 pictures after StopAt appears.
        $taken = 0; $after = -1
        for ($s = 1; $s -le $Shots; $s++) {
          Shot $h ("{0}_{1:D3}" -f $Tag, $s); $taken = $s
          if ($StopAt -and $after -lt 0) {
            $pending += $reader.ReadToEnd()
            if ($pending -match $StopAt) { $after = 0; Note "$Tag StopAt seen at picture $s" }
          }
          if ($after -ge 0) { $after++; if ($after -gt 3) { break } }
          Start-Sleep -Milliseconds $ShotGapMs
        }
        Note "$Tag seen: $($line -replace '^\S+\s+', ''); $taken pictures taken"; $result = 'seen'; break
      }
      if ($line -match '# diag replay ended') { Note "$Tag replay ended without the item"; $result = 'ended'; break }
    }
    Start-Sleep -Milliseconds 15
  }
  $reader.Dispose()
  if ($result -eq 'timeout') { Note "$Tag not seen within $TimeoutSec s" }
  $rooms = (Get-Content $log -Encoding UTF8 | Select-Object -Skip $startLines) -match '# diag (room 0x06A|receive)' | ForEach-Object { $_ -replace '^\S+\s+# ', '' }
  Note ("$Tag receipts and room 0x06A notes: " + ($rooms -join ' | '))
  [void][K6]::SetForegroundWindow($h); Start-Sleep -Milliseconds 200
  Down 0xA4; Press 0x73; Up 0xA4
  if (-not $p.WaitForExit(10000)) { Stop-Process $p -Force; Note 'game killed after Alt+F4' } else { Note "closed, exit code $($p.ExitCode)" }
} catch {
  Note "stopped: $_"
} finally {
  if (-not $p.HasExited) { Stop-Process $p -Force; Note 'game stopped' }
}
