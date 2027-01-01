// Accessibility mod: entry points, per-frame screen tracking, menu and dialogue speech.
// Rules: docs/ARCHITECTURE.md ("Hard rules") and docs/SPEECH_RULES.md.
// Screen state machines and cursor variables: docs/UI_SCREENS.md. Text: docs/TEXT_SYSTEM.md.
//
// This file only READS game memory (g_ram via variables.h, g_zenv.sram). Never write to it.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "access.h"
#include "pickups.h"
#include "screens_items.h"
#include "shops.h"
#include "archery.h"
#include "digging.h"
#include "credits.h"
#include "dungeon_map.h"
#include "map_place.h"
#include "path_log.h"
#include "pathfinder.h"
#include "bump.h"
#include "light.h"
#include "torches.h"
#include "cues.h"
#include "speech.h"
#include "status.h"
#include "text_decode.h"
#include "write_guard.h"
#include "win_hook.h"
#include <SDL.h>
#include "../types.h"
#include "../config.h"
#include "../zelda_rtl.h"
#include "../variables.h"
#include "../features.h"
#include "../messaging.h"
#include "../select_file.h"
#include "../load_gfx.h"

AccessConfig g_access_config = {
  .enabled = true,
  .speech_backend = "auto",
  .speech_output = kSpeechOutput_Both,
  .speech_rate = -1,
  .speech_volume = -1,
  .speech_pitch = -1,
  .speech_voice = "",
  .log_speech = false,
  .verbosity = 1,
  .story_split = kTextSplit_Pause,
  .write_guard = false,
  .log_keys = false,
  .map_detail = kMapDetail_Standard,
  .map_position = kMapPosition_Words,
  .map_marks = kMapMarks_Meaning,
  .arrival_volume = 50,
  .bump_volume = 50,
  .torch_volume = 50,
  .dark_list = kDarkList_Seen,
  .light_volume = 50,
  .find_speech = kFindSpeech_Torch,
  .torch_speech = true,
  .touch_speech = true,
};

// ---------------------------------------------------------------------------
// Settings: [Accessibility] in zelda3.ini (docs/ARCHITECTURE.md "Settings")

static bool ParseOnOff(const char *v, bool *out) {
  if (!_stricmp(v, "1") || !_stricmp(v, "yes") || !_stricmp(v, "true") || !_stricmp(v, "on")) { *out = true; return true; }
  if (!_stricmp(v, "0") || !_stricmp(v, "no") || !_stricmp(v, "false") || !_stricmp(v, "off")) { *out = false; return true; }
  return false;
}

static bool ParsePercent(const char *v, int *out) {
  if (!v[0] || !_stricmp(v, "default")) { *out = -1; return true; }
  char *end;
  long n = strtol(v, &end, 10);
  if (*end == '%') end++;
  if (*end || n < 0 || n > 100) return false;
  *out = (int)n;
  return true;
}

bool AccessConfig_Handle(const char *key, char *value) {
  AccessConfig *c = &g_access_config;
  if (!_stricmp(key, "Enabled")) return ParseOnOff(value, &c->enabled);
  if (!_stricmp(key, "LogSpeech")) return ParseOnOff(value, &c->log_speech);
  if (!_stricmp(key, "WriteGuard")) return ParseOnOff(value, &c->write_guard);
  if (!_stricmp(key, "LogKeys")) return ParseOnOff(value, &c->log_keys);
  if (!_stricmp(key, "FindSpeech")) {
    bool on;
    if (!_stricmp(value, "torch")) c->find_speech = kFindSpeech_Torch;
    else if (ParseOnOff(value, &on)) c->find_speech = on ? kFindSpeech_All : kFindSpeech_Off;
    else return false;
    return true;
  }
  if (!_stricmp(key, "TorchSpeech")) return ParseOnOff(value, &c->torch_speech);
  if (!_stricmp(key, "TouchSpeech")) return ParseOnOff(value, &c->touch_speech);
  if (!_stricmp(key, "LogBeacon")) return ParseOnOff(value, &c->log_beacon);
  if (!_stricmp(key, "SpeechRate")) return ParsePercent(value, &c->speech_rate);
  if (!_stricmp(key, "SpeechVolume")) return ParsePercent(value, &c->speech_volume);
  if (!_stricmp(key, "SpeechPitch")) return ParsePercent(value, &c->speech_pitch);
  if (!_stricmp(key, "StorySplit")) {
    if (!_stricmp(value, "picture")) c->story_split = kTextSplit_Picture;
    else if (!_stricmp(value, "pause")) c->story_split = kTextSplit_Pause;
    else if (!_stricmp(value, "line")) c->story_split = kTextSplit_Line;
    else return false;
    return true;
  }
  if (!_stricmp(key, "SpeechOutput")) {
    if (!_stricmp(value, "both")) c->speech_output = kSpeechOutput_Both;
    else if (!_stricmp(value, "speech")) c->speech_output = kSpeechOutput_Speech;
    else if (!_stricmp(value, "braille")) c->speech_output = kSpeechOutput_Braille;
    else return false;
    return true;
  }
  if (!_stricmp(key, "MapDetail")) {
    if (!_stricmp(value, "full")) c->map_detail = kMapDetail_Full;
    else if (!_stricmp(value, "standard")) c->map_detail = kMapDetail_Standard;
    else if (!_stricmp(value, "brief")) c->map_detail = kMapDetail_Brief;
    else return false;
    return true;
  }
  if (!_stricmp(key, "MapPosition")) {
    if (!_stricmp(value, "words")) c->map_position = kMapPosition_Words;
    else if (!_stricmp(value, "grid")) c->map_position = kMapPosition_Grid;
    else if (!_stricmp(value, "distance")) c->map_position = kMapPosition_Distance;
    else return false;
    return true;
  }
  if (!_stricmp(key, "MapMarks")) {
    if (!_stricmp(value, "meaning")) c->map_marks = kMapMarks_Meaning;
    else if (!_stricmp(value, "drawn")) c->map_marks = kMapMarks_Drawn;
    else return false;
    return true;
  }
  if (!_stricmp(key, "DarkList")) {
    if (!_stricmp(value, "now")) c->dark_list = kDarkList_Now;
    else if (!_stricmp(value, "seen")) c->dark_list = kDarkList_Seen;
    else return false;
    return true;
  }
  if (!_stricmp(key, "ArrivalVolume") || !_stricmp(key, "BumpVolume") || !_stricmp(key, "TorchVolume") || !_stricmp(key, "LightVolume")) {
    int v;
    if (!ParsePercent(value, &v) || v < 0) return false;
    *(!_stricmp(key, "BumpVolume") ? &c->bump_volume : !_stricmp(key, "TorchVolume") ? &c->torch_volume : !_stricmp(key, "LightVolume") ? &c->light_volume : &c->arrival_volume) = v;
    return true;
  }
  if (!_stricmp(key, "SpeechVoice")) {
    snprintf(c->speech_voice, sizeof(c->speech_voice), "%s", _stricmp(value, "default") ? value : "");
    return true;
  }
  if (!_stricmp(key, "Verbosity")) {
    int v = atoi(value);
    if (v < 0 || v > 2) return false;
    c->verbosity = v;
    return true;
  }
  if (!_stricmp(key, "SpeechBackend")) {
    snprintf(c->speech_backend, sizeof(c->speech_backend), "%s", value);
    return true;
  }
  return false;
}

