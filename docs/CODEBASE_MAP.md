# Codebase Map

Verified against upstream snesrev/zelda3 commit `45a149d8` on 2026-12-07.

This document is a reference map of the snesrev zelda3 C port as it exists on the `accessibility` branch: what every file is for, how one frame flows from `main()` through the game code to the screen and speakers, how pause, turbo, snapshots, replays and the ROM-compare mode work, and where the accessibility mod can hook in without disturbing the game. Every factual claim cites `path:line` plus a symbol name. Line numbers refer to the unmodified upstream files at commit `45a149d8` (checked with `git archive HEAD`); the accessibility branch's own patches, marked `// ACCESS:`, shift some lines in the working tree, so search by the symbol name if a line does not match. Anything not read directly from the source is marked "(inferred)".

## 1. Repository layout

### 1.1 Top-level files

| File | Purpose |
|---|---|
| `.gitignore` | Ignores ROM, generated assets, saves, build outputs. The accessibility branch adds `/build/` and `/access_speech.log` (`.gitignore`, "Accessibility fork" block at the end). |
| `.github/workflows/build.yaml` | CI: builds with `make` on Linux and macOS (`.github/workflows/build.yaml:11-37`). Issue/PR templates live beside it. |
| `BUILDING.md` | Upstream build notes for Linux/macOS/Switch. Note it says `cd platform/switch`; the directory is actually `src/platform/switch` (`BUILDING.md:46`). |
| `CMakeLists.txt` | Added by the accessibility fork (untracked in git at the time of writing). MSVC x64 only; fetches SDL2 2.32.10 and Prism 0.18.4; compiles `src/*.c`, `snes/*.c`, `src/access/*.c`, `gl_core`, the Opus amalgam, `volume_control.c` and the icon resource (`CMakeLists.txt:27-36`, `:58-66`). It does not define `SYSTEM_VOLUME_MIXER_AVAILABLE=0`, so the Windows session volume path is compiled in (see `docs/AUDIO.md`). Its header comment points to `docs/BUILDING.md` (`CMakeLists.txt:5`). |
| `LICENSE.txt` | MIT licence, snesrev (`LICENSE.txt:1-3`). |
| `Makefile` | Upstream GNU make build of `src/*.c snes/*.c` plus gl_core and the Opus amalgam; defines `SYSTEM_VOLUME_MIXER_AVAILABLE=0` (`Makefile:2`, `:6`); runs `assets/restool.py --extract-from-rom` to make `zelda3_assets.dat` (`Makefile:28-30`). |
| `README.md` | Upstream readme: build steps, default keys, ROM-compare usage (`README.md:42`). Its key table says Ctrl+E is Reset; the code binds Ctrl+E to CheatWalkThroughWalls and Ctrl+R to Reset (`src/config.c:39-41` `kDefaultKbdControls`). |
| `Zelda3.sln`, `zelda3.vcxproj`, `zelda3.vcxproj.filters` | Upstream Visual Studio solution/project; compiles the same sources plus `src/platform/win32/volume_control.c` (`zelda3.vcxproj`, `ClCompile` items). |
| `packages.config` | NuGet references (sdl2 2.0.5) used by the Visual Studio project. |
| `extract_assets.bat` | Windows wrapper for `python assets/restool.py --extract-from-rom`. |
| `get_python_libs.bat` | Installs Pillow and PyYAML with pip. |
| `requirements.txt` | Python requirements: Pillow, PyYAML. |
| `run_with_tcc.bat` | Builds `zelda3.exe` with TinyCC and SDL2 2.28.2 and runs it; defines `SYSTEM_VOLUME_MIXER_AVAILABLE=0` (`run_with_tcc.bat:41`). |
| `zelda3.ini` | Default configuration: `[General]`, `[Graphics]`, `[Sound]`, `[Features]`, `[KeyMap]`, `[GamepadMap]` (`zelda3.ini:1-182`). A `zelda3.user.ini` beside it takes precedence (`src/config.c:519-528` `ParseConfigFile`). |
| `zelda3.sfc` | The user's US ROM (gitignored). Needed only to build assets or for ROM-compare mode. |
| `zelda3_assets.dat` | Generated asset bundle loaded at start-up (`src/main.c:811-852` `LoadAssets`). |
| `build/` | CMake build output (gitignored by the fork). |
| `saves/ref/*.sav` | 13 reference snapshots, one per story chapter (see section 8). |

### 1.2 `src/` (game port and SDL front-end)

