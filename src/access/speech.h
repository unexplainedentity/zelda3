// Speech output through the Prism library. The only module that talks to Prism.
// All functions must be called from the main thread.
#pragma once
#include <stdbool.h>

enum {
  kSpeech_Queue = 0,      // speak after whatever is speaking now
  kSpeech_Interrupt = 1,  // stop current speech first
};

typedef struct SpeechSettings {
  const char *backend;  // "auto", "nvda", "jaws", "onecore", "sapi", "narrator"
  int rate;             // 0..100, or -1 to leave the voice's default (Windows voices only)
  int volume;           // 0..100, or -1 to leave the voice's default (Windows voices only)
  bool log_to_file;     // append every spoken line to access_speech.log
} SpeechSettings;

bool Speech_Init(const SpeechSettings *settings);
void Speech_Shutdown(void);
// Call once per main-loop pass: handles backend reselection after a screen reader starts or stops.
void Speech_Poll(void);
void Speech_Say(const char *utf8, int flags);
// Writes a non-spoken note (screen and mode changes) to the console and, with
// LogSpeech on, to access_speech.log as a line starting with "# ".
void Speech_LogNote(const char *text);
void Speech_RepeatLast(void);
void Speech_Stop(void);
// Name of the active backend as Prism reports it, or "none".
const char *Speech_BackendName(void);
