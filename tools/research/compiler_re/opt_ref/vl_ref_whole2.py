# Experiment (tools untouched): the whole-program LTCG model linked with /OPT:REF at an effective threshold.
# References: the program's own (every source's code) plus phantom calls only for what CD2 has more of: a function
# with a known CD2 address (a manifest entry, or a callee paired through a plain-exact caller) gets
# max(0, CD2's call/tail-branch sites - the program's plain call sites) phantom calls, hosted by one source that can
# name it; a manifest function nothing in the program references gets one, to stay alive. Kept virtuals are rooted
# (a vtable takes their address). Function escapes follow CD2 evidence (vl_ref.function_escapes, VL_FNESC=cd2).
# usage (repo root): py -I vl_ref_whole2.py <exe> <threshold> [--keep DIR]
import collections, inspect, os, re, sys, threading
sys.path.insert(0, os.path.join(os.getcwd(), 'tools'))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.environ.setdefault('VL_FNESC', 'cd2')
import vl_ref
import phantom
import verify_ltcg, buildcache, coff, relocs
from verify_src import FLAGS, ROOT, BIN

CAP = int(os.environ.get('VL_CAP', '16'))
KEEP_ALL = os.environ.get('VL_KEEP_ALL', '1') == '1'  # every kept function gets at least one phantom
ROOTS = {}
LOCK = threading.Lock()
PLAN = {}  # src -> {symbol: phantom count}
_READY = False


USE_NOREF = os.environ.get('VL_USE_NOREF', '1') == '1'
IL_COUNTS = os.environ.get('VL_IL_COUNTS', '0') == '1'
NOREF = os.environ.get('VL_NOREF_IMAGE', os.path.join(ROOT, 'build', 'cd2', 'vn'))


def noref_pairs():
    """[(model symbol, CD2 address)] from the NOREF whole-program image: every manifest function exact there pairs each
    call and tail branch with CD2's at the same offset (LTCG-only functions included)."""
    import cd2
    mp, pe = os.path.join(NOREF, 't.map'), os.path.join(NOREF, 't.pe')
    if not os.path.exists(pe):
        return []
    read = verify_ltcg.image_reader(pe)
    fs = verify_ltcg.map_functions(mp)
    byaddr = {a: n for a, n, *_ in fs}
    starts = sorted(byaddr)
    import bisect
    out = []
    for src, fl in vl_ref.MAN['files'].items():
        for e in fl:
            hits = [a for a, n, *_ in fs if verify_ltcg.symbol_matches(e['symbol'], n)]
            if not hits:
                continue
            a = hits[0]
            i = bisect.bisect_right(starts, a)
            nxt = starts[i] if i < len(starts) else None
            va = int(e['address'], 16)
            target = cd2.read(va, e['size'])
            ok = verify_ltcg.compare_at(read, a, nxt, target, va)
            if not ok[0]:
                continue
            ours, theirs = verify_ltcg.words(read(a, len(target))), verify_ltcg.words(target)
            for k, (w, t) in enumerate(zip(ours, theirs)):
                if w >> 26 != 18 or w & 2 or t >> 26 != 18:
                    continue
                def dest(x, base):
                    d = x & 0x03FFFFFC
                    d = d - 0x04000000 if d & 0x02000000 else d
                    return (base + 4 * k + d) & 0xFFFFFFFF
                mt, ct = dest(w, a), dest(t, va)
                if a <= mt < a + len(target):
                    continue  # a branch inside the function
                sym = byaddr.get(mt)
                if sym:  # the function is exact here, so its calls pair by position (folded bodies included)
                    out.append((sym, ct, src))
    return out


_NORM = {}


def norm(n):
    """A key for a decorated name that ignores member access (the model copies are compiled with
    /Dprivate=public, the plain objects are not): its undecorated declaration without the access keyword."""
    k = _NORM.get(n)
    if k is None:
        u = verify_ltcg.undecorated(n) or n
        k = re.sub(r'^(?:public|protected|private): ', '', u)
        _NORM[n] = k
    return k


