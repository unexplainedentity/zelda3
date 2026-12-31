# Makes dungeon_hooked.c: the game's dungeon.c with its drawing routine wrapped, so that each tile's drawer is noted.
import sys
s = open('src/dungeon.c', encoding='utf8').read().replace('\r\n', '\n')
def one(a, b):
    global s
    assert s.count(a) == 1, (s.count(a), a); s = s.replace(a, b)
one('void RoomData_DrawObject(uint16 r0, const uint8 *level_data) {', '''uint16 g_art_id[8192], g_art_nr[8192]; int g_art_count;
static uint8 s_art_before[0x20000], s_art_after[0x20000];
static void Art_Reset(void) { memset(g_art_id, 0xff, sizeof(g_art_id)); memset(g_art_nr, 0, sizeof(g_art_nr)); g_art_count = 0; }
// Draws twice from the same start, the second time over tiles with one bit turned round, so that a tile drawn over by the very
// same tile is noticed too. Its own names end in _, so that they can't hide those of a call: a "t" did, and put the torches
// that can be lit in the wrong place (corrected 2027-01-01).
#define ART(id, call) do { uint16 *art_ = (uint16 *)dung_bg2; int id_ = (id); memcpy(s_art_before, g_ram, 0x20000); call; memcpy(s_art_after, g_ram, 0x20000); \\
  memcpy(g_ram, s_art_before, 0x20000); for (int i_ = 0; i_ < 8192; i_++) art_[i_] ^= 0x8000; call; g_art_count++; \\
  const uint16 *b_ = (uint16 *)(s_art_before + ((uint8 *)art_ - g_ram)), *a_ = (uint16 *)(s_art_after + ((uint8 *)art_ - g_ram)); \\
  for (int i_ = 0; i_ < 8192; i_++) if (a_[i_] != b_[i_] || art_[i_] != (uint16)(b_[i_] ^ 0x8000)) g_art_id[i_] = id_, g_art_nr[i_] = g_art_count; \\
  memcpy(g_ram, s_art_after, 0x20000); } while (0)
static void RoomData_DrawObject_Real(uint16 r0, const uint8 *level_data);
void RoomData_DrawObject(uint16 r0, const uint8 *level_data) {
  uint8 idx = level_data[dung_load_ptr_offs + 2];
  int id = (r0 & 0xfc) == 0xfc ? 0x100 | idx & 0x3f : idx < 0xf8 ? idx : 0xf80 | (idx & 7) << 4 | ((r0 >> 8) & 3) << 2 | (r0 & 3);
  ART(id, RoomData_DrawObject_Real(r0, level_data));
}
static void RoomData_DrawObject_Real(uint16 r0, const uint8 *level_data) {''')
one('    RoomData_DrawObject_Door(d);\n', '    ART(0x2000 | d >> 8, RoomData_DrawObject_Door(d));\n')
one('      DrawObjects_PushableBlock(m.tilemap, dung_load_ptr_offs);', '      ART(0x3000, DrawObjects_PushableBlock(m.tilemap, dung_load_ptr_offs));')
one('        DrawObjects_LightableTorch(t, i - 2);', '        ART(0x3001, DrawObjects_LightableTorch(t, i - 2));')
one('  const uint8 *cur_p0 = GetDungeonRoomLayout(dungeon_room_index);\n', '  Art_Reset();\n  const uint8 *cur_p0 = GetDungeonRoomLayout(dungeon_room_index);\n')
# the macro is used above where it is made: move its block to the top
i = s.index('uint16 g_art_id[8192]'); j = s.index('static void RoomData_DrawObject_Real(uint16 r0, const uint8 *level_data);\n'); block = s[i:j]; s = s[:i] + s[j:]
k = s.index('// todo: move to config'); s = s[:k] + block + s[k:]
s = s.replace('#include "access/', '#include "src/access/')
open(sys.argv[1], 'w', encoding='utf8').write(s)
