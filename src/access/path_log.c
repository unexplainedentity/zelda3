// Accessibility mod: the beacon's log. A debugging aid, so unlike the rest of the mod it does build text while the game
// runs, but only with LogBeacon on. This file only READS game memory.
#include <stdarg.h>
#include <stdio.h>
#include <time.h>
#include <SDL.h>
#include "path_log.h"
#include "nav_scan.h"
#include "speech.h"
#include "../variables.h"
#include "../sprite.h"

static FILE *s_file;
static Uint32 s_start;
static time_t s_start_time;

void PathLog_Open(bool on) {
  if (!on || s_file) return;
  s_file = fopen("access_beacon.log", "a");
  if (!s_file) {
    Speech_LogNote("beacon log: access_beacon.log could not be opened");
    return;
  }
  s_start = SDL_GetTicks();
  s_start_time = time(NULL);
  char when[40];
  strftime(when, sizeof(when), "%Y-%m-%d %H:%M:%S", localtime(&s_start_time));
  fprintf(s_file, "--- session %s\n", when);
  fflush(s_file);
}

void PathLog_Close(void) {
  if (s_file) fclose(s_file);
  s_file = NULL;
}

bool PathLog_IsOn(void) { return s_file != NULL; }

void PathLog(unsigned frame, const char *format, ...) {
  if (!s_file) return;
  Uint32 ms = SDL_GetTicks() - s_start;
  time_t now = s_start_time + ms / 1000;
  char when[16];
  strftime(when, sizeof(when), "%H:%M:%S", localtime(&now));
  fprintf(s_file, "%s.%03u %u ", when, ms % 1000, frame);
  va_list args;
  va_start(args, format);
  vfprintf(s_file, format, args);
  va_end(args);
  fputc('\n', s_file);
  if (format[0] != '.') fflush(s_file);  // the many position lines wait for the next event
}

void PathLog_Around(unsigned frame) {
  if (!s_file) return;
  NavPlace p = NavScan_Place();
  int x = (uint16)(NavScan_LinkX() - p.x) >> 3, y = (uint16)(NavScan_LinkY() - p.y) >> 3;
  for (int f = 0; f < (player_is_indoors ? 2 : 1); f++) {
    PathLog(frame, "tiles level %d from column %d row %d (Link is on level %d, collision %d)", f, x - 10, y - 10, link_is_on_lower_level, dung_hdr_collision);
    for (int r = y - 10; r <= y + 10; r++) {
      for (int c = x - 10; c <= x + 10; c++)
        if (r < 0 || c < 0 || r * 8 >= p.size || c * 8 >= p.size) fprintf(s_file, " --");
        else fprintf(s_file, " %02X", NavScan_Tile(p.x + c * 8 + 4, p.y + r * 8 + 4, f));
      fputc('\n', s_file);
    }
  }
  for (int k = 0; k < 16; k++)
    if (sprite_state[k] >= 9)
      PathLog(frame, "sprite %02X state %d at %d,%d level %d", sprite_type[k], sprite_state[k], (int16)(Sprite_GetX(k) - p.x), (int16)(Sprite_GetY(k) - p.y), sprite_floor[k]);
  fflush(s_file);
}
