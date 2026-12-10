# ItemSwitchLR Up patch check (2026-12-10). Loads slot 1 of a test save in which Link owns only
# the boomerang (make_switchlr_test_save.py), with ItemSwitchLR on (zelda3.items2.ini). Opens the
# item menu, then: X held + Up, L held + Down, R held + Up, each from "Not assigned". Before the
# patch, Up from an unassigned button never ends here and the game hangs; the script closes a game
# that stops responding. Prints only the mod's item-menu lines and mode notes, never dialogue text.
param([string]$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path, [string]$OutDir, [string]$TestSave, [string]$Backup,
      [string]$Config = 'tools\game_tests\configs\zelda3.items2.ini')
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public struct RECT5 { public int L, T, R, B; }
public struct POINT5 { public int X, Y; }
public static class K5 {
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint code, uint type);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern void SwitchToThisWindow(IntPtr h, bool alt);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT5 r);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT5 p);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern short GetAsyncKeyState(int vk);
}
"@
[void][K5]::SetProcessDPIAware()
New-Item -ItemType Directory -Force $OutDir | Out-Null
$ext = @{0x25=1;0x26=1;0x27=1;0x28=1;0x23=1;0x24=1}
function Down([int]$vk) { $f = if ($ext.ContainsKey($vk)) { 1 } else { 0 }; [K5]::keybd_event([byte]$vk, [byte][K5]::MapVirtualKey($vk, 0), $f, [UIntPtr]::Zero) }
function Up([int]$vk) { $f = if ($ext.ContainsKey($vk)) { 1 } else { 0 }; [K5]::keybd_event([byte]$vk, [byte][K5]::MapVirtualKey($vk, 0), $f -bor 2, [UIntPtr]::Zero) }
function Press([int]$vk, [int]$holdMs = 150) { Down $vk; Start-Sleep -Milliseconds $holdMs; Up $vk }
$record = Join-Path $OutDir 'shots.txt'
function Note([string]$t) { $l = "{0:HH:mm:ss.fff} $t" -f (Get-Date); $l; Add-Content -Path $record -Value $l -Encoding UTF8 }
$log = Join-Path $Repo 'access_speech.log'
$sram = Join-Path $Repo 'saves\sram.dat'
function LineCount { (Get-Content $log -Encoding UTF8).Count }
function NewLines([int]$from) { Get-Content $log -Encoding UTF8 | Select-Object -Skip $from }
$menuWords = '^(Items\.|X button|L button|R button|Y button|Blue Boomerang|Red Boomerang|Not assigned|Moved)'
function MenuLines([int]$from) {
  NewLines $from | Where-Object { $_ -notmatch '^\S+\s+# ' } | ForEach-Object { $_ -replace '^\d\d:\d\d:\d\d\s+', '' } |
    Where-Object { $_ -match $menuWords }
}
function Shot([IntPtr]$h, [string]$name) {
  $r = New-Object RECT5; [void][K5]::GetClientRect($h, [ref]$r)
  $pt = New-Object POINT5; [void][K5]::ClientToScreen($h, [ref]$pt)
  $bmp = New-Object System.Drawing.Bitmap ($r.R - $r.L), ($r.B - $r.T)
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen($pt.X, $pt.Y, 0, 0, $bmp.Size)
  $bmp.Save((Join-Path $OutDir "$name.png"), [System.Drawing.Imaging.ImageFormat]::Png)
  $g.Dispose(); $bmp.Dispose()
}
# Hold a shoulder/face button, press a direction, report what was said and whether the game still
# answers. A hung game stops pumping window messages, so Responding turns false.
function HeldMove([IntPtr]$h, [System.Diagnostics.Process]$p, [string]$name, [int]$button, [int]$dir, [string]$dirName) {
  $m = LineCount
  Down $button; Start-Sleep -Milliseconds 1500
  Note ("$name held | " + ((MenuLines $m) -join ' / '))
  $m = LineCount
  Press $dir; Start-Sleep -Milliseconds 2500
  Shot $h "$($name)_$dirName"
  $said = (MenuLines $m) -join ' / '
  $p.Refresh(); $answering = $p.Responding
  if (-not $answering) { Start-Sleep -Seconds 4; $p.Refresh(); $answering = $p.Responding }
  Note ("$name held + $dirName | $said | game responding: $answering")
  if (-not $answering) { Up $button; throw "game stopped responding after $name + $dirName" }
  $m = LineCount
  Up $button; Start-Sleep -Milliseconds 1500
  Note ("$name released | " + ((MenuLines $m) -join ' / '))
}

