# ItemSwitchLR checks (zelda3.items2.ini: ItemSwitchLR = 1, Verbosity 2, LoadRef on plain keys).
# Loads chapter 12, opens the item menu, moves Right to the bottle, then:
#  1. holds X in the bottle box, presses Down with X held, releases X (pictures of each);
#  2. holds X again and presses Left, which changes the Y item and leaves the bottle box; then,
#     X still held (empty: "Not assigned"), presses Up four times and Down once.
# Writes <OutDir>\shots.txt: each step and the mod's lines spoken after it (item-menu lines only).
param([string]$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path, [string]$Exe, [string]$OutDir, [string]$Config = 'tools\game_tests\configs\zelda3.items2.ini', [int]$ChapterVk = 0xBB,
      [int]$Pause = 0)   # extra milliseconds after each bottle-box step, so a listener hears each line in full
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
}
"@
[void][K]::SetProcessDPIAware()
New-Item -ItemType Directory -Force $OutDir | Out-Null
$ext = @{0x25=1;0x26=1;0x27=1;0x28=1;0x23=1;0x24=1}
function Down([int]$vk) { $f = if ($ext.ContainsKey($vk)) { 1 } else { 0 }; [K]::keybd_event([byte]$vk, [byte][K]::MapVirtualKey($vk, 0), $f, [UIntPtr]::Zero) }
function Up([int]$vk) { $f = if ($ext.ContainsKey($vk)) { 1 } else { 0 }; [K]::keybd_event([byte]$vk, [byte][K]::MapVirtualKey($vk, 0), $f -bor 2, [UIntPtr]::Zero) }
function Press([int]$vk, [int]$holdMs = 150) { Down $vk; Start-Sleep -Milliseconds $holdMs; Up $vk }
function Wait([int]$ms) { Start-Sleep -Milliseconds ($ms + $Pause) }
$record = Join-Path $OutDir 'shots.txt'
function Note([string]$t) { $l = "{0:HH:mm:ss.fff} $t" -f (Get-Date); $l; Add-Content -Path $record -Value $l -Encoding UTF8 }
$log = Join-Path $Repo 'access_speech.log'
$script:mark = 0
function Mark { $script:mark = (Get-Content $log -Encoding UTF8).Count }
function SpokenSince {   # mod lines spoken since Mark (the item menu speaks only the mod's own words)
  $all = Get-Content $log -Encoding UTF8
  if ($all.Count -le $script:mark) { return '(nothing)' }
  $new = $all[$script:mark..($all.Count - 1)] | Where-Object { $_ -and $_ -notmatch '^\S+\s+# ' -and $_ -notmatch '^---' } | ForEach-Object { $_ -replace '^\d\d:\d\d:\d\d\s+', '' }
  if (-not $new) { return '(nothing)' }
  return ($new -join ' || ')
}
function Shot([IntPtr]$h, [string]$name) {
  $r = New-Object RECT; [void][K]::GetClientRect($h, [ref]$r)
  $pt = New-Object POINT; [void][K]::ClientToScreen($h, [ref]$pt)
  $bmp = New-Object System.Drawing.Bitmap ($r.R - $r.L), ($r.B - $r.T)
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen($pt.X, $pt.Y, 0, 0, $bmp.Size)
  $bmp.Save((Join-Path $OutDir "$name.png"), [System.Drawing.Imaging.ImageFormat]::Png)
  $g.Dispose(); $bmp.Dispose()
}
$UP=0x26; $DOWN=0x28; $LEFT=0x25; $RIGHT=0x27; $ENTER=0x0D; $DESCRIBE=0x44
$KX=0x53

$si = New-Object System.Diagnostics.ProcessStartInfo; $si.FileName = $Exe; $si.Arguments = "--config $Config"
$si.WorkingDirectory = $Repo; $si.UseShellExecute = $false; $si.CreateNoWindow = $true
$p = [System.Diagnostics.Process]::Start($si)
$h = [IntPtr]::Zero
for ($w = 0; $w -lt 40 -and $h -eq [IntPtr]::Zero; $w++) { Start-Sleep -Milliseconds 250; $p.Refresh(); $h = $p.MainWindowHandle }
for ($try = 0; $try -lt 20 -and [K]::GetForegroundWindow() -ne $h; $try++) { Press 0xA4 30; [void][K]::SetForegroundWindow($h); if ($try -ge 3) { [K]::SwitchToThisWindow($h, $true) }; Start-Sleep -Milliseconds 1000 }
if ([K]::GetForegroundWindow() -ne $h) { Note 'game window does not have focus; stopping'; Stop-Process $p; exit 1 }
Note 'focus ok'
Start-Sleep -Milliseconds 1500

Press $ChapterVk; Start-Sleep -Seconds 3
Mark; Press $ENTER; Start-Sleep -Milliseconds 2200; Note "open | $(SpokenSince)"
$onBottle = $false
for ($i = 0; $i -lt 20 -and -not $onBottle; $i++) {
  Mark; Press $RIGHT; Start-Sleep -Milliseconds 1000
  $s = SpokenSince
  if ($s -match 'bottle') { $onBottle = $true; Note "Right (on the bottle) | $s" }
}
if (-not $onBottle) { Note 'bottle not reached' } else {
  Wait 1200; Shot $h 'bx_1_y'
  Mark; Down $KX; Wait 900; Shot $h 'bx_2_xheld'; Note "X held in the bottle box | $(SpokenSince)"
  Mark; Press $DOWN; Wait 1000; Shot $h 'bx_3_xheld_down'; Note "X+Down in the bottle box | $(SpokenSince)"
  Mark; Up $KX; Wait 900; Shot $h 'bx_4_released'; Note "X released | $(SpokenSince)"
  Mark; Press $DESCRIBE; Wait 900; Note "D | $(SpokenSince)"
  Mark; Down $KX; Wait 900; Shot $h 'n_1_xheld'; Note "X held again in the bottle box | $(SpokenSince)"
  Mark; Press $LEFT; Wait 1800; Shot $h 'n_2_xleft'; Note "X+Left (leaves the bottle box) | $(SpokenSince)"
  for ($u = 1; $u -le 4; $u++) {
    Mark; Press $UP; Wait 1000; Shot $h "n_3_xup$u"; Note "X+Up $u | $(SpokenSince)"
  }
  Mark; Press $DOWN; Wait 1000; Shot $h 'n_4_xdown'; Note "X+Down | $(SpokenSince)"
  Mark; Up $KX; Wait 800; Note "X released | $(SpokenSince)"
}
Mark; Press $ENTER; Start-Sleep -Milliseconds 1800; Note "Start (close) | $(SpokenSince)"
Note 'Alt+F4'
[void][K]::SetForegroundWindow($h); Start-Sleep -Milliseconds 200
Down 0xA4; Press 0x73; Up 0xA4
if (-not $p.WaitForExit(10000)) { Note 'game did not close'; Stop-Process $p; exit 1 }
Note "closed, exit code $($p.ExitCode)"
