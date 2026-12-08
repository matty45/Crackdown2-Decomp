# Experiment (tools untouched): the per-file LTCG model linked with /OPT:REF (c2's -optref once-referenced inline bonus)
# at a given effective inline threshold. The file's manifest functions are kept alive by phantom /GL callers (phantom.py)
# that c2 inlines nothing into; virtual functions stay alive through the stubs' references, as before; whatever has no
# callable C++ signature falls back to an /INCLUDE root (with the copy's /Dprivate=public mangling).
# usage (repo root): py -I vl_ref.py <exe> <threshold> [substring] [--keep DIR]
#   env VL_ROOTS=all   root every function of the file by /INCLUDE instead (the first experiment)
import collections, inspect, json, os, re, subprocess, sys
sys.path.insert(0, os.path.join(os.getcwd(), 'tools'))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import verify_ltcg, buildcache, coff
from verify_src import FLAGS, BIN, ROOT
import phantom

T = int(sys.argv[2]) if len(sys.argv) > 2 and sys.argv[2].isdigit() else int(os.environ.get('VL_T', '84'))
verify_ltcg.CD2_INLT = T
buildcache.cacheable = lambda s: False  # never share these images with the real model's cache
MAN = json.load(open(os.path.join(ROOT, 'config', 'matched_functions.json')))
ALL_ROOTS = os.environ.get('VL_ROOTS') == 'all'
PUBLIC = dict(zip('ABCDEFIJKLMN', 'QRSTUVQRSTUV'))  # private/protected member access codes -> public (the copy's)


def publicized(n):
    m = re.match(r'(\?[^@?][^@]*(?:@[^@]+)*@@)([A-Z])(.*)$', n)
    return m.group(1) + PUBLIC.get(m.group(2), m.group(2)) + m.group(3) if m else n


def ref_roots(srcpath, flags, d, env):
    obj = os.path.join(d, 'roots_plain.obj')
    r = subprocess.run([os.path.join(BIN, 'cl.exe')] + flags + ['/Dprivate=public', '/Dprotected=public', '/Fo' + obj,
                       srcpath], env=env, capture_output=True, text=True)
    if r.returncode:
        raise RuntimeError(r.stdout[-1500:])
    return sorted({n for n, _, _ in coff.functions(obj)})


def keep_model(srcpath, plain_obj, flags, d, env):
    """(text to append to the copy, /INCLUDE roots)"""
    env_roots = ['?VerifyLtcgConstRegs@@YANXZ', '?VerifyLtcgPoolSeed@@YAMM@Z', '?g_vl_keep@@3QBQBHB']
    if ALL_ROOTS:
        return '', ref_roots(srcpath, flags, d, env) + env_roots
    rel = os.path.relpath(srcpath, ROOT).replace(os.sep, '/')
    entries = MAN['files'].get(rel, [])
    names = [n for n, _, _ in coff.functions(plain_obj)]
    virt = set(verify_ltcg.virtual_functions(plain_obj))
    keep = []
    kept_addr = {}
    virt_roots = []
    for e in entries:
        for n in names:
            if verify_ltcg.symbol_matches(e['symbol'], n):
                if n not in virt or n.startswith('??1'):
                    keep.append(n)
                    kept_addr[n] = int(e['address'], 16)
                else:
                    virt_roots.append(publicized(n))  # a vtable takes its address in CD2
                break
    counts = {n: 1 for n in keep}
    multi_roots = []
    here = collections.Counter(sym for name in names for off, t, sym, add in relocs_of(plain_obj, name)
                               if t == 0x06)
    if KEPT_CD2:
        refs = cd2_refs()
        for n, a in kept_addr.items():
            counts[n] = max(0 if here.get(n, 0) and n not in FORCE_KEEP else 1,
                            min(KEPT_CD2, refs.get(a, 0) - here.get(n, 0)))
    if MULTI:
        multi = multi_ref_callees(entries, plain_obj)
        if MULTI_MODE == 'root':
            multi_roots = [publicized(n) for n in multi if n not in counts]
        else:
            for sym, n in multi.items():
                want = FORCE if FORCE else min(MAX_PHANTOM, n - here.get(sym, 0))
                counts[sym] = max(counts.get(sym, 0), want)
        counts = {k: v for k, v in counts.items() if v > 0}
    text, roots, fallback = phantom.phantom_text(sorted(counts), counts)
    cl_cmd = [os.path.join(BIN, 'cl.exe')] + flags + ['/Dprivate=public', '/Dprotected=public']
    text, roots, fallback = phantom.checked(open(srcpath).read(), text, roots, fallback, cl_cmd,
                                            os.path.join(d, 'phantom_check.cpp'), env)
    return text, roots + [publicized(n) for n in fallback] + multi_roots + virt_roots + env_roots


