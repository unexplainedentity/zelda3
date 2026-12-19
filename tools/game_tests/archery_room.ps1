# Builds and runs archery_room.c: the archery game's room, run by the game's own code with no
# window (written 2026-12-19). Needs a Release build, zelda3_assets.dat and saves\ref. Everything it
# writes goes to -OutDir, which must be outside the repo or under tmp\. Modes: sweep, what every
# shot hits and what the mod says; saves, the save states for archery_check.ps1 (in -OutDir\saves).
param([Parameter(Mandatory)][string]$OutDir, [ValidateSet('sweep', 'saves')][string]$Mode = 'sweep')
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
New-Item -ItemType Directory -Force (Join-Path $OutDir 'saves') | Out-Null
$out = (Resolve-Path $OutDir).Path
Copy-Item (Join-Path $repo 'zelda3_assets.dat') $out -Force
Copy-Item (Join-Path $repo 'saves\ref') (Join-Path $out 'saves') -Recurse -Force
Copy-Item (Join-Path $repo 'build\Release\SDL2.dll') $out -Force
$main = [IO.File]::ReadAllText((Join-Path $repo 'src\main.c'))
$main = $main -creplace '(?m)^int main\(', 'int game_main(' -replace '#include "access/', '#include "src/access/'
[IO.File]::WriteAllText((Join-Path $out 'main_copy.c'), $main)
$objs = Get-ChildItem (Join-Path $repo 'build\zelda3.dir\Release\*.obj') |
  Where-Object { $_.Name -notin 'main.obj', 'speech.obj' } | ForEach-Object { '"' + $_.FullName + '"' }
$sdl = Split-Path (Get-ChildItem (Join-Path $repo 'build\_deps\sdl2-src') -Recurse -Filter SDL.h | Select-Object -First 1).DirectoryName
$vs = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat'
$rsp = @('/nologo /std:c11 /MD /O2 /W0 /utf-8 /DWIN32 /D_CONSOLE /D_CRT_SECURE_NO_WARNINGS /DNDEBUG',
  "/I`"$out`" /I`"$repo`" /I`"$repo\src`" /I`"$sdl\include`" /Fe`"$out\archery_room.exe`" /Fo`"$out\\`"",
  "`"$PSScriptRoot\archery_room.c`"") + $objs + @("`"$sdl\lib\x64\SDL2.lib`" ole32.lib user32.lib shell32.lib")
[IO.File]::WriteAllLines((Join-Path $out 'build.rsp'), $rsp)
$bat = Join-Path $out 'build.bat'
[IO.File]::WriteAllLines($bat, @('@echo off', "call `"$vs`" >nul 2>nul", "cl @`"$out\build.rsp`""))
& cmd /c $bat
if ($LASTEXITCODE) { throw 'the build failed' }
Push-Location $out
try { & .\archery_room.exe $Mode; $code = $LASTEXITCODE } finally { Pop-Location }
exit $code
