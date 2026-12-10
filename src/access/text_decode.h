// Turns the game's dialogue alphabet (docs/TEXT_SYSTEM.md section 3) into speakable UTF-8.
// Pure functions over buffers passed in; nothing here reads or writes game memory itself.
#pragma once
#include "../types.h"

// Small fixed-capacity string builder. Never allocates.
typedef struct StrBuf {
  char *p;
  int len, cap;
} StrBuf;

void Sb_Init(StrBuf *sb, char *buf, int cap);
void Sb_Add(StrBuf *sb, const char *s);
void Sb_Printf(StrBuf *sb, const char *fmt, ...);
// Appends s as a separate phrase: adds ", " first when the buffer isn't empty.
void Sb_Phrase(StrBuf *sb, const char *s);

enum {
  kTextMaxLines = 64,
  kTextMaxPages = 24,
  kTextMaxChars = 3072,
};

typedef struct DecodedMessage {
  char text[kTextMaxChars];          // every line, each NUL-terminated
  uint16 line_off[kTextMaxLines];    // start of each line in text[]
  uint8 line_page[kTextMaxLines];    // page each line belongs to
  uint8 line_wait[kTextMaxLines];    // timed [Wait]s before the line (its kTextSplit_Pause part)
  uint8 line_pic[kTextMaxLines];     // picture changes before the line (its kTextSplit_Picture part)
  int16 line_pos[kTextMaxLines];     // buffer offset the read position must pass before the line prints; -1 = the start
  bool line_selected[kTextMaxLines]; // line started with the '>' pointer
  int8 line_row[kTextMaxLines];      // box row (0-2) the line was drawn on
  int8 final_rows[3];                // line shown on each box row when the message ends, or -1
  int num_lines;
  int num_pages;
  int num_waitkeys;
  uint16 waitkey_pos[kTextMaxPages]; // buffer offset of each [Waitkey]; page k+1 starts after the k-th
  int num_waits;                     // timed [Wait]s
  uint16 wait_pos[kTextMaxPages];    // buffer offset of each [Wait]
  int num_pics;                      // picture changes: a [NextPic], or a run of them with no text between
  uint16 pic_pos[kTextMaxPages];     // buffer offset of the last [NextPic] of each picture change
  uint8 choice_cmd;                  // kTextCmd_Choose/Choose2/Choose3/Selchg/Item, or 0xff
  int16 item_pos;                    // buffer offset of an [Item] command (the pond's picker), or -1
} DecodedMessage;

// Decodes an expanded message (messaging_text_buffer layout) into lines and pages.
void TextDecode_Message(const uint8 *buf, int maxlen, DecodedMessage *out);
// Joins the lines of one page with spaces. Returns false if the page is empty.
bool TextDecode_Page(const DecodedMessage *m, int page, StrBuf *out);
// Text that advances by itself (the attract story) is spoken in parts, each when it starts
// printing (docs/SPEECH_RULES.md, "Self-advancing text"). How the text is split:
enum {
  kTextSplit_Picture = 0,  // at each picture change: [NextPic], or a run of them
  kTextSplit_Pause = 1,    // at each timed [Wait]
  kTextSplit_Line = 2,     // at each line
};
int TextDecode_NumParts(const DecodedMessage *m, int split);
// The buffer offset the game's read position (dialogue_msg_read_pos) must pass before part k
// starts printing, or -1 for a part that starts with the message.
int TextDecode_PartStart(const DecodedMessage *m, int split, int part);
// Joins the lines of one part with spaces. Returns false if the part is empty.
bool TextDecode_Part(const DecodedMessage *m, int split, int part, StrBuf *out);
// The page that follows the [Waitkey] at buffer offset pos, or -1 if pos isn't a known [Waitkey].
int TextDecode_PageAfterWaitkey(const DecodedMessage *m, int pos);
// The line that carries the '>' pointer, or -1.
int TextDecode_SelectedLine(const DecodedMessage *m);
// Box rows (bit 0 = row 1) that hold the options for a choice command, 0 if none
// (docs/TEXT_SYSTEM.md section 7).
int TextDecode_OptionRowMask(uint8 choice_cmd);
// Like TextDecode_Page, but on the last page of a choice message it leaves out the
// options that aren't highlighted: question text, then only the highlighted option and its
// place, "Continue, 1 of 2" (docs/SPEECH_RULES.md, "Choices"). The highlighted option is the
// one on box row sel_row (0-2), or with sel_row -1 the one m's own pointer marks.
bool TextDecode_PageForSpeech(const DecodedMessage *m, int page, int sel_row, StrBuf *out);
// The box row (0-2) where variant message v (the pointer-only redraw, docs/TEXT_SYSTEM.md
// section 7) puts the pointer, or -1.
int TextDecode_PointerRow(const DecodedMessage *v);
// For a choice: the option text in question message q on box row `row`, or NULL if it can't be
// determined. *place (from 1) and *count give its place among q's options, or 0 if it isn't one.
const char *TextDecode_OptionOnRow(const DecodedMessage *q, int row, int *place, int *count);
const char *TextDecode_Line(const DecodedMessage *m, int line);

// Speaks one player name from a save slot: 6 uint16 name codes (kSrmOffs_Name).
// Trailing blanks are trimmed; an all-blank name gives "".
void TextDecode_PlayerName(const uint8 *name_codes, StrBuf *out);
// Word for one naming-grid cell, e.g. "capital A", "lowercase l", "space", "end".
const char *TextDecode_NameGridCell(int code, int row);
// Plain text (one character) for a naming-grid / name code, e.g. "A", "l", " ".
const char *TextDecode_NameCodeChar(int code, int row);
