// Speech output through Prism (https://github.com/ethindp/prism, MPL-2.0).
// See docs/ARCHITECTURE.md ("Speech") and docs/SPEECH_RULES.md.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <prism.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "speech.h"

static PrismContext *g_ctx;
static PrismBackend *g_backend;
static PrismBackendId g_wanted_id;   // 0 = automatic
static uint64_t g_features;
static SpeechSettings g_settings;
static char g_backend_wanted[16];
static FILE *g_log;
static char g_last[4096];
static volatile LONG g_reselect;     // set by Prism's availability thread

static void PRISM_CALL OnAvailabilityChanged(void *userdata, PrismBackendId id, const char *name, bool available) {
  (void)userdata, (void)id, (void)name, (void)available;
  InterlockedExchange(&g_reselect, 1);
}

static PrismBackendId BackendIdFromName(const char *name) {
  if (!name || !_stricmp(name, "auto")) return 0;
  if (!_stricmp(name, "nvda")) return PRISM_BACKEND_NVDA;
  if (!_stricmp(name, "jaws")) return PRISM_BACKEND_JAWS;
  if (!_stricmp(name, "onecore")) return PRISM_BACKEND_ONE_CORE;
  if (!_stricmp(name, "sapi")) return PRISM_BACKEND_SAPI;
  if (!_stricmp(name, "narrator") || !_stricmp(name, "uia")) return PRISM_BACKEND_UIA;
  fprintf(stderr, "[access] Unknown SpeechBackend '%s', using auto\n", name);
  return 0;
}

static void ApplyVoiceSettings(void) {
  // Never change a screen reader's own settings; only the Windows voices.
  if (g_features & PRISM_BACKEND_IS_SCREEN_READER)
    return;
  if (g_settings.rate >= 0 && (g_features & PRISM_BACKEND_SUPPORTS_SET_RATE))
    prism_backend_set_rate(g_backend, g_settings.rate / 100.0f);
  if (g_settings.volume >= 0 && (g_features & PRISM_BACKEND_SUPPORTS_SET_VOLUME))
    prism_backend_set_volume(g_backend, g_settings.volume / 100.0f);
}

static void SelectBackend(void) {
  if (g_backend) {
    prism_backend_free(g_backend);
    g_backend = NULL;
  }
  g_features = 0;
  if (!g_ctx)
    return;
  if (g_wanted_id != 0) {
    PrismBackend *b = prism_registry_create(g_ctx, g_wanted_id);
    if (b) {
      PrismError err = prism_backend_initialize(b);
      if (err == PRISM_OK) {
        g_backend = b;
      } else {
        fprintf(stderr, "[access] Speech backend '%s' failed (%s); using automatic choice\n",
                g_backend_wanted, prism_error_string(err));
        prism_backend_free(b);
      }
    }
  }
  if (!g_backend)
    g_backend = prism_registry_create_best(g_ctx);
  if (g_backend) {
    g_features = prism_backend_get_features(g_backend);  // cached: probing is slow
    ApplyVoiceSettings();
    printf("[access] Speech backend: %s\n", prism_backend_name(g_backend));
    fflush(stdout);
  } else {
    fprintf(stderr, "[access] No speech backend available\n");
  }
}

bool Speech_Init(const SpeechSettings *settings) {
  g_settings = *settings;
  snprintf(g_backend_wanted, sizeof(g_backend_wanted), "%s", settings->backend ? settings->backend : "auto");
  g_settings.backend = g_backend_wanted;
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
  SelectBackend();
  InterlockedExchange(&g_reselect, 0);
  return g_backend != NULL;
}

void Speech_Shutdown(void) {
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
    // A screen reader started or stopped. Only switch automatically when the user
    // didn't ask for a specific backend, or when the chosen one went away.
    if (g_wanted_id == 0 || !g_backend)
      SelectBackend();
  }
}

static PrismError Output(const char *text, bool interrupt) {
  if (!g_backend)
    return PRISM_ERROR_NOT_INITIALIZED;
  return prism_backend_output(g_backend, text, interrupt);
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

void Speech_Say(const char *utf8, int flags) {
  if (!utf8 || !utf8[0])
    return;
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
  if (g_backend && (g_features & PRISM_BACKEND_SUPPORTS_STOP))
    prism_backend_stop(g_backend);
}

const char *Speech_BackendName(void) {
  return g_backend ? prism_backend_name(g_backend) : "none";
}
