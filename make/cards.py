# python cards.py : assets/cards/*.txt -> src/cards.inc
import ast, re
from pathlib import Path
R = Path(__file__).parent.parent
u = lambda x: ''.join(ast.literal_eval(l) for l in x.split('\n') if l.startswith('"'))
po = (R / '../scary-lab/game/american.po').read_text('utf8')
was = {k: u(s) for f, k, s in re.findall(r'msgctxt "([^"/]*)/0x([0-9A-F]+)"\nmsgid .*?\nmsgstr (".*?)(?=\n\n|\Z)', po, re.S) if f.startswith('0691181643bace08')}
c = lambda s: '"' + ''.join(chr(b) if 32 <= b < 127 and b not in (34, 92) else f'\\{b:03o}' for b in s.encode()) + '"'
def key(s):
    h = 0xcbf29ce484222325
    for b in s.encode(): h = (h ^ b) * 0x100000001b3 & (1 << 64) - 1
    return h


new = {}
for f in ('story', 'world', 'tasks'):
    for l in (R / f'assets/cards/{f}.txt').read_text('utf8').splitlines():
        if l: new.setdefault(was[l[:8]], l[9:])
(R / 'src/cards.inc').write_text(''.join(f'{{0x{key(a):016x}, {c(b)}}},\n' for a, b in sorted(new.items())), 'ascii', newline='\n')
assert len({key(a) for a in new}) == len(new)
print(len(new))
