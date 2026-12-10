# Replays a reference chapter (ReplayRef, Ctrl+key), watches access_speech.log, and when the
# Count-th line matching Pattern appears (then, if given, a line matching Then), stops the replay
# with L and opens the item menu: pictures and End readings go to OutDir (shots.txt).
# Never prints log text other than the mod's own item-menu lines.
param([string]$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path, [string]$OutDir, [string]$Tag, [string]$ChapterKey, [string]$Pattern,
      [int]$Count = 1, [string]$Then = '', [string]$WalkTo = '', [int]$TimeoutSec = 900, [string]$Config = 'tools\game_tests\configs\zelda3.itemsreplay2.ini', [string]$Exe = '', [string]$SlowAt = '')
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public struct RECT { public int L, T, R, B; }
public struct POINT { public int X, Y; }
public static class K {
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint code, uint type);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern void SwitchToThisWindow(IntPtr h, bool alt);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT p);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern short GetAsyncKeyState(int vk);
}
"@
[void][K]::SetProcessDPIAware()
New-Item -ItemType Directory -Force $OutDir | Out-Null
$ext = @{0x25=1;0x26=1;0x27=1;0x28=1;0x23=1;0x24=1}
function Down([int]$vk) { $f = if ($ext.ContainsKey($vk)) { 1 } else { 0 }; [K]::keybd_event([byte]$vk, [byte][K]::MapVirtualKey($vk, 0), $f, [UIntPtr]::Zero) }
function Up([int]$vk) { $f = if ($ext.ContainsKey($vk)) { 1 } else { 0 }; [K]::keybd_event([byte]$vk, [byte][K]::MapVirtualKey($vk, 0), $f -bor 2, [UIntPtr]::Zero) }
function Press([int]$vk, [int]$holdMs = 150) { Down $vk; Start-Sleep -Milliseconds $holdMs; Up $vk }
$record = Join-Path $OutDir 'shots.txt'
function Note([string]$t) { $l = "{0:HH:mm:ss.fff} $t" -f (Get-Date); $l; Add-Content -Path $record -Value $l -Encoding UTF8 }
$log = Join-Path $Repo 'access_speech.log'
function LastSpoken {
  $l = [string](Get-Content $log -Encoding UTF8 -Tail 40 | Where-Object { $_ -notmatch '^\S+\s+# ' -and $_ -notmatch '^---' } | Select-Object -Last 1)
  return ($l -replace '^\d\d:\d\d:\d\d\s+', '')
}
function MenuLine { $s = LastSpoken; if ($s -match '^Items\.|^(Fighter|Master|Tempered|Golden|Sword|No sword)') { return $s } else { return '(not an item-menu line)' } }
function Shot([IntPtr]$h, [string]$name) {
  $r = New-Object RECT; [void][K]::GetClientRect($h, [ref]$r)
  $pt = New-Object POINT; [void][K]::ClientToScreen($h, [ref]$pt)
  $bmp = New-Object System.Drawing.Bitmap ($r.R - $r.L), ($r.B - $r.T)
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen($pt.X, $pt.Y, 0, 0, $bmp.Size)
  $bmp.Save((Join-Path $OutDir "$name.png"), [System.Drawing.Imaging.ImageFormat]::Png)
  $g.Dispose(); $bmp.Dispose()
}
$keys = @{'1'=0x31;'2'=0x32;'3'=0x33;'4'=0x34;'5'=0x35;'6'=0x36;'7'=0x37;'8'=0x38;'9'=0x39;'0'=0x30;'-'=0xBD;'='=0xBB;'Backspace'=0x08}
$startLines = (Get-Content $log -Encoding UTF8).Count