// ---------------------------------------------------------------------------
// Small readers (read-only)

static uint16 Read16(const uint8 *p) { return p[0] | p[1] << 8; }

static const uint8 *SlotSram(int k) { return g_zenv.sram + k * 0x500; }
static bool SlotUsed(int k) { return Read16(SlotSram(k) + 0x3E5) == 0x55AA; }  // FileSelect_Main

static bool AnySlotUsed(void) { return SlotUsed(0) || SlotUsed(1) || SlotUsed(2); }

// selectfile_R16 and friends are #defines local to src/select_file.c (docs/UI_SCREENS.md).
#define acc_selectfile_R16 (g_ram[0xC8])
#define acc_copy_target_x2 (g_ram[0xCA])  // selectfile_R18 low byte (after choosing the target)
#define acc_copy_source_x2 (g_ram[0xCC])  // selectfile_R20 low byte

static void AddSlotName(StrBuf *sb, int k) {
  char name[32];
  StrBuf nb;
  Sb_Init(&nb, name, sizeof(name));
  TextDecode_PlayerName(SlotSram(k) + kSrmOffs_Name, &nb);
  Sb_Add(sb, name[0] ? name : "no name");
}

// "Slot 1, <name>, 3 hearts" or "Slot 2, empty".
static void DescribeSlot(StrBuf *sb, int k) {
  Sb_Printf(sb, "Slot %d", k + 1);
  if (!SlotUsed(k)) {
    Sb_Add(sb, ", empty");
    return;
  }
  const uint8 *s = SlotSram(k);
  Sb_Add(sb, ", ");
  AddSlotName(sb, k);
  Sb_Add(sb, ", ");
  Status_AddHearts(sb, s[kSrmOffs_Health]);
  // "Total games played" from the ending: game overs, and saves and quits too. Drawn only once the
  // game is finished, at most 999 (SelectFile_Func6_DrawOams2).
  uint16 games = Read16(s + kSrmOffs_DiedCounter);
  if (games != 0xFFFF)
    Sb_Printf(sb, games == 1 ? ", %d game played" : ", %d games played", games > 999 ? 999 : games);
}

static bool ConfirmPressed(void) {  // A/X/B/Y/Start this frame, as the file-select screens test it
  return (((filtered_joypad_L & 0xC0) | filtered_joypad_H) & 0xD0) != 0;
}

// ---------------------------------------------------------------------------
// Screens tracked by polling (docs/UI_SCREENS.md)

enum {
  kScreen_None,
  kScreen_Title,
  kScreen_FileSelect,
  kScreen_CopySource,
  kScreen_CopyTarget,
  kScreen_CopyConfirm,
  kScreen_EraseSource,
  kScreen_EraseConfirm,
  kScreen_Naming,
  kScreen_GameOver,
  kScreen_ItemMenu,
  kScreen_FluteMap,
  kScreen_DungeonMap,
};

static struct {
  int screen;
  int cursor;
  int grid_col, grid_row, name_pos;
  uint8 name[12];
} s_ui;

static DecodedMessage s_msg;          // the message being shown
static int s_msg_page;                // page last spoken
static int s_msg_part;                // next part to speak, in the attract story (StoryText_Tick)
static bool s_msg_active;
static DecodedMessage s_choice;       // scratch for choice variants
static int s_choice_row = -1;         // box row of the highlighted option after a move, -1 = the question's own
static DecodedMessage s_gameover;     // message 3, the game-over options
static bool s_have_gameover;
static char s_say[2048];

// Two scenes show messages from their own module instead of the text module (14): they set
// main_module_index back straight after Main_ShowTextMessage and call RenderText themselves.
// After Agahnim (0x35, 0x36): KillAghanim_Func5 to Func8, src/misc.c. The Triforce room (0x173):
// Module19_TriforceRoom, src/ending.c.
static bool SceneMessageOpen(void) {
  return main_module_index == 0x15 ? submodule_index >= 6 && submodule_index <= 8 :
         main_module_index == 0x19 && subsubmodule_index >= 7 && subsubmodule_index <= 9;
}

