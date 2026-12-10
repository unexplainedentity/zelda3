// Dialogue alphabet to speakable UTF-8. See docs/TEXT_SYSTEM.md and docs/SPEECH_RULES.md.
// The alphabet is ported from kTextAlphabet_US in assets/text_compression.py (MIT, upstream tool code).
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "text_decode.h"
#include "../messaging.h"

void Sb_Init(StrBuf *sb, char *buf, int cap) {
  sb->p = buf;
  sb->len = 0;
  sb->cap = cap;
  if (cap > 0)
    buf[0] = 0;
}

void Sb_Add(StrBuf *sb, const char *s) {
  while (*s && sb->len < sb->cap - 1)
    sb->p[sb->len++] = *s++;
  sb->p[sb->len] = 0;
}

void Sb_Printf(StrBuf *sb, const char *fmt, ...) {
  if (sb->len >= sb->cap - 1)
    return;
  va_list va;
  va_start(va, fmt);
  int n = vsnprintf(sb->p + sb->len, sb->cap - sb->len, fmt, va);
  va_end(va);
  if (n > 0)
    sb->len = (sb->len + n < sb->cap - 1) ? sb->len + n : sb->cap - 1;
}

void Sb_Phrase(StrBuf *sb, const char *s) {
  if (!s || !s[0])
    return;
  if (sb->len > 0)
    Sb_Add(sb, ", ");
  Sb_Add(sb, s);
}

// US dialogue alphabet, index = letter code (docs/TEXT_SYSTEM.md section 3).
enum {
  kGlyph_Ellipsis = 67, kGlyph_Pointer = 68,
  kGlyph_Ankh = 71, kGlyph_Waves = 72, kGlyph_Snake = 73,
  kGlyph_LinkL = 74, kGlyph_LinkR = 75,
  kGlyph_Up = 77, kGlyph_Down = 78, kGlyph_Left = 79, kGlyph_Right = 80,
  kGlyph_1HeartL = 82, kGlyph_1HeartR = 83, kGlyph_2HeartL = 84,
  kGlyph_3HeartL = 85, kGlyph_3HeartR = 86, kGlyph_4HeartL = 87, kGlyph_4HeartR = 88,
  kGlyph_Space = 89, kGlyph_LessThan = 90,
  kGlyph_BtnA = 91, kGlyph_BtnB = 92, kGlyph_BtnX = 93, kGlyph_BtnY = 94,
  kGlyph_Count = 95,
};

// Plain characters; NULL marks a glyph that needs special handling.
static const char *const kAlphabetUS[kGlyph_Count] = {
  "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M", "N", "O", "P",
  "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", "a", "b", "c", "d", "e", "f",
  "g", "h", "i", "j", "k", "l", "m", "n", "o", "p", "q", "r", "s", "t", "u", "v",
  "w", "x", "y", "z", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "!", "?",
  "-", ".", ",", "...", NULL, "(", ")", NULL, NULL, NULL, NULL, NULL, "\"", NULL, NULL, NULL,
  NULL, "'", NULL, NULL, NULL, NULL, NULL, NULL, NULL, " ", NULL, NULL, NULL, NULL, NULL,
};

static bool IsHylian(int c) { return c >= kGlyph_Ankh && c <= kGlyph_Snake; }

