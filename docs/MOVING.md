# Moving to another PC

How the owner carries on with this project on another Windows PC. Written 2027-01-02 from what was on the owner's PC that day, and corrected the same day after the first move, to a new PC with Windows 11 Home. That move worked: every check passed and the owner heard the game by ear (`TESTING.md`, the row of 2027-01-02).

GitHub alone is not enough. Git holds the code and the docs; several things are kept out of it on purpose (`LEGAL.md`) or live outside the project folder.

## What is where

| What | Where | How it moves |
|---|---|---|
| Code and docs | This repository | Push and pull, or with the copied folder |
| ROM, `zelda3_assets.dat`, `assets/dialogue.txt` | Repo root and `assets/`, ignored by git | With the copied folder. The last two can be made again from the ROM (`BUILDING.md`, step 2) |
| Saves and save states | `saves/`, ignored | With the copied folder |
| Speech and beacon logs | Repo root, ignored | With the copied folder |
| Survey programs, test results, pictures, backups | `tmp/`, ignored, about 2.5 GB | With the copied folder |
| Claude's notes on the project | `.claude\projects\<folder name>\memory` in the user folder | Copied by hand, see below |
| The describeme skill, used for all image work | Its own private GitHub repository, `unexplainedentity/describeme` | Cloned, see below |
| Earlier describeme jobs | `Videos\describeme` in the user folder | Optional, copied by hand. Never in git: they hold other people's videos and game artwork |
| API keys for describeme | Windows Credential Manager | They don't move. Added again on the new PC |

`tmp/` holds the only copies of some things, so don't leave it behind:

- `tmp/backup-2026-12-31-sound-beacon/`: the sound beacon, taken out and never committed (`PATHFINDING.md`);
- `tmp/backup-2026-12-31-old-sounds/`: the sounds of things in view, taken out the same day;
- `tmp/sounds/chosen with silent/`: the sounds of 87 enemies, kept for combat. Some hold the game's own effects, so they never go into git (`NAVIGATION_SOUNDS.md`).

## On the old PC

1. Commit and push what should be on GitHub, here and in the skill's folder.
2. Copy the project folder to a drive without `build/`, which remembers full paths and has to be made again. For a drive `E:`, in PowerShell:

   ```
   robocopy "$env:USERPROFILE\projects\zelda3-access" "E:\move\zelda3-access" /E /XD "$env:USERPROFILE\projects\zelda3-access\build"
   ```

   robocopy ends with an exit code from 1 to 7 when all went well; 8 or more means that something was not copied.
3. Copy Claude's notes, the folder `.claude\projects\C--Users-<user>-projects-zelda3-access` in the user folder. Only `memory` inside it is needed; the rest is past conversations.
4. Copy `.claude\settings.json` to keep Claude Code's settings. Don't copy `.claude\.credentials.json`: sign in again instead.

## On the new PC: the owner's part

1. Copy the project to `projects\zelda3-access` in the user folder.
2. Copy the notes to the same place in `.claude\projects`. The folder's name is the project's full path with every `:`, `\` and other sign turned into `-`. With another Windows user name it has to be renamed to match, or Claude doesn't find the notes.
3. Install Claude Code in PowerShell with `irm https://claude.ai/install.ps1 | iex`, open a new window, go to the project folder, type `claude` and sign in.
4. Say: "This is a new PC. Follow docs/MOVING.md: install what's missing, rebuild the mod and check it."

Later, when Claude asks: say yes to the Windows permission prompts of the installers, sign in to GitHub, and add the API keys.

## On the new PC: Claude's part

Ask the owner before installing anything, and install only what is missing.

1. **Tools.** `BUILDING.md`, step 1, lists what the build needs. Look first for what is there: `Get-Command git, gh, python, ffmpeg`, and for the Build Tools, `vswhere.exe` in `Program Files (x86)\Microsoft Visual Studio\Installer`. On the PC of 2027-01-02, Git 2.56 and Python 3.15 were already installed, Python for all users and on PATH. Any Python from 3.11 on will do, so don't add 3.12 beside it. With winget:

   ```
   winget install --id Git.Git -e
   winget install --id GitHub.cli -e --accept-source-agreements --accept-package-agreements --disable-interactivity
   winget install --id Python.Python.3.12 -e --scope user
   winget install --id Gyan.FFmpeg -e --accept-source-agreements --accept-package-agreements --disable-interactivity
   winget install --id Microsoft.VisualStudio.2022.BuildTools -e --accept-source-agreements --accept-package-agreements --disable-interactivity --override "--passive --wait --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
   ```

   The three lines with the longer options are the ones run on 2027-01-02, one after the other, and all worked. The Build Tools line brought 17.14.47 with MSVC 19.44 and CMake 3.31.6. With `--passive` it needs no choices, so run it in the background and go on meanwhile. FFmpeg is only for describeme. New tools are on PATH only in a new window; until then, call the GitHub CLI as `C:\Program Files\GitHub CLI\gh.exe`.
2. **Python packages:** `python -m pip install --user pillow pyyaml numpy yt-dlp`. `--user` is needed when Python is installed for all users, in `Program Files`. The build needs the first two, `tools/artwork/artwork.py` needs numpy, and describeme downloads videos with yt-dlp. pip warns that the folder it puts `yt-dlp.exe` in isn't on PATH. That is harmless: describeme runs it through Python.
3. **GitHub.** The owner signs in themselves, in a new PowerShell window: `gh auth login --hostname github.com --git-protocol https --web`. If it asks "Authenticate Git with your GitHub credentials?", the answer is Y. It prints a one-time code of eight characters, and Enter opens GitHub in the browser, where the owner enters the code. Then Claude runs `gh auth setup-git`. Git's `user.name` and `user.email` weren't set on the new PC. Copy them from the last commit into the user-wide settings, which prints nothing; never write the address into a file of this repository:

   ```
   git config --global user.name (git log -1 --format=%an)
   git config --global user.email (git log -1 --format=%ae)
   ```
4. **The describeme skill:**

   ```
   gh repo clone unexplainedentity/describeme "$env:USERPROFILE\.claude\skills\describeme"
   ```

   On 2027-01-02 the running Claude Code saw it at once, with no restart. Then the owner types `/describeme setup`, which checks the PC and takes the keys safely. Gemini is enough for image work; ElevenLabs is only for recorded description.
5. **Check the copy.** `git status` should be clean on the branch last worked on. `git remote -v` should list `origin` (the owner's fork) and `upstream` (snesrev/zelda3). `saves/`, `tmp/` and `zelda3.sfc` should be there. Check the ROM's hash as in `BUILDING.md`, step 2.
6. **Build** as in `BUILDING.md`, step 3. If a `build/` folder came along, it belongs to the old PC: configure into a fresh one. The first configure needs the internet, for SDL2 and Prism. On 2027-01-02 it took under a minute, and the build gave no warnings.
7. **Check the build** without the game's window: the decoder check, the ROM table check and `zelda3.exe --access-test-write-guard` (`TESTING.md`).
8. **The owner's test by ear:** run `build\Release\zelda3.exe`. "Zelda 3 access ready" is heard, then the name of the speech output. Then load a save state, for example with F5.
9. **Notes:** "what's next" should be answered from Claude's notes. If there are none, the folder in step 2 of the owner's part has the wrong name.

## Working on two PCs

Only what is committed and pushed moves by itself, here and in the skill. Pull before a session and push after it. Saves, `tmp/` and Claude's notes don't follow, so treat one PC as the main one.
