"""Scratch only: adds two read-only notes to an existing diagnostic copy (make_diag_build.py output).

  "# diag room 0xRRR"                  when Link enters another dungeon room (indoors)
  "# diag receive 0xII room 0xRRR"     when link_receiveitem_index becomes non-zero (Link_ReceiveItem)

python -I tools/game_tests/diag_extra_receive.py <diag-src folder>
"""
import os, sys

src = sys.argv[1]
p = os.path.join(src, 'src', 'access', 'access.c')
s = open(p, encoding='utf-8').read()
anchor = 'static void Tick(void) {\n  Speech_Poll();\n'
assert s.count(anchor) == 1
add = '''  {  // DIAG (scratch copy only): room changes and item receipts
    static uint16 last_room = 0xffff; static uint8 last_item;
    char note[64];
    if (player_is_indoors && dungeon_room_index != last_room) {
      snprintf(note, sizeof(note), "diag room 0x%03X", dungeon_room_index);
      Speech_LogNote(note);
      last_room = dungeon_room_index;
    }
    if (link_receiveitem_index != last_item) {
      if (link_receiveitem_index) {
        snprintf(note, sizeof(note), "diag receive 0x%02X room 0x%03X", link_receiveitem_index, dungeon_room_index);
        Speech_LogNote(note);
      }
      last_item = link_receiveitem_index;
    }
  }
'''
s = s.replace(anchor, anchor + add)
open(p, 'w', encoding='utf-8', newline='\n').write(s)
print('added room and receive notes to', p)
