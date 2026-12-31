// Speech output through Prism (https://github.com/ethindp/prism, MPL-2.0).
// See docs/ARCHITECTURE.md ("Speech") and docs/SPEECH_RULES.md.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <tlhelp32.h>
#include <prism.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "speech.h"

static PrismContext *g_ctx;
static PrismBackend *g_backend;
static PrismBackendId g_wanted_id;   // 0 = automatic
static bool g_on_narrator;           // the backend in use is Prism's UIA backend, Narrator
static uint64_t g_features;
static SpeechSettings g_settings;
static char g_backend_wanted[16];
static char g_voice_wanted[64];
static bool g_backend_unknown;       // SpeechBackend named nothing we know
static bool g_have_wanted;           // the backend in use is the one SpeechBackend names
static char g_problem[256];          // spoken once after start-up, see Speech_StartupProblem
static FILE *g_log;
static char g_last[4096];
static volatile LONG g_reselect;     // set by Prism's availability thread

static void PRISM_CALL OnAvailabilityChanged(void *userdata, PrismBackendId id, const char *name, bool available) {
  (void)userdata, (void)id, (void)name, (void)available;
  InterlockedExchange(&g_reselect, 1);
}

// ---------------------------------------------------------------------------
// Narrator watch. Prism never chooses Narrator by itself (its UIA backend is marked
// PRISM_BACKEND_REQUIRES_EXPLICIT_SELECTION), and nothing tells it when Narrator starts or stops:
// the UIA backend just goes quiet. So with SpeechBackend auto or narrator, a thread looks for
// Narrator.exe once a second and, when that changes, asks the main thread to choose again, as
// Prism's availability thread does. It never speaks (hard rule 3). docs/ARCHITECTURE.md, "Speech".

static volatile LONG g_narrator_running;  // written by the watch thread, read by the main thread
static HANDLE g_watch_thread, g_watch_stop;

static bool NarratorProcessRunning(void) {
  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (snap == INVALID_HANDLE_VALUE)
    return false;
  PROCESSENTRY32W pe;
  pe.dwSize = sizeof(pe);
  bool found = false;
  for (BOOL ok = Process32FirstW(snap, &pe); ok && !found; ok = Process32NextW(snap, &pe))
    found = _wcsicmp(pe.szExeFile, L"Narrator.exe") == 0;
  CloseHandle(snap);
  return found;
}

static DWORD WINAPI NarratorWatch(LPVOID param) {
  (void)param;
  while (WaitForSingleObject(g_watch_stop, 1000) == WAIT_TIMEOUT) {
    LONG now = NarratorProcessRunning();
    if (InterlockedExchange(&g_narrator_running, now) != now)
      InterlockedExchange(&g_reselect, 1);
  }
  return 0;
}

static void StartNarratorWatch(void) {
  InterlockedExchange(&g_narrator_running, NarratorProcessRunning());
  g_watch_stop = CreateEventW(NULL, TRUE, FALSE, NULL);
  if (g_watch_stop)
    g_watch_thread = CreateThread(NULL, 0, NarratorWatch, NULL, 0, NULL);
  if (!g_watch_thread)
    Speech_LogNote("Narrator watch did not start: Narrator starting or stopping mid-game won't be noticed");
}

static void StopNarratorWatch(void) {
  if (g_watch_thread) {
    SetEvent(g_watch_stop);
    WaitForSingleObject(g_watch_thread, INFINITE);
    CloseHandle(g_watch_thread);
    g_watch_thread = NULL;
  }
  if (g_watch_stop) {
    CloseHandle(g_watch_stop);
    g_watch_stop = NULL;
  }
}

static bool NarratorRunning(void) { return InterlockedCompareExchange(&g_narrator_running, 0, 0) != 0; }

