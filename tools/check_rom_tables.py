"""Find the port's item-menu and item-message tables in the original ROM.

Usage: python -I tools/check_rom_tables.py zelda3.sfc

Each table below is read from the C source, turned into the bytes the SNES
would hold (little-endian words, -1 as 0xFFFF), and searched for in the ROM.
A table found once, at an address in the bank its code lives in, is data the
port copied from the original game. The script prints addresses and counts
only, never game text. See docs/TESTING.md, "ROM table check".
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# (source file, table name). Element size comes from the declaration.
TABLES = [
    ("src/hud.c", "kHudBottlesItemText"),
    ("src/hud.c", "kHudBowItemText"),
    ("src/hud.c", "kHudItemText"),
    ("src/hud.c", "kHudFluteItemText"),
    ("src/hud.c", "kHudItemPalaceItem"),
    ("src/ancilla.c", "kReceiveItemMsgs"),
    ("src/ancilla.c", "kReceiveItemMsgs2"),
    ("src/ancilla.c", "kReceiveItemMsgs3"),
    ("src/sprite_main.c", "kShopKeeper_GiveItemMsgs"),
    ("src/sprite_main.c", "kShopKeeperWhere"),
]

SIZES = {"uint8": 1, "int8": 1, "uint16": 2, "int16": 2, "ItemBoxGfx": 2}


def read_table(path, name):
    text = (ROOT / path).read_text(encoding="utf-8")
    m = re.search(r"(\w+)\s+" + re.escape(name) + r"\s*\[[^\]]*\]\s*=\s*\{(.*?)\};", text, re.S)
    if not m:
        raise SystemExit(f"{name} not found in {path}")
    ctype, body = m.group(1), m.group(2)
    body = re.sub(r"//[^\n]*", "", body)
    values = [int(v, 0) for v in re.findall(r"-?(?:0x[0-9a-fA-F]+|\d+)", body)]
    size = SIZES[ctype]
    data = b"".join((v & (0xFF if size == 1 else 0xFFFF)).to_bytes(size, "little") for v in values)
    return ctype, values, data


def lorom(offset):
    return f"${0x80 | (offset // 0x8000):02X}:{0x8000 + offset % 0x8000:04X}"


def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    rom = Path(sys.argv[1]).read_bytes()
    if len(rom) % 0x8000 == 512:
        rom = rom[512:]  # copier header
    for path, name in TABLES:
        ctype, values, data = read_table(path, name)
        hits = [m.start() for m in re.finditer(re.escape(data), rom)]
        layout = ""
        if not hits and len(data) == 2 * len(values):
            # Some 16-bit tables are stored as all low bytes, then all high bytes.
            split = bytes(v & 0xFF for v in values) + bytes((v >> 8) & 0xFF for v in values)
            hits = [m.start() for m in re.finditer(re.escape(split), rom)]
            layout = " as low bytes then high bytes"
        where = ", ".join(f"{lorom(h)} (file 0x{h:05X})" for h in hits[:6]) or "not found"
        more = f" (+{len(hits) - 6} more)" if len(hits) > 6 else ""
        print(f"{name:28} {ctype:10} {len(values):3} entries, {len(data):4} bytes: {len(hits)} hit(s){layout}: {where}{more}")


if __name__ == "__main__":
    main()
