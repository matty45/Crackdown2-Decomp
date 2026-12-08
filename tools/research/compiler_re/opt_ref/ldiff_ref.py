# LTCG diff under the per-file /OPT:REF model (vl_ref.py; env VL_* as there):
# py -I ldiff_ref.py src/file.cpp 0xADDR [0xADDR...]   (run from repo root)
# Builds the per-file LTCG model exactly like `check --ltcg` and prints CD2 vs model disassembly side by side.
import os, re, subprocess, sys
sys.path.insert(0, os.path.join(os.getcwd(), 'tools'))
import cd2, verify_ltcg
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import vl_ref
from verify_ltcg import symbol_matches
src = sys.argv[1]
addrs = [int(a, 16) for a in sys.argv[2:]]
funcs = cd2.mapped(src)
read = cd2.read
obj = cd2.compile_file(src)
sizes = cd2.compile_sizes(src, os.path.dirname(obj), cd2.env())
consts = verify_ltcg.direct_constants(read, funcs)
d = cd2.scratch_dir('ltcg', os.path.basename(src))
lt = verify_ltcg.build_model(os.path.join(cd2.ROOT, src), obj, funcs, read, consts, d, cd2.env(), sizes,
                             extra_flags=cd2.file_flags(src),
                             deps=verify_ltcg.dependencies(src, obj, d, cd2.env(), cd2.manifest()))[0]
ltread, fs = lt[0], lt[1]
exe = os.path.join(d, 't.pe')
DUMP = os.path.join(cd2.BIN, 'dumpbin.exe')

def dis(path, a, n):
    out = subprocess.run([DUMP, '/nologo', '/disasm', '/range:0x%X,0x%X' % (a, a + n - 1), path], env=cd2.env(),
                         capture_output=True, text=True).stdout
    rows = []
    for l in out.splitlines():
        m = re.match(r'\s+([0-9A-F]{8}): ([0-9A-F]{8}) (.*)$', l)
        if m:
            rows.append((int(m.group(1), 16), int(m.group(2), 16), re.sub(r'\s+', ' ', m.group(3)).strip()))
    return rows

for va in addrs:
    f = [x for x in funcs if int(x['address'], 16) == va][0]
    size = f['size']
    la = [a for a, n in fs if symbol_matches(f['symbol'], n)]
    if not la:
        print('not in LTCG image', f['symbol']); continue
    la = la[0]; print('model at 0x%X' % la, [n for a, n in fs if a == la])
    nxt = [x for x, _ in fs if x > la]
    ln = (nxt[0] - la) if nxt else size + 64
    c = verify_ltcg.compare_at(ltread, la, nxt[0] if nxt else None, read(va, size), va)
    print('== %s 0x%08X  %d/%d words%s' % (f['symbol'], va, c[1], c[2], '  EXACT' if c[0] else ''))
    t = dis(cd2.EXE, va, size)
    m = dis(exe, la, ln)
    while m and m[-1][1] == 0:
        m.pop()
    mt = verify_ltcg.masked([w for _, w, _ in t], va)
    ml = verify_ltcg.masked([w for _, w, _ in m], la)
    for i in range(max(len(t), len(m))):
        a = t[i][2] if i < len(t) else ''
        b = m[i][2] if i < len(m) else ''
        same = i < len(mt) and i < len(ml) and mt[i] == ml[i]
        print('%08X %-42s %-42s %s' % (t[i][0] if i < len(t) else 0, a[:42], b[:42], '' if same else '<-'))
