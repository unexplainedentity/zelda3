# Makes the diagnostic copy of the game used for the 2026-12-10 item-menu checks (docs/TESTING.md).
# Copies CMakeLists.txt, src, snes and third_party from the repo into <dest>/diag-src and adds three
# local-only log notes (never committed, never in the repo's own sources):
#   "# diag message 0xNNN state S module 0xMM room 0xRRR"  when a message loads (OnMessageLoaded)
#   "# diag state bottles a b c d sword .. shield .. mail .. hp .. pend .. cry .. bidx .. room .."
#       when bottles, equipment, heart pieces, pendants or crystals change (Tick)
#   "# diag replay running" / "# diag replay ended"  (main loop, from ZeldaRunFrame's return)
# All three only read game memory. Then build it, reusing the repo's downloaded SDL2 and Prism:
#   cmake -S <dest>/diag-src -B <dest>/diag-build -G "Visual Studio 17 2022" -A x64
#     -DFETCHCONTENT_SOURCE_DIR_SDL2=<repo>/build/_deps/sdl2-src
#     -DFETCHCONTENT_SOURCE_DIR_PRISM=<repo>/build/_deps/prism-src
#   cmake --build <dest>/diag-build --config Release
# Run <dest>/diag-build/Release/zelda3.exe with the repo as working directory.
# Usage: python -I tools/game_tests/make_diag_build.py <repo> <dest>
import shutil, sys, os
repo, dest = sys.argv[1], sys.argv[2]
src = os.path.join(dest, 'diag-src')
os.makedirs(src, exist_ok=True)
shutil.copy(os.path.join(repo, 'CMakeLists.txt'), src)
for d in ('src', 'snes', 'third_party'):
    shutil.copytree(os.path.join(repo, d), os.path.join(src, d), dirs_exist_ok=True)

def patch(path, anchor, add):
    s = open(path, encoding='utf-8').read()
    assert s.count(anchor) == 1, (path, anchor)
    open(path, 'w', encoding='utf-8', newline='\n').write(s.replace(anchor, anchor + add))

p = os.path.join(src, 'src', 'access', 'access.c')
patch(p, 'static void OnMessageLoaded(uint8_t state_at_entry) {\n', '''  {  // DIAG (scratch copy only)
    char note[64];
    snprintf(note, sizeof(note), "diag message 0x%03X state %d module 0x%02X room 0x%03X", dialogue_message_index, state_at_entry, main_module_index, dungeon_room_index);
    Speech_LogNote(note);
  }
''')
patch(p, 'static void Tick(void) {\n  Speech_Poll();\n', '''  {  // DIAG (scratch copy only): bottle contents and equipment changes
    static uint8 last[12]; static bool init;
    uint8 now[12] = { link_bottle_info[0], link_bottle_info[1], link_bottle_info[2], link_bottle_info[3],
      link_sword_type, link_shield_type, link_armor, link_heart_pieces, link_which_pendants, link_has_crystals,
      link_item_bottle_index, main_module_index == 1 || main_module_index == 0 };
    if (!init || memcmp(now, last, 11)) {
      char note[128];
      snprintf(note, sizeof(note), "diag state bottles %d %d %d %d sword %d shield %d mail %d hp %d pend 0x%02X cry 0x%02X bidx %d room 0x%03X",
        now[0], now[1], now[2], now[3], now[4], now[5], now[6], now[7], now[8], now[9], now[10], dungeon_room_index);
      Speech_LogNote(note);
      memcpy(last, now, 12); init = true;
    }
  }
''')
patch(os.path.join(src, 'src', 'main.c'), '    bool is_replay = ZeldaRunFrame(inputs);\n', '''    {  // DIAG (scratch copy only)
      extern void Speech_LogNote(const char *text);
      static bool was_replay;
      if (is_replay != was_replay)
        Speech_LogNote(is_replay ? "diag replay running" : "diag replay ended");
      was_replay = is_replay;
    }
''')
print('diagnostic sources in', src)
