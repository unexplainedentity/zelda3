# Builds and runs a program that runs the game's own code with no window (written 2026-12-19):
# archery_room.c, bumps.c, controller_states.c, digging_field.c, dungeon_map_floors.c, ending_text.c, flute_map_places.c, light_sounds.c, listening_states.c, nav_states.c, pathfinder.c, text_states.c or torch_rooms.c, whose headers list their modes. Needs a Release build,
# zelda3_assets.dat and saves\ref. Everything it writes goes to -OutDir, which must be outside the
# repo or under tmp\; mode saves leaves save states for the real game in -OutDir\saves.
param([Parameter(Mandatory)][string]$OutDir, [ValidateSet('archery_room', 'bumps', 'controller_states', 'digging_field', 'dungeon_map_floors', 'ending_text', 'flute_map_places', 'light_sounds', 'listening_states', 'nav_states', 'pathfinder', 'text_states', 'torch_rooms')][string]$Program = 'archery_room',
      [Parameter(Mandatory)][string]$Mode)
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
New-Item -ItemType Directory -Force (Join-Path $OutDir 'saves') | Out-Null
$out = (Resolve-Path $OutDir).Path
Copy-Item (Join-Path $repo 'zelda3_assets.dat') $out -Force
Copy-Item (Join-Path $repo 'zelda3.ini') $out -Force   # controller_states.c reads the bindings
Copy-Item (Join-Path $repo 'saves\ref') (Join-Path $out 'saves') -Recurse -Force
Copy-Item (Join-Path $repo 'build\Release\SDL2.dll') $out -Force
Copy-Item (Join-Path $repo 'sounds') $out -Recurse -Force
$main = [IO.File]::ReadAllText((Join-Path $repo 'src\main.c'))
$main = $main -creplace '(?m)^int main\(', 'int game_main(' -replace '#include "access/', '#include "src/access/'
[IO.File]::WriteAllText((Join-Path $out 'main_copy.c'), $main)
$own = @('main.obj', 'speech.obj')   # the program brings its own
if ($Program -eq 'dungeon_map_floors') { $own += 'dungeon_map.obj' }
$objs = Get-ChildItem (Join-Path $repo 'build\zelda3.dir\Release\*.obj') |
  Where-Object { $_.Name -notin $own } | ForEach-Object { '"' + $_.FullName + '"' }
$sdl = Split-Path (Get-ChildItem (Join-Path $repo 'build\_deps\sdl2-src') -Recurse -Filter SDL.h | Select-Object -First 1).DirectoryName
$vs = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat'
$rsp = @('/nologo /std:c11 /MD /O2 /W0 /utf-8 /DWIN32 /D_CONSOLE /D_CRT_SECURE_NO_WARNINGS /DNDEBUG',
  "/I`"$out`" /I`"$repo`" /I`"$repo\src`" /I`"$PSScriptRoot`" /I`"$sdl\include`" /Fe`"$out\$Program.exe`" /Fo`"$out\\`"",
  "`"$PSScriptRoot\$Program.c`"") + $objs + @("`"$sdl\lib\x64\SDL2.lib`" ole32.lib user32.lib shell32.lib")
[IO.File]::WriteAllLines((Join-Path $out 'build.rsp'), $rsp)
$bat = Join-Path $out 'build.bat'
[IO.File]::WriteAllLines($bat, @('@echo off', "call `"$vs`" >nul 2>nul", "cl @`"$out\build.rsp`""))
& cmd /c $bat
if ($LASTEXITCODE) { throw 'the build failed' }
Push-Location $out
try { & ".\$Program.exe" $Mode; $code = $LASTEXITCODE } finally { Pop-Location }
exit $code