| File | Purpose |
|---|---|
| `src/ancilla.c` | Ancillae: short-lived objects spawned by Link and items (projectiles, effects, item-receipt display). Dispatch table `kAncilla_Funcs` (`src/ancilla.c:252`), indexed by `ancilla_type - 1` (`src/ancilla.c:677`); entry `Ancilla_Main` (`src/ancilla.c:619`). |
| `src/ancilla.h` | Declarations for `ancilla.c`. |
| `src/assets.h` | `kNumberOfAssets = 165` and macros naming each asset in `zelda3_assets.dat`, e.g. `kSoundBank_intro` (`src/assets.h:11`). |
| `src/attract.c` | Attract mode / story demo, main module 0x14 (`src/attract.c:372` `Module14_Attract`). |
| `src/attract.h` | Declarations for `attract.c`. |
| `src/audio.c` | Host audio glue: APU port queue between game and audio thread, `ZeldaRenderAudio`, MSU-1 player (PCM and Opus), music state save/restore for snapshots. See `docs/AUDIO.md`. |
| `src/audio.h` | Declarations for `audio.c` (`src/audio.h:7-18`). |
| `src/config.c` | ini parser, key and gamepad binding tables, feature flags (`src/config.c:313` `HandleIniConfig`, `:519` `ParseConfigFile`). |
| `src/config.h` | `Config` struct, `kKeys_*` command enum, `kMsuEnabled_*`, `kGamepadBtn_*` (`src/config.h:5-110`). |
| `src/dungeon.c` | Indoor engine: room load/draw (`src/dungeon.c:2544` `Dungeon_LoadRoom`), doors, tags, transitions; modules 0x06, 0x07, 0x11; table `kDungeonSubmodules` (`src/dungeon.c:401`). |
| `src/dungeon.h` | Declarations for `dungeon.c`. |
| `src/ending.c` | Intro (`src/ending.c:506` `Module00_Intro`), Ganon emerges (`:262` `Module18_GanonEmerges`), triforce room (`:343` `Module19_TriforceRoom`), credits (`:1279` `Module1A_Credits`). |
| `src/ending.h` | Declarations for `ending.c`. |
| `src/features.h` | Extension RAM slots (`kRam_APUI00` 0x648, `kRam_CrystalRotateCounter` 0x649, `kRam_BugsFixed` 0x64a, `kRam_Features0` 0x64c; `src/features.h:8-13`), `kFeatures0_*` flags (`:23-49`), `enhanced_features0` and MSU RAM variables (`:51-58`). |
| `src/glsl_shader.c` | Loads and runs `.glsl`/`.glslp` shader chains for the OpenGL output; includes `stb_image` (`src/glsl_shader.c:9-14`). |
| `src/glsl_shader.h` | Shader structs and limits. |
| `src/hud.c` | HUD drawing and the item menu (`src/hud.c:465` `Hud_Module_Run`), refill and low-health beep logic (`:371` `Hud_RefillLogic`), item switching. |
| `src/hud.h` | Declarations for `hud.c`. |
| `src/load_gfx.c` | Graphics decompression and VRAM upload, palettes and palette filters (fades). |
| `src/load_gfx.h` | Declarations for `load_gfx.c`. |
| `src/main.c` | SDL front-end: `main()` (`src/main.c:280`), window and renderer, game audio device and `AudioCallback` (`:179`), event loop, key commands (`:565` `HandleCommand`), frame pacing. |
| `src/messaging.c` | Interface module 0x0E (`src/messaging.c:277` `Module0E_Interface`: item menu, text box, maps, flute, save menu), game over 0x12 (`:598`), spawn select 0x1B (`:382`), text engine (`:2121` `RenderText`, `:2265` `Text_LoadCharacterBuffer`), `SaveGameFile` (`:257`). |
| `src/messaging.h` | Declarations for `messaging.c`. |
| `src/misc.c` | Main router `kMainRouting` (`src/misc.c:151`) and `Module_MainRouting` (`:324`); modules 0x05, 0x13, 0x15, 0x16, 0x17; `NMI_PrepareSprites` (`:328`); song-bank loaders (`:454-469`); SFX pan helpers (`:902-937`). |
| `src/misc.h` | Declarations for `misc.c`. |
| `src/nmi.c` | End-of-frame "vblank" work: `Interrupt_NMI` (`src/nmi.c:138`) latches audio ports, uploads VRAM, reads joypads, writes PPU registers. |
| `src/nmi.h` | Declarations for `nmi.c`. |
| `src/opengl.c` | OpenGL / OpenGL ES output backend implementing `RendererFuncs` (`src/opengl.c:253` `OpenGLRenderer_Create`); swap interval 1 (`:43`). |
| `src/overlord.c` | Overlords (invisible spawner objects), table `kOverlordFuncs` (`src/overlord.c:8`). |
| `src/overlord.h` | Declarations for `overlord.c`. |
| `src/overworld.c` | Overworld engine: modules 0x08/0x09 (and 0x0A/0x0B), spotlight modules 0x0F/0x10, screen transitions (`src/overworld.c:790` `OverworldHandleTransitions`), entrances, mirror warp; table `kOverworldSubmodules` (`:191`). |
| `src/overworld.h` | Declarations for `overworld.c`. |
| `src/player.c` | Link's state machine (`src/player.c:134` `Link_Main`, `:42` `kPlayerHandlers`), item use, `Link_ReceiveItem` (`:1885`). |
| `src/player.h` | `kPlayerState_*` enum (`src/player.h:8-33`) and declarations. |
| `src/player_oam.c` | Composes Link's sprite (OAM) and sword hitbox (`src/player_oam.c:762` `LinkOam_Main`). |
| `src/player_oam.h` | Declarations for `player_oam.c`. |
| `src/poly.c` | Polyhedral 3D renderer for the rotating triforce/crystal, run as a second "thread" (`src/poly.c:90` `Poly_RunFrame`). |
| `src/poly.h` | Declarations for `poly.c`. |
| `src/select_file.c` | File select, copy, erase and naming screens, modules 0x01-0x04 (`src/select_file.c:194`, `:365`, `:614`, `:728`). |
| `src/select_file.h` | Declarations for `select_file.c`. |
| `src/spc_player.c` | C reimplementation of the game's SPC700 sound driver (music sequencer and the three SFX ports) that drives the DSP (`src/spc_player.c:1221` `SpcPlayer_GenerateSamples`). |
| `src/spc_player.h` | `SpcPlayer` and `Channel` structs (`src/spc_player.h:4-138`). |
| `src/sprite.c` | Sprite engine core (`src/sprite.c:1110` `Sprite_Main`, `:462` `kSprite_ExecuteSingle`, garnish table `:357`). |
| `src/sprite.h` | Declarations for `sprite.c`. |
| `src/sprite_main.c` | Per-sprite-type behaviour for 243 types (`src/sprite_main.c:465` `kSpriteActiveRoutines`, `:713` `kSpritePrep_Main`). |
| `src/sprite_main.h` | Declarations for `sprite_main.c`. |
| `src/tagalong.c` | Followers (`src/tagalong.c:232` `Follower_Main`). |
| `src/tagalong.h` | Declarations for `tagalong.c`. |
| `src/tile_detect.c` | Tile attribute lookup and Link's tile collision (`src/tile_detect.c:14` `Overworld_GetTileAttributeAtLocation`, `:87` `Player_TileDetectNearby`). |
| `src/tile_detect.h` | Declarations for `tile_detect.c`. |
| `src/types.h` | Integer typedefs, build-time options (`kEnableLargeScreen`, `kPpuExtraLeftRight`; `src/types.h:8-13`), `countof`, `NORETURN`, `MemBlk` (`src/types.h:95-98`). |
| `src/util.c` | String, file and `ByteArray` helpers, ini line helpers, BPS patching (`src/util.c:41` `ReadWholeFile`, `:223` `ApplyBps`). |
| `src/util.h` | `RendererFuncs` (`src/util.h:8-13`), `ByteArray`, helper declarations. |
| `src/variables.h` | `#define` names for every game RAM location, e.g. `main_module_index` at `g_ram+0x10` (`src/variables.h:3`). |
| `src/zelda_cpu_infra.c` | ROM-compare mode: runs the original ROM on an emulated 65816 beside the C code and compares memory every frame (section 9). |
| `src/zelda_cpu_infra.h` | Declarations for `zelda_cpu_infra.c` (`EmuInitialize`, `g_emulated_ram`). |
| `src/zelda_rtl.c` | Runtime: `g_ram` (`src/zelda_rtl.c:15`), `ZeldaRunFrame` (`:687`), `ZeldaDrawPpuFrame` (`:175`), HDMA emulation, state recorder (snapshots and replays), save slots, SRAM file, cheats. |
| `src/zelda_rtl.h` | `ZeldaEnv` (`src/zelda_rtl.h:17-28`), `PlayerHandlerFunc`, `kSaveLoad_*` (`:62-66`), joypad bit enum (`:78-95`). |