static int CurrentScreen(int *cursor) {
  uint8 m = main_module_index, sm = submodule_index;
  *cursor = 0;
  switch (m) {
  case 0x00:
    return sm == 8 ? kScreen_Title : kScreen_None;   // Intro_WaitPlayer
  case 0x01:
    if (sm != 5) return kScreen_None;                // FileSelect_Main
    *cursor = acc_selectfile_R16;
    return kScreen_FileSelect;
  case 0x02:
    *cursor = acc_selectfile_R16;
    return sm == 3 ? kScreen_CopySource : sm == 4 ? kScreen_CopyTarget : sm == 5 ? kScreen_CopyConfirm : kScreen_None;
  case 0x03:
    *cursor = acc_selectfile_R16;
    return sm == 3 ? kScreen_EraseSource : sm == 4 ? kScreen_EraseConfirm : kScreen_None;
  case 0x04:
    return sm == 3 ? kScreen_Naming : kScreen_None;  // NameFile_DoTheNaming
  case 0x0E:
    if (sm == 1) return kScreen_ItemMenu;            // Hud_Module_Run (screens_items.c)
    if (DungeonMap_IsOpen()) return kScreen_DungeonMap;  // dungeon_map.c
    if (sm == 10 && overworld_map_state == 5) {      // FluteMenu_HandleSelection
      *cursor = birdtravel_var1[0] & 7;
      return kScreen_FluteMap;
    }
    return kScreen_None;
  case 0x12:
    if (sm != 9) return kScreen_None;                // GameOver_SaveAndOrContinue
    *cursor = subsubmodule_index;
    return kScreen_GameOver;
  }
  return kScreen_None;
}

// The place in a list, after the option: "Continue, 1 of 2" (docs/SPEECH_RULES.md, "Choices").
static void AddPlace(StrBuf *sb, int place, int count) {
  if (place > 0 && count > 0)
    Sb_Printf(sb, ", %d of %d", place, count);
}

// The copy and erase lists: the used slots, which the cursor stops on, then Cancel
// (CopyFile_SelectionAndBlinker, KILLFile_ChooseTarget: they skip slots whose
// selectfile_arr1 flag is clear). Returns the cursor's place, from 1; *count is the list's size.
static int UsedSlotsPlace(int cursor, int *count) {
  int place = 0, n = 0;
  for (int k = 0; k < 3; k++) {
    if (selectfile_arr1[k]) {
      n++;
      if (k == cursor) place = n;
    }
  }
  *count = n + 1;
  return cursor >= 3 ? n + 1 : place;
}

// The spoken item under the cursor for list-style screens, with its place in the list.
static void DescribeItem(StrBuf *sb, int screen, int cursor) {
  int count;
  switch (screen) {
  case kScreen_FileSelect:  // 3 slots, Copy, Erase: the cursor visits all 5 (FileSelect_Main)
    if (cursor < 3) DescribeSlot(sb, cursor);
    else Sb_Add(sb, cursor == 3 ? "Copy player" : "Erase player");
    AddPlace(sb, cursor + 1, 5);
    break;
  case kScreen_CopySource:
  case kScreen_EraseSource:
    if (cursor < 3) DescribeSlot(sb, cursor);
    else Sb_Add(sb, "Cancel");
    AddPlace(sb, UsedSlotsPlace(cursor, &count), count);
    break;
  case kScreen_CopyTarget:  // the two other slots, Cancel (CopyFile_TargetSelectionAndBlink)
    if (cursor < 2) DescribeSlot(sb, selectfile_arr2[cursor] >> 1);
    else Sb_Add(sb, "Cancel");
    AddPlace(sb, cursor + 1, 3);
    break;
  case kScreen_CopyConfirm:
    Sb_Add(sb, cursor == 0 ? "Yes, copy" : "Quit");
    AddPlace(sb, cursor + 1, 2);
    break;
  case kScreen_EraseConfirm:
    Sb_Add(sb, cursor == 0 ? "Yes, erase" : "Quit");
    AddPlace(sb, cursor + 1, 2);
    break;
  case kScreen_GameOver:  // GameOver_SaveAndOrContinue wraps the cursor through 0-2
    if (s_have_gameover) {
      const char *line = TextDecode_Line(&s_gameover, cursor);
      Sb_Add(sb, line[0] ? line : "option");
      AddPlace(sb, cursor + 1, 3);
    }
    break;
  case kScreen_FluteMap: {
    // The number drawn on the map, then what the map's picture shows there (kBirdTravel_x_lo and
    // the rest, src/messaging.c). The map has no names, so none are said; three need a compass
    // direction to tell them apart (owner, 2026-12-19; docs/SPEECH_RULES.md, "Flute map").
    static const char *const kSpots[8] = {
      "mountain", "house south of the mountain", "village", "house south of the castle",
      "grass, far east", "desert", "swamp", "lake",
    };
    Sb_Printf(sb, "%d, %s.", cursor + 1, kSpots[cursor]);
    break;
  }
  }
}

// What a screen says when it appears, before the item under the cursor.
static void DescribeScreenIntro(StrBuf *sb, int screen) {
  int v = g_access_config.verbosity;
  switch (screen) {
  case kScreen_Title:
    Sb_Add(sb, "A Link to the Past. Press Start.");
    break;
  case kScreen_FileSelect:
    Sb_Add(sb, v >= 1 ? "File select. Up and down to choose, A to confirm." : "File select.");
    break;
  case kScreen_CopySource:
    Sb_Add(sb, "Copy player. Which player do you want to copy?");
    break;
  case kScreen_CopyTarget:
    Sb_Add(sb, "Copy to which slot?");
    break;
  case kScreen_CopyConfirm:
    Sb_Printf(sb, "Copy slot %d to slot %d?", (acc_copy_source_x2 >> 1) + 1, (acc_copy_target_x2 >> 1) + 1);
    break;
  case kScreen_EraseSource:
    Sb_Add(sb, "Erase player. Which player do you want to erase?");
    break;
  case kScreen_EraseConfirm:
    Sb_Printf(sb, "Erase slot %d, ", subsubmodule_index + 1);
    AddSlotName(sb, subsubmodule_index);
    Sb_Add(sb, "? This cannot be undone.");
    break;
  case kScreen_GameOver:
    Sb_Add(sb, "Game over.");
    break;
  case kScreen_FluteMap:
    Sb_Add(sb, "Map.");
    if (v >= 2)
      Sb_Add(sb, enhanced_features0 & kFeatures0_CancelBirdTravel
                     ? " Directions choose a number. A, B or Y flies there, X cancels."
                     : " Directions choose a number. A, B, X or Y flies there.");
    break;
  }
}

// ---------------------------------------------------------------------------
// Naming keyboard (module 4, docs/UI_SCREENS.md "Naming keyboard")

