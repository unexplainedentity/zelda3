"""Diagnostic copy only: adds a read-only note to an existing diagnostic copy (make_diag_build.py
output) each time one of the counters pickups feed goes up between two frames:

  "# diag gain rupees +N"    link_rupees_goal
  "# diag gain keys +N"      link_num_keys (also goes up on entering a dungeon that has keys)
  "# diag gain bombs +N"     link_bomb_filler
  "# diag gain arrows +N"    link_arrow_filler
  "# diag gain hearts +N"    link_hearts_filler
  "# diag gain magic +N"     link_magic_filler
  "# diag gain capacity +N"  link_health_capacity
  "# diag gone 0xTT"         a sprite of a pickup type (0xD8 to 0xE6) left its slot

The fillers drain into the counts in the same frame, so a gain can be up to 2 less than the
amount picked up, and nothing at all when the count is already full (a heart at full health, a
single bomb). Every pickup from the world also empties its sprite slot that frame, so the "gone"
note is evidence that doesn't depend on the counters (an item fading out gives one too, but no
pickup line). The notes come before Pickups_Tick in the same frame, so a pickup's own gain
is logged just before its line. pickups_analyze.py pairs them.

python -I tools/game_tests/diag_extra_counters.py <diag-src folder>
"""
import os, sys

src = sys.argv[1]
p = os.path.join(src, 'src', 'access', 'access.c')
s = open(p, encoding='utf-8').read()
anchor = 'static void Tick(void) {\n  Speech_Poll();\n'
assert s.count(anchor) == 1
add = '''  {  // DIAG (diagnostic copy only): counter gains, for checking pickups
    static const char *const kNames[7] = {"rupees", "keys", "bombs", "arrows", "hearts", "magic", "capacity"};
    static int last[7]; static bool init;
    int now[7] = { link_rupees_goal, link_num_keys, link_bomb_filler, link_arrow_filler,
                   link_hearts_filler, link_magic_filler, link_health_capacity };
    for (int i = 0; i < 7; i++) {
      if (init && now[i] > last[i]) {
        char note[48];
        snprintf(note, sizeof(note), "diag gain %s +%d", kNames[i], now[i] - last[i]);
        Speech_LogNote(note);
      }
      last[i] = now[i];
    }
    static uint8 last_type[16];
    for (int k = 0; k < 16; k++) {
      uint8 t = sprite_state[k] ? sprite_type[k] : 0;
      if (init && last_type[k] >= 0xD8 && last_type[k] <= 0xE6 && t != last_type[k]) {
        char note[32];
        snprintf(note, sizeof(note), "diag gone 0x%02X", last_type[k]);
        Speech_LogNote(note);
      }
      last_type[k] = t;
    }
    init = true;
  }
'''
s = s.replace(anchor, anchor + add)
open(p, 'w', encoding='utf-8', newline='\n').write(s)
print('added counter-gain notes to', p)