### 1.3 `src/platform/`

| File | Purpose |
|---|---|
| `src/platform/switch/.gitignore` | Ignores Switch build outputs. |
| `src/platform/switch/Makefile` | devkitPro/libnx build for Nintendo Switch (`src/platform/switch/Makefile`, requires `DEVKITPRO`). |
| `src/platform/switch/icon.jpg` | Switch homebrew icon. |
| `src/platform/switch/zelda3.ini` | Switch default settings (for example 16:9 widescreen). |
| `src/platform/win32/resource.h` | Resource IDs (`IDI_ICON1`). |
| `src/platform/win32/triforce.ico` | Window/exe icon. |
| `src/platform/win32/volume_control.c` | Windows per-application session volume via WASAPI `ISimpleAudioVolume` (`src/platform/win32/volume_control.c:25` `GetApplicationVolume`, `:35` `SetApplicationVolume`, `:53` `GetSimpleAudioVolume`). |
| `src/platform/win32/volume_control.h` | Defaults `SYSTEM_VOLUME_MIXER_AVAILABLE` to 1 unless the build defines it (`src/platform/win32/volume_control.h:6-8`). |
| `src/platform/win32/zelda3.rc` | Windows resource script (icon, `src/platform/win32/zelda3.rc:55`). |

### 1.4 `snes/` (hardware emulation pieces)

| File | Purpose |
|---|---|
| `snes/apu.c`, `snes/apu.h` | SPC700 APU wrapper for the emulated SNES (`snes/apu.c:20` `apu_init`). Used by the ROM-compare emulator (`snes/snes.c:31`) and by the disabled SPC debugging block in `spc_player.c` (`src/spc_player.c:1275` `WITH_SPC_PLAYER_DEBUGGING`); not by normal port audio (inferred from the call sites). |
| `snes/cart.c`, `snes/cart.h` | Cartridge LoROM/HiROM mapping for the emulated SNES. |
| `snes/cpu.c`, `snes/cpu.h` | 65816 interpreter (`snes/cpu.c:102` `cpu_runOpcode`); ROM-compare only. |
| `snes/dma.c`, `snes/dma.h` | DMA/HDMA unit. Used by the port too: `g_zenv.dma = dma_init(NULL)` (`src/zelda_rtl.c:266`) and `dma_startDma` per frame (`src/zelda_rtl.c:180`). |
| `snes/dsp.c`, `snes/dsp.h` | S-DSP (BRR decode, envelopes, echo, mixing) at 32 kHz into a 534-sample frame buffer (`snes/dsp.h:80-81`); `dsp_getSamples` resampler (`snes/dsp.c:637`). Used by port audio. |
| `snes/dsp_regs.h` | DSP register enum (`V0VOLL` etc.). |
| `snes/input.c`, `snes/input.h` | Emulated joypad; ROM-compare only (`src/zelda_cpu_infra.c:345`). |
| `snes/ppu.c`, `snes/ppu.h` | PPU renderer used by the port to draw each frame (`snes/ppu.c:131` `PpuBeginDrawing`, `:161` `ppu_runLine`); render flags (`snes/ppu.h:38-44`). |
| `snes/saveload.h` | `SaveLoadFunc` typedef used by snapshot code. |
| `snes/snes.c`, `snes/snes.h` | Emulated SNES bus for ROM-compare (`snes/snes.c:27` `snes_init`). |
| `snes/snes_other.c` | ROM loading and header detection (`snes/snes_other.c:43` `snes_loadRom`). |
| `snes/snes_regs.h` | SNES MMIO register addresses (`INIDISP` etc.). |
| `snes/spc.c`, `snes/spc.h` | SPC700 CPU interpreter; ROM-compare/debug only (inferred, as for `apu.c`). |
| `snes/tracing.c`, `snes/tracing.h` | CPU/SPC disassembly and state-line tracing for debugging (`snes/tracing.c:118` `getProcessorStateCpu`). |

