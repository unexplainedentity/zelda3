// The dungeon map: module 0x0E, submodule 3. A cursor moves over the rooms drawn on it and each is
// spoken. See docs/UI_SCREENS.md, "Maps and flute", and docs/SPEECH_RULES.md, "Dungeon map".
// Reads game memory only; never writes it.
#pragma once
#include <stdbool.h>

enum {  // MapDetail: how much is said about a room
  kMapDetail_Full,
  kMapDetail_Standard,
  kMapDetail_Brief,
};

enum {  // MapPosition: how a place on the floor is said
  kMapPosition_Words,     // "Upper, center."
  kMapPosition_Grid,      // "Row 2, column 3."
  kMapPosition_Distance,  // "1 north of you."
};

enum {  // MapMarks: how the map's symbols are named
  kMapMarks_Meaning,  // "Boss", "Big chest", "Stairs", "Entrance"
  kMapMarks_Drawn,    // "Skull", "Red mark", "Yellow mark", "Yellow arrow"
};

// Whether the map is up and taking input.
bool DungeonMap_IsOpen(void);
// Called every frame while the map is open; entered is true on its first frame.
void DungeonMap_Tick(bool entered);

// Mod commands. They do nothing unless the map is open.
void DungeonMap_Describe(void);          // the cursor's room in full
void DungeonMap_Overview(void);          // the floors, and what the two floors shown have
void DungeonMap_ChangeFloor(int delta);  // 1 = a floor up, -1 = a floor down

// Called before each game frame with the buttons held (the bits of g_input1_state, src/main.c).
// While the map is up, the directions move the mod's cursor and L and R change floors, so they are
// taken out of what the game gets, and Up or Down is put in when the view has to scroll.
int DungeonMap_FilterInput(int inputs);
