# Building on Windows

Tested 2026-12-07 on Windows 11 with Visual Studio Build Tools 2022 (17.14, MSVC 19.44), its bundled CMake 3.31, Python 3.12.10 and Git 2.55. Built again from scratch on 2027-01-02 on a new PC (`MOVING.md`), with no warnings: Build Tools 17.14.47 (MSVC 19.44), CMake 3.31.6, Python 3.15.3 and Git 2.56.

The mod adds its own `CMakeLists.txt`. Upstream's build routes (`Zelda3.sln`, `Makefile`, `run_with_tcc.bat`) are left untouched but do **not** build the mod: they don't know about `src/access/` or Prism.

## 1. Tools

| Tool | How | Check |
|---|---|---|
| Visual Studio 2022 or Build Tools 2022, workload "Desktop development with C++" (includes CMake) | Visual Studio Installer | `vswhere -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64` |
| Python 3.11 or newer | `winget install --id Python.Python.3.12 --scope user` | `%LOCALAPPDATA%\Programs\Python\Python312\python.exe --version` |
| Pillow and PyYAML | `python -m pip install pillow pyyaml` (upstream `requirements.txt`) | |
| Git | git-scm.com | |

On a fresh install `python` on PATH may still be the Microsoft Store shortcut, which only prints "Python was not found". Use the full path above, or open a new terminal after installing.

The Build Tools' CMake is not on PATH. Either open "Developer PowerShell for VS 2022", or call it by full path:
`"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"`.

## 2. Game data from your ROM

1. Copy your US ROM to the repo root as `zelda3.sfc` (or `.smc`). It is gitignored.
2. Check it: SHA-256 must be `66871d66be19ad2c34c927d6b14cd8eb6fc3181965b6e517cb361f7316009cfb` (upstream `BUILDING.md`; checked in `assets/util.py` by SHA-1 `6D4F10A8B10E10DBE624CB23CF03B88BB8252973`).
   PowerShell: `Get-FileHash zelda3.sfc -Algorithm SHA256`
3. From the repo root: `python assets/restool.py --extract-from-rom`
   This writes `zelda3_assets.dat` (about 680 KB) and `assets/dialogue.txt`. A `SyntaxWarning: invalid escape sequence` from `assets/tables.py` under Python 3.12 is harmless.

## 3. Build

From the repo root:

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

The first configure downloads, with pinned SHA-256 hashes:

- SDL2 2.32.10, the official `SDL2-devel-2.32.10-VC.zip`.
- Prism v0.18.4, `prism-windows-x64.zip` (about 84 MB).

They land in `build/_deps/`. New `.c` files in `src/access/` are picked up automatically (re-run the configure step if one isn't).

The output goes to `build/Release/`: `zelda3.exe`, `SDL2.dll`, `prism.dll`, `prism-NOTICE`, `prism-LICENSES/`, `README-SDL.txt`.

## 4. Run

Run `build\Release\zelda3.exe`, either by double-clicking it or from the repo root. It looks for `zelda3.ini` in the current folder and up to two folders above (`SwitchDirectory` in `src/main.c`), and then reads `zelda3_assets.dat` and `saves/` from the repo root.

A console window opens next to the game. It shows `[access]` status lines and every `[speech]` line. You should hear "Zelda 3 access ready" followed by the name of the speech output.

Settings are in `zelda3.ini` under `[Accessibility]`, described in `docs/ARCHITECTURE.md`. To keep personal settings out of git, copy `zelda3.ini` to `zelda3.user.ini` and edit that; upstream reads it instead when it exists.

## Common problems

| Symptom | Cause |
|---|---|
| `Python was not found` | Store shortcut; use the full path to python.exe |
| `restool.py` complains about the ROM hash | Not the US ROM, or a headered/modified dump |
| No speech, console says `No speech backend available` | Prism found no screen reader and no Windows voice; check Windows speech settings |
| Narrator doesn't speak | Narrator needs `SpeechBackend = narrator` |
| `Cannot open include file` for a new mod file | Mod files include upstream headers as `"../name.h"` |
