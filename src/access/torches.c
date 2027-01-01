// Accessibility mod: the sounds of torches being lit and going out (the owner, 2027-01-01). The game plays its own sound when one
// is lit, the same as at every use of the lamp, and none when one goes out. As many cracks of wood as its number tell which torch
// it is, the number it has in the pathfinder's list. Once all of them burn, the room has a sound of its own, and another
// when the last one goes out in a dark room.
//
// Once the sound is over, so that the cracks can be counted, speech says where the torch stands: "Top left torch lit.", and for
// the last one "All torches lit." Of those going out only the last is spoken, in a dark room, where the pathfinder's list
// shrinks with it (the owner, 2027-01-01).
//
// This looks at the torches themselves, so that it doesn't matter what lit them. This file only READS game memory.
#include <stdio.h>
#include <string.h>
#include "torches.h"
#include "access.h"
#include "cues.h"
#include "nav_scan.h"
#include "numbers.h"
#include "route.h"
#include "speech.h"
#include "../variables.h"

enum {
  kRoomAfter = 31,  // frames: the room's sound comes when that of the last torch is over, as in the examples the owner chose by
  kSayAfter = 31,   // frames after a torch's sound begins
  kSayAfterRoom = kRoomAfter + 31,
  kSide = 64,       // tiles of 8 pixels in a room, each way
};

TorchesPlayed g_torches_played;
static int s_room = -1;     // the one these torches are in, -1 if not known
static uint16 s_all, s_lit; // a bit for each, in the game's own order
static uint8 s_number[16];  // from 1
static int s_then, s_then_cue;
static int s_sounding;        // frames until the last sound is over
static int s_say_in;          // frames until the message, 0 if there is none
static char s_message[48];
static const char *s_place[16];  // where each stands, as the message begins; NULL for one alone in its room
static int s_placed_room = -1;

static void Play(int cue) {
  g_torches_played.cue[g_torches_played.count++ % 16] = cue;
  s_sounding = kSayAfter;
  Cues_Play(cue, 0, 0, 0);
}

// What ends the stretch of floor a torch stands on: walls, doors and the passages behind them, and stairs.
static bool Ends(uint8 a) {
  return a >= 1 && a <= 4 || a == 0x26 || a == 0x27 || a == 0x43 || a >= 0x10 && a <= 0x13 || a >= 0x18 && a <= 0x1B ||
         a >= 0x30 && a <= 0x3F || a == 0x5E || a == 0x5F || a >= 0x80 && a <= 0x8F || a >= 0xF0;
}

static int Third(int v, int from, int to) { return IntMin(3 * (v - from) / (to - from), 2); }

// Gives each torch a word for its place, by thirds of the stretch of floor it stands on. Where two there would share a word,
// by how the torches on it stand to each other (docs/PATHFINDING.md, "Torch messages").
static void Place(const NavThing *torch[16]) {
  static const char *const kPlaces[9] = {"Top left", "Top center", "Top right", "Left", "Center", "Right", "Bottom left", "Bottom center", "Bottom right"};
  static bool in[kSide][kSide];
  static uint16 todo[kSide * kSide];
  NavPlace room = NavScan_Place();
  int count = 0, x[16], y[16];
  for (int k = 0; k < 16; k++) s_place[k] = NULL;
  for (int k = 0; k < 16; k++) if (torch[k]) count++, x[k] = (torch[k]->x - room.x) >> 3, y[k] = (torch[k]->y - room.y) >> 3;
  if (count < 2) return;
  for (int k = 0; k < 16; k++) {
    if (!torch[k] || s_place[k]) continue;
    int left = x[k], right = x[k], top = y[k], bottom = y[k], todos = 0;
    memset(in, 0, sizeof(in));
    in[y[k]][x[k]] = true, todo[todos++] = y[k] * kSide + x[k];
    while (todos) {
      int at = todo[--todos], c = at % kSide, r = at / kSide;
      left = IntMin(left, c), right = IntMax(right, c), top = IntMin(top, r), bottom = IntMax(bottom, r);
      for (int i = 0; i < 4; i++) {
        int c2 = c + (i == 0) - (i == 1), r2 = r + (i == 2) - (i == 3);
        if (c2 < 0 || c2 >= kSide || r2 < 0 || r2 >= kSide || in[r2][c2] || Ends(NavScan_Tile(room.x + c2 * 8, room.y + r2 * 8, torch[k]->floor))) continue;
        in[r2][c2] = true, todo[todos++] = r2 * kSide + c2;
      }
    }
    // The torches on it, and the smallest box round them.
    int used = 0, x0 = kSide, x1 = 0, y0 = kSide, y1 = 0;
    bool shared = false;
    uint16 here = 0;
    for (int i = 0; i < 16; i++) {
      if (!torch[i] || torch[i]->floor != torch[k]->floor || !in[y[i]][x[i]]) continue;
      int word = Third(y[i], top, bottom + 1) * 3 + Third(x[i], left, right + 1);
      here |= 1 << i, shared |= used >> word & 1, used |= 1 << word, s_place[i] = kPlaces[word];
      x0 = IntMin(x0, x[i]), x1 = IntMax(x1, x[i]), y0 = IntMin(y0, y[i]), y1 = IntMax(y1, y[i]);
    }
    for (int i = 0; i < 16 && shared; i++)
      if (here >> i & 1) s_place[i] = kPlaces[(y1 - y0 < 2 ? 1 : Third(y[i], y0, y1)) * 3 + (x1 - x0 < 2 ? 1 : Third(x[i], x0, x1))];
  }
}