static const uint8 *NamingNameCodes(void) {
  return g_zenv.sram + attract_legend_ctr + kSrmOffs_Name;
}

static int NamingCell(void) {
  return kNamePlayer_Tab3[(selectfile_var3 & 31) + (selectfile_var5 & 3) * 32];
}

static const char *NamingCellWord(void) {
  return TextDecode_NameGridCell(NamingCell(), selectfile_var5 & 3);
}

// What the player has typed into each of the 6 name slots, as spoken ("L", "k", "dash"),
// "" for blank. Tracked here because the game stores capital I and lowercase l as the
// same code; we know which key was pressed. NameFile_EraseSave blanks the name on entry.
static char s_name_slot[6][24];

// Spoken form of a typed character: bare letters and digits, words for symbols, "" for blank.
static void NameSlotWord(int code, int row, char *out, size_t cap) {
  const char *ch = TextDecode_NameCodeChar(code, row);
  if (ch[0] == ' ' || code == 0x59)
    out[0] = 0;
  else if ((ch[0] >= 'A' && ch[0] <= 'Z') || (ch[0] >= 'a' && ch[0] <= 'z') || (ch[0] >= '0' && ch[0] <= '9'))
    snprintf(out, cap, "%s", ch);
  else
    snprintf(out, cap, "%s", TextDecode_NameGridCell(code, row));  // "dash", "period", ...
}

// "L, i, blank, k": slot by slot, blanks before the last character named, trailing blanks dropped.
static void AddSpelledName(StrBuf *sb) {
  int last = -1;
  for (int i = 0; i < 6; i++)
    if (s_name_slot[i][0]) last = i;
  if (last < 0) {
    Sb_Add(sb, "blank");
    return;
  }
  for (int i = 0; i <= last; i++) {
    if (i) Sb_Add(sb, ", ");
    Sb_Add(sb, s_name_slot[i][0] ? s_name_slot[i] : "blank");
  }
}

static void Naming_Enter(StrBuf *sb) {
  Sb_Add(sb, "Name entry. ");
  if (g_access_config.verbosity >= 1)
    Sb_Add(sb, "Left and right choose a letter, up and down change row, A types it into the current slot, Start finishes. ");
  Sb_Add(sb, NamingCellWord());
}

// The describe key on the naming screen: "Name: L, i, n. Next slot 4. Cursor on capital L."
static void Naming_Describe(StrBuf *sb) {
  Sb_Add(sb, "Name: ");
  AddSpelledName(sb);
  Sb_Printf(sb, ". Next slot %d. Cursor on %s.", (selectfile_var4 % 6) + 1, NamingCellWord());
}

// Speech after typing or moving the name cursor follows docs/SPEECH_RULES.md "Naming keyboard":
//   typed:             "capital L, slot 1."     (slot = the one the character went into)
//   typed over char:   "space over k, slot 4."
//   cursor left/right: "Slot 4, k."             (slot = where the heart moved to)
static void Naming_Tick(bool entered) {
  StrBuf sb;
  Sb_Init(&sb, s_say, sizeof(s_say));
  const uint8 *codes = NamingNameCodes();
  int col = selectfile_var3, row = selectfile_var5, pos = selectfile_var4;
  if (entered) {
    memset(s_name_slot, 0, sizeof(s_name_slot));
    Naming_Enter(&sb);
  } else if (pos != s_ui.name_pos || memcmp(codes, s_ui.name, 12) != 0) {
    int cell = NamingCell();
    int new_slot = pos % 6;
    if (cell == 0x5a || cell == 0x44) {
      // The cursor-left / cursor-right keys only move the heart.
      Sb_Printf(&sb, "Slot %d, %s.", new_slot + 1, s_name_slot[new_slot][0] ? s_name_slot[new_slot] : "blank");
    } else {
      // A typed the key under the cursor into the slot the heart was on, then the heart advanced.
      int typed_slot = s_ui.name_pos % 6;
      char typed[24];
      NameSlotWord(cell, row & 3, typed, sizeof(typed));
      Sb_Add(&sb, NamingCellWord());
      if (s_name_slot[typed_slot][0] && strcmp(s_name_slot[typed_slot], typed) != 0)
        Sb_Printf(&sb, " over %s", s_name_slot[typed_slot]);
      Sb_Printf(&sb, ", slot %d.", typed_slot + 1);
      snprintf(s_name_slot[typed_slot], sizeof(s_name_slot[typed_slot]), "%s", typed);
    }
  } else if (col != s_ui.grid_col || row != s_ui.grid_row) {
    Sb_Add(&sb, NamingCellWord());
  } else if (((filtered_joypad_H & 0x10) || (ConfirmPressed() && NamingCell() == 0x6F)) &&
             main_module_index == 4) {
    // Finishing with an all-blank name is refused by NameFile_DoTheNaming.
    bool blank = true;
    for (int i = 0; i < 6; i++)
      blank &= Read16(codes + i * 2) == 0xA9;
    if (blank)
      Sb_Add(&sb, "The name is blank. Type at least one letter first.");
  }
  memcpy(s_ui.name, codes, 12);
  s_ui.grid_col = col, s_ui.grid_row = row, s_ui.name_pos = pos;
  if (sb.len)
    Speech_Say(s_say, kSpeech_Interrupt);
}

// ---------------------------------------------------------------------------
// Per-frame tracking

// The flute map's blinking picture of Link's face, where he stood as it opened
// (FluteMenu_HandleSelection): "You: castle." (owner, 2026-12-20; docs/SPEECH_RULES.md, "Flute map").
static void AddFluteMapYou(StrBuf *sb) {
  Sb_Printf(sb, " You: %s.", MapPlace_LightWorld(link_x_coord_spexit, link_y_coord_spexit));
}

// kSpeak_Item: the item under the cursor. kSpeak_Entered: the screen just appeared, so what it is
// comes first. kSpeak_Describe: the same, for the describe key.
enum { kSpeak_Item, kSpeak_Entered, kSpeak_Describe };

