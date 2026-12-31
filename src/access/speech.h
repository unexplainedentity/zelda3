// Speech output through the Prism library. The only module that talks to Prism.
// All functions must be called from the main thread.
#pragma once
#include <stdbool.h>

enum {
  kSpeech_Queue = 0,      // speak after whatever is speaking now
  kSpeech_Interrupt = 1,  // stop current speech first
};

enum {
  kSpeechOutput_Both = 0,     // speech and braille, where the backend has braille
  kSpeechOutput_Speech = 1,   // speech only
  kSpeechOutput_Braille = 2,  // braille only; backends without braille still speak
};

typedef struct SpeechSettings {
  const char *backend;  // "auto" or a SpeechBackend name (kBackends in speech.c)
  int output;           // kSpeechOutput_*
  int rate;             // 0..100, or -1 to leave the voice's default (Windows voices only)
  int volume;           // 0..100, or -1 to leave the voice's default (Windows voices only)
  int pitch;            // 0..100, or -1 to leave the voice's default (Windows voices only)
  const char *voice;    // part of a voice's name, e.g. "Zira", or "" for the default (Windows voices only)
  bool log_to_file;     // append every spoken line to access_speech.log
} SpeechSettings;

bool Speech_Init(const SpeechSettings *settings);
// After Speech_Init: a short sentence to speak about a setting that could not be applied,
// such as a voice that was not found, or NULL when all is well.
const char *Speech_StartupProblem(void);
void Speech_Shutdown(void);
// Call once per main-loop pass: handles backend reselection after a screen reader starts or stops.
void Speech_Poll(void);
void Speech_Say(const char *utf8, int flags);
// How many times Speech_Say has spoken, to tell whether something else has spoken since.
int Speech_Count(void);
// Writes a non-spoken note (screen and mode changes) to the console and, with
// LogSpeech on, to access_speech.log as a line starting with "# ".
void Speech_LogNote(const char *text);
void Speech_RepeatLast(void);
void Speech_Stop(void);
// Name of the active backend as Prism reports it, or "none".
const char *Speech_BackendName(void);
// Developer tool (--access-speech-info): prints what each Windows backend supports, its
// current rate, volume and pitch, and its voices. Speaks nothing. Returns the exit code.
int Speech_PrintBackendInfo(void);
// Developer tool: after Speech_Init, prints the backend, voice, rate, volume and pitch in use.
void Speech_PrintCurrent(void);
