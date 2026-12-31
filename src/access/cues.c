// Accessibility mod: the mixer for the mod's own sounds. They come from cue_bank.c; which play, and when, from
// pathfinder.c and bump.c. It has its own SDL device, so it never touches the game's sound, its lock or
// its memory (docs/AUDIO.md, section 8). SDL calls Mixed() on its own thread; everything that thread
// shares with the game's is changed under SDL's lock for the device.
#define _USE_MATH_DEFINES
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <SDL.h>
#include "cues.h"
#include "speech.h"
#include "../types.h"

enum { kVoices = 24 };

typedef struct Voice {
  CueSound sound;  // samples NULL: free
  double at, step;
  float left, right;
} Voice;

static Voice s_voices[kVoices];
static SDL_AudioDeviceID s_device;
static int s_rate = kCueMixRate;
static float s_volumes[kCue_Count];
static bool s_ready;

void Cues_Mix(float *out, int frames) {
  memset(out, 0, frames * 2 * sizeof(float));
  for (Voice *v = s_voices; v != s_voices + kVoices; v++) {
    for (int i = 0; v->sound.samples && i < frames; i++) {
      int k = (int)v->at;
      if (k + 1 >= v->sound.count) {
        v->sound.samples = NULL;
        break;
      }
      const float *s = v->sound.samples + k;
      float x = s[0] + (s[1] - s[0]) * (float)(v->at - k);
      out[i * 2] += x * v->left;
      out[i * 2 + 1] += x * v->right;
      v->at += v->step;
    }
  }
  for (int i = 0; i < frames * 2; i++)
    out[i] = out[i] > 1 ? 1 : out[i] < -1 ? -1 : out[i];
}

static void SDLCALL Mixed(void *user, Uint8 *stream, int bytes) {
  Cues_Mix((float *)stream, bytes / (2 * sizeof(float)));
}

void Cues_Init(void) {
  int missing = CueBank_Init();
  for (int i = 0; i < kCue_Count; i++) s_volumes[i] = 1;
  s_ready = true;
  if (missing) {
    char note[80];
    snprintf(note, sizeof(note), "mod sounds: %d files missing from the sounds folder", missing);
    Speech_LogNote(note);
  }
}

bool Cues_OpenDevice(void) {
  SDL_AudioSpec want = {0}, have;
  want.freq = kCueMixRate;
  want.format = AUDIO_F32SYS;
  want.channels = 2;
  want.samples = 512;  // about 10 ms
  want.callback = Mixed;
  s_device = SDL_OpenAudioDevice(NULL, 0, &want, &have, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
  char note[160];
  if (!s_device) {
    snprintf(note, sizeof(note), "mod sounds: no sound device (%s)", SDL_GetError());
    Speech_LogNote(note);
    return false;
  }
  s_rate = have.freq;
  SDL_PauseAudioDevice(s_device, 0);
  snprintf(note, sizeof(note), "mod sounds: device open, %d Hz, %d frames at a time", have.freq, have.samples);
  Speech_LogNote(note);
  return true;
}

void Cues_Shutdown(void) {
  if (s_device) SDL_CloseAudioDevice(s_device);  // waits for Mixed to return
  s_device = 0;
  s_ready = false;
  memset(s_voices, 0, sizeof(s_voices));
  CueBank_Shutdown();
}

bool Cues_Ready(void) { return s_ready; }

void Cues_SetVolume(int cue, int volume) { s_volumes[cue] = volume / 50.0f; }

void Cues_Play(int cue, float side, float pitch, float loudness) {
  CueSound sound = CueBank_Get(cue);
  if (!s_ready || !sound.samples)
    return;
  float gain = s_volumes[cue] * powf(10, loudness / 20);
  double angle = (side + 1) * M_PI / 4;  // the same power wherever it is
  if (s_device) SDL_LockAudioDevice(s_device);
  Voice *v = s_voices;  // a free one, or the one nearest its end
  for (Voice *o = s_voices; o != s_voices + kVoices && v->sound.samples; o++)
    if (!o->sound.samples || o->sound.count - o->at < v->sound.count - v->at) v = o;
  v->sound = sound;
  v->at = 0;
  v->step = pow(2, pitch / 12) * kCueRate / s_rate;
  v->left = gain * (float)cos(angle);
  v->right = gain * (float)sin(angle);
  if (s_device) SDL_UnlockAudioDevice(s_device);
}