static void SpeakScreen(int screen, int cursor, int how) {
  StrBuf sb;
  Sb_Init(&sb, s_say, sizeof(s_say));
  if (how != kSpeak_Item) {
    DescribeScreenIntro(&sb, screen);
    if (screen == kScreen_FluteMap && how == kSpeak_Entered)
      AddFluteMapYou(&sb);
    if (sb.len) Sb_Add(&sb, " ");
  }
  DescribeItem(&sb, screen, cursor);
  if (screen == kScreen_FluteMap && how == kSpeak_Describe)
    AddFluteMapYou(&sb);  // after the number, which is what the player has moved to
  while (sb.len > 0 && s_say[sb.len - 1] == ' ')
    s_say[--sb.len] = 0;
  if (sb.len)
    Speech_Say(s_say, kSpeech_Interrupt);
}

// Names of main_module_index values (kMainRouting, src/misc.c; docs/GAME_MODES.md), for the log.
static const char *const kModuleNames[28] = {
  "intro", "file select", "copy player", "erase player", "name entry", "load game",
  "entering dungeon", "dungeon", "loading overworld", "overworld", "loading overworld (special)",
  "overworld (special)", "unused 0x0C", "unused 0x0D", "menu or text", "spotlight close",
  "spotlight open", "falling into a dungeon", "game over", "pendant victory", "attract demo",
  "mirror warp", "crystal victory", "save and quit", "Ganon emerges", "triforce room",
  "credits", "spawn select",
};

static void LogModeChange(void) {
  static int last_module = -1, last_sub = -1;
  int m = main_module_index, sm = submodule_index;
  if (m == last_module && (sm == last_sub || m != 14))
    return;  // log every module change, plus submodule changes inside the menu/text module
  last_module = m, last_sub = sm;
  char note[96];
  snprintf(note, sizeof(note), "mode 0x%02X %s, submodule %d", m, m < 28 ? kModuleNames[m] : "?", sm);
  Speech_LogNote(note);
}

static void StoryText_Tick(void);

static void Tick(void) {
  Speech_Poll();
  LogModeChange();
  Pickups_Tick();
  Status_Tick();
  Shops_Tick();
  Archery_Tick();
  Digging_Tick();
  Credits_Tick();
  Pathfinder_Tick();
  Bump_Tick();
  Torches_Tick();
  Light_Tick();
  if (s_msg_active && main_module_index == 20)
    StoryText_Tick();

  // The wish pond's item picker (message 0x8A): waiting for a choice once the game's read
  // position is on the [Item] command and its countdown has ended (RenderText_Draw_ChooseItem).
  ItemPicker_Tick(s_msg_active && s_msg.item_pos >= 0 && main_module_index == 14 && submodule_index == 2 &&
                  dialogue_msg_read_pos == (uint16)s_msg.item_pos && text_wait_countdown2 == 0);

  int cursor;
  int screen = CurrentScreen(&cursor);
  bool entered = screen != s_ui.screen;

  if (screen == kScreen_Naming) {
    Naming_Tick(entered);
  } else if (screen == kScreen_ItemMenu) {
    ItemMenu_Tick(entered);
  } else if (screen == kScreen_DungeonMap) {
    DungeonMap_Tick(entered);
  } else if (screen != kScreen_None && (entered || cursor != s_ui.cursor)) {
    SpeakScreen(screen, cursor, entered ? kSpeak_Entered : kSpeak_Item);
  } else if (screen == kScreen_FileSelect && cursor >= 3 && ConfirmPressed() && !AnySlotUsed()) {
    Speech_Say("There are no saved players yet.", kSpeech_Interrupt);
  }
  s_ui.screen = screen;
  s_ui.cursor = cursor;

  // A message box closed: forget it so Describe doesn't repeat stale text.
  if (s_msg_active && main_module_index != 14 && main_module_index != 20 && main_module_index != 0x12 &&
      main_module_index != 0x1B && !SceneMessageOpen())
    s_msg_active = false;
}

void Access_Tick(void) {
  if (!g_access_config.enabled)
    return;
  WriteGuard_Begin();
  Tick();
  WriteGuard_End("Access_Tick");
}

// ---------------------------------------------------------------------------
// Dialogue hooks (docs/TEXT_SYSTEM.md sections 4-8)

enum { kMessageBufferMax = 0x800 };

static void SpeakPage(int page, int flags) {
  StrBuf sb;
  Sb_Init(&sb, s_say, sizeof(s_say));
  // On a choice's last page: question text plus only the highlighted option and its place
  // (docs/SPEECH_RULES.md, "Choices").
  if (TextDecode_PageForSpeech(&s_msg, page, s_choice_row, &sb))
    Speech_Say(s_say, flags);
}

// The attract story (module 20) advances by itself. Its text is spoken one part at a time, as
// each part starts printing; StorySplit chooses picture, pause or line parts. Parts queue
// rather than cut each other off (docs/SPEECH_RULES.md, "Self-advancing text").
static void SpeakStoryPart(int part) {
  StrBuf sb;
  Sb_Init(&sb, s_say, sizeof(s_say));
  if (TextDecode_Part(&s_msg, g_access_config.story_split, part, &sb))
    Speech_Say(s_say, kSpeech_Queue);
}

// Speaks every part that has started printing: the game's read position has moved past
// the command before it (a [Wait] or [NextPic] holds the position until it is done).
// Called when the message loads and each frame after. Reads game memory only.
static void StoryText_Tick(void) {
  int split = g_access_config.story_split;
  int n = TextDecode_NumParts(&s_msg, split);
  while (s_msg_part < n && (int)dialogue_msg_read_pos > TextDecode_PartStart(&s_msg, split, s_msg_part))
    SpeakStoryPart(s_msg_part++);
}

