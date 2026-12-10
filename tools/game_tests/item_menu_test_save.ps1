# Loads slot 1 of a test save (make_items_test_save.py) and reads the item menu: the bow with no
# arrows, then the four bottles. Pictures and the mod's item-menu lines go to OutDir (shots.txt).
# Prints only the mod's item-menu lines and mode notes, never dialogue text.
param([string]$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path, [string]$OutDir, [string]$TestSave, [string]$Backup)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public struct RECT4 { public int L, T, R, B; }
public struct POINT4 { public int X, Y; }
public static class K4 {
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint code, uint type);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern void SwitchToThisWindow(IntPtr h, bool alt);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out RECT4 r);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref POINT4 p);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
}
"@
[void][K4]::SetProcessDPIAware()
New-Item -ItemType Directory -Force $OutDir | Out-Null
$ext = @{0x25=1;0x26=1;0x27=1;0x28=1;0x23=1;0x24=1}
function Down([int]$vk) { $f = if ($ext.ContainsKey($vk)) { 1 } else { 0 }; [K4]::keybd_event([byte]$vk, [byte][K4]::MapVirtualKey($vk, 0), $f, [UIntPtr]::Zero) }
function Up([int]$vk) { $f = if ($ext.ContainsKey($vk)) { 1 } else { 0 }; [K4]::keybd_event([byte]$vk, [byte][K4]::MapVirtualKey($vk, 0), $f -bor 2, [UIntPtr]::Zero) }
function Press([int]$vk, [int]$holdMs = 150) { Down $vk; Start-Sleep -Milliseconds $holdMs; Up $vk }
$record = Join-Path $OutDir 'shots.txt'
function Note([string]$t) { $l = "{0:HH:mm:ss.fff} $t" -f (Get-Date); $l; Add-Content -Path $record -Value $l -Encoding UTF8 }
$log = Join-Path $Repo 'access_speech.log'
$sram = Join-Path $Repo 'saves\sram.dat'
function NewLines([int]$from) { Get-Content $log -Encoding UTF8 | Select-Object -Skip $from }
function MenuLines([int]$from) {
  NewLines $from | Where-Object { $_ -notmatch '^\S+\s+# ' -and $_ -match '^\S+\s+(Items\.|Bow|Life|Cure|Bee|Mushroom|Empty|Magic|Faerie|Good|Sword|No sword|.*bottle)' } |
    ForEach-Object { $_ -replace '^\d\d:\d\d:\d\d\s+', '' }
}
function Shot([IntPtr]$h, [string]$name) {
  $r = New-Object RECT4; [void][K4]::GetClientRect($h, [ref]$r)
  $pt = New-Object POINT4; [void][K4]::ClientToScreen($h, [ref]$pt)
  $bmp = New-Object System.Drawing.Bitmap ($r.R - $r.L), ($r.B - $r.T)
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen($pt.X, $pt.Y, 0, 0, $bmp.Size)
  $bmp.Save((Join-Path $OutDir "$name.png"), [System.Drawing.Imaging.ImageFormat]::Png)
  $g.Dispose(); $bmp.Dispose()
}

Copy-Item $TestSave $sram -Force
$start = (Get-Content $log -Encoding UTF8).Count
$si = New-Object System.Diagnostics.ProcessStartInfo
$si.FileName = Join-Path $Repo 'build\Release\zelda3.exe'
$si.WorkingDirectory = $Repo; $si.UseShellExecute = $false; $si.CreateNoWindow = $true
$p = [System.Diagnostics.Process]::Start($si)
try {
  $h = [IntPtr]::Zero
  for ($w = 0; $w -lt 40 -and $h -eq [IntPtr]::Zero; $w++) { Start-Sleep -Milliseconds 250; $p.Refresh(); $h = $p.MainWindowHandle }
  for ($try = 0; $try -lt 10 -and [K4]::GetForegroundWindow() -ne $h; $try++) { Press 0xA4 30; [void][K4]::SetForegroundWindow($h); if ($try -ge 3) { [K4]::SwitchToThisWindow($h, $true) }; Start-Sleep -Milliseconds 700 }
  if ([K4]::GetForegroundWindow() -ne $h) { throw 'no focus' }
  Start-Sleep -Seconds 3
  Press 0x0D; Start-Sleep -Seconds 3          # Start: skip the intro to file select
  Note ("file select: " + ((NewLines $start | Where-Object { $_ -match '# mode' } | Select-Object -Last 1) -replace '^\S+\s+', ''))
  Press 0x58; Start-Sleep -Seconds 4          # A: load file 1
  $opened = $false
  for ($try = 0; $try -lt 6 -and -not $opened; $try++) {
    for ($i = 0; $i -lt 6; $i++) { Press 0x58; Start-Sleep -Milliseconds 900 }   # A: page through the opening message
    Start-Sleep -Seconds 2
    $mark = (Get-Content $log -Encoding UTF8).Count
    Press 0x0D                                   # Start: item menu
    for ($w = 0; $w -lt 8 -and -not $opened; $w++) { Start-Sleep -Milliseconds 500; $opened = [bool](MenuLines $mark | Where-Object { $_ -match '^Items\.' }) }
    if (-not $opened) { Note "try $try : menu not open yet; $((NewLines $start | Where-Object { $_ -match '# mode' } | Select-Object -Last 1) -replace '^\S+\s+', '')" }
  }
  if (-not $opened) { throw 'menu did not open' }
  Start-Sleep -Milliseconds 800
  Shot $h 'open'; Note ("open | " + ((MenuLines $mark) -join ' / '))
  $m = (Get-Content $log -Encoding UTF8).Count; Press 0x23; Start-Sleep -Seconds 3
  Note ("End | " + ((MenuLines $m) -join ' / '))
  $m = (Get-Content $log -Encoding UTF8).Count; Press 0x28; Start-Sleep -Milliseconds 2200
  Shot $h 'bottle1'; Note ("Down | " + ((MenuLines $m) -join ' / '))
  foreach ($b in 2..4) {
    $m = (Get-Content $log -Encoding UTF8).Count; Press 0x28; Start-Sleep -Milliseconds 1200
    Shot $h "bottle$b"; Note ("Down | " + ((MenuLines $m) -join ' / '))
  }
  Press 0x0D; Start-Sleep -Seconds 2             # Start: close the menu
  [void][K4]::SetForegroundWindow($h); Start-Sleep -Milliseconds 300
  Down 0xA4; Press 0x73; Up 0xA4
  if (-not $p.WaitForExit(8000)) { Stop-Process $p -Force; Note 'killed after Alt+F4' }
} catch {
  Note "stopped: $_"
} finally {
  if (-not $p.HasExited) { Stop-Process $p -Force; Note 'game stopped' }
  if ($Backup) { Copy-Item $Backup $sram -Force; Note 'save restored' }
}
NewLines $start | Where-Object { $_ -match 'write guard: checked' } | ForEach-Object { Note ($_ -replace '^\S+\s+', '') }
