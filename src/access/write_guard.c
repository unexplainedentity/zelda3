// Write guard: see write_guard.h, docs/ARCHITECTURE.md ("Write guard") and docs/TESTING.md.
//
// This file only READS game memory: it copies it into its own buffers and compares them.
// The guarded regions are what upstream's save states store, minus the sound chip
// (InternalSaveLoad, src/zelda_rtl.c), which the audio thread changes all the time.
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "write_guard.h"
#include "speech.h"
#include "text_decode.h"
#include "../types.h"
#include "../zelda_rtl.h"
#include "../../snes/ppu.h"
#include "../../snes/dma.h"

typedef enum RegionKind {
  kRegion_Ram,      // g_zenv.ram: SNES banks $7E and $7F
  kRegion_SaveRam,  // g_zenv.sram
  kRegion_Ppu,      // the whole Ppu struct: VRAM, CGRAM, OAM and registers
  kRegion_Dma,      // the Dma struct
  kRegion_Test,     // a mod-owned buffer, used only by the self-test
} RegionKind;

typedef struct GuardRegion {
  RegionKind kind;
  const char *name;   // used in reports: "game memory", "save memory", ...
  const uint8 *live;  // the memory being guarded: only ever read
  size_t size;
  uint8 *copy;        // mod-owned copy taken by WriteGuard_Begin
} GuardRegion;

enum {
  kMaxRegions = 4,
  kMaxBytesListed = 8,    // changed bytes listed per region in one report
  kMaxCallsReported = 5,  // calls reported in full; later ones are only counted
};

static GuardRegion s_regions[kMaxRegions];
static int s_num_regions;
static bool s_on;
static int s_depth;
static uint64 s_calls_checked, s_calls_changed;
static bool s_alert_spoken;
static char s_report[1024];  // the last report line, kept for the self-test

static bool AddRegion(RegionKind kind, const char *name, const void *live, size_t size) {
  if (s_num_regions >= kMaxRegions)
    return false;
  uint8 *copy = (uint8 *)malloc(size);
  if (!copy)
    return false;
  GuardRegion *r = &s_regions[s_num_regions++];
  r->kind = kind;
  r->name = name;
  r->live = (const uint8 *)live;
  r->size = size;
  r->copy = copy;
  return true;
}

static void FreeRegions(void) {
  for (int i = 0; i < s_num_regions; i++)
    free(s_regions[i].copy);
  memset(s_regions, 0, sizeof(s_regions));
  s_num_regions = 0;
}

static void ResetCounters(void) {
  s_depth = 0;
  s_calls_checked = s_calls_changed = 0;
  s_alert_spoken = false;
  s_report[0] = 0;
}

bool WriteGuard_Init(bool enabled) {
  FreeRegions();
  ResetCounters();
  s_on = false;
  if (!enabled)
    return false;
  // Sizes as in InternalSaveLoad (src/zelda_rtl.c).
  bool ok = AddRegion(kRegion_Ram, "game memory", g_zenv.ram, 0x20000) &&
            AddRegion(kRegion_SaveRam, "save memory", g_zenv.sram, 0x2000) &&
            AddRegion(kRegion_Ppu, "video state", g_zenv.ppu, sizeof(Ppu)) &&
            AddRegion(kRegion_Dma, "DMA state", g_zenv.dma, sizeof(Dma));
  if (!ok) {
    fprintf(stderr, "[access] Write guard: not enough memory, so the guard is off\n");
    FreeRegions();
    return false;
  }
  s_on = true;
  return true;
}

bool WriteGuard_IsOn(void) {
  return s_on;
}

void WriteGuard_Begin(void) {
  if (!s_on)
    return;
  if (s_depth++ > 0)
    return;  // nested: the outermost pair does the check
  for (int i = 0; i < s_num_regions; i++)
    memcpy(s_regions[i].copy, s_regions[i].live, s_regions[i].size);
}

