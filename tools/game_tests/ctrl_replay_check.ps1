# For each key, starts the game with zelda3.itemsreplay.ini (ReplayRef = Ctrl+1 .. Ctrl+Backspace)
# plus the key log, sends Ctrl+key once, and reports whether a replay began: the log shows a game
# mode other than the intro and file select (0x00 to 0x04) or the attract mode (0x14) within 6 seconds. Closes the game, restores the save.
param([string]$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path, [string]$Backup, [string[]]$Keys = @('1','6','7','8','0','='))
$ErrorActionPreference = 'Stop'
Add-Type @"
using System; using System.Runtime.InteropServices;
public static class K3 {
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint code, uint type);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern void SwitchToThisWindow(IntPtr h, bool alt);
}
"@
function Down([int]$vk) { [K3]::keybd_event([byte]$vk, [byte][K3]::MapVirtualKey($vk, 0), 0, [UIntPtr]::Zero) }
function Up([int]$vk) { [K3]::keybd_event([byte]$vk, [byte][K3]::MapVirtualKey($vk, 0), 2, [UIntPtr]::Zero) }
function Press([int]$vk, [int]$holdMs = 150) { Down $vk; Start-Sleep -Milliseconds $holdMs; Up $vk }
$vks = @{'1'=0x31;'2'=0x32;'3'=0x33;'4'=0x34;'5'=0x35;'6'=0x36;'7'=0x37;'8'=0x38;'9'=0x39;'0'=0x30;'-'=0xBD;'='=0xBB;'Backspace'=0x08}
$log = Join-Path $Repo 'access_speech.log'
$sram = Join-Path $Repo 'saves\sram.dat'
$cfg = Join-Path $Repo 'zelda3.ctrlreplay.ini'
Set-Content -Path $cfg -Encoding ASCII -Value "!include tools/game_tests/configs/zelda3.itemsreplay.ini`r`n[Accessibility]`r`nLogKeys = 1`r`nLogSpeech = 1"
foreach ($k in $Keys) {
  if ($Backup) { Copy-Item $Backup $sram -Force }
  $start = (Get-Content $log -Encoding UTF8).Count
  $si = New-Object System.Diagnostics.ProcessStartInfo
  $si.FileName = Join-Path $Repo 'build\Release\zelda3.exe'; $si.Arguments = '--config zelda3.ctrlreplay.ini'
  $si.WorkingDirectory = $Repo; $si.UseShellExecute = $false; $si.CreateNoWindow = $true
  $p = [System.Diagnostics.Process]::Start($si)
  $result = 'no replay'
  try {
    $h = [IntPtr]::Zero
    for ($w = 0; $w -lt 40 -and $h -eq [IntPtr]::Zero; $w++) { Start-Sleep -Milliseconds 250; $p.Refresh(); $h = $p.MainWindowHandle }
    for ($try = 0; $try -lt 10 -and [K3]::GetForegroundWindow() -ne $h; $try++) { Press 0xA4 30; [void][K3]::SetForegroundWindow($h); if ($try -ge 3) { [K3]::SwitchToThisWindow($h, $true) }; Start-Sleep -Milliseconds 700 }
    if ([K3]::GetForegroundWindow() -ne $h) { throw 'no focus' }
    Start-Sleep -Milliseconds 2500
    $mark = (Get-Content $log -Encoding UTF8).Count
    Down 0xA2; Start-Sleep -Milliseconds 60; Press $vks[$k]; Up 0xA2
    for ($w = 0; $w -lt 12 -and $result -eq 'no replay'; $w++) {
      Start-Sleep -Milliseconds 500
      $new = Get-Content $log -Encoding UTF8 | Select-Object -Skip $mark
      $m = $new | Where-Object { $_ -match '# mode 0x(0[5-9A-F]|1[0-35-9A-F]) ' } | Select-Object -First 1
      if ($m) { $result = "replay began: $($m.Substring(10))" }
    }
    [void][K3]::SetForegroundWindow($h); Start-Sleep -Milliseconds 300
    Down 0xA4; Press 0x73; Up 0xA4
    if (-not $p.WaitForExit(8000)) { Stop-Process $p -Force }
  } finally {
    if (-not $p.HasExited) { Stop-Process $p -Force; $result += ' (game stopped)' }
    if ($Backup) { Copy-Item $Backup $sram -Force }
  }
  $keyLines = Get-Content $log -Encoding UTF8 | Select-Object -Skip $start | Where-Object { $_ -match "SDL key down ($([regex]::Escape($k))|Left Ctrl)" } | Select-Object -First 2
  "Ctrl+$k : $result | " + (($keyLines | ForEach-Object { $_.Substring(10) }) -join ' / ')
  Get-Content $log -Encoding UTF8 | Select-Object -Skip $start | Where-Object { $_ -match 'write guard: checked' } | ForEach-Object { "   $($_.Substring(10))" }
}
Remove-Item $cfg
