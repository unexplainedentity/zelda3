// For the programs that run the game's own code with no window, sound, speech or keys (written
// 2026-12-19). windowless.ps1 builds them: it links them with the objects of the last Release build
// and runs them in an output folder holding copies of zelda3_assets.dat and saves\ref, so the
// repo's saves are not touched. main_copy.c is a copy of src/main.c whose main() is renamed. Speech
// is collected in s_said instead of spoken. The program defines ModTick, the part of the mod to run
// after each frame, as Access_Tick does in the game.
#pragma once
#include "main_copy.c"
#include <direct.h>
#include "src/access/speech.h"
#include "src/sprite.h"

static char s_said[8192];
static int s_lines;                // how many lines have been said
static char s_latest[256];         // the last of them
bool Speech_Init(const SpeechSettings *s) { return true; }
const char *Speech_StartupProblem(void) { return NULL; }
void Speech_Shutdown(void) {}
void Speech_Poll(void) {}
void Speech_Say(const char *t, int f) { s_lines++; snprintf(s_latest, sizeof(s_latest), "%s", t); size_t n = strlen(s_said); snprintf(s_said + n, sizeof(s_said) - n, "%s%s", n ? " " : "", t); }
int Speech_Count(void) { return s_lines; }
void Speech_LogNote(const char *t) {}
void Speech_RepeatLast(void) {}
void Speech_Stop(void) {}
const char *Speech_BackendName(void) { return "none"; }
int Speech_PrintBackendInfo(void) { return 0; }
void Speech_PrintCurrent(void) {}

enum { kUp = 1 << 4, kDown = 1 << 5, kLeft = 1 << 6, kRight = 1 << 7, kA = 1 << 8, kY = 1 << 1 };
static void ModTick(void);
static void Run(int input, int frames) { while (frames-- > 0) { ZeldaRunFrame(input); ModTick(); } }
static void Load(int slot) { SaveLoadSlot(kSaveLoad_Load, slot); Run(0, 1); s_said[0] = 0; }

static void StartGame(void) {
  setvbuf(stdout, NULL, _IONBF, 0);
  g_audio_mutex = SDL_CreateMutex();
  LoadAssets();
  ZeldaInitialize();
  ZeldaSetLanguage(NULL);
  Run(0, 60);
}
