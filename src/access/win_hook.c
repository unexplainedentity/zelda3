// Windows message hook and SDL event filter: see win_hook.h and docs/ARCHITECTURE.md
// ("Alt+F4, Alt and the key log").
//
// SDL calls the hook for every message the main thread takes from its queue, before
// TranslateMessage and DispatchMessage (WIN_PumpEvents, SDL 2.32 src/video/windows/
// SDL_windowsevents.c). Only key messages are looked at. Nothing here touches game memory.
#include <stdio.h>
#include <SDL.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "win_hook.h"
#include "speech.h"
#include "write_guard.h"

static bool s_log_keys;

// Bits of a key message's lParam.
#define KEY_EXTENDED (1 << 24)
#define KEY_ALT_HELD (1 << 29)    // context code: Alt was down (WM_SYSKEYDOWN, WM_SYSKEYUP)
#define KEY_WAS_DOWN (1 << 30)    // previous state: set on auto-repeat

static bool SdlSeesAlt(void) {
  const Uint8 *ks = SDL_GetKeyboardState(NULL);
  return ks[SDL_SCANCODE_LALT] || ks[SDL_SCANCODE_RALT];
}

// One note per press or release, for example
// "key down F4 (sys): vk 73, scan 3E; Alt held: message yes, Windows yes, SDL no; extra info 0".
// The hook runs before SDL handles the message, so "SDL" is SDL's key state at that moment,
// which is what SDL's own Alt+F4 test reads.
static void LogKey(unsigned int msg, Uint64 wparam, Sint64 lparam) {
  bool down = msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN;
  if (down && (lparam & KEY_WAS_DOWN))
    return;
  char name[32];
  if (!GetKeyNameTextA((LONG)lparam, name, sizeof(name)))
    snprintf(name, sizeof(name), "unnamed");
  char note[200];
  snprintf(note, sizeof(note),
           "key %s %s%s: vk %02X, scan %02X%s; Alt held: message %s, Windows %s, SDL %s; extra info %llX",
           down ? "down" : "up", name,
           (msg == WM_SYSKEYDOWN || msg == WM_SYSKEYUP) ? " (sys)" : "",
           (unsigned)wparam, (unsigned)((lparam >> 16) & 0xFF),
           (lparam & KEY_EXTENDED) ? " extended" : "",
           (lparam & KEY_ALT_HELD) ? "yes" : "no",
           (GetKeyState(VK_MENU) & 0x8000) ? "yes" : "no",
           SdlSeesAlt() ? "yes" : "no",
           (unsigned long long)GetMessageExtraInfo());
  Speech_LogNote(note);
}

static void SDLCALL Hook(void *userdata, void *hwnd, unsigned int msg, Uint64 wparam, Sint64 lparam) {
  (void)userdata;
  (void)hwnd;
  if (msg != WM_KEYDOWN && msg != WM_SYSKEYDOWN && msg != WM_KEYUP && msg != WM_SYSKEYUP)
    return;
  WriteGuard_Begin();
  if (s_log_keys)
    LogKey(msg, wparam, lparam);
  // Alt+F4. SDL closes the window only if its own key state has Alt down when F4 arrives,
  // and it doesn't pass the key on to Windows (WM_SYSKEYDOWN in WIN_WindowProc). With
  // Narrator running, Alt+F4 did nothing (docs/TESTING.md). Windows marks the F4 message
  // itself with whether Alt is held, so quit on that, as SDL would (same hint).
  if (msg == WM_SYSKEYDOWN && wparam == VK_F4 && (lparam & KEY_ALT_HELD) && !(lparam & KEY_WAS_DOWN) &&
      !SDL_GetHintBoolean(SDL_HINT_WINDOWS_NO_CLOSE_ON_ALT_F4, SDL_FALSE)) {
    Speech_LogNote(SdlSeesAlt() ? "Alt+F4: closing (SDL also saw Alt)"
                                : "Alt+F4: closing (SDL missed the Alt press)");
    SDL_Event quit = {.type = SDL_QUIT};
    SDL_PushEvent(&quit);
  }
  WriteGuard_End("WinHook");
}

// Alt on SDL's key events. When SDL misses the Alt press (under Narrator it always does),
// every key pressed with Alt reaches the game as the bare key: Alt+Enter as Enter, the
// Start button, instead of fullscreen. SDL passes each event through the event filter
// before queuing it, and the queued copy keeps any change (SDL_PushEvent, SDL 2.32
// src/events/SDL_events.c). So when Windows says Alt is held and the event lacks it, add
// Left Alt to the event's modifiers, which the game's key lookup reads (FindCmdForSdlKey,
// src/config.c). Key events come from the main thread, while it dispatches key messages.
static SDL_EventFilter s_prev_filter;
static void *s_prev_filter_data;

// The key log's note for a key event as the game will get it, for example
// "SDL key down Right Shift; modifiers: right Shift" or
// "SDL key down Return; modifiers: left Alt (Alt added: SDL missed it)".
static void LogSdlKey(const SDL_Event *e, bool alt_added) {
  static const struct { Uint16 bit; const char *name; } kMods[] = {
    {KMOD_LSHIFT, "left Shift"}, {KMOD_RSHIFT, "right Shift"}, {KMOD_LCTRL, "left Ctrl"},
    {KMOD_RCTRL, "right Ctrl"}, {KMOD_LALT, "left Alt"}, {KMOD_RALT, "right Alt"},
  };
  char mods[80] = "";
  size_t n = 0;
  for (size_t i = 0; i < sizeof(kMods) / sizeof(kMods[0]); i++) {
    if ((e->key.keysym.mod & kMods[i].bit) && n < sizeof(mods))
      n += snprintf(mods + n, sizeof(mods) - n, "%s%s", n ? ", " : "", kMods[i].name);
  }
  char note[160];
  snprintf(note, sizeof(note), "SDL key %s %s; modifiers: %s%s",
           e->type == SDL_KEYDOWN ? "down" : "up", SDL_GetScancodeName(e->key.keysym.scancode),
           n ? mods : "none", alt_added ? " (Alt added: SDL missed it)" : "");
  Speech_LogNote(note);
}

static int SDLCALL AddMissingAlt(void *userdata, SDL_Event *e) {
  (void)userdata;
  if (e->type == SDL_KEYDOWN || e->type == SDL_KEYUP) {
    bool add_alt = !(e->key.keysym.mod & KMOD_ALT) && (GetKeyState(VK_MENU) & 0x8000);
    if (add_alt || (s_log_keys && !e->key.repeat)) {
      WriteGuard_Begin();
      if (add_alt)
        e->key.keysym.mod |= KMOD_LALT;
      if (s_log_keys && !e->key.repeat)
        LogSdlKey(e, add_alt);
      WriteGuard_End("WinHook");
    }
  }
  return s_prev_filter ? s_prev_filter(s_prev_filter_data, e) : 1;
}

void WinHook_Init(bool log_keys) {
  s_log_keys = log_keys;
  SDL_SetWindowsMessageHook(Hook, NULL);
  SDL_GetEventFilter(&s_prev_filter, &s_prev_filter_data);
  SDL_SetEventFilter(AddMissingAlt, NULL);
  if (log_keys)
    Speech_LogNote("key log on: each key press and release that reaches the game window is noted");
}

void WinHook_Shutdown(void) {
  SDL_SetWindowsMessageHook(NULL, NULL);
  SDL_SetEventFilter(s_prev_filter, s_prev_filter_data);
}
