# Shared helpers for scripted game tests. The procedure they follow is in docs/TESTING.md,
# "Scripted game tests": brief the owner first, back up the save, start the game with no console,
# send keys with scan codes, check what the mod said in access_speech.log, stop at the first step
# that doesn't match, close the game and restore the save.
#
# Use:  Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
# Output never includes game dialogue: Invoke-Step prints only lines that match its pattern,
# which are the mod's own words; anything else is counted.

Add-Type @"
using System; using System.Runtime.InteropServices;
public struct ZgtRect { public int L, T, R, B; }
public struct ZgtPoint { public int X, Y; }
public static class ZgtNative {
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint code, uint type);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern void SwitchToThisWindow(IntPtr h, bool alt);
  [DllImport("user32.dll")] public static extern short GetAsyncKeyState(int vk);
  [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h, out ZgtRect r);
  [DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref ZgtPoint p);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
}
"@

$script:Repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$script:Log = Join-Path $script:Repo 'access_speech.log'
$script:Sram = Join-Path $script:Repo 'saves\sram.dat'
$script:Record = $null
$script:Pass = 0
$script:Fail = 0
$script:SettleMs = 500   # pause after each successful step

# Virtual-key codes for the default keys (docs/KEYS.md).
$Keys = @{
  Up = 0x26; Down = 0x28; Left = 0x25; Right = 0x27
  A = 0x58; B = 0x5A; X = 0x53; Y = 0x41; L = 0x43; R = 0x56      # SNES buttons: x, z, s, a, c, v
  Start = 0x0D; Select = 0xA1                                       # Enter, Right Shift
  Describe = 0x44; Home = 0x24                                      # mod: D describe (End until 2026-12-20), repeat
  HudLife = 0x48; HudRupees = 0x52; HudItem = 0x49; HudAmmo = 0x42  # mod: H, R, I, B (the HUD keys)
  MapOverview = 0x4D; FloorUp = 0x21; FloorDown = 0x22              # mod, on the dungeon map: M, Page Up, Page Down
  ReplayTurbo = 0x54; StopReplay = 0x4C                             # T, L
  Ch1 = 0x31; Ch2 = 0x32; Ch3 = 0x33; Ch4 = 0x34; Ch5 = 0x35; Ch6 = 0x36; Ch7 = 0x37
  Ch8 = 0x38; Ch9 = 0x39; Ch10 = 0x30; Ch11 = 0xBD; Ch12 = 0xBB; Ch13 = 0x08   # LoadRef / ReplayRef keys
}
$script:Extended = @{0x25 = 1; 0x26 = 1; 0x27 = 1; 0x28 = 1; 0x23 = 1; 0x24 = 1; 0x21 = 1; 0x22 = 1}

function Get-RepoRoot { $script:Repo }

# Starts a run: results go to <OutDir>\results.txt as well as the screen.
function Initialize-TestRun([string]$OutDir) {
  New-Item -ItemType Directory -Force $OutDir | Out-Null
  $script:Record = Join-Path $OutDir 'results.txt'
  $script:Pass = 0; $script:Fail = 0
  [void][ZgtNative]::SetProcessDPIAware()
}

function Write-TestNote([string]$Text) {
  $l = "{0:HH:mm:ss.fff} $Text" -f (Get-Date)
  Write-Host $l
  if ($script:Record) { Add-Content -Path $script:Record -Value $l -Encoding UTF8 }
}

# Keys: scan codes are needed (the game ignores .NET SendKeys), the extended flag for arrows,
# Home, Page Up and Page Down, and about 150 ms of hold, because the game reads buttons once per frame.
function Send-KeyDown([int]$Vk) {
  $f = if ($script:Extended.ContainsKey($Vk)) { 1 } else { 0 }
  [ZgtNative]::keybd_event([byte]$Vk, [byte][ZgtNative]::MapVirtualKey($Vk, 0), $f, [UIntPtr]::Zero)
}
function Send-KeyUp([int]$Vk) {
  $f = if ($script:Extended.ContainsKey($Vk)) { 1 } else { 0 }
  [ZgtNative]::keybd_event([byte]$Vk, [byte][ZgtNative]::MapVirtualKey($Vk, 0), $f -bor 2, [UIntPtr]::Zero)
}
function Send-Key([int]$Vk, [int]$HoldMs = 150) { Send-KeyDown $Vk; Start-Sleep -Milliseconds $HoldMs; Send-KeyUp $Vk }

