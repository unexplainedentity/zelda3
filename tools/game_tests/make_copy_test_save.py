"""Make a local test save with slot 2 empty, for the copy list's "n of m".

python -I tools/game_tests/make_copy_test_save.py <source sram.dat> <output sram.dat>

Slot 2 and its mirror are zeroed, as the game's own erase does (SelectFile_Func16,
src/select_file.c:133). Slots 1 and 3 must be in use and are copied unchanged. The copy
list then holds slot 1, slot 3 and Cancel. This is a test file, not mod code.
"""
import struct
import sys

src, dst = sys.argv[1], sys.argv[2]
data = bytearray(open(src, "rb").read())
for k in (0, 2):
    assert struct.unpack_from("<H", data, k * 0x500 + 0x3E5)[0] == 0x55AA, f"slot {k + 1} is not in use"
k = 1
data[k * 0x500:(k + 1) * 0x500] = bytes(0x500)
data[k * 0x500 + 0xF00:(k + 1) * 0x500 + 0xF00] = bytes(0x500)
open(dst, "wb").write(data)
print("slot 2 emptied; slots 1 and 3 unchanged")