// SpeechBackend values (besides "auto"), in the order --access-speech-info lists them.
static const struct { const char *setting; PrismBackendId id; } kBackends[] = {
  {"nvda", PRISM_BACKEND_NVDA},
  {"jaws", PRISM_BACKEND_JAWS},
  {"narrator", PRISM_BACKEND_UIA},
  {"zdsr", PRISM_BACKEND_ZDSR},
  {"zoomtext", PRISM_BACKEND_ZOOM_TEXT},
  {"systemaccess", PRISM_BACKEND_SYSTEM_ACCESS},
  {"pctalker", PRISM_BACKEND_PC_TALKER},
  {"sensereader", PRISM_BACKEND_SENSE_READER},
  {"boypcreader", PRISM_BACKEND_BOY_PC_READER},
  {"windoweyes", PRISM_BACKEND_WINDOW_EYES},
  {"onecore", PRISM_BACKEND_ONE_CORE},
  {"sapi", PRISM_BACKEND_SAPI},
  {"clipboard", PRISM_BACKEND_CLIPBOARD},
  {"none", PRISM_BACKEND_NO_SPEECH},
};

static PrismBackendId BackendIdFromName(const char *name) {
  if (!name || !_stricmp(name, "auto")) return 0;
  if (!_stricmp(name, "uia")) return PRISM_BACKEND_UIA;  // older name for narrator
  for (size_t i = 0; i < sizeof(kBackends) / sizeof(kBackends[0]); i++) {
    if (!_stricmp(name, kBackends[i].setting))
      return kBackends[i].id;
  }
  g_backend_unknown = true;
  return 0;
}

// Prism feature flags as words, for the speech log and --access-speech-info.
static const struct { uint64_t flag; const char *name; } kFeatures[] = {
  {PRISM_BACKEND_IS_SCREEN_READER, "screen reader"},
  {PRISM_BACKEND_IS_SPEECH_ENGINE, "speech engine"},
  {PRISM_BACKEND_REQUIRES_EXPLICIT_SELECTION, "only when chosen"},
  {PRISM_BACKEND_SUPPORTS_SPEAK, "speak"},
  {PRISM_BACKEND_SUPPORTS_BRAILLE, "braille"},
  {PRISM_BACKEND_SUPPORTS_OUTPUT, "output"},
  {PRISM_BACKEND_SUPPORTS_STOP, "stop"},
  {PRISM_BACKEND_SUPPORTS_IS_SPEAKING, "is-speaking"},
  {PRISM_BACKEND_SUPPORTS_PAUSE, "pause"},
  {PRISM_BACKEND_SUPPORTS_SET_RATE, "set rate"},
  {PRISM_BACKEND_SUPPORTS_SET_VOLUME, "set volume"},
  {PRISM_BACKEND_SUPPORTS_SET_PITCH, "set pitch"},
  {PRISM_BACKEND_SUPPORTS_COUNT_VOICES, "list voices"},
  {PRISM_BACKEND_SUPPORTS_SET_VOICE, "choose voice"},
  {PRISM_BACKEND_SUPPORTS_SPEAK_SSML, "SSML"},
};

// Writes the features in f as words, separated by commas.
static void FeatureWords(uint64_t f, char *out, size_t cap) {
  size_t len = 0;
  out[0] = 0;
  for (size_t k = 0; k < sizeof(kFeatures) / sizeof(kFeatures[0]) && len < cap; k++) {
    if (f & kFeatures[k].flag)
      len += snprintf(out + len, cap - len, "%s%s", len ? ", " : "", kFeatures[k].name);
  }
}

// Adds a sentence to what start-up says after the ready message, and logs it as a note.
static void AddProblem(const char *fmt, ...) {
  size_t len = strlen(g_problem);
  if (len + 2 >= sizeof(g_problem))
    return;
  if (len)
    g_problem[len++] = ' ';
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(g_problem + len, sizeof(g_problem) - len, fmt, ap);
  va_end(ap);
  Speech_LogNote(g_problem + len);
}

// Case-insensitive (ASCII) test: does name contain part?
static bool NameContains(const char *name, const char *part) {
  size_t n = strlen(part);
  for (; *name; name++) {
    if (!_strnicmp(name, part, n))
      return true;
  }
  return false;
}