# The speech log. Read with sharing, because the game has it open for writing.
function Read-LogLines {
  if (-not (Test-Path $script:Log)) { return @() }
  $fs = New-Object System.IO.FileStream($script:Log, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, [System.IO.FileShare]::ReadWrite)
  try { $text = (New-Object System.IO.StreamReader($fs, [System.Text.Encoding]::UTF8)).ReadToEnd() } finally { $fs.Dispose() }
  $lines = $text -split "`r?`n"
  if ($lines.Count -and $lines[-1] -eq '') { $lines = $lines[0..($lines.Count - 2)] }
  return ,$lines
}
function Get-LogCount { (Read-LogLines).Count }
# Spoken lines after line From, without the time, notes ("#") or session lines.
function Get-SpokenSince([int]$From) {
  $all = Read-LogLines
  if ($From -ge $all.Count) { return }
  $all[$From..($all.Count - 1)] | Where-Object { $_ -notmatch '^\S+\s+# ' -and $_ -notmatch '^---' } |
    ForEach-Object { $_ -replace '^\d\d:\d\d:\d\d\s+', '' }
}
# Notes ("# mode 0x12 game over, submodule 9" and so on) after line From, without the time and "#".
function Get-NotesSince([int]$From) {
  $all = Read-LogLines
  if ($From -ge $all.Count) { return }
  $all[$From..($all.Count - 1)] | Where-Object { $_ -match '^\S+\s+# ' } | ForEach-Object { $_ -replace '^\d\d:\d\d:\d\d\s+# ', '' }
}

# Waits for a spoken line (or with -Note, a log note) matching Pattern after line From.
function Wait-Log([string]$Pattern, [int]$From, [int]$TimeoutMs = 3000, [switch]$Note) {
  for ($t = 0; $t -le $TimeoutMs; $t += 200) {
    $lines = if ($Note) { Get-NotesSince $From } else { Get-SpokenSince $From }
    $hit = $lines | Where-Object { $_ -match $Pattern } | Select-Object -Last 1
    if ($hit) { return $hit }
    Start-Sleep -Milliseconds 200
  }
  return $null
}

# One checked step: press a key (or none with -Vk 0), wait for a spoken line matching Expect.
# Notes "ok" with the line, or "FAIL" with what was said, and then throws, ending the run.
# -Hold presses the key and keeps it down; -Release lets it go.
function Invoke-Step([string]$Label, [int]$Vk, [string]$Expect, [int]$TimeoutMs = 2500, [switch]$Hold, [switch]$Release) {
  $m = Get-LogCount
  if ($Vk -and $Hold) { Send-KeyDown $Vk } elseif ($Vk -and $Release) { Send-KeyUp $Vk } elseif ($Vk) { Send-Key $Vk }
  $hit = Wait-Log $Expect $m $TimeoutMs
  if ($hit) {
    $script:Pass++; Write-TestNote "ok   $Label | $hit"
    # Let the screen settle before the next key, as a player would: the game ignores a press
    # while a box is still opening (seen 2026-12-11: Down 0.2 s after reaching the bottle).
    Start-Sleep -Milliseconds $script:SettleMs
    return $hit
  }
  $script:Fail++
  $said = @(Get-SpokenSince $m | Where-Object { $_ -match '^(Items\.|Game over|File select|Slot |Copy|Erase|Cancel|No items|[XYLR] button|Moved)' -or $_ -match ', \d of \d$' })
  Write-TestNote "FAIL $Label | expected /$Expect/ | mod lines: $($said -join ' / ') | other lines: $(@(Get-SpokenSince $m).Count - $said.Count)"
  throw "step failed: $Label"
}

# A check passed that wasn't an Invoke-Step (for example a line found with Wait-Log): count and note it.
function Write-TestOk([string]$Text) { $script:Pass++; Write-TestNote "ok   $Text" }

# For a script's catch block: notes why the run stopped, and counts it as a failure unless it was a
# failed step, which Invoke-Step has already counted.
function Write-TestStop([string]$Reason) {
  if ($Reason -notmatch '^step failed: ') { $script:Fail++ }
  Write-TestNote "stopped: $Reason"
}

