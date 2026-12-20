// Accessibility mod: the ending's text (module 0x1A, Module1A_Credits in src/ending.c). It is
// drawn as tiles, not messages, so it is decoded here from the game's own tables: kEnding0_Data
// for the sixteen captions (Credits_AddEndingSequenceText) and kEnding_Credits_Text for the
// credits and "Quest History" (Credits_AddNextAttribution). Decided by the owner on 2026-12-20
// (docs/SPEECH_RULES.md, "The ending"). What is drawn: docs/UI_SCREENS.md, "The ending". The
// alphabet: docs/TEXT_SYSTEM.md, section 8.
//
// This file only READS game memory.
#include <string.h>
#include "credits.h"
#include "speech.h"
#include "text_decode.h"
#include "../types.h"
#include "../variables.h"
#include "../assets.h"

enum {
  kSub_CreditsStart = 0x20,    // EndSequence_32; the scenes are 0x00 to 0x1F, two for each
  kSub_FadeInTheEnd = 0x25,    // Credits_FadeInTheEnd
  kRows = 394,                 // rows of text tiles, as Credits_AddNextAttribution counts them
  kRow_QuestHistory = 322,     // its title; everything from here on names places
  kRow_Total = 393,
  kScreenHeight = 224,
};

// The rows with a number (kEnding_Digits_ScrollY / 2, at the line's lower row) and the entry of
// deaths_per_palace each shows (kEnding_Func9_Tab2). Entry 15 is death_var2, the total.
static const struct { uint16 row; uint8 palace; } kCounts[] = {
  {329, 1}, {333, 0}, {337, 2}, {341, 3}, {345, 10},
  {350, 6}, {354, 5}, {358, 8}, {362, 11}, {366, 9}, {370, 7}, {374, 12}, {378, 13},
  {kRow_Total, 15},
};

static struct {
  int scene;     // the scene whose caption was said last, -1 = none
  int row;       // the next row of the credits to say, -1 = the credits haven't started
  int scroll;    // BG3VOFS_copy2 on the last frame
  bool end;      // "The End." was said
} s_credits = { .scene = -1, .row = -1 };

static char s_text[512];

// One byte of the two tables as a capital letter, digit or mark. Large letters are two tiles
// high, on two rows with the same text; *top is set for the upper half. 0 = nothing to say.
static char Letter(uint8 c, bool *top) {
  static const char kMarks[] = {0, '\'', '-', '.'};  // 0x34 is the upper part of 0x35
  if (c < 0x34) return 'A' + c % 26;                 // small letters, in two colours
  if (c < 0x38) return kMarks[c - 0x34];
  if (c < 0x52) return 'A' + c - 0x38;               // small letters, third colour
  if (c == 0x52) return '.';                         // a dot of the last caption's ellipsis
  if (c < 0x79) {
    *top = true;
    return c < 0x5d ? '0' + c - 0x53 : c < 0x77 ? 'A' + c - 0x5d : c == 0x77 ? '\'' : '!';
  }
  if (c < 0x83) return '0' + c - 0x79;
  if (c < 0x9d) return 'A' + c - 0x83;
  return c == 0x9d ? '\'' : c == 0x9e ? '!' : ' ';
}

static bool IsSmall(uint8 c) { return c < 0x53; }
static bool IsLetter(char c) { return c >= 'A' && c <= 'Z'; }
static bool IsDigit(char c) { return c >= '0' && c <= '9'; }

// Decodes n bytes into capitals. False when there is nothing to say: no text, or the upper half
// of large letters, whose lower half holds the whole line, also the small "LEVEL" beside it.
static bool DecodeLine(const uint8 *src, int n, char *raw, int cap) {
  int len = 0;
  bool top = false;
  for (int i = 0; i < n && len < cap - 1; i++) {
    char c = Letter(src[i], &top);
    if (c) raw[len++] = c;
  }
  raw[len] = 0;
  return len && !top;
}

// Adds a decoded line in ordinary capitals, so that no screen reader spells it out. Names and
// places get a capital on each word, other lines only on the first, unless the line goes on with
// the sentence before it.
static void AddLine(StrBuf *sb, const char *raw, bool title, bool goes_on) {
  bool start = !goes_on;                  // the next letter starts a sentence, or a column
  for (const char *p = raw; *p; ) {
    char out[2] = {*p, 0};
    if (*p == ' ') {
      int gap = (int)strspn(p, " ");
      bool split = gap > 1 || (p > raw && IsDigit(p[-1]));  // the next column, or after a level
      Sb_Add(sb, split ? ", " : " ");
      start |= split || (p > raw && p[-1] == '.');
      p += gap;
    } else if (IsLetter(*p)) {
      int n = 0;
      while (IsLetter(p[n])) n++;
      bool minor = (n == 2 && !memcmp(p, "OF", 2));
      bool ending = p > raw && p[-1] == '\'' && n == 1;     // the s of 's
      bool capital = start || (title && !minor && !ending);
      // The one name inside a sentence.
      if ((n == 6 && !strncmp(p, "MASTER SWORD", 12)) || (n == 5 && p - raw >= 7 && !strncmp(p - 7, "MASTER SWORD", 12)))
        capital = true;
      if (p > raw && p[-1] == '\'' && n > 1)
        Sb_Add(sb, " ");                                    // drawn without a space: THIEVES'TOWN
      for (int i = 0; i < n; i++) {
        out[0] = i || !capital ? p[i] + 'a' - 'A' : p[i];
        Sb_Add(sb, out);
      }
      start = false;
      p += n;
      if (IsDigit(*p))
        Sb_Add(sb, " ");                                    // LEVEL1
    } else {
      Sb_Add(sb, out);
      p++;
    }
  }
}

