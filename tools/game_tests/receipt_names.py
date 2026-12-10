# For each item that sets a picture-only piece of gear, print its receipt message id and which
# name words that message contains. Prints only words from WORDS, never message text.
import re, sys
repo = sys.argv[1]
misc = open(repo + '/src/misc.c', encoding='utf-8').read()
anc = open(repo + '/src/ancilla.c', encoding='utf-8').read()
def table(src, name):
    m = re.search(r'%s\[\d+\]\s*=\s*\{(.*?)\};' % name, src, re.S)
    return [int(x, 0) for x in re.findall(r'-?0x[0-9a-fA-F]+|-?\d+', m.group(1))]
loc = table(misc, 'kMemoryLocationToGiveItemTo')
val = table(misc, 'kValueToGiveItemTo')
msg = table(anc, 'kReceiveItemMsgs')
VARS = {0xF359: 'sword', 0xF35A: 'shield', 0xF35B: 'armor', 0xF354: 'gloves', 0xF355: 'boots',
        0xF356: 'flippers', 0xF357: 'moon pearl'}
WORDS = ['sword', 'shield', 'mail', 'armor', 'tunic', 'clothes', 'shoes', 'boots', 'pegasus', 'glove',
         'mitt', 'flippers', 'zora', 'pearl', 'master', 'tempered', 'golden', 'gold', 'fighter',
         'red', 'blue', 'green', 'mirror', 'fire', 'dash', 'run', 'swim', 'lift', 'level', 'stronger', 'power']
lines = {}
for ln in open(repo + '/assets/dialogue.txt', encoding='utf-8'):
    n, _, rest = ln.partition(': ')
    if n.strip().isdigit(): lines[int(n) - 1] = rest.lower()
for j in range(76):
    a = loc[j] & 0xFFFF
    if a in VARS:
        m = msg[j]
        text = lines.get(m, '') if m >= 0 else ''
        found = [w for w in WORDS if re.search(r'\b' + w + r'\b', text)]
        print('item 0x%02X: %-10s = %3d, message %s: %s' % (j, VARS[a], val[j], ('0x%X' % m) if m >= 0 else 'none', ', '.join(found) or '-'))
