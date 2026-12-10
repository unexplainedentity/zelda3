"""Scratch only: adds a read-only note to an existing diagnostic copy when a heart container
sprite (type 0xEA, Sprite_HeartContainer) becomes active: "# diag heart container slot N z Z".

python -I tools/game_tests/diag_extra_heart.py <diag-src folder>
"""
import os, sys

src = sys.argv[1]
p = os.path.join(src, 'src', 'access', 'access.c')
s = open(p, encoding='utf-8').read()
anchor = 'static void Tick(void) {\n  Speech_Poll();\n'
assert s.count(anchor) == 1
add = '''  {  // DIAG (scratch copy only): a heart container sprite appears
    static bool shown[16];
    for (int k = 0; k < 16; k++) {
      bool on = sprite_state[k] != 0 && sprite_type[k] == 0xEA;
      if (on && !shown[k]) {
        char note[64];
        snprintf(note, sizeof(note), "diag heart container slot %d z %d", k, sprite_z[k]);
        Speech_LogNote(note);
      }
      shown[k] = on;
    }
  }
'''
s = s.replace(anchor, anchor + add)
open(p, 'w', encoding='utf-8', newline='\n').write(s)
print('added heart container note to', p)
