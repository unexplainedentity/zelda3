// Accessibility mod: one sound for walking into anything solid (the owner, 2026-12-31): a wall, furniture, a person. It
// plays when Link stops, and again, slowly, as long as he goes on pushing. The game itself makes no sound, and Link's legs go
// on walking on the spot, so what counts is whether he gets anywhere.
//
// This file only READS game memory.
#include <stdlib.h>
#include "bump.h"
#include "cues.h"
#include "nav_scan.h"
#include "touch.h"
#include "../variables.h"
#include "../player.h"

enum {
  kStopped = 4,   // frames without moving a pixel: walking at his slowest, he moves in every second one
  kSlipping = 12, // the same in water and on ice, where he gathers speed slowly
  kAgain = 36,    // frames between two bumps while he pushes, as in the example the owner chose by
};

BumpPlayed g_bump_played;
static int s_still;    // frames he has tried to walk and not moved
static bool s_rest;
static uint16 s_rest_x, s_rest_y;

void Bump_Rest(void) {
  s_rest = true, s_rest_x = link_x_coord, s_rest_y = link_y_coord;
}

// Whether the game lets him walk now, by its own test (PlayerHandler_00_Ground_3, src/player.c): not while he swings the
// sword, lifts, throws, pulls, uses an item, dashes or has been hit, nor in a sand pit that drags him down, which is faster than
// any walk.
static bool FreeToWalk(void) {
  int state = link_player_handler_state;
  return Nav_Walking() && (state == kPlayerState_Ground || state == kPlayerState_Swimming || state == kPlayerState_PermaBunny || state == kPlayerState_TempBunny) &&
         abs((int8)link_actual_vel_x) <= 48 && abs((int8)link_actual_vel_y) <= 48 &&
         !link_auxiliary_state && !link_incapacitated_timer && !link_unk_master_sword && !link_is_transforming && !link_is_running &&
         !(link_grabbing_wall & ~2) && !(link_state_bits & 0x7f) && !(link_state_bits & 0x80 && link_picking_throw_state & 1) &&
         !link_item_in_hand && !link_position_mode && (button_b_frames >= 9 || button_mask_b_y & 0x20 || !(button_mask_b_y & 0x80)) &&
         !(force_move_any_direction & 15);
}

void Bump_Tick(void) {
  static uint8 last_frame, last_held, last_count;
  static uint16 last_x, last_y;
  if (frame_counter == last_frame) return;  // paused
  last_frame = frame_counter;
  Touch_Tick();
  int held = joypad1H_last & 15;
  bool moved = link_x_coord != last_x || link_y_coord != last_y;
  last_x = link_x_coord, last_y = link_y_coord;
  if (moved || !held || held != last_held) s_still = 0;
  if (!held || abs((int16)(link_x_coord - s_rest_x)) > 8 || abs((int16)(link_y_coord - s_rest_y)) > 8) s_rest = false;  // he may slide a last pixel or two
  last_held = held;
  // At a ledge he leans over the edge for a third of a second, while the game counts down, and then hops: nothing solid stops him
  // there (RunLedgeHopTimer, src/player.c; the owner heard it, 2026-12-31).
  bool hopping = link_timer_jump_ledge < last_count;
  last_count = link_timer_jump_ledge;
  if (moved || !held || hopping || !FreeToWalk()) {
    s_still = 0;
    return;
  }
  s_still++;
  bool slips = link_flag_moving || link_player_handler_state == kPlayerState_Swimming;
  // There he also stands still for a moment as he turns round: only with some speed does something stop him.
  if (slips && !(held & 3 && abs((int8)link_actual_vel_x) >= 8 || held & 12 && abs((int8)link_actual_vel_y) >= 8)) s_still = 0;
  int stopped = slips ? kSlipping : kStopped;
  if (s_rest || s_still < stopped || (s_still - stopped) % kAgain) return;
  Cues_Play(kCue_Bump, held & 2 ? -.6f : held & 1 ? .6f : 0, 0, 0);  // from the side it is on
  g_bump_played.count++;
  g_bump_played.first += s_still == stopped;
  g_bump_played.held = held;
  Touch_Bumped(held);
}