// Names a guarded byte: a SNES address for game memory (docs/RAM_MAP.md "Bank layout"),
// the VRAM, CGRAM or OAM word for video state, otherwise the offset into the region.
static void DescribeOffset(RegionKind kind, size_t off, char *buf, size_t cap) {
  if (kind == kRegion_Ram) {
    snprintf(buf, cap, "$%02X%04X", off < 0x10000 ? 0x7E : 0x7F, (unsigned)(off & 0xFFFF));
    return;
  }
  if (kind == kRegion_Ppu) {
    size_t v = offsetof(Ppu, vram), c = offsetof(Ppu, cgram), o = offsetof(Ppu, oam);
    if (off >= v && off < v + sizeof(((Ppu *)0)->vram)) {
      snprintf(buf, cap, "VRAM word 0x%04X", (unsigned)((off - v) / 2));
      return;
    }
    if (off >= c && off < c + sizeof(((Ppu *)0)->cgram)) {
      snprintf(buf, cap, "CGRAM entry 0x%02X", (unsigned)((off - c) / 2));
      return;
    }
    if (off >= o && off < o + sizeof(((Ppu *)0)->oam)) {
      snprintf(buf, cap, "OAM word 0x%03X", (unsigned)((off - o) / 2));
      return;
    }
  }
  snprintf(buf, cap, "offset 0x%X", (unsigned)off);
}

// One report line per changed region, for example:
// "write guard: Access_Tick changed game memory, 2 bytes: $7E01A0 from 0x12 to 0x34, $7E01A1 from 0x00 to 0x01"
static void ReportRegion(const char *where, const GuardRegion *r) {
  size_t count = 0;
  for (size_t i = 0; i < r->size; i++)
    count += r->copy[i] != r->live[i];
  StrBuf sb;
  Sb_Init(&sb, s_report, sizeof(s_report));
  Sb_Printf(&sb, "write guard: %s changed %s, %u byte%s:", where, r->name, (unsigned)count, count == 1 ? "" : "s");
  int listed = 0;
  for (size_t i = 0; i < r->size && listed < kMaxBytesListed; i++) {
    if (r->copy[i] == r->live[i])
      continue;
    char where_byte[40];
    DescribeOffset(r->kind, i, where_byte, sizeof(where_byte));
    Sb_Printf(&sb, "%s %s from 0x%02X to 0x%02X", listed ? "," : "", where_byte, r->copy[i], r->live[i]);
    listed++;
  }
  if (count > (size_t)listed)
    Sb_Add(&sb, ", and more");
  Speech_LogNote(s_report);
}

void WriteGuard_End(const char *where) {
  if (!s_on || s_depth == 0)
    return;
  if (--s_depth > 0)
    return;
  s_calls_checked++;
  bool changed = false;
  for (int i = 0; i < s_num_regions; i++) {
    const GuardRegion *r = &s_regions[i];
    if (memcmp(r->copy, r->live, r->size) == 0)
      continue;
    if (!changed) {
      changed = true;
      s_calls_changed++;
    }
    if (s_calls_changed <= kMaxCallsReported)
      ReportRegion(where, r);
  }
  if (!changed)
    return;
  if (s_calls_changed == kMaxCallsReported + 1)
    Speech_LogNote("write guard: further changes are counted but not listed; the total is logged at exit");
  if (!s_alert_spoken) {
    s_alert_spoken = true;
    Speech_Say("Write guard: the mod changed game memory. Details are in the speech log.", kSpeech_Queue);
  }
}

void WriteGuard_Shutdown(void) {
  if (!s_on)
    return;
  char note[160];
  if (s_calls_changed == 0) {
    snprintf(note, sizeof(note), "write guard: checked %llu mod calls; none changed game state",
             (unsigned long long)s_calls_checked);
  } else {
    snprintf(note, sizeof(note), "write guard: checked %llu mod calls; %llu changed game state (the first %d are listed above)",
             (unsigned long long)s_calls_checked, (unsigned long long)s_calls_changed, kMaxCallsReported);
  }
  Speech_LogNote(note);
  FreeRegions();
  s_on = false;
}