static void OnMessageLoaded(uint8_t state_at_entry) {
  if (state_at_entry == 3) {
    // A choice handler reloaded a variant message. Variants only redraw the pointer
    // column, so the option text comes from the question on the row the pointer is on.
    TextDecode_Message(messaging_text_buffer, kMessageBufferMax, &s_choice);
    int row = TextDecode_PointerRow(&s_choice), place = 0, count = 0;
    const char *option = s_msg_active ? TextDecode_OptionOnRow(&s_msg, row, &place, &count) : NULL;
    if (option) {
      s_choice_row = row;  // the describe key reads this option, not the question's first one
      StrBuf sb;
      Sb_Init(&sb, s_say, sizeof(s_say));
      Sb_Add(&sb, option);
      AddPlace(&sb, place, count);
      Speech_Say(s_say, kSpeech_Interrupt);
    } else {
      char buf[32];
      snprintf(buf, sizeof(buf), "option %d", choice_in_multiselect_box + 1);
      Speech_Say(buf, kSpeech_Interrupt);
    }
    return;
  }
  Pickups_NoteMessage(dialogue_message_index);  // the wish pond's give-back (pickups.c)
  if (main_module_index == 0x12 && dialogue_message_index == 3) {
    // Game-over options: spoken by the game-over screen tracker, one line per option.
    TextDecode_Message(messaging_text_buffer, kMessageBufferMax, &s_gameover);
    s_have_gameover = true;
    return;
  }
  TextDecode_Message(messaging_text_buffer, kMessageBufferMax, &s_msg);
  s_msg_active = true;
  s_msg_page = 0;
  s_msg_part = 0;
  s_choice_row = -1;
  if (main_module_index == 20)
    StoryText_Tick();  // parts that start with the message; the rest follow the screen
  else
    SpeakPage(0, kSpeech_Interrupt);
}

void Access_OnMessageLoaded(uint8_t state_at_entry) {
  if (!g_access_config.enabled)
    return;
  WriteGuard_Begin();
  OnMessageLoaded(state_at_entry);
  WriteGuard_End("Access_OnMessageLoaded");
}

static void OnWaitkeyPassed(int pos) {
  if (!s_msg_active)
    return;
  int page = TextDecode_PageAfterWaitkey(&s_msg, pos);
  if (page < 0)
    page = s_msg_page + 1;
  if (page < s_msg.num_pages) {
    s_msg_page = page;
    SpeakPage(page, kSpeech_Interrupt);
  }
}

void Access_OnWaitkeyPassed(int pos) {
  if (!g_access_config.enabled)
    return;
  WriteGuard_Begin();
  OnWaitkeyPassed(pos);
  WriteGuard_End("Access_OnWaitkeyPassed");
}

// ---------------------------------------------------------------------------
// Commands

static void DescribeWhereAmI(void) {
  int cursor;
  int screen = CurrentScreen(&cursor);
  if (screen == kScreen_Naming) {
    StrBuf sb;
    Sb_Init(&sb, s_say, sizeof(s_say));
    Naming_Describe(&sb);
    Speech_Say(s_say, kSpeech_Interrupt);
    return;
  }
  if (screen == kScreen_ItemMenu) {
    ItemMenu_Describe();
    return;
  }
  if (screen == kScreen_DungeonMap) {
    DungeonMap_Describe();
    return;
  }
  if (screen != kScreen_None) {
    SpeakScreen(screen, cursor, kSpeak_Describe);
    return;
  }
  // A message box on screen: the text box (module 14, submodule 2), the Select menu
  // (submodule 11, Module0E_0B_SaveMenu), spawn select (module 27, Module1B_SpawnSelect) or a
  // scene that shows its own messages.
  uint8 mod = main_module_index, sub = submodule_index;
  if (s_msg_active && ((mod == 14 && (sub == 2 || sub == 11)) || mod == 0x1B || SceneMessageOpen())) {
    SpeakPage(s_msg_page, kSpeech_Interrupt);
    ItemPicker_Describe();  // the pond's item picker: the highlighted item after the question
    return;
  }
  if (Credits_Describe())
    return;
  StrBuf sb;
  Sb_Init(&sb, s_say, sizeof(s_say));
  uint8 m = main_module_index;
  if (m == 0x07 || m == 0x09 || m == 0x0B || m == 0x0E) {
    Sb_Add(&sb, player_is_indoors ? "Indoors" : "Outdoors");
    if (is_in_dark_world)
      Sb_Add(&sb, ", dark world");
    Sb_Add(&sb, ".");  // health is on its own key (Status_SayLife)
  } else {
    Sb_Add(&sb, "Please wait.");
  }
  Speech_Say(s_say, kSpeech_Interrupt);
}

void Access_Command(int cmd) {
  if (!g_access_config.enabled)
    return;
  WriteGuard_Begin();
  switch (cmd) {
  case kAccessCmd_Repeat: Speech_RepeatLast(); break;
  case kAccessCmd_StopSpeech: Speech_Stop(); break;
  case kAccessCmd_Describe: DescribeWhereAmI(); break;
  case kAccessCmd_Life: Status_SayLife(); break;
  case kAccessCmd_Rupees: Status_SayRupees(); break;
  case kAccessCmd_Item: Status_SayItem(); break;
  case kAccessCmd_Ammo: Status_SayAmmo(); break;
  case kAccessCmd_MapOverview: DungeonMap_Overview(); break;
  case kAccessCmd_FloorUp: DungeonMap_ChangeFloor(1); break;
  case kAccessCmd_FloorDown: DungeonMap_ChangeFloor(-1); break;
  case kAccessCmd_PathNext: Pathfinder_Step(1); break;
  case kAccessCmd_PathPrevious: Pathfinder_Step(-1); break;
  case kAccessCmd_PathNextCategory: Pathfinder_Category(1); break;
  case kAccessCmd_PathPreviousCategory: Pathfinder_Category(-1); break;
  // One button on a controller for both: the overview does nothing off the dungeon map, this nothing on it.
  case kAccessCmd_PathToggle: Pathfinder_Toggle(); DungeonMap_Overview(); break;
  case kAccessCmd_PathRepeat: Pathfinder_Repeat(); break;
  }
  WriteGuard_End("Access_Command");
}