# Starts zelda3.exe with a config (a path relative to the repo), with no console window, and
# brings its window to the front. -Exe runs another build, such as a diagnostic copy; it still
# runs in the repo folder, so it uses the repo's assets, saves and speech log.
# Returns @{ Process; Handle; LogStart }.
function Start-TestGame([string]$Config, [string]$Exe) {
  $si = New-Object System.Diagnostics.ProcessStartInfo
  $si.FileName = if ($Exe) { $Exe } else { Join-Path $script:Repo 'build\Release\zelda3.exe' }
  if ($Config) { $si.Arguments = "--config `"$Config`"" }
  $si.WorkingDirectory = $script:Repo; $si.UseShellExecute = $false; $si.CreateNoWindow = $true
  $logStart = Get-LogCount
  $p = [System.Diagnostics.Process]::Start($si)
  $h = [IntPtr]::Zero
  for ($w = 0; $w -lt 40 -and $h -eq [IntPtr]::Zero; $w++) { Start-Sleep -Milliseconds 250; $p.Refresh(); $h = $p.MainWindowHandle }
  for ($try = 0; $try -lt 10 -and [ZgtNative]::GetForegroundWindow() -ne $h; $try++) {
    Send-Key 0xA4 30   # a tap of Alt lets this process change the foreground window
    [void][ZgtNative]::SetForegroundWindow($h)
    if ($try -ge 3) { [ZgtNative]::SwitchToThisWindow($h, $true) }
    Start-Sleep -Milliseconds 700
  }
  if ([ZgtNative]::GetForegroundWindow() -ne $h) { Stop-Process $p -Force; throw 'the game window did not get focus' }
  # A modifier Windows still thinks is held would turn the next key into a chord (seen 2026-12-10).
  foreach ($vk in 0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5) { if ([ZgtNative]::GetAsyncKeyState($vk) -band 0x8000) { Send-KeyUp $vk } }
  Write-TestNote "game started ($Config)"
  return @{ Process = $p; Handle = $h; LogStart = $logStart }
}

function Test-GameFocus($Game) { [ZgtNative]::GetForegroundWindow() -eq $Game.Handle }

# Closes the game with Alt+F4, or stops it if it doesn't close.
function Stop-TestGame($Game) {
  if (-not $Game -or $Game.Process.HasExited) { return }
  [void][ZgtNative]::SetForegroundWindow($Game.Handle); Start-Sleep -Milliseconds 300
  Send-KeyDown 0xA4; Send-Key 0x73; Send-KeyUp 0xA4
  if (-not $Game.Process.WaitForExit(8000)) { Stop-Process $Game.Process -Force; Write-TestNote 'game stopped (Alt+F4 did not close it)' }
  else { Write-TestNote 'game closed' }
}

# Ends a run: closes the game, restores the save, reports the write guard and the totals.
function Complete-TestRun($Game, [string]$Backup) {
  Stop-TestGame $Game
  if ($Backup) {
    Copy-Item $Backup $script:Sram -Force
    $same = (Get-FileHash $Backup).Hash -eq (Get-FileHash $script:Sram).Hash
    Write-TestNote $(if ($same) { 'save restored; it matches the backup' } else { 'SAVE NOT RESTORED: it differs from the backup' })
  }
  if ($Game) { Get-NotesSince $Game.LogStart | Where-Object { $_ -match '^write guard: checked' } | ForEach-Object { Write-TestNote $_ } }
  Write-TestNote "passed $script:Pass, failed $script:Fail"
}

# A picture of the game window, for checking against the speech by eye or with a screen reader's OCR.
function Save-GameShot($Game, [string]$Path) {
  Add-Type -AssemblyName System.Drawing
  $r = New-Object ZgtRect; [void][ZgtNative]::GetClientRect($Game.Handle, [ref]$r)
  $pt = New-Object ZgtPoint; [void][ZgtNative]::ClientToScreen($Game.Handle, [ref]$pt)
  $bmp = New-Object System.Drawing.Bitmap ($r.R - $r.L), ($r.B - $r.T)
  $g = [System.Drawing.Graphics]::FromImage($bmp)
  $g.CopyFromScreen($pt.X, $pt.Y, 0, 0, $bmp.Size)
  $bmp.Save($Path, [System.Drawing.Imaging.ImageFormat]::Png)
  $g.Dispose(); $bmp.Dispose()
}

Export-ModuleMember -Function * -Variable Keys