// ---------------------------------------------------------------------------
// Self-test: runs the real Begin/End code on a mod-owned buffer instead of game memory.

static uint8 s_test_mem[64];  // mod-owned; standing in for game memory

static void UseTestRegion(void) {
  FreeRegions();
  ResetCounters();
  memset(s_test_mem, 0, sizeof(s_test_mem));
  s_on = AddRegion(kRegion_Test, "test memory", s_test_mem, sizeof(s_test_mem));
}

static int s_passed, s_total;

static void Check(bool ok, const char *what) {
  s_total++;
  s_passed += ok;
  printf("  %s: %s\n", ok ? "pass" : "FAIL", what);
}

int WriteGuard_SelfTest(void) {
  printf("Write guard self-test (on a mod-owned buffer; game memory is not touched)\n");
  s_passed = s_total = 0;

  UseTestRegion();
  WriteGuard_Begin();
  WriteGuard_End("test");
  Check(s_on && s_calls_checked == 1 && s_calls_changed == 0, "a call that changes nothing is not reported");

  UseTestRegion();
  WriteGuard_Begin();
  s_test_mem[5] = 0xAB;
  WriteGuard_End("test");
  Check(s_calls_changed == 1 && strstr(s_report, "test changed test memory, 1 byte: offset 0x5 from 0x00 to 0xAB") != NULL,
        "a changed byte is reported with its offset and both values");

  UseTestRegion();
  WriteGuard_Begin();
  WriteGuard_Begin();
  s_test_mem[7] = 1;
  WriteGuard_End("inner");
  bool inner_quiet = s_calls_changed == 0;
  WriteGuard_End("outer");
  Check(inner_quiet && s_calls_checked == 1 && s_calls_changed == 1 && strstr(s_report, "outer changed") != NULL,
        "nested calls are checked once, at the outer end");

  UseTestRegion();
  for (int i = 0; i < kMaxCallsReported + 2; i++) {
    WriteGuard_Begin();
    s_test_mem[i]++;
    WriteGuard_End("repeat");
  }
  Check(s_calls_checked == kMaxCallsReported + 2 && s_calls_changed == kMaxCallsReported + 2,
        "changes past the report limit are still counted");

  UseTestRegion();
  WriteGuard_Begin();
  for (int i = 0; i < 20; i++)
    s_test_mem[i] = 0xFF;
  WriteGuard_End("many");
  Check(strstr(s_report, "20 bytes") != NULL && strstr(s_report, ", and more") != NULL,
        "a long report lists the first bytes and says there are more");

  UseTestRegion();
  s_on = false;
  WriteGuard_Begin();
  s_test_mem[9] = 1;
  WriteGuard_End("off");
  Check(s_calls_checked == 0 && s_calls_changed == 0, "a guard that is off checks nothing");

  char buf[40];
  DescribeOffset(kRegion_Ram, 0x01A0, buf, sizeof(buf));
  bool bank7e = !strcmp(buf, "$7E01A0");
  DescribeOffset(kRegion_Ram, 0x10152, buf, sizeof(buf));
  Check(bank7e && !strcmp(buf, "$7F0152"), "game memory offsets are named as SNES addresses");

  DescribeOffset(kRegion_Ppu, offsetof(Ppu, vram) + 2 * 0x1234, buf, sizeof(buf));
  bool vram = !strcmp(buf, "VRAM word 0x1234");
  DescribeOffset(kRegion_Ppu, offsetof(Ppu, cgram) + 2 * 0x21 + 1, buf, sizeof(buf));
  Check(vram && !strcmp(buf, "CGRAM entry 0x21"), "video state offsets are named as VRAM and CGRAM words");

  FreeRegions();
  ResetCounters();
  s_on = false;
  printf("Write guard self-test: %d of %d checks passed\n", s_passed, s_total);
  return s_passed == s_total ? 0 : 1;
}