### 1.5 `assets/` (Python tools)

Generated files in `assets/` (dialogue dump, music/SFX text dumps, YAML, PNG, `sound/`) are gitignored (`assets/.gitignore`) and are not described here.

| File | Purpose |
|---|---|
| `assets/restool.py` | Entry point: extract from ROM and/or build `zelda3_assets.dat`; language options (`assets/restool.py:9-49`). |
| `assets/extract_resources.py` | Extracts levels, maps, sprites, music and text from the ROM into editable files (`assets/extract_resources.py:529` `main`). |
| `assets/compile_resources.py` | Builds `zelda3_assets.dat` from the extracted files and the ROM. |
| `assets/extract_music.py` | Dumps the three sound banks to text and `.spc`, and the SFX tables to `sfx.txt` (`assets/extract_music.py:451` `extract_sound_data`, `:395` `print_all_sfx`). |
| `assets/compile_music.py` | Compiles the music/SFX text back into SPC sound-bank data. |
| `assets/decode_music.py` | Older variant of `extract_music.py`; imports a `brr_tools` module that is not in the repo (`assets/decode_music.py:6`). |
| `assets/sprite_sheets.py` | Decodes/encodes sprite sheets, Link sprite, HUD icons, font to/from PNG. |
| `assets/sprite_sheet_info.py` | Data describing each sprite sheet (names, palettes). |
| `assets/tables.py` | Name tables and ROM pointer tables used by the tools. |
| `assets/text_compression.py` | Dialogue alphabet and dictionary compression/decompression per language. |
| `assets/util.py` | ROM loading, byte access, decompression helpers. |
| `assets/palette_usage.bin` | Binary data read by `sprite_sheets.py` (`assets/sprite_sheets.py:124`). |

### 1.6 `other/`

| File | Purpose |
|---|---|
| `other/extract_snapshot_log.py` | Prints the joypad log stored in a snapshot file (reads the 32-byte header and log; `other/extract_snapshot_log.py:1-13`). |
| `other/make_text_dict.py` | Builds a text-compression dictionary by n-gram search. |
| `other/replace_in_files.py` | Renames identifiers across files from a mapping file. |
| `other/msu/encode_opus.py` | Converts MSU-1 PCM tracks to the `.opuz` format the MSU player reads. |
| `other/3x5_font.png` | Small font image read by `assets/sprite_sheets.py:302`. |
| `other/glitches_faq.txt` | Third-party glitches FAQ text (reference only). |
| `other/name_remap.txt` | Old-to-new symbol name mapping used during the reverse engineering. |
| `other/names.txt` | Address-to-name list (registers and RAM). |

### 1.7 `third_party/`

| Path | Purpose |
|---|---|
| `third_party/.gitignore` | Ignores locally unpacked `tcc/` and `SDL2-2.*` used by `run_with_tcc.bat`. |
| `third_party/gl_core/gl_core_3_1.c`, `.h` | OpenGL 3.1 core function loader for `opengl.c`. |
| `third_party/opus-1.3.1-stripped/` | Decoder-only Opus 1.3.1; built through `opus_decoder_amalgam.c` (`Makefile:2`); used for `.opuz` MSU tracks (`src/audio.c:7`, `:225`). |
| `third_party/stb/stb_image.h` | Image loader used by `glsl_shader.c` for shader textures. |

## 2. Start-up sequence (`main`, `src/main.c:280`)

1. Optional `--config <file>`; otherwise `SwitchDirectory` walks up to two parent folders looking for `zelda3.ini` (`src/main.c:283-288`, `:855` `SwitchDirectory`).
2. `ParseConfigFile` (called at `src/main.c:289`, defined at `src/config.c:519`), `LoadAssets` (called at `src/main.c:290`, defined at `src/main.c:811`), `LoadLinkGraphics` (`src/main.c:291`).
3. `ZeldaInitialize` creates DMA, PPU, SRAM buffer and the `SpcPlayer` (`src/main.c:293`; `src/zelda_rtl.c:265-275`).
4. Feature flags are stored in `g_wanted_zelda_features` and only written into RAM later by `ZeldaRunFrame` (`src/main.c:299-300`; `src/zelda_rtl.c:721-725`). MSU and language are configured (`src/main.c:306-307`).
5. Audio config values are sanitised (`src/main.c:317-327`).
6. `SDL_Init(VIDEO | AUDIO | GAMECONTROLLER)` (`src/main.c:330`).
7. Renderer backend chosen; `SDL_CreateWindow` (`src/main.c:339-352`); hit-test callback; `g_renderer_funcs.Initialize(window)` (`:355`).
8. `g_audio_mutex = SDL_CreateMutex()` (`src/main.c:360`); if `EnableAudio`, the game audio device is opened with `AudioCallback` (`:363-377`).
9. If a ROM path was given on the command line, `LoadRom` enables ROM-compare mode (`src/main.c:379-380`, `:766`).
10. `saves/` is created and `saves/sram.dat` is read (`src/main.c:382-388`; `src/zelda_rtl.c:871` `ZeldaReadSram`).
11. Gamepads are opened (`src/main.c:390-391`).
12. If `Autosave` is set, slot 0 is loaded before the first frame (`src/main.c:400-401`).
13. Main loop (`src/main.c:403-497`).

