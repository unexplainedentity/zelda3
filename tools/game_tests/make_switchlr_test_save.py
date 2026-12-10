"""Make a local test save for the ItemSwitchLR Up patch (2026-12-10).

python -I tools/game_tests/make_switchlr_test_save.py <source sram.dat> <output sram.dat>

Slot 1 of the source is changed so that Link owns only the blue boomerang (item slot 2,
column 2): item slots 1-20 ($7EF340-$7EF353) are cleared, then $7EF341 = 1. Nothing is
owned in column 1, so without the patch Up from an unassigned X, L or R never ends.
The X, L and R choices and the grid order are RAM only ($656-$658, $225), so they start
unassigned and in grid order. The checksum is fixed as Intro_FixCksum (src/select_file.c:157)
does. Slots 2 and 3 are copied unchanged. A test file, not mod code.
"""
import struct
import sys

SLOT = 0  # slot 1
ITEMS, BOOMERANG = 0x340, 0x341

src, dst = sys.argv[1], sys.argv[2]
data = bytearray(open(src, "rb").read())
base = SLOT * 0x500
assert struct.unpack_from("<H", data, base + 0x3E5)[0] == 0x55AA, "slot 1 is not in use"
data[base + ITEMS:base + ITEMS + 20] = bytes(20)
data[base + BOOMERANG] = 1
words = struct.unpack_from("<639H", data, base)
struct.pack_into("<H", data, base + 0x4FE, (0x5A5A - sum(words)) & 0xFFFF)
assert sum(struct.unpack_from("<640H", data, base)) & 0xFFFF == 0x5A5A
open(dst, "wb").write(data)
print("slot 1: only the blue boomerang; checksum fixed")