Copy-Item $TestSave $sram -Force
$start = LineCount
$si = New-Object System.Diagnostics.ProcessStartInfo
$si.FileName = Join-Path $Repo 'build\Release\zelda3.exe'; $si.Arguments = "--config $Config"
$si.WorkingDirectory = $Repo; $si.UseShellExecute = $false; $si.CreateNoWindow = $true
$p = [System.Diagnostics.Process]::Start($si)
try {
  $h = [IntPtr]::Zero
  for ($w = 0; $w -lt 40 -and $h -eq [IntPtr]::Zero; $w++) { Start-Sleep -Milliseconds 250; $p.Refresh(); $h = $p.MainWindowHandle }
  for ($try = 0; $try -lt 10 -and [K5]::GetForegroundWindow() -ne $h; $try++) { Press 0xA4 30; [void][K5]::SetForegroundWindow($h); if ($try -ge 3) { [K5]::SwitchToThisWindow($h, $true) }; Start-Sleep -Milliseconds 700 }
  if ([K5]::GetForegroundWindow() -ne $h) { throw 'no focus' }
  foreach ($mk in 0xA0,0xA1,0xA2,0xA3,0xA4,0xA5) { if ([K5]::GetAsyncKeyState($mk) -band 0x8000) { Up $mk } }
  Start-Sleep -Seconds 3
  Press 0x0D; Start-Sleep -Seconds 3          # Start: skip the intro to file select
  Note ("file select: " + ((NewLines $start | Where-Object { $_ -match '# mode' } | Select-Object -Last 1) -replace '^\S+\s+', ''))
  Press 0x58; Start-Sleep -Seconds 4          # A: load file 1
  $opened = $false
  for ($try = 0; $try -lt 6 -and -not $opened; $try++) {
    for ($i = 0; $i -lt 6; $i++) { Press 0x58; Start-Sleep -Milliseconds 900 }   # A: page through the opening message
    Start-Sleep -Seconds 2
    $mark = LineCount
    Press 0x0D                                   # Start: item menu
    for ($w = 0; $w -lt 8 -and -not $opened; $w++) { Start-Sleep -Milliseconds 500; $opened = [bool](MenuLines $mark | Where-Object { $_ -match '^Items\.' }) }
    if (-not $opened) { Note "try $try : menu not open yet; $((NewLines $start | Where-Object { $_ -match '# mode' } | Select-Object -Last 1) -replace '^\S+\s+', '')" }
  }
  if (-not $opened) { throw 'menu did not open' }
  Start-Sleep -Milliseconds 1500
  Shot $h 'open'; Note ("open | " + ((MenuLines $mark) -join ' / '))
  HeldMove $h $p 'X' 0x53 0x26 'Up'      # the case that hung before the patch
  HeldMove $h $p 'L' 0x43 0x28 'Down'    # upstream's own fix (2e23116)
  HeldMove $h $p 'R' 0x56 0x26 'Up'
  Press 0x0D; Start-Sleep -Seconds 2             # Start: close the menu
  [void][K5]::SetForegroundWindow($h); Start-Sleep -Milliseconds 300
  Down 0xA4; Press 0x73; Up 0xA4
  if (-not $p.WaitForExit(8000)) { Stop-Process $p -Force; Note 'killed after Alt+F4' }
} catch {
  Note "stopped: $_"
} finally {
  if (-not $p.HasExited) { Stop-Process $p -Force; Note 'game stopped' }
  if ($Backup) { Copy-Item $Backup $sram -Force; Note 'save restored' }
}
NewLines $start | Where-Object { $_ -match 'write guard: checked' } | ForEach-Object { Note ($_ -replace '^\S+\s+', '') }