## 3. Per-frame flow

One pass of `while(running)` in `main` (`src/main.c:403`):

1. **Events.** `SDL_PollEvent` loop (`src/main.c:404-441`). Keys go through `HandleInput` (`:652`) to `FindCmdForSdlKey` (`src/config.c:109`) and `HandleCommand` (`src/main.c:565`). Joypad commands only set bits in `g_input1_state` via `kKbdRemap` (`:566-573`); `Turbo` sets `g_turbo` (`:575-578`); every other command runs `HandleCommand_Locked` while holding `g_audio_mutex` (`:580-584`, `:596`).
2. **Audio pause sync.** If `g_paused` changed, `SDL_PauseAudioDevice(device, g_paused)` (`src/main.c:443-447`). `audiopaused` starts as true, so the first pass un-pauses the game device (`:398`).
3. **Pause branch.** If `g_paused`, `SDL_Delay(16)` and `continue`: no game frame, no drawing (`src/main.c:449-452`).
4. **Input word.** `inputs = g_input1_state | g_gamepad_buttons` (`src/main.c:455-458`). Bit layout from `kKbdRemap` (`:567`): B=0, Y=1, Select=2, Start=3, Up=4, Down=5, Left=6, Right=7, A=8, X=9, L=10, R=11.
5. **Run one game frame under the audio mutex** (`src/main.c:460-462`):
   - `ZeldaRunFrame(inputs)` (`src/zelda_rtl.c:687`): cancels opposite directions (`:690-691`); if replaying, inputs come from `StateRecorder_ReadNextReplayState` (`:698-699`), otherwise inputs are recorded (`:702`) and three host-owned RAM bytes are patched and recorded: `kRam_APUI00` music-playing flag (`:705-710`), `kRam_BugsFixed` (`:715-719`), `enhanced_features0` (`:721-725`). Chooses `run_what` (bit 0 game loop, bit 1 poly renderer; `:729-740`). Runs `ZeldaRunFrameInternal` directly, or the compare runner in ROM-compare mode (`:742-747`). Then `ZeldaPushApuState` queues this frame's APU port values for the audio thread (`:749`). Returns `is_replay`.
   - `ZeldaRunFrameInternal` (`src/zelda_rtl.c:285`): one-time `ZeldaInitializationCode` when `animated_tile_data_src == 0` (`:286-287`, `:237`); `ZeldaRunPolyLoop` if `run_what & 2` (`:289-290`, `:277`); `ZeldaRunGameLoop` if `run_what & 1` (`:291-292`); then `Interrupt_NMI(input)` (`:293`).
   - `ZeldaRunGameLoop` (`src/zelda_rtl.c:257`): `frame_counter++`, `ClearOamBuffer`, `Module_MainRouting`, `NMI_PrepareSprites`, `nmi_boolean = 0` (`:258-262`).
   - `Module_MainRouting` (`src/misc.c:324`): `kMainRouting[main_module_index]()` (`:325`). See `docs/GAME_MODES.md`.
   - `Interrupt_NMI` (`src/nmi.c:138`): `Interrupt_NMI_AudioParts_Locked` copies `music_control` / `sound_effect_*` to the APU ports (`:140`, `:109-136`); if `nmi_boolean` is clear, `NMI_DoUpdates` (VRAM uploads) and `NMI_ReadJoypads` (`:142-146`); poly-thread IRQ graphics (`:148-151`); `WritePpuRegisters` (`:152`, `:67`). Joypad state for the game (`filtered_joypad_H` etc.) is therefore read at the end of frame N and used by game logic in frame N+1 (`src/nmi.c:155-170`) (inferred consequence of the order).
6. `frameCtr++` (`src/main.c:464`).
7. **Turbo skip.** `if ((g_turbo ^ (is_replay & g_replay_turbo)) && (frameCtr & (g_turbo ? 0xf : 0x7f)) != 0) continue;` (`src/main.c:466-468`). Skipped frames are neither drawn nor delayed.
8. **Draw.** `DrawPpuFrameWithPerf` (`src/main.c:470`, `:147`): `BeginDraw`, `ZeldaDrawPpuFrame` (`src/zelda_rtl.c:175`: `PpuBeginDrawing`, HDMA channels 6/7 via `SimpleHdma`, `ppu_runLine` for each of 224 or 240 lines, `:178-216`), optional FPS digits, `EndDraw`. The SDL backend's `EndDraw` calls `SDL_RenderPresent` (`src/main.c:258-268`) on a renderer created with `SDL_RENDERER_PRESENTVSYNC` unless `SDL-Software` (`:213-215`); the OpenGL backend uses `SDL_GL_SwapWindow` with swap interval 1 (`src/opengl.c:43`, `:243`).
9. Optional FPS in the window title (`src/main.c:472-476`).
10. **Frame pacing.** Unless `DisableFrameDelay`, sleep to a 17/17/16 ms cadence (about 60 Hz), with a 500 ms cap on catch-up (`src/main.c:478-496`).

## 4. Threads and the audio mutex