int Access_FindKeyCommand(int key, int mod, bool pressed) {
  static struct { int key, cmd; } held[16];
  int cmd = FindCmdForSdlKey(key, mod), at = -1, empty = 0;
  if (!g_access_config.enabled)
    return cmd;
  for (int i = 0; i < countof(held); i++) {
    if (held[i].cmd && held[i].key == key) at = i;
    if (!held[i].cmd) empty = i;
  }
  if (!pressed) {
    if (at < 0) return cmd;
    cmd = held[at].cmd;
    held[at].cmd = 0;
    return cmd;
  }
  if (at >= 0 && held[at].cmd <= kKeys_Controls_Last)
    return held[at].cmd;  // a game button repeating, whatever else has been pressed since
  if (at >= 0 && held[at].cmd >= kKeys_AccPathNext && held[at].cmd <= kKeys_AccPathRepeat)
    return 0;  // held down, these would run through the list 30 times a second (the owner's log, 2026-12-31)
  if (!cmd && (mod & KMOD_SHIFT)) {
    cmd = FindCmdForSdlKey(key, mod & ~KMOD_SHIFT);
    if (cmd > kKeys_Controls_Last) cmd = 0;
  }
  if (at < 0) at = empty;
  held[at].key = key, held[at].cmd = cmd;
  return cmd;
}

int Access_FilterInput(int inputs) {
  return g_access_config.enabled ? DungeonMap_FilterInput(inputs) : inputs;
}

// ---------------------------------------------------------------------------
// Lifecycle

static SpeechSettings ConfiguredSpeech(void) {
  SpeechSettings ss = {
    .backend = g_access_config.speech_backend,
    .output = g_access_config.speech_output,
    .rate = g_access_config.speech_rate,
    .volume = g_access_config.speech_volume,
    .pitch = g_access_config.speech_pitch,
    .voice = g_access_config.speech_voice,
    .log_to_file = g_access_config.log_speech,
  };
  return ss;
}

static void Init(void) {
  SpeechSettings ss = ConfiguredSpeech();
  Speech_Init(&ss);
  s_ui.screen = -1;
  s_ui.cursor = -1;
  StrBuf sb;
  Sb_Init(&sb, s_say, sizeof(s_say));
  Sb_Printf(&sb, "Zelda 3 access ready, %s.", Speech_BackendName());
  const char *problem = Speech_StartupProblem();
  if (problem)
    Sb_Printf(&sb, " %s", problem);
  Speech_Say(s_say, kSpeech_Queue);
  if (WriteGuard_IsOn())
    Speech_LogNote("write guard on: game memory, save memory, video and DMA state are checked around every mod call");
  Cues_Init();
  Cues_SetVolume(kCue_Arrival, g_access_config.arrival_volume);
  Cues_SetVolume(kCue_Bump, g_access_config.bump_volume);
  for (int cue = kCue_TorchLit; cue <= kCue_RoomDark; cue++) Cues_SetVolume(cue, g_access_config.torch_volume);
  for (int cue = kCue_LightOpen; cue <= kCue_LightPit; cue++) Cues_SetVolume(cue, g_access_config.light_volume);
  PathLog_Open(g_access_config.log_beacon);
  Cues_OpenDevice();
}

void Access_Init(void) {
  if (!g_access_config.enabled) {
    printf("[access] Accessibility disabled in zelda3.ini\n");
    return;
  }
  // After ZeldaInitialize (src/main.c), so the game's memory exists to be guarded.
  WriteGuard_Init(g_access_config.write_guard);
  WriteGuard_Begin();
  Init();
  WinHook_Init(g_access_config.log_keys);
  WriteGuard_End("Access_Init");
}

void Access_Shutdown(void) {
  if (g_access_config.enabled) {
    WinHook_Shutdown();
    Cues_Shutdown();
    PathLog_Close();
    WriteGuard_Shutdown();  // logs its totals, so it goes before the speech log closes
    Speech_Shutdown();
  }
}

// ---------------------------------------------------------------------------
// Developer tool: --access-dump-dialogue <file>
// Expands each message like Text_LoadCharacterBuffer (src/messaging.c) but into a local
// buffer, then decodes it with the speech decoder. [Name] becomes PLAYER, [Number] becomes 0.
// Output: "<id>: page | page ..." plus " {choice}" when the message ends in a choice.
// Compare with assets/dialogue.txt using tools/compare_dialogue.py. Both files stay local.

static int ExpandMessageForDump(int id, uint8 *dst, int cap) {
  MemBlk dictionary = FindIndexInMemblk(g_zenv.dialogue_blk, 0);
  MemBlk dialogue = FindIndexInMemblk(g_zenv.dialogue_blk, 1);
  MemBlk text_str = FindIndexInMemblk(dialogue, id);
  if (!text_str.ptr)
    return -1;
  static const uint8 kPlayer[] = {15, 11, 0, 24, 4, 17};  // P L A Y E R in the US alphabet
  const uint8 *src = text_str.ptr, *src_end = src + text_str.size;
  int n = 0;
  while (src < src_end && n < cap - 8) {
    uint8 c = *src++;
    if (c >= kTextDictBase) {
      MemBlk blk = FindIndexInMemblk(dictionary, c - kTextDictBase);
      for (size_t j = 0; j < blk.size && n < cap - 8; j++)
        dst[n++] = blk.ptr[j];
      continue;
    }
    uint32 cmd = Text_DecodeCmd(c, src);
    switch (TEXTCMD_CMD(cmd)) {
    case kTextCmd_Name:
      for (int j = 0; j < 6; j++) dst[n++] = kPlayer[j];
      break;
    case kTextCmd_Window: case kTextCmd_Position: case kTextCmd_Color:
      break;
    case kTextCmd_Number:
      dst[n++] = 0x34;
      break;
    default:
      dst[n++] = c;
      if (TEXTCMD_MULTIBYTE(cmd))
        dst[n++] = *src;
      break;
    }
    src += TEXTCMD_MULTIBYTE(cmd);
  }
  dst[n++] = 0x7f;
  return n;
}