// SpeechVoice: the first voice whose name contains the setting, e.g. "Zira".
static void SelectVoice(void) {
  const uint64_t need = PRISM_BACKEND_SUPPORTS_COUNT_VOICES | PRISM_BACKEND_SUPPORTS_GET_VOICE_NAME |
                        PRISM_BACKEND_SUPPORTS_SET_VOICE;
  char msg[512];
  if ((g_features & need) != need) {
    snprintf(msg, sizeof(msg), "SpeechVoice ignored: %s can't change voice", prism_backend_name(g_backend));
    Speech_LogNote(msg);
    return;
  }
  size_t count = 0;
  if (prism_backend_count_voices(g_backend, &count) != PRISM_OK)
    count = 0;
  int len = snprintf(msg, sizeof(msg), "SpeechVoice '%s' not found in %s. Its voices:", g_voice_wanted,
                     prism_backend_name(g_backend));
  for (size_t i = 0; i < count; i++) {
    const char *name = NULL;
    if (prism_backend_get_voice_name(g_backend, i, &name) != PRISM_OK || !name)
      continue;
    if (NameContains(name, g_voice_wanted)) {
      PrismError err = prism_backend_set_voice(g_backend, i);
      if (err == PRISM_OK) {
        snprintf(msg, sizeof(msg), "voice: %s", name);
      } else {
        snprintf(msg, sizeof(msg), "SpeechVoice: %s could not be chosen (%s)", name, prism_error_string(err));
      }
      Speech_LogNote(msg);
      if (err != PRISM_OK)
        AddProblem("Voice %s could not be chosen, using the default voice.", g_voice_wanted);
      return;
    }
    if (len > 0 && (size_t)len < sizeof(msg))
      len += snprintf(msg + len, sizeof(msg) - len, "%s %s", i ? ";" : "", name);
  }
  Speech_LogNote(msg);
  AddProblem("Voice %s not found, using the default voice.", g_voice_wanted);
}

static void ReportLevelError(const char *setting, PrismError err) {
  if (err == PRISM_OK)
    return;
  char msg[128];
  snprintf(msg, sizeof(msg), "%s could not be applied: %s", setting, prism_error_string(err));
  Speech_LogNote(msg);
}

static void ApplyVoiceSettings(void) {
  // Only the Windows voices. Never a screen reader's own settings, and not clipboard or none.
  if (!(g_features & PRISM_BACKEND_IS_SPEECH_ENGINE))
    return;
  // Voice first: a new voice could come with its own rate and pitch.
  if (g_voice_wanted[0])
    SelectVoice();
  if (g_settings.rate >= 0 && (g_features & PRISM_BACKEND_SUPPORTS_SET_RATE))
    ReportLevelError("SpeechRate", prism_backend_set_rate(g_backend, g_settings.rate / 100.0f));
  if (g_settings.volume >= 0 && (g_features & PRISM_BACKEND_SUPPORTS_SET_VOLUME))
    ReportLevelError("SpeechVolume", prism_backend_set_volume(g_backend, g_settings.volume / 100.0f));
  if (g_settings.pitch >= 0 && (g_features & PRISM_BACKEND_SUPPORTS_SET_PITCH))
    ReportLevelError("SpeechPitch", prism_backend_set_pitch(g_backend, g_settings.pitch / 100.0f));
}

// SpeechBackend auto: a running screen reader Prism finds (NVDA, JAWS and so on), else Narrator if
// it is running (owner, 2026-12-10), else Prism's choice of Windows voice (OneCore, then SAPI).
static PrismBackend *AutoBackend(void) {
  PrismBackend *best = prism_registry_create_best(g_ctx);
  if (best && (prism_backend_get_features(best) & PRISM_BACKEND_IS_SCREEN_READER))
    return best;
  if (NarratorRunning()) {
    PrismBackend *n = prism_registry_create(g_ctx, PRISM_BACKEND_UIA);
    if (n && prism_backend_initialize(n) == PRISM_OK) {
      if (best)
        prism_backend_free(best);
      g_on_narrator = true;
      return n;
    }
    if (n)
      prism_backend_free(n);
    Speech_LogNote("Narrator is running, but Prism's UIA backend did not start");
  }
  return best;
}

