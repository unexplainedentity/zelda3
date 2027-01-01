// The kinds of things around Link, and the mod's own sounds: the last ones in the list and the bump. See docs/NAVIGATION_SOUNDS.md.
#pragma once
#include <stdbool.h>

enum { kCueRate = 32000 };  // samples a second, as the game's sound chip makes them

enum {
  kCue_None,
  kCue_Bump, kCue_Person, kCue_Door, kCue_StairsUp, kCue_StairsDown, kCue_Pit, kCue_Water, kCue_Chest,
  kCue_Pot, kCue_Sign, kCue_Switch, kCue_Rupee, kCue_Key, kCue_Item, kCue_Rat, kCue_Bee,
  kCue_BallAndChainGuard, kCue_WallCannon, kCue_Wizzrobe, kCue_Wallmaster, kCue_Bumper, kCue_Cucco, kCue_Keese,
  kCue_Raven, kCue_Vulture, kCue_Octorok, kCue_ArcherGuard, kCue_JavelinGuard, kCue_BushGuard, kCue_RedGoriya,
  kCue_RedZazak, kCue_Lynel, kCue_SwordGuard, kCue_SpearGuard, kCue_ChainChomp, kCue_Medusa, kCue_Zora,
  kCue_Beamos, kCue_LaserEye, kCue_FourWayShooter, kCue_FireDebirando, kCue_Stalfos, kCue_BombGuard,
  kCue_StalfosKnight, kCue_Zol, kCue_Hoarder, kCue_Pirogusu, kCue_WalkingZora, kCue_Kyameron, kCue_Block,
  kCue_Armos, kCue_Stal, kCue_Rock, kCue_Boulder, kCue_Thief, kCue_SpikeBlock,
  kCue_CannonGuard, kCue_Ledge, kCue_Zirro, kCue_YellowStalfos, kCue_Pokey, kCue_Bush,
  kCue_FallingIce, kCue_Torch, kCue_Kodongo, kCue_Heart, kCue_Magic, kCue_Bombs, kCue_Arrows, kCue_Hinox,
  kCue_Moblin, kCue_KnifeGuard, kCue_GreenStalfos, kCue_Gibdo, kCue_Eyegore, kCue_Pengator, kCue_Freezor,
  kCue_Deadrock, kCue_StalfosHead, kCue_Poe, kCue_Octoballoon, kCue_Hover, kCue_Gibo, kCue_Snapdragon,
  kCue_Ropa, kCue_Tektite, kCue_Pikit, kCue_Toppo, kCue_MiniMoldorm, kCue_Sluggula, kCue_Rope, kCue_Popo,
  kCue_Crab, kCue_MiniHelmasaur, kCue_HardhatBeetle, kCue_Terrorpin, kCue_Geldman, kCue_Leever, kCue_Zoro,
  kCue_Babasu, kCue_Swamola, kCue_Buzzblob, kCue_Bari, kCue_Antifairy, kCue_AntifairyCircle, kCue_Spark,
  kCue_FireBar, kCue_FireSnake, kCue_Roller, kCue_BigSpike, kCue_LandMine,
  kCue_Arrival, kCue_Alert,
  kCue_TorchLit, kCue_TorchLit5 = kCue_TorchLit + 4,  // torches 1 to 5: as many as a room has, at most
  kCue_TorchOut, kCue_TorchOut5 = kCue_TorchOut + 4,
  kCue_RoomLit, kCue_RoomDark,
  kCue_LightOpen, kCue_LightWall, kCue_LightTorch, kCue_LightDoor, kCue_LightStairsUp, kCue_LightStairsDown,  // what the lamp shows (light.c)
  kCue_LightChest, kCue_LightPot, kCue_LightPickup, kCue_LightSwitch, kCue_LightPit,
  kCue_Count,
};

typedef struct CueSound {
  const float *samples;  // mono; NULL when the sound couldn't be made
  int count;
} CueSound;

// Reads the sounds from the files in sounds\. Call once. Returns how many of those files are missing.
int CueBank_Init(void);
void CueBank_Shutdown(void);
CueSound CueBank_Get(int cue);
const char *CueBank_Name(int cue);
