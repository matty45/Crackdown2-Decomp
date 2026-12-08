# Experiment (tools untouched): the per-file LTCG model linked with /OPT:REF, given the whole-program model's
# reference counts. Each callee the file's code references (and each manifest function the file keeps) is topped up
# with phantom calls to the count it has in the whole program (vl_ref_whole2's plan: /Ob0 body counts plus CD2's
# deficit), minus the file's own body count; a kept function nothing in the file references gets one phantom, and a
# second link adds one for any kept function the first discarded (vl_ref's two-pass wrapper).
# usage (repo root): py -I vl_ref_pf.py <exe> <T> [file substring] [--keep DIR]
#   needs build/cd2/vn (the NOREF whole-program image, for the plan's call pairing).
import collections, os, sys, threading
sys.path.insert(0, os.path.join(os.getcwd(), 'tools'))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
os.environ.setdefault('VL_FNESC', 'cd2')
os.environ['VL_IL_COUNTS'] = '1'
import vl_ref  # patches verify_ltcg.build_ltcg (per-file /OPT:REF, two-pass keep)
import buildcache
_enabled = buildcache.enabled
import vl_ref_whole2 as w  # the whole-program plan; importing it patches only the whole-program functions
buildcache.enabled = _enabled  # it switches the compile cache off for its own links; the plain/Ob0 compiles may use it
import phantom, verify_ltcg, coff, relocs
from verify_src import BIN, ROOT

CAP = int(os.environ.get('VL_CAP', '16'))
_LOCK = threading.Lock()
_GLOBAL = None  # norm key -> target reference count


def global_targets(env):
    """{norm key: the callee's reference count in the whole-program model (body counts + CD2 deficit), capped}"""
    global _GLOBAL
    with _LOCK:
        if _GLOBAL is None:
            w.plan(env)
            here = collections.Counter()
            seen = set()
            d0 = os.path.join(ROOT, 'build', 'cd2', 'vlref_ob0')
            for src in verify_ltcg.whole_sources():
                obj = os.path.join(d0, verify_ltcg.whole_tag(src) + '.obj')
                o = relocs.Obj(obj, {})
                for n, _, _ in coff.functions(obj):
                    if n in seen:
                        continue
                    seen.add(n)
                    for off, t, sym, add in o.relocations(n):
                        if t == relocs.REL24:
                            here[w.norm(sym)] += 1
            target = dict(here)
            for src, d in w.PLAN.items():
                for sym, n in d.items():
                    k = w.norm(sym)
                    target[k] = target.get(k, 0) + n
            _GLOBAL = {k: min(CAP, v) for k, v in target.items()}
    return _GLOBAL


def keep_model(srcpath, plain_obj, flags, d, env):
    targets = global_targets(env)
    rel = os.path.relpath(srcpath, ROOT).replace(os.sep, '/')
    entries = vl_ref.MAN['files'].get(rel, [])
    names = [n for n, _, _ in coff.functions(plain_obj)]
    virt = set(verify_ltcg.virtual_functions(plain_obj))
    keep, virt_roots = [], []
    for e in entries:
        for n in names:
            if verify_ltcg.symbol_matches(e['symbol'], n):
                if n not in virt or n.startswith('??1'):
                    keep.append(n)
                else:
                    virt_roots.append(vl_ref.publicized(n))
                break
    # the file's own body counts (its /Ob0 object), and a mangled name per key to call it by
    obj0 = os.path.join(ROOT, 'build', 'cd2', 'vlref_ob0', verify_ltcg.whole_tag(rel) + '.obj')
    mine, name_of = collections.Counter(), {}
    if os.path.exists(obj0):
        o = relocs.Obj(obj0, {})
        for n, _, _ in coff.functions(obj0):
            for off, t, sym, add in o.relocations(n):
                if t == relocs.REL24:
                    k = w.norm(sym)
                    mine[k] += 1
                    name_of.setdefault(k, sym)
    counts = {}
    for k, sym in name_of.items():
        n = targets.get(k, 0) - mine[k]
        if n > 0:
            counts[sym] = n
    for n in keep:
        k = w.norm(n)
        want = max(targets.get(k, 0) - mine[k], 0)
        if mine[k] == 0 or n in vl_ref.FORCE_KEEP:
            want = max(want, 1)
        sym = name_of.get(k, n)
        if want > 0:
            counts[sym] = max(counts.get(sym, 0), want)
        elif sym in counts:
            pass
    text, roots, fallback = phantom.phantom_text(sorted(counts), counts)
    cl_cmd = [os.path.join(BIN, 'cl.exe')] + flags + ['/Dprivate=public', '/Dprotected=public']
    text, roots, fallback = phantom.checked(open(srcpath).read(), text, roots, fallback, cl_cmd,
                                            os.path.join(d, 'phantom_check.cpp'), env)
    env_roots = ['?VerifyLtcgConstRegs@@YANXZ', '?VerifyLtcgPoolSeed@@YAMM@Z', '?g_vl_keep@@3QBQBHB']
    return text, roots + [vl_ref.publicized(n) for n in fallback] + virt_roots + env_roots


vl_ref.keep_model = keep_model
# vl_ref's patched build_ltcg resolves keep_model through its exec namespace: point that at this one too
import inspect
_ns = vl_ref._build_ref.__globals__
_ns['keep_model'] = keep_model

if __name__ == '__main__':
    sys.argv = [sys.argv[0], sys.argv[1]] + sys.argv[3:]
    verify_ltcg.main()
