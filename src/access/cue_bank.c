// Accessibility mod: the kinds of things around Link, and the mod's own sounds, read from sounds\ at start-up. They are made
// from scratch by tools/make_sounds.py. Until 2026-12-31 each kind had a sound of its own, most of them remade from the game's
// (docs/NAVIGATION_SOUNDS.md, "Removed").
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL.h>
#include "cue_bank.h"
#include "speech.h"
#include "../types.h"

typedef struct Clip { float *s; int n; } Clip;

// For the logs and the tests.
static const char *const kNames[kCue_Count] = {
  [kCue_Bump] = "bump", [kCue_Person] = "person", [kCue_Door] = "door", [kCue_StairsUp] = "stairs up",
  [kCue_StairsDown] = "stairs down", [kCue_Pit] = "pit", [kCue_Water] = "water", [kCue_Chest] = "chest",
  [kCue_Pot] = "pot", [kCue_Sign] = "sign", [kCue_Switch] = "switch", [kCue_Rupee] = "rupee",
  [kCue_Key] = "key", [kCue_Item] = "item", [kCue_Rat] = "rat", [kCue_Bee] = "bee",
  [kCue_BallAndChainGuard] = "ball and chain guard", [kCue_WallCannon] = "wall cannon", [kCue_Wizzrobe] = "Wizzrobe", [kCue_Wallmaster] = "Wallmaster",
  [kCue_Bumper] = "bumper", [kCue_Cucco] = "Cucco", [kCue_Keese] = "Keese", [kCue_Raven] = "raven",
  [kCue_Vulture] = "vulture", [kCue_Octorok] = "Octorok", [kCue_ArcherGuard] = "archer guard", [kCue_JavelinGuard] = "javelin guard",
  [kCue_BushGuard] = "bush guard", [kCue_RedGoriya] = "red Goriya", [kCue_RedZazak] = "red Zazak", [kCue_Lynel] = "Lynel",
  [kCue_SwordGuard] = "sword guard", [kCue_SpearGuard] = "spear guard", [kCue_ChainChomp] = "Chain Chomp", [kCue_Medusa] = "Medusa",
  [kCue_Zora] = "Zora", [kCue_Beamos] = "Beamos", [kCue_LaserEye] = "laser eye", [kCue_FourWayShooter] = "four-way shooter",
  [kCue_FireDebirando] = "fire Debirando", [kCue_Stalfos] = "Stalfos", [kCue_BombGuard] = "bomb guard", [kCue_StalfosKnight] = "Stalfos knight",
  [kCue_Zol] = "Zol", [kCue_Hoarder] = "Hoarder", [kCue_Pirogusu] = "Pirogusu", [kCue_WalkingZora] = "walking Zora",
  [kCue_Kyameron] = "Kyameron", [kCue_Block] = "block", [kCue_Armos] = "Armos", [kCue_Stal] = "Stal",
  [kCue_Rock] = "rock", [kCue_Boulder] = "boulder", [kCue_Thief] = "thief", [kCue_SpikeBlock] = "spike block",
  [kCue_CannonGuard] = "cannon guard", [kCue_Ledge] = "ledge", [kCue_Zirro] = "Zirro", [kCue_YellowStalfos] = "yellow Stalfos",
  [kCue_Pokey] = "Pokey", [kCue_Bush] = "bush", [kCue_FallingIce] = "falling ice", [kCue_Torch] = "torch",
  [kCue_Kodongo] = "Kodongo", [kCue_Heart] = "heart", [kCue_Magic] = "magic", [kCue_Bombs] = "bombs",
  [kCue_Arrows] = "arrows", [kCue_Hinox] = "Hinox", [kCue_Moblin] = "Moblin", [kCue_KnifeGuard] = "knife guard",
  [kCue_GreenStalfos] = "green Stalfos", [kCue_Gibdo] = "Gibdo", [kCue_Eyegore] = "Eyegore", [kCue_Pengator] = "Pengator",
  [kCue_Freezor] = "Freezor", [kCue_Deadrock] = "Deadrock", [kCue_StalfosHead] = "Stalfos head", [kCue_Poe] = "Poe",
  [kCue_Octoballoon] = "Octoballoon", [kCue_Hover] = "Hover", [kCue_Gibo] = "Gibo", [kCue_Snapdragon] = "Snapdragon",
  [kCue_Ropa] = "Ropa", [kCue_Tektite] = "Tektite", [kCue_Pikit] = "Pikit", [kCue_Toppo] = "Toppo",
  [kCue_MiniMoldorm] = "Mini Moldorm", [kCue_Sluggula] = "Sluggula", [kCue_Rope] = "Rope", [kCue_Popo] = "Popo",
  [kCue_Crab] = "crab", [kCue_MiniHelmasaur] = "Mini Helmasaur", [kCue_HardhatBeetle] = "Hardhat Beetle", [kCue_Terrorpin] = "Terrorpin",
  [kCue_Geldman] = "Geldman", [kCue_Leever] = "Leever", [kCue_Zoro] = "Zoro", [kCue_Babasu] = "Babasu",
  [kCue_Swamola] = "Swamola", [kCue_Buzzblob] = "Buzzblob", [kCue_Bari] = "Bari", [kCue_Antifairy] = "Antifairy",
  [kCue_AntifairyCircle] = "Antifairy circle", [kCue_Spark] = "spark", [kCue_FireBar] = "fire bar", [kCue_FireSnake] = "fire snake",
  [kCue_Roller] = "roller", [kCue_BigSpike] = "big spike", [kCue_LandMine] = "land mine", [kCue_Arrival] = "arrival",
  [kCue_Alert] = "alert",
  [kCue_TorchLit] = "torch 1 lit", "torch 2 lit", "torch 3 lit", "torch 4 lit", "torch 5 lit",
  [kCue_TorchOut] = "torch 1 out", "torch 2 out", "torch 3 out", "torch 4 out", "torch 5 out",
  [kCue_RoomLit] = "room lit", [kCue_RoomDark] = "room dark",
  [kCue_LightOpen] = "light open", "light wall", "light torch", "light door", "light stairs up", "light stairs down",
  "light chest", "light pot", "light pickup", "light switch", "light pit",
};
static const uint8 kSounds[] = {  // the alert isn't played yet (docs/PATHFINDING.md)
  kCue_Arrival, kCue_Bump, kCue_Alert, kCue_RoomLit, kCue_RoomDark,
  kCue_TorchLit, kCue_TorchLit + 1, kCue_TorchLit + 2, kCue_TorchLit + 3, kCue_TorchLit + 4,
  kCue_TorchOut, kCue_TorchOut + 1, kCue_TorchOut + 2, kCue_TorchOut + 3, kCue_TorchOut + 4,
  kCue_LightOpen, kCue_LightWall, kCue_LightTorch, kCue_LightDoor, kCue_LightStairsUp, kCue_LightStairsDown,
  kCue_LightChest, kCue_LightPot, kCue_LightPickup, kCue_LightSwitch, kCue_LightPit,
};
static CueSound s_sounds[kCue_Count];