// Appends the spoken form of one letter. prev is the previous letter code on the line (or -1).
static void AppendLetter(StrBuf *sb, int c, int prev) {
  if (c < 0 || c >= kGlyph_Count) {
    Sb_Add(sb, " ");
    return;
  }
  if (kAlphabetUS[c]) {
    Sb_Add(sb, kAlphabetUS[c]);
    return;
  }
  const char *word = NULL;
  switch (c) {
  // Hylian glyphs are said once per message, by TextDecode_Message.
  case kGlyph_LinkL: word = "Link"; break;
  case kGlyph_LinkR: word = prev == kGlyph_LinkL ? NULL : "Link"; break;
  case kGlyph_Up: word = "up"; break;
  case kGlyph_Down: word = "down"; break;
  case kGlyph_Left: word = "left"; break;
  case kGlyph_Right: word = "right"; break;
  case kGlyph_1HeartL: word = "quarter heart"; break;
  // The half heart is drawn [2HeartL][1HeartR] (message 0x156): both pictures have an empty
  // right half, so 1HeartR after 2HeartL is the second half of "half heart".
  case kGlyph_1HeartR:
    word = (prev == kGlyph_1HeartL || prev == kGlyph_2HeartL) ? NULL : "quarter heart"; break;
  case kGlyph_2HeartL: word = "half heart"; break;
  case kGlyph_3HeartL: word = "three-quarter heart"; break;
  case kGlyph_3HeartR: word = prev == kGlyph_3HeartL ? NULL : "three-quarter heart"; break;
  case kGlyph_4HeartL: word = "full heart"; break;
  case kGlyph_4HeartR: word = prev == kGlyph_4HeartL ? NULL : "full heart"; break;
  case kGlyph_LessThan: word = "left"; break;
  case kGlyph_BtnA: word = "A"; break;
  case kGlyph_BtnB: word = "B"; break;
  case kGlyph_BtnX: word = "X"; break;
  case kGlyph_BtnY: word = "Y"; break;
  }
  if (word) {
    Sb_Add(sb, " ");
    Sb_Add(sb, word);
    Sb_Add(sb, " ");
  }
}

// Collapses runs of spaces and trims both ends, in place.
static void Tidy(char *s) {
  char *d = s;
  bool space = true;  // drops leading spaces
  for (char *p = s; *p; p++) {
    if (*p == ' ') {
      if (!space)
        *d++ = ' ';
      space = true;
    } else {
      *d++ = *p;
      space = false;
    }
  }
  if (d > s && d[-1] == ' ')
    d--;
  *d = 0;
}

typedef struct LineBuilder {
  char buf[512];
  StrBuf sb;
  bool selected;
  int prev;
  int used;  // bytes of DecodedMessage.text in use
  int row;   // box row being written, 0-2
  int wait;  // timed [Wait]s passed so far
  int pic;   // picture changes passed so far
  bool text_since_pic;  // a letter since the last [NextPic]
  bool hylian_said;     // "ancient text" already said in this message
  int start_pos;        // buffer offset the line being built starts printing after; -1 = the start
} LineBuilder;

static void Line_Reset(LineBuilder *lb) {
  Sb_Init(&lb->sb, lb->buf, sizeof(lb->buf));
  lb->selected = false;
  lb->prev = -1;
}

// Stores the line being built (if it has any text or the pointer) and starts a new one,
// which starts printing once the read position passes buffer offset next_pos.
static void Line_Finish(LineBuilder *lb, DecodedMessage *m, int page, int next_pos) {
  Tidy(lb->buf);
  int n = (int)strlen(lb->buf);
  int row = lb->row;
  if ((n > 0 || lb->selected) && m->num_lines < kTextMaxLines && lb->used + n + 1 <= kTextMaxChars) {
    memcpy(m->text + lb->used, lb->buf, n + 1);
    m->line_off[m->num_lines] = (uint16)lb->used;
    m->line_page[m->num_lines] = (uint8)page;
    m->line_wait[m->num_lines] = (uint8)lb->wait;
    m->line_pic[m->num_lines] = (uint8)lb->pic;
    m->line_pos[m->num_lines] = (int16)lb->start_pos;
    m->line_selected[m->num_lines] = lb->selected;
    m->line_row[m->num_lines] = (int8)row;
    m->final_rows[row] = (int8)m->num_lines;
    m->num_lines++;
    lb->used += n + 1;
    if (page + 1 > m->num_pages)
      m->num_pages = page + 1;
  } else if (lb->sb.len > 0) {
    m->final_rows[row] = -1;  // the row was overwritten with blanks
  }
  Line_Reset(lb);
  lb->start_pos = next_pos;
}

// [Scroll]: the box moves up one row and writing continues on the bottom row.
static void Box_Scroll(DecodedMessage *m) {
  m->final_rows[0] = m->final_rows[1];
  m->final_rows[1] = m->final_rows[2];
  m->final_rows[2] = -1;
}

