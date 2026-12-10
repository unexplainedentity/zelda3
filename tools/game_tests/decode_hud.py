import re, sys
src = open(sys.argv[1], encoding='utf-8').read()
def table(name):
    m = re.search(r'%s\[\d*\]\s*=\s*\{(.*?)\};' % name, src, re.S)
    return [int(x, 16) for x in re.findall(r'0x[0-9a-fA-F]+', m.group(1))]
def ch(t):
    lo = t & 0x3ff
    if 0x150 <= lo <= 0x169: return chr(ord("A") + lo - 0x150)
    if lo in (0xf5, 0x7f): return " "
    return '{%02x}' % lo
for name, rowlen in [('kHudItemText', 16), ('kHudBottlesItemText', 16), ('kHudMushroomItemText', 16),
                     ('kHudFluteItemText', 16), ('kHudMirrorItemText', 16), ('kHudBowItemText', 16),
                     ('kHudAbilityText', 10), ('kHudGlovesText', 10), ('kHudEquipmentDungeonItemText', 8)]:
    t = table(name)
    print(name)
    for i in range(0, len(t), rowlen):
        r = t[i:i+rowlen]
        h = rowlen // 2 if rowlen == 16 else 5
        print('  %2d: [%s] [%s]' % (i // rowlen, ''.join(ch(x) for x in r[:h]), ''.join(ch(x) for x in r[h:])))