def plan(env):
    """Assign every phantom to one hosting source (run once, before the per-source compiles)."""
    global _READY
    with LOCK:
        if _READY:
            return
        import cd2
        refs = vl_ref.cd2_refs()
        sources = verify_ltcg.whole_sources()
        d = os.path.join(ROOT, 'build', 'cd2', 'vlref_plain')
        os.makedirs(d, exist_ok=True)
        here = collections.Counter()
        objs = {}
        for src in sources:
            obj = os.path.join(d, verify_ltcg.whole_tag(src) + '.obj')
            r = buildcache.compile(verify_ltcg.plain_command(src, obj), env)
            if r.returncode:
                raise RuntimeError(src)
            objs[src] = obj
        if IL_COUNTS:
            # c2 counts a function's references once per body: compile without inline expansion (/Ob0), so every
            # call sits in its callee's caller's own body, and count each body once program-wide (COMDAT copies of
            # one inline function in many objects are one body)
            d0 = os.path.join(ROOT, 'build', 'cd2', 'vlref_ob0')
            os.makedirs(d0, exist_ok=True)
            import concurrent.futures

            def ob0(src):
                obj = os.path.join(d0, verify_ltcg.whole_tag(src) + '.obj')
                cmd = [('/Ob0' if a == '/Ob1' else a) for a in verify_ltcg.plain_command(src, obj)]
                r = buildcache.compile(cmd, env)
                if r.returncode:
                    raise RuntimeError(src + ' /Ob0')
                return obj
            with concurrent.futures.ThreadPoolExecutor(max_workers=verify_ltcg.WORKERS) as pool:
                ob0s = list(pool.map(ob0, sources))
            seen = set()
            for obj in ob0s:
                o = relocs.Obj(obj, {})
                for n, _, _ in coff.functions(obj):
                    if n in seen:
                        continue
                    seen.add(n)
                    for off, t, sym, add in o.relocations(n):
                        if t == relocs.REL24:
                            here[norm(sym)] += 1
        else:
            for src in sources:
                o = relocs.Obj(objs[src], {})
                for n, _, _ in coff.functions(objs[src]):
                    for off, t, sym, add in o.relocations(n):
                        if t == relocs.REL24:
                            here[norm(sym)] += 1
        want = {}  # symbol -> (count, hosting source)
        for src in sources:
            obj = objs[src]
            entries = vl_ref.MAN['files'].get(src, [])
            names = [n for n, _, _ in coff.functions(obj)]
            virt = set(verify_ltcg.virtual_functions(obj))
            known = {}
            for e in entries:
                for n in names:
                    if verify_ltcg.symbol_matches(e['symbol'], n):
                        if n not in virt or n.startswith('??1'):
                            known[n] = (int(e['address'], 16), True)
                        break
            for sym, addr in vl_ref.callee_pairs(entries, obj):
                known.setdefault(sym, (addr, False))
            for sym, (addr, kept) in known.items():
                key = norm(sym)
                n = min(CAP, refs.get(addr, 0) - here.get(key, 0))
                if kept and (KEEP_ALL or here.get(key, 0) == 0):
                    n = max(n, 1)
                if n > 0 and key not in want:
                    want[key] = (n, src, sym)
        if USE_NOREF:
            for sym, ct, src in noref_pairs():
                key = norm(sym)
                n = min(CAP, refs.get(ct, 0) - here.get(key, 0))
                if n > 0 and key not in want:
                    want[key] = (n, src, sym)
        for key, (n, src, sym) in want.items():
            PLAN.setdefault(src, {})[sym] = n
        _READY = True


def keep_for(src, plain, d, env):
    plan(env)
    path = os.path.join(ROOT, src)
    tag = verify_ltcg.whole_tag(src)
    own = os.path.join(d, 'ph_' + tag)
    os.makedirs(own, exist_ok=True)
    counts = PLAN.get(src, {})
    text, roots, fallback = phantom.phantom_text(sorted(counts), counts, tag='_%s_' % tag)
    flags = FLAGS + ['/I' + os.path.dirname(path)] + verify_ltcg.file_flags(src)
    cl_cmd = [os.path.join(BIN, 'cl.exe')] + flags + ['/Dprivate=public', '/Dprotected=public']
    text, roots, fallback = phantom.checked(open(path).read(), text, roots, fallback, cl_cmd,
                                            os.path.join(own, 'phantom_check.cpp'), env)
    names = [n for n, _, _ in coff.functions(plain)]
    virt = set(verify_ltcg.virtual_functions(plain))
    virt_roots = []
    for e in vl_ref.MAN['files'].get(src, []):
        for n in names:
            if verify_ltcg.symbol_matches(e['symbol'], n):
                if n in virt and not n.startswith('??1'):
                    virt_roots.append(vl_ref.publicized(n))
                break
    with LOCK:
        ROOTS[src] = roots + [vl_ref.publicized(n) for n in fallback] + virt_roots
    return text


def patch(fn, reps, extra):
    s = inspect.getsource(fn)
    for a, b in reps:
        assert s.count(a) == 1, a
        s = s.replace(a, b)
    ns = dict(vars(verify_ltcg))
    ns.update(extra)
    exec(compile(s, fn.__name__ + '_ref2', 'exec'), ns)
    return ns[fn.__name__]


verify_ltcg.whole_object = patch(verify_ltcg.whole_object, [
    ("    globs = [g for g in data_symbols(plain) if escapes is None or g in escapes] + function_symbols(plain)\n",
     "    globs = [g for g in data_symbols(plain) if escapes is None or g in escapes] + vl_ref.function_escapes(path, plain)\n"),
    ("    text = escape_copy(open(path).read(), globs, 'g_verify_ltcg_escapes_' + tag)\n",
     "    text = escape_copy(open(path).read(), globs, 'g_verify_ltcg_escapes_' + tag) + keep_for(src, plain, d, env)\n"),
], dict(keep_for=keep_for, vl_ref=vl_ref))


def root_args():
    names = sorted(set(n for v in ROOTS.values() for n in v)) + ['?VerifyLtcgConstRegs@@YANXZ', '?VerifyLtcgPoolSeed@@YAMM@Z',
                                                                    '?g_vl_keep@@3QBQBHB']
    return ['/INCLUDE:%s' % n for n in names]


verify_ltcg.build_whole = patch(verify_ltcg.build_whole, [
    ("'/ENTRY:VerifyLtcgStub', '/OPT:NOREF',", "'/ENTRY:VerifyLtcgStub', '/OPT:REF',"),
    ("    outputs = {ext:", "    refs = [x for x in refs if not x.startswith('??1')]\n    outputs = {ext:"),
    ("        rsp = os.path.join(d, 'link.rsp')\n", "        args += root_args()\n        rsp = os.path.join(d, 'link.rsp')\n"),
    ("        names = (names - dup) | unres",
     "        bad = unres & set(n for v in ROOTS.values() for n in v)\n"
     "        for k in ROOTS:\n            ROOTS[k] = [x for x in ROOTS[k] if x not in bad]\n"
     "        names = (names - dup) | (unres - bad)"),
], dict(root_args=root_args, ROOTS=ROOTS))
buildcache.enabled = lambda: False
_cacheable = buildcache.cacheable
buildcache.cacheable = lambda s: False

if __name__ == '__main__':
    sys.argv = [sys.argv[0], sys.argv[1], '--whole'] + sys.argv[3:]
    verify_ltcg.main()