- Two threads touch emulator state: the main thread (events, game frame, drawing) and SDL's audio thread, which calls `AudioCallback` (`src/main.c:179`).
- `g_audio_mutex` (`src/main.c:174`) is held by the main thread for the whole game frame (`:460-462`) and for every non-joypad command (`:582-584`, which covers save, load, replay, reset, pause, volume). `AudioCallback` holds it while it renders and copies audio (`:180`, `:200`). `ZeldaApuLock` / `ZeldaApuUnlock` wrap the same mutex for other files (`src/main.c:587-593`) and are used by `ZeldaPushApuState`, `ZeldaRenderAudio`, `ZeldaPlayMsuAudioTrack`, `LoadSongBank` (`src/audio.c:410`, `:451`, `:144`, `:539`) and by reset/load/save in `zelda_rtl.c` (`src/zelda_rtl.c:386`, `:395`, `:406`). These nested locks rely on SDL2 mutexes being recursive (inferred from SDL2 documentation; not stated in this repo).
- Consequence: the audio thread can wait for up to one emulated frame, and anything the mod does while holding the mutex delays game audio (inferred).
- The main thread is the only writer of `g_ram` during normal play (inferred from the call sites: the audio thread runs `ZeldaRenderAudio` / `MsuPlayer_Mix`, which touch `SpcPlayer` and MSU state, not `g_ram`; `src/audio.c:284`, `:450`). Reading `g_ram` from the main thread after `ZeldaRunFrame` returns therefore needs no lock (inferred).

## 5. Pause, turbo and replay turbo

| Feature | Command / default key | Code | Behaviour |
|---|---|---|---|
| Pause | `Pause`, Shift+P (`zelda3.ini:161`; default `src/config.c:41`) | `src/main.c:626` | Toggles `g_paused`. |
| Pause dimmed | `PauseDimmed`, P (`zelda3.ini:162`) | `src/main.c:627-639` | Toggles `g_paused`; on Windows also draws a dark overlay once. |
| While paused | | `src/main.c:443-452` | Game audio device paused with `SDL_PauseAudioDevice`; loop sleeps 16 ms; events are still processed; no `ZeldaRunFrame`, no drawing. |
| Turbo | `Turbo`, Tab, held (`zelda3.ini:163`) | `src/main.c:575-578`, `:466` | While held, only every 16th frame is drawn and no frame delay runs, so the game runs as fast as the CPU allows. |
| Replay turbo | `ReplayTurbo`, T, toggles; default on (`src/main.c:58`, `:640`) | `src/main.c:466` | While a replay is playing, only every 128th frame is drawn. Because the condition uses XOR, holding Tab during a turbo replay returns it to normal speed (inferred from the expression). |

## 6. Snapshots, replays and the state recorder

All in `src/zelda_rtl.c`:

- `StateRecorder` (`src/zelda_rtl.c:412-428`) keeps a joypad log (`log`), an optional base snapshot (`base_snapshot`), and replay cursors.
- Recording: every non-replay frame, `StateRecorder_Record` appends input-bit changes (`src/zelda_rtl.c:443-459`). Deliberate RAM changes made by the host are appended as patch commands with `StateRecorder_RecordPatchByte` (`:461-477`). Cheats go through `StateRecoderMultiPatch_*` so they are recorded too (`:833-868` `PatchCommand`).
- Replay: `StateRecorder_ReadNextReplayState` re-applies input toggles and RAM patches in order (`src/zelda_rtl.c:597-646`); replay ends at `total_frames` (`:641-644`). `StopReplay` (L) truncates the log at the current point (`:648-654`). `ClearKeyLog` (K) takes a fresh base snapshot and empties the log (`:561-595`).
- Snapshot payload (`InternalSaveLoad`, `src/zelda_rtl.c:364-377`): APU RAM (64 KiB), DSP state, DMA state, PPU state, SRAM (8 KiB), and the full 128 KiB `g_ram`, with padding fields kept for format compatibility. Music state is copied into SPC RAM / game RAM before saving and restored after loading (`:404-410` `SaveSnesState`, `:393-402` `LoadSnesState`; `src/audio.c:468`, `:507`).
- File layout (`StateRecorder_Save`, `src/zelda_rtl.c:533-559`): eight `uint32` header words (version 1, total frames, log size, last inputs, frames since last, base-snapshot flag plus replay position, snapshot size, replay frame counter), then the log, the base snapshot, then the current snapshot.
- Loading for play (`kSaveLoad_Load`) restores the current snapshot and resumes a replay if the file was saved mid-replay (`src/zelda_rtl.c:517-530`). Loading for replay (`kSaveLoad_Replay`) restores the base snapshot, or calls `ZeldaReset(false)` (which clears SRAM) if there is none, and replays the whole log (`:503-516`).

## 7. Save-state slots