static Clip NewClip(int n) { Clip c = {calloc(IntMax(n, 1), sizeof(float)), n}; return c; }

static Clip LoadMade(const char *name) {
  Clip c = {NULL, 0};
  char path[96];
  SDL_AudioSpec spec;
  Uint8 *data;
  Uint32 bytes;
  snprintf(path, sizeof(path), "sounds/%s.wav", name);
  if (!SDL_LoadWAV(path, &spec, &data, &bytes))
    return c;
  if (spec.format == AUDIO_S16LSB && spec.channels == 1 && spec.freq == kCueRate) {
    c = NewClip(bytes / 2);
    for (int i = 0; i < c.n; i++) c.s[i] = ((int16 *)data)[i] / 32767.0f;
  }
  SDL_FreeWAV(data);
  return c;
}

int CueBank_Init(void) {
  int missing = 0;
  for (int i = 0; i < countof(kSounds); i++) {
    int cue = kSounds[i];
    Clip c = LoadMade(kNames[cue]);
    if (!c.s) {
      char note[96];
      snprintf(note, sizeof(note), "sound file missing or not usable: sounds\\%s.wav", kNames[cue]);
      Speech_LogNote(note);
      missing++;
      continue;
    }
    s_sounds[cue].samples = c.s, s_sounds[cue].count = c.n;
  }
  return missing;
}

void CueBank_Shutdown(void) {
  for (int i = 0; i < kCue_Count; i++) {
    free((void *)s_sounds[i].samples);
    s_sounds[i].samples = NULL;
    s_sounds[i].count = 0;
  }
}

CueSound CueBank_Get(int cue) { return s_sounds[cue]; }
const char *CueBank_Name(int cue) { return cue && kNames[cue] ? kNames[cue] : "none"; }