static void SelectBackend(void) {
  if (g_backend) {
    prism_backend_free(g_backend);
    g_backend = NULL;
  }
  g_features = 0;
  g_have_wanted = false;
  g_on_narrator = false;
  g_problem[0] = 0;
  if (!g_ctx)
    return;
  if (g_backend_unknown)
    AddProblem("Unknown speech backend %s.", g_backend_wanted);
  if (g_wanted_id == PRISM_BACKEND_UIA && !NarratorRunning()) {
    // Prism's UIA backend starts without Narrator, but then nothing hears it. Use auto until
    // Narrator starts; the Narrator watch then chooses again.
    AddProblem("Narrator is not running.");
  } else if (g_wanted_id != 0) {
    PrismBackend *b = prism_registry_create(g_ctx, g_wanted_id);
    if (!b) {
      AddProblem("Speech backend %s is not in this build.", g_backend_wanted);
    } else {
      PrismError err = prism_backend_initialize(b);
      if (err == PRISM_OK) {
        g_backend = b;
        g_have_wanted = true;
        g_on_narrator = g_wanted_id == PRISM_BACKEND_UIA;
      } else {
        // Logged with the reason; spoken as a short sentence.
        char msg[128];
        snprintf(msg, sizeof(msg), "speech backend %s did not start: %s", g_backend_wanted, prism_error_string(err));
        Speech_LogNote(msg);
        AddProblem("%s is not available.", prism_backend_name(b));
        prism_backend_free(b);
      }
    }
  }
  if (!g_backend)
    g_backend = AutoBackend();
  if (g_backend) {
    g_features = prism_backend_get_features(g_backend);  // cached: probing is slow
    char words[256], note[320];
    FeatureWords(g_features, words, sizeof(words));
    snprintf(note, sizeof(note), "speech backend: %s%s; supports: %s", Speech_BackendName(),
             g_on_narrator ? " (Prism's UIA)" : "", words);
    Speech_LogNote(note);
    ApplyVoiceSettings();
    if (g_settings.output == kSpeechOutput_Braille && !(g_features & PRISM_BACKEND_SUPPORTS_BRAILLE))
      AddProblem("Braille is not available with %s, using speech.", prism_backend_name(g_backend));
  } else {
    fprintf(stderr, "[access] No speech backend available\n");
  }
}

bool Speech_Init(const SpeechSettings *settings) {
  g_settings = *settings;
  snprintf(g_backend_wanted, sizeof(g_backend_wanted), "%s", settings->backend ? settings->backend : "auto");
  g_settings.backend = g_backend_wanted;
  snprintf(g_voice_wanted, sizeof(g_voice_wanted), "%s", settings->voice ? settings->voice : "");
  g_settings.voice = g_voice_wanted;
  g_wanted_id = BackendIdFromName(g_backend_wanted);

  PrismConfig cfg = prism_config_init();
  cfg.availability_callback = OnAvailabilityChanged;
  g_ctx = prism_init(&cfg);
  if (!g_ctx) {
    fprintf(stderr, "[access] Prism failed to initialise; no speech\n");
    return false;
  }
  if (g_settings.log_to_file) {
    g_log = fopen("access_speech.log", "a");
    if (g_log) {
      time_t now = time(NULL);
      fprintf(g_log, "\n--- session %s", ctime(&now));
    }
  }
  StartNarratorWatch();
  SelectBackend();
  InterlockedExchange(&g_reselect, 0);
  return g_backend != NULL;
}

const char *Speech_StartupProblem(void) {
  return g_problem[0] ? g_problem : NULL;
}

void Speech_Shutdown(void) {
  StopNarratorWatch();
  if (g_backend) {
    prism_backend_free(g_backend);
    g_backend = NULL;
  }
  if (g_ctx) {
    prism_shutdown(g_ctx);
    g_ctx = NULL;
  }
  if (g_log) {
    fclose(g_log);
    g_log = NULL;
  }
}

void Speech_Poll(void) {
  if (InterlockedExchange(&g_reselect, 0)) {
    // A screen reader started or stopped. Choose again unless the backend the user asked
    // for is already in use: with auto, when nothing works, or while on a fallback
    // (for example the chosen screen reader was started after the game). Also on Narrator,
    // which goes quiet without an error when Narrator stops.
    if (g_wanted_id == 0 || !g_backend || !g_have_wanted || g_on_narrator)
      SelectBackend();
  }
}

// SpeechOutput: both (speech and braille), speech only, or braille only. A backend without
// braille always speaks.
static PrismError Output(const char *text, bool interrupt) {
  if (!g_backend)
    return PRISM_ERROR_NOT_INITIALIZED;
  if (g_settings.output == kSpeechOutput_Braille && (g_features & PRISM_BACKEND_SUPPORTS_BRAILLE))
    return prism_backend_braille(g_backend, text);
  if (g_settings.output == kSpeechOutput_Speech && (g_features & PRISM_BACKEND_SUPPORTS_SPEAK))
    return prism_backend_speak(g_backend, text, interrupt);
  return prism_backend_output(g_backend, text, interrupt);
}