void TextDecode_Message(const uint8 *buf, int maxlen, DecodedMessage *m) {
  memset(m, 0, sizeof(*m));
  m->choice_cmd = 0xff;
  m->item_pos = -1;
  m->final_rows[0] = m->final_rows[1] = m->final_rows[2] = -1;
  LineBuilder lb;
  lb.used = 0;
  lb.row = 0;  // line 1 is implicit at the start
  lb.wait = 0;
  lb.pic = 0;
  lb.text_since_pic = false;
  lb.hylian_said = false;
  lb.start_pos = -1;
  Line_Reset(&lb);
  int page = 0;
  for (int i = 0; i < maxlen;) {
    uint32 cmd = Text_DecodeCmd(buf[i], &buf[i + 1]);
    int len = 1 + TEXTCMD_MULTIBYTE(cmd);
    switch (TEXTCMD_CMD(cmd)) {
    case kTextCmd_IsLetter: {
      int letter = TEXTCMD_PARAM(cmd);
      if (letter == kGlyph_Pointer) {
        lb.selected = true;  // marks the highlighted option; not spoken
      } else if (IsHylian(letter)) {
        // "ancient text" once per message, however many lines of glyphs it has
        // (docs/SPEECH_RULES.md, "Glyphs in dialogue"). A line of glyphs alone after
        // the first is left empty, so it is dropped.
        if (!lb.hylian_said)
          Sb_Add(&lb.sb, " ancient text ");
        lb.hylian_said = true;
        lb.text_since_pic = true;
      } else {
        AppendLetter(&lb.sb, letter, lb.prev);
        lb.text_since_pic = true;
      }
      lb.prev = letter;
      break;
    }
    case kTextCmd_1: case kTextCmd_2: case kTextCmd_3:
      Line_Finish(&lb, m, page, i);
      lb.row = TEXTCMD_CMD(cmd) - kTextCmd_1;
      break;
    case kTextCmd_Scroll:
      Line_Finish(&lb, m, page, i);
      Box_Scroll(m);
      lb.row = 2;
      break;
    case kTextCmd_Waitkey:
      Line_Finish(&lb, m, page, i);
      if (m->num_waitkeys < kTextMaxPages)
        m->waitkey_pos[m->num_waitkeys++] = (uint16)i;
      if (page + 1 < kTextMaxPages)
        page++;
      break;
    case kTextCmd_Wait:
      // A timed pause ends a part of self-advancing text. Every [Wait] in the US script
      // ends a line (docs/TEXT_SYSTEM.md), so finishing the line here changes no line.
      Line_Finish(&lb, m, page, i);
      if (m->num_waits < kTextMaxPages) {
        m->wait_pos[m->num_waits++] = (uint16)i;
        lb.wait++;
      }
      break;
    case kTextCmd_NextPic:
      // A palette fade in the attract story. A fade-out and fade-in pair, with no text
      // between, is one picture change, so the change is at the run's last [NextPic].
      // Only blanks come before a [NextPic] on its line, so finishing it changes no line.
      Line_Finish(&lb, m, page, i);
      if (m->num_pics > 0 && !lb.text_since_pic) {
        m->pic_pos[m->num_pics - 1] = (uint16)i;
      } else if (m->num_pics < kTextMaxPages) {
        m->pic_pos[m->num_pics++] = (uint16)i;
        lb.pic++;
      }
      lb.text_since_pic = false;
      break;
    case kTextCmd_Choose: case kTextCmd_Choose2: case kTextCmd_Choose3:
    case kTextCmd_Selchg: case kTextCmd_Item:
      m->choice_cmd = (uint8)TEXTCMD_CMD(cmd);
      if (TEXTCMD_CMD(cmd) == kTextCmd_Item)
        m->item_pos = (int16)i;   // the game's read position stays here while the picker waits
      break;
    case kTextCmd_EndMessage:
      len = maxlen;  // stop
      break;
    default:
      break;  // speed, sound, colour: nothing to say
    }
    i += len;
  }
  Line_Finish(&lb, m, page, maxlen);
}

const char *TextDecode_Line(const DecodedMessage *m, int line) {
  return (line >= 0 && line < m->num_lines) ? m->text + m->line_off[line] : "";
}

