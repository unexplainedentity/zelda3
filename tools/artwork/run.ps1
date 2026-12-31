# Builds rooms.c against the objects of the last Release build and runs it in tmp\artwork\out. Nothing it writes may be committed: it is
# the game's artwork (docs\LEGAL.md). -List is relative to that folder.
param([string]$Mode = 'layout', [string]$List = '', [switch]$NoBuild)
$ErrorActionPreference = 'Stop'
$src = $PSScriptRoot; $repo = (Resolve-Path "$src\..\..").Path; $out = "$repo\tmp\artwork\out"
New-Item -ItemType Directory -Force "$out\saves" | Out-Null
Copy-Item "$repo\zelda3_assets.dat", "$repo\build\Release\SDL2.dll", "$repo\zelda3.ini" $out -Force; Copy-Item "$repo\saves\ref" "$out\saves" -Recurse -Force
if (-not $NoBuild) {
  $main = [IO.File]::ReadAllText("$repo\src\main.c") -creplace '(?m)^int main\(', 'int game_main(' -replace '#include "access/', '#include "src/access/'
  [IO.File]::WriteAllText("$out\main_copy.c", $main)
  Push-Location $repo; try { & python "$src\hook.py" "$out\dungeon_hooked.c"; if ($LASTEXITCODE) { throw 'hook failed' } } finally { Pop-Location }
  $objs = Get-ChildItem "$repo\build\zelda3.dir\Release\*.obj" | Where-Object { $_.Name -notin 'main.obj', 'speech.obj', 'dungeon.obj' } | ForEach-Object { '"' + $_.FullName + '"' }
  $sdl = "$repo\build\_deps\sdl2-src"
  $rsp = @('/nologo /std:c11 /MD /O2 /W0 /utf-8 /DWIN32 /D_CONSOLE /D_CRT_SECURE_NO_WARNINGS /DNDEBUG',
    "/I`"$out`" /I`"$repo`" /I`"$repo\src`" /I`"$repo\tools\game_tests`" /I`"$sdl\include`" /Fe`"$out\rooms.exe`" /Fo`"$out\\`"", "`"$src\rooms.c`"", "`"$out\dungeon_hooked.c`"") + $objs + @("`"$sdl\lib\x64\SDL2.lib`" ole32.lib user32.lib shell32.lib")
  [IO.File]::WriteAllLines("$out\build.rsp", $rsp)
  [IO.File]::WriteAllLines("$out\build.bat", @('@echo off', 'call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul', "cl @`"$out\build.rsp`""))
  & cmd /c "$out\build.bat" | Out-Null; if ($LASTEXITCODE) { throw 'build failed' }
}
Push-Location $out; try { & .\rooms.exe $Mode $List } finally { Pop-Location }