static const char *OutputDescription(void) {
  if (!g_backend)
    return "nothing";
  if (!(g_features & (PRISM_BACKEND_IS_SCREEN_READER | PRISM_BACKEND_IS_SPEECH_ENGINE)))
    return "text only, to the backend (clipboard or none)";
  bool braille = (g_features & PRISM_BACKEND_SUPPORTS_BRAILLE) != 0;
  if (g_settings.output == kSpeechOutput_Braille && braille)
    return "braille only";
  if (g_settings.output == kSpeechOutput_Speech && (g_features & PRISM_BACKEND_SUPPORTS_SPEAK))
    return "speech only";
  return braille ? "speech and braille" : "speech (no braille with this backend)";
}

// One timestamped line in access_speech.log, e.g. "14:03:27  Slot 1, empty".
static void WriteLog(const char *prefix, const char *text) {
  if (!g_log)
    return;
  time_t now = time(NULL);
  struct tm tmv;
  localtime_s(&tmv, &now);
  fprintf(g_log, "%02d:%02d:%02d  %s%s\n", tmv.tm_hour, tmv.tm_min, tmv.tm_sec, prefix, text);
  fflush(g_log);
}

void Speech_LogNote(const char *text) {
  printf("[access] %s\n", text);
  fflush(stdout);
  WriteLog("# ", text);
}

static int g_say_count;
int Speech_Count(void) { return g_say_count; }

void Speech_Say(const char *utf8, int flags) {
  if (!utf8 || !utf8[0])
    return;
  g_say_count++;
  bool interrupt = (flags & kSpeech_Interrupt) != 0;
  printf("[speech]%s %s\n", interrupt ? "" : " (queued)", utf8);
  fflush(stdout);
  WriteLog("", utf8);
  if (utf8 != g_last)
    snprintf(g_last, sizeof(g_last), "%s", utf8);
  PrismError err = Output(utf8, interrupt);
  if (err == PRISM_ERROR_BACKEND_NOT_AVAILABLE || err == PRISM_ERROR_NOT_INITIALIZED) {
    // The screen reader probably exited or restarted: choose again and retry once.
    SelectBackend();
    err = Output(utf8, interrupt);
  }
  if (err != PRISM_OK && g_backend)
    fprintf(stderr, "[access] Speech failed: %s\n", prism_error_string(err));
}

void Speech_RepeatLast(void) {
  if (g_last[0])
    Speech_Say(g_last, kSpeech_Interrupt);
}

void Speech_Stop(void) {
  // Narrator (Prism's UIA backend): Prism stops by raising an empty notification
  // (source/backends/uia.cpp, StopCommand), which Narrator announces as "Prism speech,
  // custom". Ctrl, the default stop key, already silences Narrator, so do nothing.
  if (g_on_narrator)
    return;
  if (g_backend && (g_features & PRISM_BACKEND_SUPPORTS_STOP))
    prism_backend_stop(g_backend);
}

// Prism calls Narrator's backend "UIA"; players know it as Narrator, the SpeechBackend name.
const char *Speech_BackendName(void) {
  return g_on_narrator ? "Narrator" : g_backend ? prism_backend_name(g_backend) : "none";
}

// Developer tool (--access-speech-info): what each Windows backend offers. Prints only; speaks nothing.
enum { kLevel_Rate, kLevel_Volume, kLevel_Pitch };

static void PrintLevel(PrismBackend *b, uint64_t f, int which) {
  static const uint64_t kGetFlag[] = {PRISM_BACKEND_SUPPORTS_GET_RATE, PRISM_BACKEND_SUPPORTS_GET_VOLUME,
                                      PRISM_BACKEND_SUPPORTS_GET_PITCH};
  static const char *const kWhat[] = {"rate", "volume", "pitch"};
  if (!(f & kGetFlag[which]))
    return;
  const char *what = kWhat[which];
  float v = 0;
  PrismError err = which == kLevel_Rate ? prism_backend_get_rate(b, &v)
                 : which == kLevel_Volume ? prism_backend_get_volume(b, &v)
                 : prism_backend_get_pitch(b, &v);
  if (err == PRISM_OK)
    printf("  Current %s: %.2f, which is %d on the 0 to 100 scale\n", what, v, (int)(v * 100.0f + 0.5f));
  else
    printf("  Current %s: unreadable (%s)\n", what, prism_error_string(err));
}