bool TextDecode_Page(const DecodedMessage *m, int page, StrBuf *out) {
  int start = out->len;
  for (int l = 0; l < m->num_lines; l++) {
    if (m->line_page[l] != page)
      continue;
    const char *s = TextDecode_Line(m, l);
    if (!s[0])
      continue;
    if (out->len > start)
      Sb_Add(out, " ");
    Sb_Add(out, s);
  }
  return out->len > start;
}

int TextDecode_NumParts(const DecodedMessage *m, int split) {
  switch (split) {
  case kTextSplit_Picture: return m->num_pics + 1;
  case kTextSplit_Pause: return m->num_waits + 1;
  default: return m->num_lines;
  }
}

int TextDecode_PartStart(const DecodedMessage *m, int split, int part) {
  switch (split) {
  case kTextSplit_Picture: return part > 0 && part <= m->num_pics ? m->pic_pos[part - 1] : -1;
  case kTextSplit_Pause: return part > 0 && part <= m->num_waits ? m->wait_pos[part - 1] : -1;
  default: return part >= 0 && part < m->num_lines ? m->line_pos[part] : -1;
  }
}

bool TextDecode_Part(const DecodedMessage *m, int split, int part, StrBuf *out) {
  int start = out->len;
  for (int l = 0; l < m->num_lines; l++) {
    int p = split == kTextSplit_Picture ? m->line_pic[l] : split == kTextSplit_Pause ? m->line_wait[l] : l;
    if (p != part)
      continue;
    const char *s = TextDecode_Line(m, l);
    if (!s[0])
      continue;
    if (out->len > start)
      Sb_Add(out, " ");
    Sb_Add(out, s);
  }
  return out->len > start;
}

int TextDecode_PageAfterWaitkey(const DecodedMessage *m, int pos) {
  for (int k = 0; k < m->num_waitkeys; k++)
    if (m->waitkey_pos[k] == pos)
      return k + 1;
  return -1;
}

int TextDecode_SelectedLine(const DecodedMessage *m) {
  for (int l = 0; l < m->num_lines; l++)
    if (m->line_selected[l])
      return l;
  return -1;
}

int TextDecode_OptionRowMask(uint8 choice_cmd) {
  switch (choice_cmd) {
  case kTextCmd_Choose: case kTextCmd_Selchg: return 6;  // rows 2-3 (RenderText_Draw_Choose2LowOr3 / 2HiOr3)
  case kTextCmd_Choose3: return 7;                       // rows 1-3 (RenderText_Draw_Choose3)
  case kTextCmd_Choose2: return 3;                       // rows 1-2 (RenderText_Draw_Choose1Or2)
  default: return 0;
  }
}

// The options of a choice, top to bottom: the lines showing in its option rows when the
// message ends. Returns how many.
static int ChoiceOptions(const DecodedMessage *m, int lines[3]) {
  int mask = TextDecode_OptionRowMask(m->choice_cmd), n = 0;
  for (int r = 0; r < 3; r++)
    if ((mask >> r & 1) && m->final_rows[r] >= 0)
      lines[n++] = m->final_rows[r];
  return n;
}

bool TextDecode_PageForSpeech(const DecodedMessage *m, int page, int sel_row, StrBuf *out) {
  int options[3], n = ChoiceOptions(m, options);
  if (!n || page != m->num_pages - 1)
    return TextDecode_Page(m, page, out);
  // The highlighted option: the one on sel_row, else the one with the pointer, else the first.
  int place = 0;
  for (int k = 0; k < n && !place; k++)
    if (sel_row >= 0 ? m->final_rows[sel_row] == options[k] : m->line_selected[options[k]])
      place = k + 1;
  if (!place)
    place = 1;
  int selected = options[place - 1];
  int start = out->len;
  for (int l = 0; l < m->num_lines; l++) {
    bool is_option = l == options[0] || (n > 1 && l == options[1]) || (n > 2 && l == options[2]);
    if (m->line_page[l] != page || (is_option && l != selected))
      continue;
    const char *s = TextDecode_Line(m, l);
    if (!s[0])
      continue;
    if (out->len > start)
      Sb_Add(out, " ");
    Sb_Add(out, s);
    if (l == selected)
      Sb_Printf(out, ", %d of %d", place, n);  // docs/SPEECH_RULES.md, "Choices"
  }
  return out->len > start;
}

