# HUD keys (first used 2026-12-19): for each reference chapter given, load it (LoadRef), press H, R,
# I and B in play and check the form of what each says, then D, which says only where Link is. On
# the first chapter that starts outdoors it also checks H over the item menu (the display stays on
# screen) and with the world map open ("Status not shown."), then again in play once the map is
# closed. Chapter 13 loads into the credits: "Status not shown." With -Shots, it saves a picture
# after each chapter's keys (<OutDir>\chNN_hud.png), to check the spoken values by eye.
param([Parameter(Mandatory)][string]$OutDir, [Parameter(Mandatory)][string]$Backup,
      [string]$Chapters = '1,2,3,4,5,6,7,8,9,10,11,12,13', [switch]$Shots,
      [string]$Config = 'tools\game_tests\configs\zelda3.items.ini')
$ErrorActionPreference = 'Stop'
Import-Module (Join-Path $PSScriptRoot 'GameTest.psm1') -Force
Initialize-TestRun $OutDir
$game = $null
# docs/SPEECH_RULES.md, "HUD keys".
$life = '^(Timer: \d+\. )?Life: (half a heart|\d+ hearts?|\d+ and a half hearts) of \d+\. (Magic|Half magic): \d+%\.$'
$rupees = '^\d+ rupees?( full)?\.$'
$item = '^(?!Life|Status|Items)[A-Z][^.]*\.$'
$ammo = '^\d+ bombs?( full)?, \d+ (silver )?arrows?( full)?(, \d+ keys?)?\.$'
$notShown = '^Status not shown\.$'
function Shot([string]$Name) { if ($Shots) { Save-GameShot $game (Join-Path $OutDir "$Name.png") } }
$outdoorsDone = $false
try {
  $game = Start-TestGame $Config
  Start-Sleep -Seconds 2
  [void](Invoke-Step 'title H' $Keys.HudLife $notShown)
  foreach ($c in ($Chapters -split ',' | ForEach-Object { [int]$_ })) {
    $tag = 'ch{0:D2}' -f $c
    if (-not (Test-GameFocus $game)) { throw 'the game window lost focus' }
    $m = Get-LogCount
    Send-Key $Keys["Ch$c"]
    # From the title the load is noted as a mode change; between chapters the game stays in play.
    [void](Wait-Log '^mode 0x(0[79]|1A) ' $m 2500 -Note)
    Start-Sleep -Seconds 3
    if ($c -eq 13) {
      [void](Invoke-Step "$tag H (credits)" $Keys.HudLife $notShown)
      continue
    }
    [void](Invoke-Step "$tag H" $Keys.HudLife $life)
    [void](Invoke-Step "$tag R" $Keys.HudRupees $rupees)
    [void](Invoke-Step "$tag I" $Keys.HudItem $item)
    [void](Invoke-Step "$tag B" $Keys.HudAmmo $ammo)
    Shot "${tag}_hud"
    $where = Invoke-Step "$tag D" $Keys.Describe '^(Indoors|Outdoors)(, dark world)?\.$' 2500
    if ($outdoorsDone -or $where -notmatch '^Outdoors') { continue }
    $outdoorsDone = $true
    [void](Invoke-Step "$tag Start" $Keys.Start '^(Items\. |No items\.)' 5000)
    [void](Invoke-Step "$tag H (item menu)" $Keys.HudLife $life)
    Send-Key $Keys.Start; Start-Sleep -Seconds 2
    $m = Get-LogCount
    Send-Key $Keys.X   # the world map (Messaging_OverworldMap, module 0x0E submodule 7)
    if (-not (Wait-Log '^mode 0x0E .*submodule 7$' $m 3000 -Note)) { throw 'the world map did not open' }
    Start-Sleep -Seconds 3
    [void](Invoke-Step "$tag H (world map)" $Keys.HudLife $notShown)
    # X closes the map only when it is zoomed out; zoomed in, it zooms out (WorldMap_PlayerControl).
    $m = Get-LogCount
    $closed = $false
    for ($press = 0; $press -lt 3 -and -not $closed; $press++) {
      Send-Key $Keys.X
      $closed = [bool](Wait-Log '^mode 0x09 ' $m 3000 -Note)
    }
    if (-not $closed) { throw 'the world map did not close' }
    Start-Sleep -Seconds 1
    [void](Invoke-Step "$tag H (map closed)" $Keys.HudLife $life)
  }
  if (-not $outdoorsDone) { Write-TestNote 'note: no chapter started outdoors, so the item menu and map were not checked' }
} catch {
  Write-TestStop "$_"
} finally {
  Complete-TestRun $game $Backup
}
