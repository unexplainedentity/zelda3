// Write guard: checks hard rule 1 (the mod never writes game memory) while the game runs.
// Every mod entry point is bracketed by WriteGuard_Begin/End. Begin copies the guarded game
// state into mod-owned buffers; End compares and reports any byte that changed.
// See docs/ARCHITECTURE.md ("Write guard") and docs/TESTING.md ("Write guard").
#pragma once
#include <stdbool.h>

// Sets the guard up when enabled (allocates its copies once). Call once, after the game's
// memory exists and before the first WriteGuard_Begin. Returns whether the guard is on.
bool WriteGuard_Init(bool enabled);
bool WriteGuard_IsOn(void);

// Bracket each mod entry point. Nested pairs check only at the outermost End.
// where names the entry point in reports, for example "Access_Tick".
void WriteGuard_Begin(void);
void WriteGuard_End(const char *where);

// Logs the totals and frees the copies. Call before Speech_Shutdown so the log is still open.
void WriteGuard_Shutdown(void);

// Developer self-test (--access-test-write-guard). Exercises the detection and reporting on
// mod-owned buffers only; never touches game memory. Returns the process exit code.
int WriteGuard_SelfTest(void);
