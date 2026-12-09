// Windows message hook and SDL event filter: make Alt+F4 close the game, and Alt combinations
// such as Alt+Enter work, under Narrator, whose Alt press SDL never registers. Also writes the
// optional key log (LogKeys). See docs/ARCHITECTURE.md ("Alt+F4, Alt and the key log").
// Reads key messages and changes only SDL key events; never touches game memory.
#pragma once
#include <stdbool.h>

// Call once from Access_Init, before the main loop. log_keys writes a note for each key
// press and release that reaches the game window.
void WinHook_Init(bool log_keys);
void WinHook_Shutdown(void);