// The torches that can be lit, in the part of the room Link can be in.
static void Gather(void) {
  static NavThing t[256];
  int quarters = Route_Quarters(), place = NavScan_Place().id, n = NavScan_WholePlace(t, 256);
  const NavThing *torch[16] = {0};
  s_all = 0;
  for (int i = 0; i < n; i++) {
    if (t[i].cue != kCue_Torch || !(quarters & 1 << ((t[i].y >> 8 & 1) * 2 + (t[i].x >> 8 & 1)))) continue;
    int k = t[i].key & 15, number = Numbers_Of(place, quarters, &t[i]);
    s_all |= 1 << k, torch[k] = &t[i], s_number[k] = number ? IntMin(number, 5) : 1;  // alone in the room, it has no number
  }
  // Once for each visit: in some rooms a wall moves when the torches are lit, and the places should stay the same.
  if (s_placed_room != dungeon_room_index) s_placed_room = dungeon_room_index, Place(torch);
}

static void SayNow(void) {
  s_say_in = 0;
  Speech_Say(s_message, kSpeech_Queue);
}

// Something has changed: plans what is to be said of it.
static void Message(uint16 lit, uint16 changed) {
  bool alone = !(s_all & s_all - 1);
  if (!g_access_config.torch_speech) return;
  if (lit & changed) {
    if (s_say_in && strncmp(s_message, "All", 3)) SayNow();  // another one lit before the first was spoken of
    int k = 0;
    while (!(lit & changed & 1 << k)) k++;
    s_say_in = kSayAfter;
    if (alone || !s_place[k]) snprintf(s_message, sizeof(s_message), "Torch lit.");
    else if (lit == s_all) snprintf(s_message, sizeof(s_message), "All torches lit."), s_say_in = kSayAfterRoom;
    else snprintf(s_message, sizeof(s_message), "%s torch lit.", s_place[k]);
  } else {
    if (s_say_in && !strncmp(s_message, "All", 3)) s_say_in = 0;  // no longer true
    if (!lit && dung_want_lights_out) snprintf(s_message, sizeof(s_message), alone ? "Torch out." : "All torches out."), s_say_in = kSayAfterRoom;
  }
}

// Whether Link is still in the room he was in. While something in it moves, he is: in the torch puzzles the doors open, or a chest
// appears, in the very frame in which the fourth is lit. In the other submodules he is on his way to another room, or is put
// back into this one, where the torches are as he finds them.
static bool InRoom(void) {
  if (main_module_index != 7) return false;
  switch (submodule_index) {
  case 0: case 3: case 4: case 5: case 9:  // walking about, a part of the room changing, doors
  case 10:                                 // the room getting brighter or darker
  case 11: case 12: case 13: case 22: case 23: return true;  // water, pegs, a pressure plate
  }
  return false;
}

static uint16 Lit(void) {
  uint16 lit = 0;
  for (int k = 0; k < 16; k++)
    if (s_all >> k & 1 && dung_object_tilemap_pos[(dung_index_of_torches_start >> 1) + k] & 0x8000) lit |= 1 << k;
  return lit;
}

bool Torches_Busy(void) { return s_sounding || s_then || s_say_in; }

void Torches_Tick(void) {
  static uint8 last_frame;
  uint8 passed = frame_counter - last_frame;
  if (!passed) return;  // paused
  last_frame = frame_counter;
  if (passed != 1) s_room = s_placed_room = -1, s_then = s_say_in = 0;  // a save state: nothing was lit or went out
  if (!InRoom()) {
    s_room = -1;
    if (main_module_index != 14) s_then = s_say_in = 0;  // on his way out; but not for a menu or a message
  }
  else if (s_room != dungeon_room_index) {
    if (Nav_Walking()) s_room = dungeon_room_index, Gather(), s_lit = Lit();
  } else {
    uint16 lit = Lit(), changed = lit ^ s_lit;
    for (int k = 0; k < 16; k++)
      if (changed >> k & 1) Play((lit >> k & 1 ? kCue_TorchLit : kCue_TorchOut) + s_number[k] - 1);
    if (changed) {
      s_then = 0;
      if (lit & changed && lit == s_all) s_then = kRoomAfter, s_then_cue = kCue_RoomLit;
      else if (!lit && NavScan_InTheDark()) s_then = kRoomAfter, s_then_cue = kCue_RoomDark;  // not where another light is left
      Message(lit, changed);
    }
    s_lit = lit;
  }
  if (s_sounding) s_sounding--;
  if (s_then && !--s_then) Play(s_then_cue);
  if (s_say_in && !--s_say_in) SayNow();
}