static void EndSentence(StrBuf *sb) {
  if (sb->len && sb->p[sb->len - 1] != '.' && sb->p[sb->len - 1] != '!')
    Sb_Add(sb, ".");
}

// A scene's caption: what happens in small letters, then the place in large ones. The last
// scene's two small lines are one sentence.
static void AddCaption(StrBuf *sb, int scene) {
  const uint8 *p = &kEnding0_Data[kEnding0_Offs[scene]];
  const uint8 *end = &kEnding0_Data[kEnding0_Offs[scene + 1]];
  bool small_before = false;
  while (p < end) {
    int n = (p[3] >> 1) + 1;               // after the address, the length, as the game reads it
    char raw[40];
    p += 4;
    if (DecodeLine(p, n, raw, sizeof(raw))) {
      bool small = IsSmall(p[0]), goes_on = small && small_before;
      if (!goes_on) EndSentence(sb);
      if (sb->len) Sb_Add(sb, " ");
      AddLine(sb, raw, !small, goes_on);
      small_before = small;
    }
    p += n;
  }
  EndSentence(sb);
}

// The line of the credits whose lower row is r. False when no line ends on that row.
static bool AddCreditsLine(StrBuf *sb, int r) {
  const uint8 *p = &kEnding_Credits_Text[kEnding_Credits_Offs[r]];
  char raw[40];
  if (p[0] == 0xff || !DecodeLine(p + 2, (p[1] + 1) >> 1, raw, sizeof(raw)))
    return false;
  if (sb->len) Sb_Add(sb, " ");
  AddLine(sb, raw, r >= kRow_QuestHistory ? r != kRow_Total : !IsSmall(p[2]), false);
  for (int i = 0; i < countof(kCounts); i++) {
    if (kCounts[i].row == r) {
      int games = deaths_per_palace[kCounts[i].palace];
      Sb_Printf(sb, ", %d", games < 1000 ? games : 999);
    }
  }
  EndSentence(sb);
  return true;
}

// Row r is drawn 32 rows below the top of the screen before any scrolling.
static int RowTop(int r) { return (r + 32) * 8 - BG3VOFS_copy2; }
static bool RowShown(int r) { return RowTop(r) + 8 <= kScreenHeight; }
// The upper row of the line whose lower row is r: large letters and all numbers are two rows high.
static int UpperRow(int r) {
  bool large = r > 0 && kEnding_Credits_Text[kEnding_Credits_Offs[r - 1]] != 0xff;
  return large || r >= kCounts[0].row ? r - 1 : r;
}

void Credits_Tick(void) {
  if (main_module_index != 0x1A) {
    s_credits.scene = s_credits.row = -1;
    s_credits.end = false;
    return;
  }
  StrBuf sb;
  Sb_Init(&sb, s_text, sizeof(s_text));
  int sub = submodule_index;
  if (sub < kSub_CreditsStart) {
    s_credits.row = -1;
    s_credits.end = false;
    if ((sub & 1) && sub >> 1 != s_credits.scene) {  // the scene is loaded and starts to fade in
      s_credits.scene = sub >> 1;
      AddCaption(&sb, s_credits.scene);
      Speech_Say(s_text, kSpeech_Queue);
    }
    return;
  }
  s_credits.scene = -1;
  if (sub == kSub_CreditsStart)
    return;
  int scroll = BG3VOFS_copy2;
  if (s_credits.row < 0 || scroll < s_credits.scroll || scroll > s_credits.scroll + 8) {
    // The start, or a save state loaded partway: say only what scrolls in from now on.
    s_credits.row = 0;
    s_credits.end = false;
    while (s_credits.row < kRows && RowShown(s_credits.row))
      s_credits.row++;
  }
  s_credits.scroll = scroll;
  while (s_credits.row < kRows && RowShown(s_credits.row)) {
    Sb_Init(&sb, s_text, sizeof(s_text));
    if (AddCreditsLine(&sb, s_credits.row++))
      Speech_Say(s_text, kSpeech_Queue);
  }
  if (sub >= kSub_FadeInTheEnd && !s_credits.end) {
    s_credits.end = true;
    Speech_Say("The End.", kSpeech_Queue);  // drawn as a picture, so no table holds the words
  }
}

bool Credits_Describe(void) {
  if (main_module_index != 0x1A)
    return false;
  StrBuf sb;
  Sb_Init(&sb, s_text, sizeof(s_text));
  int sub = submodule_index;
  if (sub < kSub_CreditsStart) {
    AddCaption(&sb, sub >> 1);
  } else if (sub > kSub_CreditsStart) {
    for (int r = 0; r < kRows && RowShown(r); r++) {
      if (RowTop(UpperRow(r)) >= 0)
        AddCreditsLine(&sb, r);
    }
    if (sub >= kSub_FadeInTheEnd)
      Sb_Add(&sb, sb.len ? " The End." : "The End.");
  }
  if (!sb.len)
    return false;
  Speech_Say(s_text, kSpeech_Interrupt);
  return true;
}