- `SaveLoadSlot(cmd, which)` (`src/zelda_rtl.c:794-815`): slot files are `saves/save%d.sav` with `which` = slot index (`:801`). The commands map as `Load` n → `SaveLoadSlot(kSaveLoad_Load, n)`, `Save` n → `kSaveLoad_Save`, `Replay` n → `kSaveLoad_Replay` (`src/main.c:599-604`). F1 is index 0, so it uses `saves/save0.sav` (`src/config.c:29`, `src/main.c:600`).
- Default keys: F1-F10 load, Shift+F1-F10 save, Ctrl+F1-F10 replay (`src/config.c:28-33`; `zelda3.ini:171-173`). Each group has 20 slots (`src/config.h:9-14`), only 10 bound by default.
- `Autosave = 1` loads slot 0 at start and saves slot 0 at quit (`src/main.c:400-401`, `:498-499`).
- In-game saves (the game's own save files) are separate: `SaveGameFile` writes SRAM and calls `ZeldaWriteSram`, which renames `saves/sram.dat` to `saves/sram.bak` and writes a new `saves/sram.dat` (`src/messaging.c:257-268`; `src/zelda_rtl.c:881-889`).

## 8. Reference saves (`saves/ref/`)

- 13 snapshot files, "Chapter 1 - Zelda's Rescue.sav" to "Chapter 13 - After Ganon's Tower.sav", listed in `kReferenceSaves` (`src/zelda_rtl.c:778-792`). They use the same snapshot format as section 6 (loaded by `StateRecorder_Load`, `src/zelda_rtl.c:809`).
- Loaded with the `LoadRef` command (play from that state) or `ReplayRef` (replay its log) (`src/config.h:15-18`; `src/main.c:605-608`), which call `SaveLoadSlot` with `which = 256 + index`; `SaveLoadSlot` then opens `saves/ref/<name>` (`src/zelda_rtl.c:796-799`). Saving to a reference slot is refused (`:797-798`).
- No keys are bound by default (`src/config.c:34-37` are all `N`). `zelda3.ini` has commented-out bindings: `LoadRef = 1,2,...,0,-,=,Backspace` and `ReplayRef = Ctrl+1,...` (`zelda3.ini:175-177`).
- `kKeys_LoadRef` reserves 20 slots (`src/config.h:15-16`) but there are only 13 names; binding more than 13 keys would index past `kReferenceSaves` (`src/zelda_rtl.c:799`) (inferred from the code; not tested).

## 9. ROM-compare mode (`src/zelda_cpu_infra.c`)

- Enabled by passing a ROM path as the first non-`--config` argument (`src/main.c:379-380`; `README.md:42`). `LoadRom` → `EmuInitialize` patches the ROM, creates an emulated SNES and registers `EmuRunFrameWithCompare` and `EmuSynchronizeWholeState` as callbacks (`src/main.c:766-773`; `src/zelda_cpu_infra.c:578-585`; `src/zelda_rtl.c:308-312` `ZeldaSetupEmuCallbacks`).
- Used only when no enhanced features and no alternate-language dialogue flags are active: `if (g_emu_runframe == NULL || enhanced_features0 != 0 || g_zenv.dialogue_flags)` runs the C code alone (`src/zelda_rtl.c:742-747`).
- `EmuRunFrameWithCompare` (`src/zelda_cpu_infra.c:330-373`): snapshots both sides, verifies they match before the frame (`:336-341`, prints "early fail" and `assert(0)`), runs the original code on the emulated CPU (`:344-347`), runs `ZeldaRunFrameInternal` (`:350-353`), then compares again (`:356`). `VerifySnapshotsEq` compares all 128 KiB of RAM (minus a short list of known-volatile bytes), SRAM and VRAM (`src/zelda_cpu_infra.c:80-171`). On mismatch it rewinds both sides and re-runs the frame (`:358-367`), so a persistent mismatch repeats the same frame (inferred: a debugging aid).
- RAM changes made by the host while not replaying are mirrored into the emulator with `EmuSyncMemoryRegion` (`src/zelda_rtl.c:321-326`, used at `:708`, `:717`, `:723`), and whole-state changes (load, reset, SRAM read) with `EmuSynchronizeWholeState` (`:314-317`, `:389`, `:401`, `:877`).

## 10. Determinism: where it matters

The game's behaviour must be a pure function of the starting snapshot and the input word passed to `ZeldaRunFrame`, plus host patches that are recorded. Places that depend on this:

| Mechanism | Why a stray `g_ram` write breaks it | Source |
|---|---|---|
| Replays | Only inputs and recorded patches are stored; an unrecorded write is not reproduced, so the replay diverges. | `src/zelda_rtl.c:443-477`, `:597-646` |
| Snapshots | The full `g_ram` is saved, so a mod write becomes part of every save state. | `src/zelda_rtl.c:375` `InternalSaveLoad` |
| ROM-compare | Any difference from the emulated original is reported before or after each frame. | `src/zelda_cpu_infra.c:336-341`, `:356-367`; `src/zelda_rtl.c:742` |
| Host patches done correctly | Every host write is paired with `EmuSyncMemoryRegion` and `StateRecorder_RecordPatchByte`. This is the only sanctioned pattern, and the mod does not use it. | `src/zelda_rtl.c:705-725`, `:833-842` |
| ini warnings | Upstream documents that some options make replays incompatible or break memory compare. | `zelda3.ini:7-10` |

**Rule for the mod: mod code never writes `g_ram` (or `g_zenv.sram`, VRAM, or any game variable), and never calls game functions that write them.** If the mod ever needs to drive the game, the only replay-safe channel is the input word given to `ZeldaRunFrame`, because it is recorded (`src/zelda_rtl.c:702`) (inferred design note).

## 11. Hook points for the mod

| Hook | Location | Notes |
|---|---|---|
| Per-frame tick | In `main`, after `SDL_UnlockMutex(g_audio_mutex)` at `src/main.c:462` and before the turbo `continue` at `src/main.c:466` (the natural spot is next to `frameCtr++` at `src/main.c:464`). | Runs once per emulated frame, including frames skipped by turbo. Outside `g_audio_mutex`, so slow work (speech calls) does not block game audio. Has `is_replay` from `src/main.c:461`. Placing it after `src/main.c:466` would miss 15 of 16 frames in turbo and 127 of 128 in replay turbo. |
| Paused tick | `src/main.c:449-452`, before `SDL_Delay(16); continue;` | Without a call here the mod gets no ticks while paused. Game state does not change while paused, so this is for speech housekeeping and mod menus. |
| Initialisation | After the window exists: `SDL_CreateWindow` at `src/main.c:347`, `g_window` set at `:352`, renderer at `:355`. Recommended: after the game audio block ends at `:377` and before `LoadRom` at `:379` (or at least before the main loop at `:403`). | `SDL_INIT_AUDIO` is already initialised (`:330`), so the mod can open its own audio device here. If `EnableAudio = 0`, the game device is not opened (`:363`) but SDL audio is still initialised. A failure in mod init should not stop the game (design note). |
| Shutdown | After the loop ends (`src/main.c:497`), before `SDL_DestroyWindow` (`:512`) and `SDL_Quit` (`:513`). | Early `return 1` paths (`:332`, `:350`, `:356`, `:372`) and `Die()` (`:71-77`, calls `exit(1)`) skip this; the mod must tolerate not being shut down (for example flush logs as it goes). |
| Event loop / commands | `SDL_PollEvent` loop `src/main.c:404-441`; command dispatch `HandleCommand_Locked` `:596-650` (runs under `g_audio_mutex`). | Mod keys must not collide with the defaults in section 12. A new `kKeys_*` value must also be added to `kKeyNameId` (`src/config.c:56-62`) to be bindable. |
| ini settings | `GetIniSection` `src/config.c:267-281`, `HandleIniConfig` `:313-481`. | An unknown section such as `[Accessibility]` currently prints "Invalid .ini section" and its keys are ignored (`src/config.c:494-497`, `:512`), so a new section needs a parser change. |
| Event: module dispatch | `Module_MainRouting` `src/misc.c:324` | Every game frame. Polling `main_module_index` / `submodule_index` in the per-frame tick gives the same information without editing game code. |
| Event: dungeon room loaded | `Dungeon_LoadRoom` `src/dungeon.c:2544` | Called from `Module07_02_01_LoadNextRoom` (`src/dungeon.c:6689`), `Dungeon_InitializeRoomFromSpecial` (`:6947`), `Module07_11_02_LoadAndPrepRoom` (`:7508`), `Dungeon_LoadAndDrawRoom` (`:8277`). |
| Event: overworld screen properties | `Overworld_LoadNewScreenProperties` `src/overworld.c:1813` | Only called from `LoadOverworldFromDungeon` (`:1810`) and `Overworld_LoadBirdTravelPos` (`:2006`). Ordinary screen-edge scrolling changes `overworld_screen_index` in `OverworldHandleTransitions` (`src/overworld.c:824`) without calling it. Polling `overworld_screen_index` (`src/variables.h:97`) is more reliable. |
| Event: item received | `Link_ReceiveItem` `src/player.c:1885` | Called from chests (`Link_PerformOpenChest`, `src/player.c:3815`), many sprites in `sprite_main.c`, ancillae (`src/ancilla.c:3421`, `:3771`, `:4019`) and `src/sprite.c:1406`. |
| Event: message text loaded | `Text_LoadCharacterBuffer` `src/messaging.c:2265` | Expands `dialogue_message_index` into `messaging_text_buffer` (`g_ram+0x11200`, `src/variables.h:1159`). Called from `Text_Initialize_initModuleStateLoop` (`src/messaging.c:2146`) and from the choice handlers (`:2596`, `:2668`, `:2690`, `:2710`). |

General notes on in-game hooks: they run inside `ZeldaRunFrame`, so under `g_audio_mutex` (`src/main.c:460-462`); they also run during replays and turbo; and loading a snapshot changes state without any of them firing (`src/zelda_rtl.c:393-402`). A per-frame poll that compares state with the previous frame handles all three cases (inferred design advice). Hooks must only copy data out; they must not write game state.

## 12. Default key bindings (to avoid collisions)

From `kDefaultKbdControls` (`src/config.c:24-42`) and `zelda3.ini` `[KeyMap]` (`zelda3.ini:141-177`). Defaults apply for any command not named in the ini (`src/config.c:253-265` `RegisterDefaultKeys`).

| Keys | Command |
|---|---|
| Arrows, Right Shift, Return, X, Z, S, A, C, V | Joypad Up/Down/Left/Right, Select, Start, A, B, X, Y, L, R |
| F1-F10 / Shift+F1-F10 / Ctrl+F1-F10 | Load / Save / Replay slot |
| W, Shift+W, O, Ctrl+E | Cheats: life, equipment, keys, walk through walls |
| K, L | Clear key log, stop replay |
| Alt+Return, Ctrl+R | Fullscreen, reset |
| Shift+P, P | Pause, pause dimmed |
| Tab, T | Turbo (hold), replay turbo (toggle) |
| F, Shift+R | Display perf, toggle renderer (Shift+R is in the ini; upstream's default was R, which the mod now uses) |
| Ctrl+Up, Ctrl+Down | Window bigger/smaller (ini only; no code default) |
| Shift+=, Shift+- | Volume up/down (ini only; no code default) |
| 1-0, -, =, Backspace (and Ctrl+ variants) | LoadRef / ReplayRef, only if uncommented in the ini |

## Open questions

- Whether SDL 2.32.10 (the version fetched by `CMakeLists.txt:28`) still guarantees recursive mutexes on every backend; the nested `ZeldaApuLock` calls depend on it. Not verified in this repo.
- Whether `EmuRunFrameWithCompare` looping on a persistent mismatch (`src/zelda_cpu_infra.c:358-367`) is intended to hang, or whether a release build ever gets there; not run.
- Whether binding more than 13 `LoadRef` keys really reads past `kReferenceSaves`; not run.
- `CMakeLists.txt` points to `docs/BUILDING.md` (`CMakeLists.txt:5`); that file did not exist when this document was written.
- `src/access/` and several `// ACCESS:` patches to upstream files (for example `src/messaging.c`, `src/select_file.c`) were being added while this survey ran; this map describes only upstream code and does not cover them.
- The exact one-frame input latency described in section 3 step 5 was inferred from call order, not measured.