int TextDecode_PointerRow(const DecodedMessage *v) {
  int sel = TextDecode_SelectedLine(v);
  int row = sel >= 0 ? v->line_row[sel] : -1;
  return row >= 0 && row <= 2 ? row : -1;
}

const char *TextDecode_OptionOnRow(const DecodedMessage *q, int row, int *place, int *count) {
  *place = *count = 0;
  if (row < 0 || row > 2 || q->final_rows[row] < 0)
    return NULL;
  int line = q->final_rows[row];
  int options[3], n = ChoiceOptions(q, options);
  for (int k = 0; k < n; k++) {
    if (options[k] == line) {
      *place = k + 1;
      *count = n;
    }
  }
  const char *s = TextDecode_Line(q, line);
  return s[0] ? s : NULL;
}

// Name codes (naming font) to dialogue alphabet, as Text_WritePlayerName does.
static int NameCodeFromSram(uint16 a) {
  return (a & 0xF) | ((a >> 1) & 0xF0);
}

static bool IsLowerAscii(char ch) { return ch >= 'a' && ch <= 'z'; }

void TextDecode_PlayerName(const uint8 *name_codes, StrBuf *out) {
  char tmp[8];
  int n = 0;
  for (int i = 0; i < 6; i++) {
    uint16 a = name_codes[i * 2] | name_codes[i * 2 + 1] << 8;
    int t = NameCodeFromSram(a);
    const char *s;
    if (t == 0x5f) {
      s = "\1";  // capital I or lowercase l: resolved below
    } else {
      int c = Text_FilterPlayerNameCharacters((uint8)t);
      s = (c < kGlyph_Count && kAlphabetUS[c] && c != kGlyph_Ellipsis) ? kAlphabetUS[c] : " ";
    }
    tmp[n++] = s[0];
  }
  // One glyph serves capital I and lowercase l (docs/SPEECH_RULES.md "Names"):
  // lowercase l when a neighbouring letter is lowercase, otherwise capital I.
  for (int i = 0; i < n; i++) {
    if (tmp[i] != '\1')
      continue;
    bool lower = (i > 0 && IsLowerAscii(tmp[i - 1])) || (i + 1 < n && IsLowerAscii(tmp[i + 1]));
    tmp[i] = lower ? 'l' : 'I';
  }
  while (n > 0 && tmp[n - 1] == ' ')
    n--;
  tmp[n] = 0;
  Tidy(tmp);
  Sb_Add(out, tmp);
}

const char *TextDecode_NameCodeChar(int code, int row) {
  if (code == 0x5f)
    return row == 1 ? "l" : "I";
  int c = Text_FilterPlayerNameCharacters((uint8)code);
  return (c < kGlyph_Count && kAlphabetUS[c] && c != kGlyph_Ellipsis) ? kAlphabetUS[c] : " ";
}

const char *TextDecode_NameGridCell(int code, int row) {
  static char buf[32];
  switch (code) {
  case 0x59: return "space";
  case 0x5a: return "cursor left";
  case 0x44: return "cursor right";
  case 0x6f: return "end";
  }
  const char *ch = TextDecode_NameCodeChar(code, row);
  char c = ch[0];
  if (c >= 'A' && c <= 'Z')
    snprintf(buf, sizeof(buf), "capital %c", c);
  else if (c >= 'a' && c <= 'z')
    snprintf(buf, sizeof(buf), "lowercase %c", c);
  else if (c >= '0' && c <= '9')
    snprintf(buf, sizeof(buf), "%c", c);
  else {
    switch (c) {
    case '-': return "dash";
    case '.': return "period";
    case ',': return "comma";
    case '!': return "exclamation mark";
    case '?': return "question mark";
    case '(': return "left paren";
    case ')': return "right paren";
    default: return "space";
    }
  }
  return buf;
}
