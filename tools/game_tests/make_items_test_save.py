"""Make a local test save for the item-menu names never seen in play.

python -I tools/game_tests/make_items_test_save.py <source sram.dat> <output sram.dat>

Slot 1 of the source is changed: bow level 2 (bow and arrows) with 0 arrows, so the game's own
HUD refresh must lower it to level 1 ("BOW"); bottles 3, 5, 7 and 1 (Life Medicine, Cure-All
Medicine, Bee, Mushroom); bottle 1 selected. The checksum is fixed the way Intro_FixCksum
(src/select_file.c:157) does, so Intro_ValidateSram keeps the slot. Slots 2 and 3 are copied
unchanged. This is a test file, not mod code: the mod still never writes game memory.
"""
import struct
import sys

SLOT = 0  # slot 1
OFFS = {"bow": 0x340, "bottle_index": 0x34F, "bottles": 0x35C, "arrows": 0x377}

src, dst = sys.argv[1], sys.argv[2]
data = bytearray(open(src, "rb").read())
base = SLOT * 0x500
assert struct.unpack_from("<H", data, base + 0x3E5)[0] == 0x55AA, "slot 1 is not in use"
data[base + OFFS["bow"]] = 2
data[base + OFFS["arrows"]] = 0
data[base + OFFS["bottles"]:base + OFFS["bottles"] + 4] = bytes([3, 5, 7, 1])
data[base + OFFS["bottle_index"]] = 1
words = struct.unpack_from("<639H", data, base)
struct.pack_into("<H", data, base + 0x4FE, (0x5A5A - sum(words)) & 0xFFFF)
assert sum(struct.unpack_from("<640H", data, base)) & 0xFFFF == 0x5A5A
open(dst, "wb").write(data)
print("slot 1: bow 2, arrows 0, bottles 3 5 7 1, bottle index 1; checksum fixed")