static bool Access_DumpDialogue(const char *filename) {
  FILE *f = fopen(filename, "wb");
  if (!f)
    return false;
  static uint8 buf[kMessageBufferMax];
  static DecodedMessage m;
  int count = 0;
  for (int id = 0; id < 4096; id++) {
    int n = ExpandMessageForDump(id, buf, sizeof(buf));
    if (n < 0)
      break;
    TextDecode_Message(buf, n, &m);
    fprintf(f, "%d:", id);
    for (int p = 0; p < m.num_pages; p++) {
      char page[kTextMaxChars];
      StrBuf sb;
      Sb_Init(&sb, page, sizeof(page));
      TextDecode_Page(&m, p, &sb);
      fprintf(f, "%s %s", p ? " |" : "", page);
    }
    if (m.choice_cmd != 0xff)
      fprintf(f, " {choice}");
    int sel = TextDecode_SelectedLine(&m);
    if (sel >= 0)
      fprintf(f, " {selected %d}", sel);
    // Length of each part of self-advancing text, checked by tools/compare_dialogue.py.
    // Line parts are the lines themselves, which the page text already checks.
    static const struct { int split; const char *name; } kDumpSplits[] = {
      {kTextSplit_Pause, "parts"}, {kTextSplit_Picture, "pics"},
    };
    for (int s = 0; s < 2; s++) {
      int split = kDumpSplits[s].split;
      if ((split == kTextSplit_Pause ? m.num_waits : m.num_pics) == 0)
        continue;
      fprintf(f, " {%s", kDumpSplits[s].name);
      for (int k = 0; k < TextDecode_NumParts(&m, split); k++) {
        char part[kTextMaxChars];
        StrBuf sb;
        Sb_Init(&sb, part, sizeof(part));
        TextDecode_Part(&m, split, k, &sb);
        fprintf(f, " %d", sb.len);
      }
      fprintf(f, "}");
    }
    fprintf(f, "\n");
    count++;
  }
  fclose(f);
  printf("[access] Dumped %d messages to %s\n", count, filename);

  // Self-check: every choice question must yield a distinct option for each pointer variant,
  // with its place in the list ("1 of 2"). Prints ids and counts only, never game text.
  static DecodedMessage v;
  int questions = 0, ok = 0;
  for (int id = 0; id < count; id++) {
    int n = ExpandMessageForDump(id, buf, sizeof(buf));
    TextDecode_Message(buf, n, &m);
    static const uint8 kVariantsChoose[] = {1, 2}, kVariantsSelchg[] = {11, 12};
    static const uint8 kVariantsChoose3[] = {6, 7, 8}, kVariantsChoose2[] = {9, 10};
    const uint8 *vars;
    int nv;
    switch (m.choice_cmd) {
    case kTextCmd_Choose: vars = kVariantsChoose, nv = 2; break;
    case kTextCmd_Selchg: vars = kVariantsSelchg, nv = 2; break;
    case kTextCmd_Choose3: vars = kVariantsChoose3, nv = 3; break;
    case kTextCmd_Choose2: vars = kVariantsChoose2, nv = 2; break;
    default: continue;
    }
    if (id == vars[0] || id == vars[nv - 1] || (nv == 3 && id == vars[1]))
      continue;  // the variants themselves
    questions++;
    const char *seen[3] = {0};
    bool good = true;
    for (int k = 0; k < nv; k++) {
      int vn = ExpandMessageForDump(vars[k], buf, sizeof(buf));
      TextDecode_Message(buf, vn, &v);
      int place, count;
      seen[k] = TextDecode_OptionOnRow(&m, TextDecode_PointerRow(&v), &place, &count);
      if (!seen[k] || (k > 0 && seen[k] == seen[k - 1]))
        good = false;
      // The variants point at the options top to bottom, so each is "k+1 of nv".
      if (place != k + 1 || count != nv)
        good = false;
    }
    // The question's own pointer must be on one of the option rows, so the first
    // announcement speaks exactly one option.
    int sel = TextDecode_SelectedLine(&m);
    if (sel < 0 || !(TextDecode_OptionRowMask(m.choice_cmd) >> m.line_row[sel] & 1))
      good = false;
    if (good)
      ok++;
    else
      printf("[access] choice message %d: options not resolved\n", id);
  }
  printf("[access] Choice check: %d of %d questions resolve every option\n", ok, questions);
  return true;
}

// Prints what the mod says for each of the 128 naming-keyboard cells, row by row,
// plus a count per kind. Lets anyone check that no character is read as "space".
static int DumpNamingGrid(void) {
  int letters = 0, digits = 0, symbols = 0, controls = 0, blanks = 0;
  for (int row = 0; row < 4; row++) {
    printf("Row %d:\n", row + 1);
    for (int col = 0; col < 32; col++) {
      int code = kNamePlayer_Tab3[col + row * 32];
      const char *word = TextDecode_NameGridCell(code, row);
      printf("  column %2d: %s\n", col + 1, word);
      if (code == 0x59) blanks++;
      else if (code == 0x5a || code == 0x44 || code == 0x6f) controls++;
      else if (!strncmp(word, "capital", 7) || !strncmp(word, "lowercase", 9)) letters++;
      else if (word[0] >= '0' && word[0] <= '9') digits++;
      else symbols++;
    }
  }
  printf("Totals: %d letters, %d digits, %d symbols, %d control cells, %d blank cells\n",
         letters, digits, symbols, controls, blanks);
  return 0;
}

int Access_DevCommand(int argc, char **argv) {
  if (!strcmp(argv[0], "--access-dump-dialogue") && argc >= 2)
    return Access_DumpDialogue(argv[1]) ? 0 : 1;
  if (!strcmp(argv[0], "--access-dump-naming"))
    return DumpNamingGrid();
  if (!strcmp(argv[0], "--access-test-write-guard"))
    return WriteGuard_SelfTest();
  if (!strcmp(argv[0], "--access-speech-info")) {
    int rc = Speech_PrintBackendInfo();
    // Then start speech exactly as the game would, with the ini's settings, but silently.
    SpeechSettings ss = ConfiguredSpeech();
    ss.log_to_file = false;
    printf("\nWith the ini file's settings (SpeechBackend = %s, SpeechVoice = %s):\n", ss.backend,
           ss.voice[0] ? ss.voice : "default");
    fflush(stdout);
    Speech_Init(&ss);
    Speech_PrintCurrent();
    Speech_Shutdown();
    return rc;
  }
  fprintf(stderr, "Unknown or incomplete developer option: %s\n", argv[0]);
  return 1;
}