MULTI_MODE = os.environ.get('VL_MULTI_MODE', 'root')
FORCE = int(os.environ.get('VL_PH_FORCE', '0'))
KEPT_CD2 = int(os.environ.get('VL_KEPT_CD2', '0'))
FORCE_KEEP = set()  # kept functions a first link discarded: they get one phantom reference  # cap; 0 = one phantom reference per kept function
_CD2_REFS = None


def cd2_refs():
    """{target: number of b/bl sites in CD2's code} (unconditional relative branches: calls and tail calls)"""
    global _CD2_REFS
    if _CD2_REFS is None:
        import cd2, struct
        path = os.path.join(ROOT, 'build', 'cd2', 'opt_ref_cd2_refs.json')  # derived from the game: never in the repo
        if os.path.exists(path):
            _CD2_REFS = {int(k): v for k, v in json.load(open(path)).items()}
        else:
            out = collections.Counter()
            for lo, hi in verify_ltcg.CD2_CODE:
                data = cd2.read(lo, hi - lo)
                ws = struct.unpack('>%dI' % ((hi - lo) // 4), data[:(hi - lo) // 4 * 4])
                for i, w in enumerate(ws):
                    if w >> 26 == 18 and not w & 2:
                        disp = w & 0x03FFFFFC
                        disp = disp - 0x04000000 if disp & 0x02000000 else disp
                        t = (lo + 4 * i + disp) & 0xFFFFFFFF
                        if not lo <= t < hi or True:
                            out[t] += 1
            _CD2_REFS = dict(out)
            json.dump({str(k): v for k, v in _CD2_REFS.items()}, open(path, 'w'))
    return _CD2_REFS


MAX_PHANTOM = int(os.environ.get('VL_MAXPH', '8'))
_RELOCS = {}


def relocs_of(plain_obj, name):
    import relocs
    if plain_obj not in _RELOCS:
        _RELOCS[plain_obj] = relocs.Obj(plain_obj, {})
    return _RELOCS[plain_obj].relocations(name)


MULTI = os.environ.get('VL_MULTI', '1') == '1'


def callee_addresses(entries, plain_obj):
    """{callee symbol: CD2 address} from the calls of the file's manifest functions (callee_pairs)"""
    return {sym: addr for sym, addr in callee_pairs(entries, plain_obj)}


def multi_ref_callees(entries, plain_obj):
    import cd2
    refs = cd2_refs()
    taken = verify_ltcg.taken_addresses(cd2.read)
    out = {}
    for sym, addr in callee_pairs(entries, plain_obj):
        n = refs.get(addr, 0)
        if n >= 2 or verify_ltcg.is_taken(taken, addr, 4):
            out[sym] = max(out.get(sym, 0), n if n >= 2 else MAX_PHANTOM)
    return out


def callee_pairs(entries, plain_obj):
    """[(callee symbol, CD2 address)]: every call of a plain-exact manifest function of the file pairs the callee's
    symbol with CD2's target; a function exact only otherwise pairs its calls in order when both have as many."""
    import cd2, relocs
    robj = relocs.Obj(plain_obj, {})
    compiled = list(coff.functions(plain_obj))
    out = []
    for e in entries:
        found = [(n, c, rel) for n, c, rel in compiled if verify_ltcg.symbol_matches(e['symbol'], n)]
        if not found:
            continue
        name, code, rel = found[0]
        va = int(e['address'], 16)
        target = cd2.read(va, e['size'])
        if coff.compare(code, target, rel)[0]:
            out += [(sym, addr) for sym, addr, kind, _ in relocs.resolve(robj, name, target, va)[0]
                    if kind in ('call', 'branch')]
            continue
        ws = verify_ltcg.words(target)
        theirs = []
        for i, w in enumerate(ws):
            if w >> 26 == 18 and w & 1:
                disp = w & 0x03FFFFFC
                disp = disp - 0x04000000 if disp & 0x02000000 else disp
                theirs.append((disp if w & 2 else va + 4 * i + disp) & 0xFFFFFFFF)
        ours = [sym for off, t, sym, add in sorted(robj.relocations(name))
                if t == relocs.REL24 and off + 4 <= len(code) and code[off + 3] & 1]
        if len(ours) == len(theirs):
            out += [(sym, addr) for sym, addr in zip(ours, theirs) if consistent(sym, addr)]
    return out


_BY_ADDR = None


def consistent(sym, addr):
    """False when CD2's address is a manifest function that sym does not name (an order pairing gone wrong)"""
    global _BY_ADDR
    if _BY_ADDR is None:
        _BY_ADDR = {}
        for f, fl in MAN['files'].items():
            for e in fl:
                _BY_ADDR.setdefault(int(e['address'], 16), []).append(e['symbol'])
    names = _BY_ADDR.get(addr)
    return names is None or any(verify_ltcg.symbol_matches(p, sym) for p in names)


def roots_rsp(d, roots):
    p = os.path.join(d, 'roots.rsp')
    open(p, 'w').write(''.join('/INCLUDE:%s\n' % n for n in roots))
    return '@' + p


src = inspect.getsource(verify_ltcg.build_ltcg)
FNESC = os.environ.get('VL_FNESC', 'all')


def function_escapes(srcpath, plain_obj):
    """The static/free functions whose address the model takes. 'all': every one the file defines (the NOREF
    model's rule). 'cd2': only those whose CD2 address is known (a manifest entry of the file, or a call of a
    plain-exact function paired with CD2's target) and taken in CD2 (code builds it or data holds it)."""
    qs = verify_ltcg.function_symbols(plain_obj)
    if FNESC == 'all':
        return qs
    import cd2
    rel = os.path.relpath(srcpath, ROOT).replace(os.sep, '/')
    entries = MAN['files'].get(rel, [])
    taken = verify_ltcg.taken_addresses(cd2.read)
    addr_of = {}
    names = [n for n, _, _ in coff.functions(plain_obj)]
    for e in entries:
        for n in names:
            if verify_ltcg.symbol_matches(e['symbol'], n):
                addr_of[n] = int(e['address'], 16)
                break
    addr_of.update(callee_addresses(entries, plain_obj))
    keep = set()
    for n, a in addr_of.items():
        m = re.match(r'\?([A-Za-z_]\w*)@((?:[A-Za-z_]\w*@)*)@([SKCY])', n)
        if m and verify_ltcg.is_taken(taken, a, 4):
            scopes = [x for x in m.group(2).split('@') if x]
            keep.add('::' + '::'.join(list(reversed(scopes)) + [m.group(1)]))
    return [q for q in qs if q in keep]


reps = [
    ("    globs = [g for g in data_symbols(plain_obj) if escapes is None or g in escapes] + function_symbols(plain_obj)",
     "    globs = [g for g in data_symbols(plain_obj) if escapes is None or g in escapes] + function_escapes(srcpath, plain_obj)"),
    ("'/OPT:NOREF'", "'/OPT:REF'"),
    ("'/PDB:' + os.path.join(d, 't.pdb'), inline,", "'/PDB:' + os.path.join(d, 't.pdb'), inline, roots_rsp(d, roots),"),
    ("    text = escape_copy(open(srcpath).read(), globs)\n",
     "    text = escape_copy(open(srcpath).read(), globs)\n    extra, roots = keep_model(srcpath, plain_obj, flags, d, env)\n    text += extra\n"),
    ("    outputs = {ext:", "    refs = [x for x in refs if not x.startswith('??1')]\n    outputs = {ext:"),
    ("        names = (names - dup) | unres",
     "        bad = unres & set(roots)  # a name that cannot be rooted: drop it, never stub it\n"
     "        roots[:] = [x for x in roots if x not in bad]\n"
     "        names = (names - dup) | (unres - bad)"),
]
for a, b in reps:
    assert src.count(a) == 1, a
    src = src.replace(a, b)
ns = dict(vars(verify_ltcg))
ns.update(keep_model=keep_model, roots_rsp=roots_rsp, function_escapes=function_escapes)
exec(compile(src, 'build_ltcg_ref', 'exec'), ns)
_build_ref = ns['build_ltcg']


def build_ltcg_two_pass(srcpath, plain_obj, *a, **k):
    """Link; if a kept manifest function of the file was discarded (every reference in the model inlined), give it
    one phantom reference and link again."""
    lt = _build_ref(srcpath, plain_obj, *a, **k)
    rel = os.path.relpath(srcpath, ROOT).replace(os.sep, '/')
    names = [n for n, _, _ in coff.functions(plain_obj)]
    have = [n for _, n in lt[1]]
    missing = set()
    for e in MAN['files'].get(rel, []):
        hit = [n for n in names if verify_ltcg.symbol_matches(e['symbol'], n)]
        if hit and not any(verify_ltcg.symbol_matches(e['symbol'], h) for h in have):
            missing.add(hit[0])
    if missing - FORCE_KEEP:
        FORCE_KEEP.update(missing)
        lt = _build_ref(srcpath, plain_obj, *a, **k)
    return lt


verify_ltcg.build_ltcg = build_ltcg_two_pass

if __name__ == '__main__':
    sys.argv = [sys.argv[0], sys.argv[1]] + sys.argv[3:]
    verify_ltcg.main()
