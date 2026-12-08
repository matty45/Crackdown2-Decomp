# Side-by-side of a whole-program model image (kept dir) against CD2: py -I wdiff.py KEEPDIR 0xADDR [...]
import json, os, re, subprocess, sys
sys.path.insert(0, os.path.join(os.getcwd(), 'tools'))
import cd2, verify_ltcg
from verify_ltcg import symbol_matches
keep = sys.argv[1]
man = json.load(open('config/matched_functions.json'))
entries = {int(e['address'], 16): e for fl in man['files'].values() for e in fl}
fs = verify_ltcg.map_functions(os.path.join(keep, 't.map'))  # [(addr, symbol, object)]
exe = os.path.join(keep, 't.pe')
DUMP = os.path.join(cd2.BIN, 'dumpbin.exe')


def dis(path, a, n):
    out = subprocess.run([DUMP, '/nologo', '/disasm', '/range:0x%X,0x%X' % (a, a + n - 1), path], env=cd2.env(),
                         capture_output=True, text=True).stdout
    return [(int(m.group(1), 16), int(m.group(2), 16), re.sub(r'\s+', ' ', m.group(3)).strip())
            for m in (re.match(r'\s+([0-9A-F]{8}): ([0-9A-F]{8}) (.*)$', l) for l in out.splitlines()) if m]


for arg in sys.argv[2:]:
    va = int(arg, 16)
    e = entries[va]
    hits = sorted(a for a, n, *_ in fs if symbol_matches(e['symbol'], n))
    if not hits:
        print('not in image', e['symbol'])
        continue
    la = hits[0]
    nxt = min([a for a, *_ in fs if a > la] or [la + e['size'] + 64])
    t, m = dis(cd2.EXE, va, e['size']), dis(exe, la, nxt - la)
    print('== %s CD2 0x%08X model 0x%08X' % (e['symbol'], va, la))
    for i in range(max(len(t), len(m))):
        a = t[i][2] if i < len(t) else ''
        b = m[i][2] if i < len(m) else ''
        print('%-46s %-46s' % (a[:46], b[:46]))
