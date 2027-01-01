// Accessibility mod entry points called from upstream code. See docs/ARCHITECTURE.md.
// Everything here only reads game state; nothing may write g_ram or save RAM.
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct AccessConfig {
  bool enabled;
  char speech_backend[16];  // auto, or a SpeechBackend name such as nvda, sapi, narrator (speech.c)
  int speech_output;        // kSpeechOutput_* (speech.h): both, speech, braille
  int speech_rate;          // 0..100, -1 = voice default
  int speech_volume;        // 0..100, -1 = voice default
  int speech_pitch;         // 0..100, -1 = voice default
  char speech_voice[64];    // part of a voice's name, "" = default voice
  bool log_speech;
  int verbosity;            // 0 none, 1 short hints, 2 full instructions
  int story_split;          // kTextSplit_* (text_decode.h): how the attract story is split
  bool write_guard;         // check every mod call for game-memory writes (write_guard.c)
  bool log_keys;            // note each key message the game window gets (win_hook.c)
  int map_detail;           // kMapDetail_* (dungeon_map.h): how much the dungeon map says of a room
  int map_position;         // kMapPosition_*: places on it in words, rows and columns, or from Link
  int map_marks;            // kMapMarks_*: its symbols by what they mean, or as drawn
  int arrival_volume;       // 0..100, the sound of arriving where the beacon leads
  int bump_volume;          // 0..100, walking into something solid (bump.c); 0 = off
  int dark_list;            // kDarkList_*: what the pathfinder's list holds in a dark room
  int torch_volume;         // 0..100, torches being lit and going out (torches.c); 0 = off
  int light_volume;         // 0..100, what the lamp's light touches in dark rooms (light.c); 0 = off
  int find_speech;          // kFindSpeech_*: say what is seen for the first time in a dark room (pathfinder.c)
  bool torch_speech;        // say which torch has been lit, and when all burn or none does (torches.c)
  bool touch_speech;        // say what Link walks into (touch.c)
  bool log_beacon;          // record how the beacon is followed (path_log.c)
} AccessConfig;

enum { kFindSpeech_Off, kFindSpeech_Torch, kFindSpeech_All };  // never, only what a lit torch shows, or what the lamp does too
enum { kDarkList_Now, kDarkList_Seen };  // what is in sight at the moment, or all that has been since Link came in

extern AccessConfig g_access_config;

// [Accessibility] section of zelda3.ini. Returns false for an unknown key.
bool AccessConfig_Handle(const char *key, char *value);

// Called once after the window exists, before the main loop.
void Access_Init(void);
// Called once per main-loop pass, after the game frame ran (outside g_audio_mutex).
void Access_Tick(void);
void Access_Shutdown(void);

// Mod commands (kKeys_Acc*), see docs/INPUT.md.
enum {
  kAccessCmd_Repeat,
  kAccessCmd_StopSpeech,
  kAccessCmd_Describe,
  kAccessCmd_Life,
  kAccessCmd_Rupees,
  kAccessCmd_Item,
  kAccessCmd_Ammo,
  kAccessCmd_MapOverview,
  kAccessCmd_FloorUp,
  kAccessCmd_FloorDown,
  kAccessCmd_PathNext,
  kAccessCmd_PathPrevious,
  kAccessCmd_PathNextCategory,
  kAccessCmd_PathPreviousCategory,
  kAccessCmd_PathToggle,
  kAccessCmd_PathRepeat,
};
void Access_Command(int cmd);

// The command (kKeys_*) of a key pressed or let go. A key let go goes to the command it was pressed for, and a
// game button works while Shift is held for something else (docs/PATHFINDING.md, "Keys: what was checked").
int Access_FindKeyCommand(int key, int mod, bool pressed);

// Called before each game frame with the buttons held; returns the ones the game should get.
// Changes them only while the dungeon map is open (dungeon_map.c).
int Access_FilterInput(int inputs);

// Hooks inside game code (read-only).
// End of Text_LoadCharacterBuffer(); state_at_entry is text_render_state on entry.
void Access_OnMessageLoaded(uint8_t state_at_entry);
// A [Waitkey] at buffer offset pos was just passed by the player.
void Access_OnWaitkeyPassed(int pos);
// Pickups (pickups.c). Top of Sprite_HandleAbsorptionByPlayer: Link touched absorbable sprite k.
void Access_OnAbsorb(int k);
// Ancilla22_ItemReceipt, where the item's message would be shown (not in shops). step is the
// receipt's ancilla_step: 2 means the item isn't held up (the wish pond, a boss heart container).
void Access_OnItemReceipt(int item, int step);
// Dungeon_DeleteRupeeTile: Link walked over a rupee set in the floor (a rupee floor).
void Access_OnRupeeTile(void);

// Developer tools, run from the command line before the window opens (docs/TESTING.md):
//   --access-dump-dialogue <file>   decode every message to a UTF-8 file
//   --access-dump-naming            print what is spoken for every naming-keyboard cell
//   --access-test-write-guard       self-test of the write guard on mod-owned buffers
//   --access-speech-info            list each speech backend's features, levels and voices
// Returns the process exit code.
int Access_DevCommand(int argc, char **argv);