if (-not $Exe) { $Exe = Join-Path $Repo 'build\Release\zelda3.exe' }
$si = New-Object System.Diagnostics.ProcessStartInfo; $si.FileName = $Exe; $si.Arguments = "--config $Config"
$si.WorkingDirectory = $Repo; $si.UseShellExecute = $false; $si.CreateNoWindow = $true
$p = [System.Diagnostics.Process]::Start($si)
Start-Sleep -Seconds 1
$h = [IntPtr]::Zero
for ($w = 0; $w -lt 40 -and $h -eq [IntPtr]::Zero; $w++) { Start-Sleep -Milliseconds 250; $p.Refresh(); $h = $p.MainWindowHandle }
for ($try = 0; $try -lt 20 -and [K]::GetForegroundWindow() -ne $h; $try++) {
  Press 0xA4 30   # a tap of Alt lets this process change the foreground window
  [void][K]::SetForegroundWindow($h); if ($try -ge 3) { [K]::SwitchToThisWindow($h, $true) }
  Start-Sleep -Milliseconds 1000
}
Start-Sleep -Milliseconds 1500
if ([K]::GetForegroundWindow() -ne $h) { Note "game window does not have focus (handle $h); stopping"; Stop-Process $p; exit 1 }
Note "$Tag focus ok; replay chapter key $ChapterKey"
# A modifier Windows thinks is held turns the chapter key into Alt+2 and so on (seen 2026-12-10:
# Alt was held as far as Windows knew, though no Alt press reached the game). Release any that are.
$held = @()
foreach ($m in @(@('Left Alt',0xA4),@('Right Alt',0xA5),@('Left Ctrl',0xA2),@('Right Ctrl',0xA3),@('Left Shift',0xA0),@('Right Shift',0xA1))) {
  if ([K]::GetAsyncKeyState($m[1]) -band 0x8000) { $held += $m[0]; Up $m[1] }
}
if ($held.Count) { Note "$Tag released held keys: $($held -join ', ')"; Start-Sleep -Milliseconds 300 }
Press $keys[$ChapterKey]   # ReplayRef on plain keys (zelda3.itemsreplay2.ini)
# With the diagnostic build, press again if the replay hasn't started (a press can be lost at the title).
if ($Exe -match 'diag') {
  for ($again = 0; $again -lt 3; $again++) {
    Start-Sleep -Seconds 4
    $new = Get-Content $log -Encoding UTF8 | Select-Object -Skip $startLines
    if ($new -match '# diag replay running') { break }
    Note "$Tag replay not started; pressing chapter key $ChapterKey again"
    [void][K]::SetForegroundWindow($h); Press $keys[$ChapterKey]
  }
}

$deadline = (Get-Date).AddSeconds($TimeoutSec)
if ($Exe -match 'diag' -and -not ((Get-Content $log -Encoding UTF8 | Select-Object -Skip $startLines) -match '# diag replay running')) {
  Note "$Tag replay never started; giving up"; $deadline = Get-Date
}
$slowed = $false; $hits = 0; $phase = 0; $seen = $startLines + 2
while ((Get-Date) -lt $deadline) {
  $all = Get-Content $log -Encoding UTF8
  for ($i = $seen; $i -lt $all.Count; $i++) {
    if ($SlowAt -and -not $slowed -and $all[$i] -match $SlowAt) { Press 0x54 60; $slowed = $true; Note "$Tag fast-forward off (T)" }
    if ($phase -eq 0 -and $all[$i] -match $Pattern) { $hits++; if ($hits -ge $Count) { $phase = if ($Then) { 1 } else { 2 } } }
    elseif ($phase -eq 1 -and $all[$i] -match $Then) { $phase = 2 }
    if ($phase -eq 2) { break }
  }
  $seen = $all.Count
  if ($phase -eq 2) { break }
  Start-Sleep -Milliseconds 40
}
if ($phase -ne 2) { Note "$Tag trigger not seen within $TimeoutSec s" } else {
  Press 0x4C 60  # L: stop the replay
  Note "$Tag trigger seen; replay stopped"
  Start-Sleep -Milliseconds 700
  Shot $h "${Tag}_stopped"
  $opened = $false
  for ($try = 0; $try -lt 6 -and -not $opened; $try++) {
    Press 0x0D; Start-Sleep -Milliseconds 2200
    if ((LastSpoken) -match '^Items\.') { $opened = $true; break }
    Press 0x58; Start-Sleep -Milliseconds 1200   # A: close a text box, if any
  }
  if ($opened) {
    Shot $h "${Tag}_open"; Note "${Tag}_open | $(MenuLine)"
    Press 0x23; Start-Sleep -Milliseconds 700
    Note "${Tag}_end | $(MenuLine)"
    if ($WalkTo) {
      for ($i = 0; $i -lt 22; $i++) {
        Press 0x27; Start-Sleep -Milliseconds 1100
        $s = LastSpoken
        if ($s -match $WalkTo) { Start-Sleep -Milliseconds 600; Shot $h "${Tag}_walk"; Note "${Tag}_walk | $s"; Press 0x23; Start-Sleep -Milliseconds 700; Note "${Tag}_walkend | $(MenuLine)"; break }
      }
    }
    Press 0x0D; Start-Sleep -Milliseconds 1500
  } else { Note "$Tag menu did not open"; Shot $h "${Tag}_failed" }
}
Note 'Alt+F4'
[void][K]::SetForegroundWindow($h); Start-Sleep -Milliseconds 200
[K]::keybd_event(0xA4, [byte][K]::MapVirtualKey(0xA4, 0), 0, [UIntPtr]::Zero)
Press 0x73
[K]::keybd_event(0xA4, [byte][K]::MapVirtualKey(0xA4, 0), 2, [UIntPtr]::Zero)
if (-not $p.WaitForExit(10000)) { Note 'game did not close'; Stop-Process $p; exit 1 }
Note "closed, exit code $($p.ExitCode)"