int Speech_PrintBackendInfo(void) {
  PrismConfig cfg = prism_config_init();
  PrismContext *ctx = prism_init(&cfg);
  if (!ctx) {
    printf("Prism failed to initialise\n");
    return 1;
  }
  PrismBackend *best = prism_registry_create_best(ctx);
  bool reader = best && (prism_backend_get_features(best) & PRISM_BACKEND_IS_SCREEN_READER);
  bool narrator = NarratorProcessRunning();
  printf("Automatic choice (SpeechBackend = auto): %s\n",
         !reader && narrator ? "Narrator" : best ? prism_backend_name(best) : "none");
  printf("  Narrator is %srunning. Auto uses it when it runs and no other screen reader does.\n",
         narrator ? "" : "not ");
  if (best)
    prism_backend_free(best);

  for (size_t i = 0; i < sizeof(kBackends) / sizeof(kBackends[0]); i++) {
    printf("\nSpeechBackend = %s\n", kBackends[i].setting);
    PrismBackend *b = prism_registry_create(ctx, kBackends[i].id);
    if (!b) {
      printf("  Not available in this Prism build\n");
      continue;
    }
    printf("  Prism name: %s\n", prism_backend_name(b));
    PrismError err = prism_backend_initialize(b);
    if (err != PRISM_OK) {
      printf("  Does not start: %s\n", prism_error_string(err));
      prism_backend_free(b);
      continue;
    }
    uint64_t f = prism_backend_get_features(b);
    char words[256];
    FeatureWords(f, words, sizeof(words));
    printf("  Supports: %s\n", words);
    PrintLevel(b, f, kLevel_Rate);
    PrintLevel(b, f, kLevel_Volume);
    PrintLevel(b, f, kLevel_Pitch);
    size_t count = 0;
    if ((f & PRISM_BACKEND_SUPPORTS_COUNT_VOICES) && prism_backend_count_voices(b, &count) == PRISM_OK) {
      size_t current = (size_t)-1;
      if (f & PRISM_BACKEND_SUPPORTS_GET_VOICE)
        (void)prism_backend_get_voice(b, &current);
      printf("  Voices: %zu\n", count);
      for (size_t v = 0; v < count; v++) {
        const char *name = NULL, *lang = NULL;
        if (!(f & PRISM_BACKEND_SUPPORTS_GET_VOICE_NAME) || prism_backend_get_voice_name(b, v, &name) != PRISM_OK)
          name = "(no name)";
        if (!(f & PRISM_BACKEND_SUPPORTS_GET_VOICE_LANGUAGE) || prism_backend_get_voice_language(b, v, &lang) != PRISM_OK)
          lang = "?";
        printf("    %zu. %s, %s%s\n", v + 1, name, lang, v == current ? " (current)" : "");
      }
    }
    prism_backend_free(b);
  }
  prism_shutdown(ctx);
  return 0;
}

void Speech_PrintCurrent(void) {
  if (!g_backend) {
    printf("  No speech backend\n");
    return;
  }
  printf("  Backend: %s\n", prism_backend_name(g_backend));
  size_t current;
  const char *name = NULL;
  if ((g_features & PRISM_BACKEND_SUPPORTS_GET_VOICE) && (g_features & PRISM_BACKEND_SUPPORTS_GET_VOICE_NAME) &&
      prism_backend_get_voice(g_backend, &current) == PRISM_OK &&
      prism_backend_get_voice_name(g_backend, current, &name) == PRISM_OK && name)
    printf("  Voice: %s\n", name);
  PrintLevel(g_backend, g_features, kLevel_Rate);
  PrintLevel(g_backend, g_features, kLevel_Volume);
  PrintLevel(g_backend, g_features, kLevel_Pitch);
  printf("  Output: %s\n", OutputDescription());
  printf("  Spoken at start-up after the ready message: %s\n", g_problem[0] ? g_problem : "(nothing)");
}
