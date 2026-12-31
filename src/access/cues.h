// Plays the mod's own sounds through the mod's own sound device (docs/AUDIO.md, section 8).
#pragma once
#include <stdbool.h>
#include "cue_bank.h"

// Reads the sounds. Nothing is heard until Cues_OpenDevice.
void Cues_Init(void);
// Opens a device of the mod's own, so that cues never touch the game's sound. Returns false, with a
// note in the log, if there is none; the game goes on without cues.
bool Cues_OpenDevice(void);
void Cues_Shutdown(void);
bool Cues_Ready(void);  // Cues_Init has run

// How loud one sound is, 0 to 100: at 50, as at the start, it plays as made, at 100 twice as strong.
void Cues_SetVolume(int cue, int volume);

// Starts a sound. side: -1 left to 1 right. pitch in semitones. loudness in dB, 0 or below.
void Cues_Play(int cue, float side, float pitch, float loudness);

// Mixes what is playing into frames of stereo, at kCueMixRate unless a device chose another rate.
// The device calls this; the tests call it with no device.
enum { kCueMixRate = 48000 };
void Cues_Mix(float *out, int frames);
