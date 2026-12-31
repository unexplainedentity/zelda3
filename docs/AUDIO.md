# Audio

Verified against upstream snesrev/zelda3 commit `45a149d8` on 2026-12-07.

This document explains how the zelda3 port produces game audio end to end (from the game's RAM requests, through the C reimplementation of the SNES sound driver and the S-DSP, to SDL), which configuration keys control it, how the audio mutex, pause, turbo, snapshots and MSU-1 interact with it, how the Windows volume keys work, where the game's sound-effect IDs are defined, and the audio design the accessibility mod uses for its own cues. Every claim cites `path:line` plus a symbol name. Line numbers refer to the unmodified upstream files at commit `45a149d8`; the accessibility branch's own `// ACCESS:` patches shift some lines in the working tree, so search by symbol name if a line does not match. Anything not read directly from the source is marked "(inferred)".

## 1. Pipeline at a glance

```
game code (main thread, inside ZeldaRunFrame, g_audio_mutex held)
  writes music_control / sound_effect_ambient / sound_effect_1 / sound_effect_2   (g_ram 0x12C-0x12F)
        |
  Interrupt_NMI -> Interrupt_NMI_AudioParts_Locked        src/nmi.c:109, :140
        |  zelda_apu_write(APUI00..APUI03)                 src/audio.c:405
        |  (or ZeldaPlayMsuAudioTrack for music)           src/audio.c:137
        v
  ZeldaPushApuState: 4 port bytes -> 16-entry ring        src/audio.c:409, called src/zelda_rtl.c:749
        |
SDL audio thread
  AudioCallback (g_audio_mutex held)                       src/main.c:179
    ZeldaRenderAudio                                       src/audio.c:450
      ZeldaPopApuState -> SpcPlayer.input_ports            src/audio.c:418
      SpcPlayer_GenerateSamples (driver + dsp_cycle x534)  src/spc_player.c:1221
      dsp_getSamples (534 @32 kHz -> output rate)          snes/dsp.c:637
      MsuPlayer_Mix (if an MSU track is open, stereo)      src/audio.c:284
    copy (or SDL_MixAudioFormat with SDL volume) to stream src/main.c:188-193
    ZeldaDiscardUnusedAudioFrames                          src/audio.c:423
```

## 2. Step by step

### 2.1 Game-side requests (RAM)

| Variable | Address | Defined at | APU port | SPC driver handler |
|---|---|---|---|---|
| `music_control` | 0x12C | `src/variables.h:177` | APUI00 (`snes/snes_regs.h:67`) | `Port0_HandleMusic` (`src/spc_player.c:592`) |
| `sound_effect_ambient` | 0x12D | `src/variables.h:178` | APUI01 (`snes/snes_regs.h:68`) | `Port1_HandleCmd` (`src/spc_player.c:970`) |
| `sound_effect_1` | 0x12E | `src/variables.h:179` | APUI02 (`snes/snes_regs.h:69`) | `Port2_HandleCmd` (`src/spc_player.c:1035`) |
| `sound_effect_2` | 0x12F | `src/variables.h:180` | APUI03 (`snes/snes_regs.h:70`) | `Port3_HandleCmd` (`src/spc_player.c:1099`) |

Related bookkeeping bytes: `music_unk1` (0x130), `sound_effect_ambient_last` (0x131), `queued_music_control` (0x132), `last_music_control` (0x133) (`src/variables.h:181-184`).

The original names count ports from 1, so the helpers are named one higher than the variables: `SpriteSfx_QueueSfx1WithPan` writes `sound_effect_ambient`, `SpriteSfx_QueueSfx2WithPan` writes `sound_effect_1`, `SpriteSfx_QueueSfx3WithPan` writes `sound_effect_2`, each only if the slot is still free (`src/misc.c:906-919`). `Ancilla_Sfx2_Near` / `Ancilla_Sfx3_Near` do the same with Link's position for panning (`src/misc.c:186-192`, `:688-691`).

**Pan bits.** For `sound_effect_1` / `sound_effect_2`, the low 6 bits are the sound ID and the top 2 bits are pan (`src/spc_player.c:1038-1039`, `:1102-1103`). `CalculateSfxPan` returns 0x80 when the source is left of the middle band of the screen, 0x40 when right of it, 0 in the middle (`src/misc.c:925-932`; left/right reading inferred from the arithmetic). `CalculateSfxPan_Arbitrary` uses the same values (`src/misc.c:934-937`).

**Music commands** (`Port0_HandleMusic`): 0xF0 stop/pause music (`src/spc_player.c:726-729`), 0xF1 fade master volume to 0 then pause (`:707-713`), 0xF2 drop master volume to 0x70 (`:714-719`), 0xF3 restore it (`:720-725`), 0xFF "load new music" is not implemented (`:704-706`); any other non-zero value starts that song from the table at SPC RAM 0xD000 (`:730-736`).

### 2.2 End of frame: `Interrupt_NMI_AudioParts_Locked` (`src/nmi.c:109-136`)

Called first in `Interrupt_NMI` (`src/nmi.c:140`), which runs at the end of every `ZeldaRunFrameInternal` (`src/zelda_rtl.c:293`), so it runs on the main thread with `g_audio_mutex` held (`src/main.c:460-462`).

- Music: if `music_control` is non-zero and that track is not already playing (`ZeldaIsPlayingMusicTrackWithBug`, `src/audio.c:110-116`), it records `last_music_control`, calls `ZeldaPlayMsuAudioTrack(music_control)`, updates `music_unk1` for values below 0xF2, and clears `music_control` (`src/nmi.c:110-121`).
- Ambient: when `sound_effect_ambient` is 0, APUI01 is cleared only if the SPC still reports the last ambient value; otherwise the value is written and the request cleared (`src/nmi.c:123-130`).
- SFX: `sound_effect_1` → APUI02 and `sound_effect_2` → APUI03, then both are cleared (`src/nmi.c:131-134`). The SPC side only reacts when a port value changes (`ReadPortFromSnes`, `src/spc_player.c:1112-1119`).

### 2.3 Port latch and queue (`src/audio.c:399-436`)

- `zelda_apu_write` only stores the byte in `g_apu_write.ports[adr & 3]` (`src/audio.c:405-407`).
- `ZeldaPushApuState` (`src/audio.c:409-416`), called at the end of `ZeldaRunFrame` (`src/zelda_rtl.c:749`), copies the four bytes into a 16-entry ring `g_apu_write_ents` (`src/audio.c:403`) under the mutex. The queue exists because "the snes and audio callback are not in sync" (`src/audio.c:399`).
- `ZeldaPopApuState` (`src/audio.c:418-421`) moves the oldest queued entry into `SpcPlayer.input_ports`, one entry per rendered audio frame.
- `ZeldaDiscardUnusedAudioFrames` (`src/audio.c:423-432`, called from `src/main.c:199`) drops a queued entry that repeats the current port state once 16 or more writes have accumulated, which keeps latency bounded (inferred purpose).
- Feedback to the game: `ZeldaIsMusicPlaying` (`src/audio.c:460-466`) is copied into `g_ram[kRam_APUI00]` each non-replay frame and recorded as a replay patch (`src/zelda_rtl.c:704-710`); game code reads it via `zelda_read_apui00` (`src/audio.c:438-444`). `zelda_apu_read` returns the SPC's `port_to_snes` (`src/audio.c:446-448`), used for the ambient check above.

### 2.4 Audio thread: `AudioCallback` → `ZeldaRenderAudio`

- `AudioCallback` (`src/main.c:179-201`) locks `g_audio_mutex`, and each time its one-frame buffer `g_audiobuffer` is exhausted calls `ZeldaRenderAudio(g_audiobuffer, g_frames_per_block, g_audio_channels)` (`:182-186`). It copies to SDL's stream with `memcpy` at full volume, or with `SDL_MixAudioFormat` at `g_sdl_audio_mixer_volume` otherwise (`:188-193`).
- `g_frames_per_block = (534 * have.freq) / 32000` (`src/main.c:375`), one game frame of audio at the output rate (735 samples at 44100 Hz; inferred arithmetic).
- `ZeldaRenderAudio` (`src/audio.c:450-458`): lock, pop one port entry, `SpcPlayer_GenerateSamples`, `dsp_getSamples`, MSU mix if `g_msu_player.f && channels == 2`, unlock.

### 2.5 SPC driver: `SpcPlayer` (`src/spc_player.c`)

- C reimplementation of the game's SPC700 sound program; state in `SpcPlayer` (`src/spc_player.h:60-138`), with 64 KiB of SPC RAM holding song and sample data.
- `SpcPlayer_GenerateSamples` (`src/spc_player.c:1221-1246`) alternates driver ticks (every 64 DSP cycles: `Spc_Loop_Part2` then `Spc_Loop_Part1`, `:1227-1231`) with `dsp_cycle` calls until the DSP has 534 samples ("sample rate 32000", `:1233-1244`).
- `Spc_Loop_Part2` (`src/spc_player.c:1139-1171`) runs SFX ports 1-3 on the SFX timer and port 0 music on the tempo timer; `Spc_Loop_Part1` (`:1121-1137`) writes key-on/key-off and echo registers to the DSP.
- SFX take DSP voices from music: `Port2_AllocateChan` / `Port3_AllocateChan` pick a free or same-sound voice starting from voice 7 (`src/spc_player.c:1010-1033`, `:1074`); the ambient port uses voices 7 and 6 (`Port1_Play_Inner`, `:907-930`).
- Song banks are uploaded with `LoadSongBank` (`src/audio.c:538-542`) → `SpcPlayer_Upload` (`src/spc_player.c:1248-1270`), which also clears the ports and all active SFX. Banks: `kSoundBank_intro`, `kSoundBank_indoor`, `kSoundBank_ending` (`src/assets.h:11-16`), loaded by `Sound_LoadIntroSongBank`, `LoadOverworldSongs` (also the intro bank), `LoadDungeonSongs`, `LoadCreditsSongs` (`src/misc.c:454-469`).

### 2.6 DSP: `snes/dsp.c`

- `dsp_cycle` (`snes/dsp.c:132-159`) mixes the 8 voices, applies master volume, echo and mute, and appends one stereo 16-bit sample at 32 kHz to `sampleBuffer` (534 stereo samples, `snes/dsp.h:80-81`).
- `dsp_getSamples` (`snes/dsp.c:637-659`) resamples 534 samples to the requested count by nearest-sample stepping (no filtering), averages L and R for mono output, and resets the buffer.

### 2.7 Device configuration

`[Sound]` is ini section 2 (`src/config.c:272-273`), parsed in `HandleIniConfig` (`src/config.c:378-408`). Shipped values are in `zelda3.ini:66-92`.

| Key | Config field | Parsed at | Validation / default | Shipped value |
|---|---|---|---|---|
| `EnableAudio` | `enable_audio` | `src/config.c:379-380` | if false, no device is opened (`src/main.c:363`) | 1 (`zelda3.ini:67`) |
| `AudioFreq` | `audio_freq` | `src/config.c:381-383` | 11025-48000, else 44100 (`src/main.c:318-319`, `kDefaultFreq` `:49`) | 44100 (`zelda3.ini:70`) |
| `AudioChannels` | `audio_channels` | `src/config.c:384-386` | 1-2, else 2 (`src/main.c:322-323`, `kDefaultChannels` `:50`) | 2 (`zelda3.ini:73`) |
| `AudioSamples` | `audio_samples` | `src/config.c:387-389` | power of two, else 2048 (`src/main.c:326-327`, `kDefaultSamples` `:51`) | 512 (`zelda3.ini:76`) |
| `EnableMSU` | `enable_msu` | `src/config.c:390-399` | `false`, `true`, `deluxe`, `opuz`, `deluxe-opuz` (`kMsuEnabled_*`, `src/config.h:79-83`) | false (`zelda3.ini:82`) |
| `MSUPath` | `msu_path` | `src/config.c:400-402` | prefix; track number and extension appended | `msu/alttp_msu-` (`zelda3.ini:85`) |
| `ResumeMSU` | `resume_msu` | `src/config.c:406-407` | bool | 1 (`zelda3.ini:89`) |
| `MSUVolume` | `msuvolume` | `src/config.c:403-405` | `atoi`, default 100 (`src/config.c:520`) | 100% (`zelda3.ini:92`) |

The device is opened in `main` with `AUDIO_S16`, the configured rate, channels and buffer size, and `AudioCallback` (`src/main.c:358-377`); `SDL_OpenAudioDevice(NULL, 0, &want, &have, 0)` with no allowed changes, so SDL converts to the requested spec if the hardware differs (inferred from SDL2 documentation).

## 3. The audio mutex

- `g_audio_mutex` (`src/main.c:174`, created `:360`) guards `SpcPlayer`, the APU queue and MSU state.
- Holders: the main thread for each whole game frame (`src/main.c:460-462`) and for every non-joypad command (`:580-584`); `AudioCallback` while rendering (`:180`, `:200`); `ZeldaApuLock`/`ZeldaApuUnlock` (`:587-593`) in `ZeldaPushApuState`, `ZeldaRenderAudio`, `ZeldaPlayMsuAudioTrack`, `LoadSongBank` (`src/audio.c:410`, `:451`, `:144`, `:539`) and in reset/load/save (`src/zelda_rtl.c:386-388`, `:395-400`, `:406-409`).
- Functions with the `_Locked` suffix (`Interrupt_NMI_AudioParts_Locked`, `ZeldaRestoreMusicAfterLoad_Locked`, `ZeldaSaveMusicStateToRam_Locked`; `src/nmi.c:109`, `src/audio.c:468`, `:507`) expect the lock to be held already (inferred from naming and call sites). The nested locking relies on SDL2 mutexes being recursive (inferred from SDL2 documentation).
- Because the main thread holds the lock for a whole emulated frame, the audio thread can stall for that long; any extra work done under the lock adds to it (inferred).

## 4. Pause, turbo, snapshots

- **Pause.** When `g_paused` changes, only the game's device is paused or resumed: `SDL_PauseAudioDevice(device, audiopaused)` (`src/main.c:443-447`). While paused, no game frames run (`:449-452`), so no new requests are produced. `audiopaused` starts true and the first loop pass un-pauses the device (`:398`).
- **Turbo / replay turbo.** Game frames run faster than the audio thread consumes them (`src/main.c:466-468`); the ring keeps only the last 16 port states (`src/audio.c:411-413`), so older states are overwritten and short SFX requests can be lost (inferred from the ring logic).
- **Snapshots.** `SaveSnesState` calls `ZeldaSaveMusicStateToRam_Locked` (`src/zelda_rtl.c:407`; `src/audio.c:507-517`), which copies driver variables into SPC RAM, stores the latest port values at SPC RAM 0x410, and writes `msu_volume` and `msu_resume_info` into game RAM. `LoadSnesState` calls `ZeldaRestoreMusicAfterLoad_Locked` (`src/zelda_rtl.c:399`; `src/audio.c:468-505`), which restores them, reopens the MSU track, and resets the queue (`ZeldaResetApuQueue`, `src/audio.c:434-436`). `ZeldaReset` passes `is_reset = true`, which reinitialises the driver (`src/zelda_rtl.c:387`; `src/audio.c:479-481`).

## 5. MSU-1 path (`src/audio.c`)

- `ZeldaEnableMsu` (`src/audio.c:519-536`), called from `main` (`src/main.c:306`), sets the mode, warns that PCM MSU needs `AudioFreq = 44100` and Opuz needs 48000, and precomputes fade steps scaled by `MSUVolume`.
- `ZeldaPlayMsuAudioTrack` (`src/audio.c:137-158`): with MSU off it writes the value to APUI00. With MSU on it opens a new track for song values (`MsuPlayer_Open`), sets a volume ramp for 0xF1-0xF3, and then either passes the value to the SPC (no MSU track playing) or writes 0xF0 to pause SPC music.
- `MsuPlayer_Open` (`src/audio.c:171-238`): file name `<MSUPath><track>.pcm` or `.opuz` (`:196`); MSU Deluxe remaps tracks by overworld area or entrance (`RemapMsuDeluxeTrack`, `:87-100`); accepts `MSU1` PCM (`:230-234`) or `OPUZ` Opus (`:224-229`, decoder at 48 kHz stereo); can resume a previous position (`:175-187`, `:209-217`).
- `MsuPlayer_Mix` (`src/audio.c:284-397`) decodes or reads 16-bit stereo frames, handles loop points, and mixes them into the DSP output one sample per output sample (no resampling; inferred from the loop, which is why the rate warnings exist).
- Mixing helpers: `MixToBuffer` (`src/audio.c:266-282`) uses `MixToBufferWithVolumeRamp` (`:255-264`) while a fade is in progress and `MixToBufferWithVolume` (`:240-253`) otherwise. Both add into an interleaved stereo `int16` buffer with `+=` and no clamping, so loud passages can wrap around (inferred from the code). They are `static` to `audio.c`.
- MSU is mixed only for stereo output (`src/audio.c:455`).

## 6. Volume keys and the Windows mixer

- Commands `VolumeUp` / `VolumeDown` (`src/config.h:35-36`), bound in the shipped ini to Shift+= and Shift+- (`zelda3.ini:168-169`; no code defaults), call `HandleVolumeAdjustment` (`src/main.c:645-646`, `:697-707`).
- If `SYSTEM_VOLUME_MIXER_AVAILABLE` is true, it reads and sets the Windows per-application volume in 5 % steps (`src/main.c:698-702`). Otherwise it changes `g_sdl_audio_mixer_volume` in steps of `SDL_MIX_MAXVOLUME / 16`, which `AudioCallback` applies to game audio only (`src/main.c:704-705`, `:188-193`).
- Windows mixer: `GetSimpleAudioVolume` (`src/platform/win32/volume_control.c:53-82`) gets the default render endpoint (`eRender, eConsole`), activates `IAudioSessionManager`, and returns `ISimpleAudioVolume` for session `GUID_NULL`, i.e. the process's default audio session. `GetApplicationVolume` / `SetApplicationVolume` (`src/platform/win32/volume_control.c:25-42`) read and set its master volume; `SetApplicationMuted` (`src/platform/win32/volume_control.c:44-51`) exists but is not called anywhere in `src/`. COM is initialised lazily on the calling thread (`InitializeCom`, `src/platform/win32/volume_control.c:19-23`).
- Which builds use it: `volume_control.h` defaults the macro to 1 (`src/platform/win32/volume_control.h:6-8`) and `main.c` includes it only on `_WIN32` (`src/main.c:7-8`). `Makefile:6` and `run_with_tcc.bat:41` force it to 0. `zelda3.vcxproj` and the fork's `CMakeLists.txt` (`CMakeLists.txt:62-66`) compile `volume_control.c` without overriding it, so MSVC builds of this mod use the Windows session volume.
- Consequence for the mod: on the CMake build, the game's volume keys move the whole process's session volume. A second SDL device opened by the mod in the same process is probably in the same default session and would be scaled too (inferred; not verified).

## 7. Sound-effect IDs

The code does not name the game's sound effects. There is no enum or table of names in `src/`; a search for `kSfx`/`SFX_` finds nothing (only the sound-bank asset names in `src/assets.h:11-16`). Where they are defined:

- **Sound data**: the SFX programs live in the intro sound bank (`kSoundBank_intro`, `src/assets.h:11`) uploaded to SPC RAM. Pointer tables in SPC RAM: ambient (port 1) at 0x17C0 (`src/spc_player.c:962`), with a chained second sound at 0x1800 (`:916`); `sound_effect_1` (port 2) sounds chain through 0x189E and echo flags at 0x18DD (`:1044`, `:1011`); `sound_effect_2` (port 3) chains through 0x199A (`:1108`).
- **Extraction tool**: `print_all_sfx` dumps three tables to `assets/sfx.txt`: `SfxPort1` at 0x17C0 with 32 entries, `SfxPort2` at 0x1820 with 63, `SfxPort3` at 0x191C with 63 (`assets/extract_music.py:395-416`). Entries are named only by SPC address (`Sfx_0x....`, `:408`), not by meaning. `assets/sfx.txt` is generated and gitignored (`assets/.gitignore`).
- **The same number means different sounds on different ports**: an ID in `sound_effect_1` indexes the port-2 table and an ID in `sound_effect_2` the port-3 table (`src/spc_player.c:1035-1046`, `:1099-1110`).

IDs observed at UI-relevant call sites (meanings inferred from the calling code, not from any name in the source):

| Variable | ID | Call site | Inferred meaning |
|---|---|---|---|
| `sound_effect_2` | 0x20 | `src/select_file.c:332`, `:336`; `src/hud.c:658` | Menu cursor move |
| `sound_effect_1` | 0x2C | `src/select_file.c:341`; `src/misc.c:635` | Menu confirm (also victory spin) |
| `sound_effect_1` | 0x3C | `src/select_file.c:360`, `:852` | Error / not allowed |
| `sound_effect_1` | 0x2B | `src/select_file.c:824` | Naming-screen action |
| `sound_effect_2` | 17 (0x11) | `src/hud.c:490` (`Hud_ClearTileMap`) | Item menu opening |
| `sound_effect_2` | 18 (0x12) | `src/hud.c:619` | Item menu closing (Start) |
| `sound_effect_1` | 43 (0x2B) | `src/hud.c:429` (`Hud_RefillLogic`) | Low-health beep; disabled by `kFeatures0_DisableLowHealthBeep` (`src/hud.c:428`, `src/features.h:30`) |
| `sound_effect_1` | 41 (0x29) | `src/hud.c:399` | Rupee counter tick |
| `sound_effect_1` | 45 (0x2D) | `src/hud.c:382` | Magic refill tick |
| `sound_effect_2` | 13 (0x0D) | `src/hud.c:443` | Heart refill tick |
| `sound_effect_2` | 12 (0x0C) | `src/messaging.c:2514` (`VWF_RenderSingle`) | Text character blip |
| `sound_effect_2` | 36 (0x24) | `src/messaging.c:2472`, `:2585` | Text waiting for a key / choice prompt |
| `sound_effect_1` | 43 (0x2B) | `src/messaging.c:2587` | Text choice confirmed |
| `sound_effect_2` | 32 (0x20) | `src/messaging.c:2594` | Text choice cursor moved |
| `sound_effect_2` | message-defined | `src/messaging.c:2463-2465` (`kTextCmd_Sound`) | Sound command embedded in a message |
| `sound_effect_ambient` | 5 | `src/dungeon.c:6409`, `src/messaging.c:613` | Silence/stop ambient (inferred: also used as the end-of-fade sound, `src/spc_player.c:933-939`) |
| `music_control` | 0xF1 (241) | `src/messaging.c:612` (`Death_Func1`), `src/ending.c:654` (`FadeMusicAndResetSRAMMirror`) | Fade out music (command semantics in section 2.1) |

**The other song banks leave the effect tables alone** (compared in SPC RAM, 2026-12-30): `LoadDungeonSongs` changes nothing below 0x2B00 and `LoadCreditsSongs` nothing below 0x2900.

**Measured 2026-12-30** by playing each effect alone with no window, for the mod's own sounds (`NAVIGATION_SOUNDS.md`):

- **Length:** the 126 effects of `sound_effect_1` and `sound_effect_2` last 0.41 seconds in the middle, and eight in ten are between 0.1 and 1.6 seconds. 60 are 0.35 seconds or shorter; 27 are longer than a second.
- **Pitch or noise:** 50 have a clear pitch, 43 are mostly noise, 33 are in between. 17 of those with a clear pitch lie between 1,300 and 2,300 Hz, among them the rupee pickup and the menu cursor.
- **Ambient:** ids 5, 6, 0x19 and 0x1A are silent; most of the others go on until stopped.
- **Echo:** set by the song, not the effect. All 16 songs of the intro bank use a delay of 32 ms, with a feedback of 10 to 80 out of 128 and an echo volume of 0 to 120 out of 127.

**A private copy of the driver works** (tested 2026-12-30): `SpcPlayer_Create`, `SpcPlayer_Initialize` and `SpcPlayer_Upload` with `kSoundBank_intro` make a second player that shares nothing with the game's. All 126 effects of ports 2 and 3 came out byte for byte as the game renders them, in 0.6 seconds. Clear its 64 KB of RAM first (`SpcPlayer_Create` does not), and reset it before each effect.

## 8. Mod audio design

**Since 2026-12-31** the mod only reads three sounds of its own from `sounds\` and mixes them (`src/access/cue_bank.c`, `cues.c`). What is said below about remaking the game's effects is how it was done until then (`NAVIGATION_SOUNDS.md`, "Removed").

Built on 2026-12-30 as designed here (`src/access/cues.c`, `src/access/cue_bank.c`), at 48,000 Hz, 32-bit float, 512 frames at a time.

**Chosen approach.** The mod plays its accessibility cues through **its own SDL audio device**, opened by the mod (stereo, its own sample rate and buffer size, its own callback or queue), separate from the game's device opened at `src/main.c:363-377`. It is opened in `Access_Init` after `SDL_Init` (`src/main.c:330`) and after the game's device (`:377`), and closed in `Access_Shutdown` before `SDL_Quit` (`:513`).

Properties this gives:

1. **Cues keep playing while the game is paused.** The pause branch only calls `SDL_PauseAudioDevice` on the game's device ID (`src/main.c:443-447`); the mod's device is unaffected. The mod's paused tick (see `docs/CODEBASE_MAP.md`, section 11) can still trigger cues.
2. **No game RAM, no audio mutex.** The mod's mixer never reads or writes `g_ram`, `SpcPlayer` or the APU queue, and never takes `g_audio_mutex`. Its own callback uses its own lock (or `SDL_QueueAudio` from the main thread), so it cannot stall game audio and is not stalled by a long game frame (`src/main.c:460-462`).
3. **Independent volume.** Cue volume is a mod setting applied in the mod's mixer, separate from `g_sdl_audio_mixer_volume` (`src/main.c:66`). Caveat: on Windows MSVC builds the game's VolumeUp/VolumeDown keys change the process session volume (section 6), which probably scales the mod's device as well (inferred).

Trade-offs compared with mixing cues into `AudioCallback`:

| Aspect | Separate mod device (chosen) | Mixing into `AudioCallback` |
|---|---|---|
| Pause | Cues continue (`src/main.c:443-447` pauses only the game device). | Cues stop with the game device. |
| Locking | No contention with `g_audio_mutex`. | Runs inside the game's lock (`src/main.c:180-200`), adding work to a path that already waits on whole game frames. |
| Upstream changes | None in the audio path; only init/shutdown hooks. | Requires editing `AudioCallback` or `ZeldaRenderAudio`. |
| Format | Mod chooses stereo, rate and buffer (for low latency) regardless of `AudioChannels`/`AudioFreq`/`AudioSamples`. | Bound to the game's format; with `AudioChannels = 1` there is no stereo panning; latency is the game's buffer size (`zelda3.ini:76`). |
| `EnableAudio = 0` | Mod can still play cues (SDL audio is initialised at `src/main.c:330`). | No callback exists, so no cues. |
| Turbo | Unaffected. | Unaffected if cues are mixed directly in the callback rather than sent through the APU queue (inferred). |
| Synchronisation | No sample-accurate alignment with game audio; two streams mixed by the OS. | Sample-accurate with game audio. |
| Ducking | Cannot lower game audio without touching the game path. | Could duck game audio in the same buffer. |
| Clipping | OS mixer sums both streams. | Must clamp; the existing `MixToBufferWithVolume*` helpers do not clamp and are `static` (`src/audio.c:240-264`). |
| Volume keys | Windows session volume (MSVC build) probably affects both (inferred); SDL mixer volume affects only the game. | One shared volume. |
| Failure mode | Second device may fail to open; the mod must carry on silently. | No extra device. |

**Rule: never trigger cues by writing `sound_effect_*` (or `music_control`) in game RAM.** Reasons, all from the code:

- They are game RAM (`src/variables.h:177-180`); writing them breaks replays (not recorded, `src/zelda_rtl.c:443-477`), is captured in snapshots (`src/zelda_rtl.c:375`), and fails ROM-compare (`src/zelda_cpu_infra.c:336-341`).
- They are only sent at the end of a game frame (`src/nmi.c:131-134`), so they do nothing while the game is paused.
- Game SFX steal DSP voices from music (`src/spc_player.c:1010-1033`) and compete with the game's own requests, which are written only when the slot is free (`src/misc.c:906-919`).
- IDs have no names in the code and differ per port (section 7), so there is no stable meaning to rely on.

## Open questions

- Whether SDL's WASAPI backend puts a second device from the same process in the same default audio session, so that `SetApplicationVolume` (`src/platform/win32/volume_control.c:35`) also scales mod cues. Needs a test on Windows.
- Whether `GetSimpleAudioVolume` acting on the default endpoint (`src/platform/win32/volume_control.c:67`) still controls the game when the user has routed the app to a non-default device in Windows settings.
- The inferred meanings in the SFX table (section 7) were not verified by listening.
- Exact behaviour of dropped port states during turbo (section 4) was inferred from the ring code, not measured.
- Whether SDL 2.32.10 (fetched by `CMakeLists.txt:28`) keeps `SDL_mutex` recursive on all backends.
