"""cd2: the contributor tool for the Crackdown 2 decompilation. One entry point for any person or agent.

usage: py -I tools/cd2.py <command> [arguments] [--json]

  config --xdk <dir> [--ruffking-pdb P] [--burn-pdb P] [--bench-dir D]
                                 one time: where the extracted XDK 9328 is (written to local.json, ignored by git);
                                 the PDB options are for maintainers' tools/headers/ref_dump.ps1 only; --bench-dir
                                 moves the benchmark workspaces (default %LOCALAPPDATA%\\cd2-bench; never in the repo)
  setup <default_patched.xex>    one time: verify the XEX, extract the exe, split it into one target object per source
                                 file (jeff), all under build/cd2 (ignored by git)
  doctor                         check the environment: pinned compiler, extracted exe, split, built tools
  status                         per source file: functions in its range, matched, LTCG-only, in progress, open
  tasks [file] [--tier N]        open functions of the scaffolded files, easiest first
  show <address>                 a task brief: file, size, difficulty, status, neighbours, hints, CD2's assembly
  claim <address> <symbol>       start a task: map the function to the symbol you write for it (local, untracked)
  unclaim <address>              drop a claim
  check <file.cpp> [--ltcg] [--explain]
                                 the edit loop: source policy, compile, compare every function of the file mapped by
                                 config/matched_functions.json or a claim, verify relocation targets; logs the attempt;
                                 --explain adds the mismatch classifier's findings for each function not yet exact
  diff <file.cpp> <address>      instruction diff of one function against CD2 (objdiff), differing regions only, with
                                 the mismatch classifier's findings and hints (tools/mismatch.py)
  search <file.cpp> <address> [--apply] [--rounds N] [--budget N] [--jobs N]
                                 try source transformations (operand order, if/else arms, statement order, ...) and
                                 keep those that bring the function closer to CD2 (tools/search.py)
  search-test [--limit N]        break solved functions with one transformation each; the search must restore them
  bench list|suite|prepare|check|score|run|report|selftest [address] [--model M] [--agent A] [--tier N] [--limit N]
        [--resume] [--matrix FILE] [--jobs N]
                                 the benchmark: re-solve solved functions in isolated workspaces (tools/bench.py).
                                 `bench run --model NAME --agent A` runs an agent over the suite; A is
                                 chat:<model> (any model behind an OpenAI-compatible API, tools/bench_chat.py),
                                 claude:<model> or kilo:<provider/model> (those CLIs, sandboxed), or the command of
                                 any other agent. `bench run --matrix FILE` runs several (one `NAME AGENT` per line)
                                 task by task, --jobs N at a time (default 2). IDE agents: `bench prepare --model
                                 NAME` (the whole suite), work through the workspaces, then `bench score --model
                                 NAME`. An agent that exits with an error without working is an agent error, not
                                 scored; after 3 in a row its model is skipped, and --resume re-runs only the tasks
                                 without a genuine result
  lint [file.cpp ...]            the source policy on the preprocessed source (default: every file in src/)
  verify [--facts]               every gate; exit status 0 only if all pass. --facts needs no game file: the facts
                                 recorded in config/target_facts.json stand in for it
  facts record                   record those facts from your copy of the game (after adding matches to the manifest)
  review <branch> [--record-facts]
                                 maintainers, before merging a contribution: verify it with this checkout's tools and
                                 config (only its changes to src/, include/, the manifest and the notes are applied),
                                 list its changes anywhere else, summarize what it adds, removes and changes (and the
                                 data coverage before and after), then restore the checkout
  datasplits [file ...] [--write]
                                 maintainers: propose each file's data ranges in config/splits.txt from the data the
                                 gates locate; --write replaces the ranges it wrote before
  objdiff                        objdiff.json for objdiff's GUI (every split unit, ours beside CD2's)
  report                         objdiff's progress report (build/cd2/report.json) and its summary
  compile-commands               compile_commands.json for clangd

--json prints one JSON object instead of text, for agents and scripts.

Nothing a contributor writes decides what counts as matched: check and verify compare by symbol against your own
extracted copy of the game, with the pinned compiler (config/toolchain.txt) and the maintainers' symbol table
(config/matched_functions.json). docs/contributor-harness.md explains the workflow and the rules.
"""
import argparse, bisect, collections, concurrent.futures, datetime, hashlib, itertools, json, os, re, shutil, struct, subprocess, sys
import tempfile
import threading
import time

TOOLS = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, TOOLS)
import buildcache  # noqa: E402
import coff  # noqa: E402
import relocs  # noqa: E402
import mismatch  # noqa: E402
import search as srch  # noqa: E402
import bench  # noqa: E402
import verify_ltcg  # noqa: E402
from verify_src import (ROOT, XDK, BIN, EXPECTED_ENTRY, CODE_SECTIONS, game_image, game_file, toolchain_problems,  # noqa: E402
                        local_config, run_compiler, flags_for, plain_command, file_flags, ltcg_built, symbol_matches,
                        manifest_index, verify_workers, vtable_fact,
                        vtable_slot_problem, waived, load_middleware, compiled_as_c, compile_sizes, game_tables,
                        game_data_check, work_dir)
from check_integrity import load_splits  # noqa: E402

XEX_SHA1 = 'EC7B163617CD725F50B0CCA665AAF943F9BC6D8A'
WORK = os.path.join(ROOT, 'build', 'cd2')
EXE = os.path.join(WORK, 'orig', 'default_patched.exe')
JEFF = os.path.join(ROOT, 'build', 'tools', 'bin', 'jeff.exe')
OBJDIFF = os.path.join(ROOT, 'build', 'tools', 'bin', 'objdiff-cli.exe')
MANIFEST = os.path.join(ROOT, 'config', 'matched_functions.json')
SPLITS = os.path.join(ROOT, 'config', 'splits.txt')
ALIASES = os.path.join(ROOT, 'config', 'symbol_aliases.txt')
OPEN_NOTES = os.path.join(ROOT, 'docs', 'open-functions.md')
CLAIMS = os.path.join(WORK, 'claims.json')
ATTEMPTS = os.path.join(WORK, 'attempts.jsonl')
JEFF_SECTIONS = [('.rdata', 'rodata'), ('.pdata', 'rodata'), ('.text', 'code'), ('PSFD00', 'code'), ('.data', 'data'),
                 ('.tls', 'data'), ('.XBMOVIE', 'data'), ('.edata', 'rodata'), ('.idata', 'data'), ('.XBLD', 'data'),
                 ('.reloc', 'data')]


class Fail(Exception):
    pass


_proc = None


def scratch(*parts):
    """A scratch path private to this process (build/cd2/tmp/<pid>_cd2.../...), removed when it exits: several cd2.py
    processes (a benchmark, an agent's check, a verify) may run at once and must never share a working file. Folders
    left by processes that were killed are removed by the next tool that starts (verify_src.work_dir)."""
    global _proc
    if _proc is None:
        _proc = work_dir('cd2_')
    p = os.path.join(_proc, *parts)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    return p


def scratch_dir(*parts):
    """A directory private to this process (see scratch)."""
    d = scratch(*parts)
    os.makedirs(d, exist_ok=True)
    return d


def env():
    return dict(os.environ, PATH=BIN + ';' + os.environ['PATH'],
                INCLUDE=os.path.join(XDK, 'include', 'xbox') + ';' + os.path.join(ROOT, 'include'))


def rel(path):
    """A path relative to the repository, or absolute when it is outside (e.g. a benchmark workspace)."""
    p = os.path.abspath(path)
    try:
        inside = os.path.commonpath([os.path.normcase(p), os.path.normcase(ROOT)]) == os.path.normcase(ROOT)
    except ValueError:  # another drive
        inside = False
    return (os.path.relpath(p, ROOT) if inside else p).replace('\\', '/')


def need_toolchain():
    problems = toolchain_problems()
    if problems:
        raise Fail('wrong toolchain (set XDK_DIR to the extracted XDK 9328):\n  ' + '\n  '.join(problems))


def need_setup():
    if not os.path.exists(os.path.join(WORK, 'symbols.txt')) or not os.path.exists(os.path.join(WORK, 'split', 'obj')):
        raise Fail('not set up: run  py -I tools/cd2.py setup <path to default_patched.xex>')


# ---------------------------------------------------------------------------------------------------- game data

_reader = None


def read(va, n):
    global _reader
    if _reader is None:
        if not os.path.exists(EXE):
            raise Fail('no extracted exe: run  py -I tools/cd2.py setup <path to default_patched.xex>')
        r, entry = game_image(EXE)
        if entry != EXPECTED_ENTRY:
            raise Fail('%s is not the title-update build' % EXE)
        _reader = r
    return _reader(va, n)


_references = None
SCRIPT_NAME = re.compile(r'^[A-Za-z_][A-Za-z0-9_]{2,63}$')


def game_references():
    """Where the game itself refers to each function: {'names': {fn: [[site, string]]}, 'vtables': {fn: [[table,
    slot, installed_at]]}, 'tables': {table: words}, 'callers': {fn: n}} (hex strings). tables: each table's length, up
    to the next table code installs or the end of its run of code pointers. names: the function's address is built (lis/addi) and the
    next string built within 16 instructions is identifier-like, which is how CD2 registers script methods (the string is
    the method's name; only the function built last gets it). vtables: a word in read-only data points at the function; the table starts at the nearest earlier
    word of the same run of code pointers whose address code builds (a constructor installing the vtable). Computed once
    from the extracted game and cached in build/cd2/references.json (keyed by the executable's size and time)."""
    global _references
    if _references is not None:
        return _references
    path = os.path.join(WORK, 'references.json')
    key = '%d:%d:3' % (os.path.getsize(EXE), int(os.path.getmtime(EXE)))  # :2 = registers forgotten when overwritten; :3 = tables
    if os.path.exists(path):
        try:
            with open(path) as fh:
                cached = json.load(fh)
        except ValueError:  # being written by another process: computed again
            cached = {}
        if cached.get('key') == key:
            _references = cached
            return cached
    exe = game_file(EXE)
    pe = struct.unpack_from('<I', exe, 0x3C)[0]
    nsec = struct.unpack_from('<H', exe, pe + 6)[0]
    opt = struct.unpack_from('<H', exe, pe + 20)[0]
    base = struct.unpack_from('<I', exe, pe + 24 + 28)[0]
    secs = []
    for i in range(nsec):
        name, vs, va, rs, rp = struct.unpack_from('<8sIIII', exe, pe + 24 + opt + 40 * i)
        secs.append((name.rstrip(b'\0').decode('latin-1'), base + va, min(vs, rs), rp))
    starts = jeff_symbols()

    def cstr(a):
        try:
            b = read(a, 64).split(b'\0')[0]
        except Exception:
            return None
        s = b.decode('latin-1')
        return s if SCRIPT_NAME.match(s) else None
    names, callers, built = {}, collections.Counter(), {}
    for name, va, size, rp in secs:
        if name != '.text':
            continue
        ws = verify_ltcg.code_words(memoryview(exe)[rp:rp + size // 4 * 4])
        hi, pending = {}, []  # pending: [(function address, site, instructions left)] for the last function built
        for i, w in enumerate(ws):
            op, at = w >> 26, va + 4 * i
            pending = [(f, s, n - 1) for f, s, n in pending if n > 1]
            rd, ra = (w >> 21) & 31, (w >> 16) & 31
            if op == 15:  # lis rD (an address's high half), or addis rD, rA: rD no longer holds one
                if ra == 0:
                    hi[rd] = (w & 0xFFFF) << 16
                else:
                    hi.pop(rd, None)
            elif op == 14:  # addi rD, rA: an address if rA holds a high half; either way rD is overwritten
                if ra in hi:
                    lo = w & 0xFFFF
                    a = (hi[ra] + (lo - 0x10000 if lo & 0x8000 else lo)) & 0xFFFFFFFF
                    built.setdefault(a, at)
                    if a in starts:
                        pending = [(a, at, 16)]
                    elif pending:
                        s = cstr(a)
                        if s:
                            f, site, _ = pending[-1]
                            names.setdefault('0x%08X' % f, []).append(['0x%08X' % site, s])
                            pending = []
                hi.pop(rd, None)
            elif op in (32, 33, 34, 35, 40, 41, 42, 43):  # integer loads overwrite rD
                hi.pop(rd, None)
            elif op in (24, 25) or (op == 31 and (w >> 1) & 0x3FF == 444):  # ori, oris, or (mr) overwrite rA
                hi.pop(ra, None)
            elif op == 18 and w & 3 == 1:
                d = w & 0x03FFFFFC
                t = (at + (d - 0x04000000 if d & 0x02000000 else d)) & 0xFFFFFFFF
                if t in starts:
                    callers['0x%08X' % t] += 1
    vtables, tables = {}, {}
    for name, va, size, rp in secs:
        if name in ('.text', '.pdata') or not size:
            continue
        ws = verify_ltcg.code_words(memoryview(exe)[rp:rp + size // 4 * 4])
        run = None  # index where the current run of code pointers starts
        for i, w in enumerate(itertools.chain(ws, (None,))):
            if w not in starts:
                if run is not None:  # the run ends: each table in it runs to the next table or the run's end
                    heads = [k for k in range(run, i) if va + 4 * k in built] + [i]
                    for a, b in zip(heads, heads[1:]):
                        tables['0x%08X' % (va + 4 * a)] = b - a
                run = None
                continue
            if run is None:
                run = i
            table = next((k for k in range(i, run - 1, -1) if va + 4 * k in built), None)
            if table is not None:
                vtables.setdefault('0x%08X' % w, []).append(['0x%08X' % (va + 4 * table), i - table,
                                                             '0x%08X' % built[va + 4 * table]])
    _references = dict(key=key, names=names, vtables=vtables, tables=tables, callers=dict(callers))
    write_json(path, _references)
    write_json(os.path.join(WORK, 'reference_names.json'), dict(key=key, names=names))
    return _references


def write_json(path, value):
    """json.dump to path through a name of this process's own: the gates that run at once may all write the same
    cache, and none may read it half written"""
    tmp = '%s.%d.%d' % (path, os.getpid(), threading.get_ident())
    with open(tmp, 'w') as fh:
        json.dump(value, fh)
    os.replace(tmp, path)


def game_reference_names():
    """game_references()['names'] alone (the script method names), from build/cd2/reference_names.json when it is the
    current executable's: the LTCG gates need no more of the references, whose vtables are most of their memory"""
    if _references is not None:
        return _references['names']
    key = '%d:%d:3' % (os.path.getsize(EXE), int(os.path.getmtime(EXE)))
    try:
        with open(os.path.join(WORK, 'reference_names.json')) as fh:
            kept = json.load(fh)
        if kept.get('key') == key:
            return kept['names']
    except (OSError, ValueError):
        pass
    names = game_references()['names']
    write_json(os.path.join(WORK, 'reference_names.json'), dict(key=key, names=names))
    return names


JEFF_FUNCTION = re.compile(r'^(\S+) = \.text:0x([0-9A-Fa-f]+); // type:function size:0x([0-9A-Fa-f]+)')


def jeff_symbols():
    """{address: (name, size)} of the functions jeff found (build/cd2/symbols.txt), at the extents that matches prove
    (matched_extents)."""
    out = {}
    for line in open(os.path.join(WORK, 'symbols.txt')):
        m = JEFF_FUNCTION.match(line)
        if m:
            out[int(m.group(2), 16)] = (m.group(1), int(m.group(3), 16))
    return matched_extents(out)


def matched_extents(syms):
    """jeff's analysis can start a function inside another one (it cut the last 12 bytes of lgc.c's reallymarkobject off
    as a function of their own). A matched function compiles exact over its manifest size, which proves its extent: a
    start inside that extent is not a function, and the function reaches at least to the extent's end."""
    starts = sorted(syms)
    out = dict(syms)
    for es in manifest()['files'].values():
        for e in es:
            a, size = int(e['address'], 16), e['size']
            if not e.get('matching', True) or a not in out:
                continue
            for s in starts[bisect.bisect_right(starts, a):bisect.bisect_left(starts, a + size)]:
                out.pop(s, None)
            out[a] = (out[a][0], max(out[a][1], size))
    return out


def write_jeff_symbols(syms):
    """Write the extents of syms (jeff_symbols) back into build/cd2/symbols.txt: a function line not in syms is
    dropped, and a size that differs is replaced."""
    path = os.path.join(WORK, 'symbols.txt')
    out = []
    for line in open(path, newline=''):
        m = JEFF_FUNCTION.match(line)
        if m:
            a = int(m.group(2), 16)
            if a not in syms:
                continue
            line = line.replace('size:0x' + m.group(3), 'size:0x%X' % syms[a][1], 1)
        out.append(line)
    open(path, 'w', newline='').write(''.join(out))


def manifest():
    return json.load(open(MANIFEST))


def claims():
    return json.load(open(CLAIMS)) if os.path.exists(CLAIMS) else {}


def file_functions(splits, syms):
    """{file: [address, ...]} of every function a file owns: its text range, plus hot, init and atexit functions."""
    import bisect
    starts = sorted(syms)
    out = {}
    for f, e in splits.items():
        addrs = set(e['hot'] + e['init'] + e['atexit'])
        if e['text']:
            addrs.update(starts[bisect.bisect_left(starts, e['text'][0]):bisect.bisect_left(starts, e['text'][1])])
        out[f] = sorted(addrs)
    return out


_owner_index = None


def _split_owners(splits):
    """Index splits for owner(): sorted text ranges and the hot/init/atexit addresses, with each file's order so that
    overlaps still pick the first file as the linear scan did"""
    global _owner_index
    if _owner_index is not None and _owner_index[0] is splits:
        return _owner_index[1]
    ranges, points = [], {}
    for i, (f, e) in enumerate(splits.items()):
        if e['text']:
            ranges.append((e['text'][0], e['text'][1], i, f))
        for kind in ('hot', 'init', 'atexit'):
            for a in e[kind]:
                if a not in points or i < points[a][0]:
                    points[a] = (i, f)
    ranges.sort()
    starts, maxends, reach = [], [], -1
    for s, end, _, _ in ranges:
        starts.append(s)
        reach = max(reach, end)
        maxends.append(reach)
    _owner_index = (splits, (starts, maxends, ranges, points))
    return _owner_index[1]


def owner(addr, splits):
    starts, maxends, ranges, points = _split_owners(splits)
    best = points.get(addr)
    i = bisect.bisect_right(starts, addr) - 1
    while i >= 0 and maxends[i] > addr:
        s, end, order, f = ranges[i]
        if s <= addr < end and (best is None or order < best[0]):
            best = (order, f)
        i -= 1
    return best[1] if best else None


def mapped(file, man=None, cl=None):
    """The functions of a file with a symbol: manifest entries, then local claims. [{address, size, symbol, ...}]"""
    man = man or manifest()
    out = [dict(f, source='manifest') for f in man['files'].get(file, [])]
    known = {int(f['address'], 16) for f in out}
    for a, c in sorted((cl if cl is not None else claims()).items()):
        if c['file'] == file and int(a, 16) not in known:
            out.append(dict(address=a, size=c['size'], symbol=c['symbol'], matching=False, source='claim'))
    return out


# ---------------------------------------------------------------------------------------------------- difficulty

def _sx(v, bits):
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


def features(code):
    ws = struct.unpack('>%dI' % (len(code) // 4), code[:len(code) // 4 * 4])
    back = 0
    for i, w in enumerate(ws):
        op = w >> 26
        if op == 16 and not w & 2 and _sx(w & 0xFFFC, 16) < 0:
            back += 1
        elif op == 18 and not w & 3 and _sx(w & 0x3FFFFFC, 26) < 0:
            back += 1
    return dict(instructions=len(ws),
                calls=sum(1 for w in ws if w >> 26 == 18 and w & 1),
                float_ops=sum(1 for w in ws if w >> 26 in (48, 49, 50, 51, 52, 53, 54, 55, 59, 63)),
                vmx=sum(1 for w in ws if w >> 26 in (4, 5, 6)),
                # a jump table loads its target with an indexed load (lwzx) right before mtctr/bctr; a bctr alone may
                # be a virtual tail call
                jump_table=any(w == 0x4E800420 and any(x >> 26 == 31 and (x >> 1) & 0x3FF == 23 for x in ws[max(0, i - 4):i])
                               for i, w in enumerate(ws)),
                loops=back)


def anchored_float_loads(code):
    """lfs/lfd at a displacement from a register set to an address in .rdata (lis + addi): how LTCG loads the float
    constants it gathered. A plain build loads each constant from its own address instead (lis + lfs)."""
    ws = struct.unpack('>%dI' % (len(code) // 4), code[:len(code) // 4 * 4])
    high, anchors, n = {}, set(), 0
    for w in ws:
        op, rd, ra, lo = w >> 26, (w >> 21) & 31, (w >> 16) & 31, _sx(w & 0xFFFF, 16)
        if op in (48, 50) and ra in anchors:  # lfs/lfd f, d(anchor)
            n += 1
        elif op == 15 and ra == 0:  # lis rD, hi
            high[rd] = (w & 0xFFFF) << 16
            anchors.discard(rd)
        elif op == 14:  # addi rD, rA, lo (li when rA is 0): an address when rA holds a high half
            if ra and ra in high and verify_ltcg.RDATA[0] <= (high[ra] + lo) & 0xFFFFFFFF < verify_ltcg.RDATA[1]:
                anchors.add(rd)
            else:
                anchors.discard(rd)
            if rd != ra:
                high.pop(rd, None)
        elif op in (32, 33, 34, 35, 40, 41, 42, 43):  # integer loads overwrite rD
            anchors.discard(rd)
            high.pop(rd, None)
        elif op == 31 and (w >> 1) & 0x3FF == 444:  # or rA, rS, rB (mr): overwrites rA
            anchors.discard(ra)
            high.pop(ra, None)
    return n


def tier(ft):
    """1 = small and straight (anyone), 2 = medium, 3 = large or a jump table, 4 = very large or VMX (experts)."""
    n = ft['instructions']
    t = 1 if n <= 24 else 2 if n <= 80 else 3 if n <= 250 else 4
    if ft['jump_table']:
        t = max(t, 3)
    if ft['vmx']:
        t = 4
    return t


# ---------------------------------------------------------------------------------------------------- source policy

# the operand of a cast in the pointer-arithmetic patterns: a name followed by any member accesses, calls and
# subscripts, or a parenthesised expression
POLICY_OPERAND = r'(?:\w+(?:\s*(?:\.|->)\s*(?:operator\s*->|\w+)|\s*\([^()]*\)|\s*\[[^\[\]]*\])*|\([^()]*\))'
# an integer type a pointer can be cast to (a bare `unsigned` or `signed` too)
INTEGER_TYPE = (r'(?:(?:un)?signed(?:\s+(?:int|long|short|__int64))?|int|long|short|__int64|size_t|uintptr_t|intptr_t|'
                r'DWORD|UINT|u32|s32|uint32_t|int32_t)')
POLICY_ERRORS = [
    (re.compile(r'\b_{0,2}asm\b'), 'inline assembly'),
    (re.compile(r'\b__emit\b'), '__emit (raw machine code)'),
    (re.compile(r'__declspec\s*\(\s*(naked|allocate)\b'), '__declspec(naked/allocate)'),
    (re.compile(r'\b__pragma\b'), '__pragma'),
] + [(re.compile(p.replace('OPERAND', POLICY_OPERAND)), 'pointer arithmetic: %s (declare the member, array or global '
                                                          'with its real type and use it by name; see AGENTS.md)' % what)
       for p, what in (
    # a cast to a byte pointer, then an offset or an index: reaching a field by its address instead of its member
    (r'\(\s*(?:const\s+)?(?:(?:un)?signed\s+)?char\s*(?:const\s*)?\*\s*\)\s*&?\s*OPERAND\s*[-+\[]',
     'a byte-pointer cast used to reach memory by offset'),
    (r'_cast\s*<\s*(?:const\s+)?(?:(?:un)?signed\s+)?char\s*(?:const\s*)?\*\s*>\s*\([^()]*\)\s*[-+\[]',
     'a byte-pointer cast used to reach memory by offset'),
    # a pointer turned into a number
    (r'reinterpret_cast\s*<\s*(?:const\s+)?' + INTEGER_TYPE + r'\s*>', 'a pointer converted to an integer'),
    (r'\(\s*' + INTEGER_TYPE + r'\s*\)\s*(?:this\b|&|\(\s*this\s*\))', 'a pointer converted to an integer'),
    # an address written as a number (a global read this way has no relocation, so its target is never checked)
    (r'_cast\s*<[^<>;]*\*\s*>\s*\(\s*(?:0x0*[1-9A-Fa-f][0-9A-Fa-f]*|[1-9]\d*)\s*\)', 'a hard-coded address'),
    (r'\(\s*(?:const\s+)?[\w:]+(?:\s+\w+)?\s*\*+\s*\)\s*\(?\s*0x[0-9A-Fa-f]{5,}', 'a hard-coded address'),
    # an address computed from an integer, or raw memory indexed through a cast
    # (the - of a -> is not arithmetic)
    (r'reinterpret_cast\s*<[^<>;]*\*\s*>\s*\([^()]*(?:\+|-(?!>))[^()]*\)', 'an address computed with integer arithmetic'),
    (r'_cast\s*<[^<>;]*\*\s*>\s*\([^()]*\)\s*\[', 'raw memory indexed through a cast'),
    (r'\(\s*\(\s*(?:const\s+)?[\w:]+\s*\*\s*\)\s*OPERAND\s*\)\s*\[', 'raw memory indexed through a cast'),
)]
PRAGMA_ALLOWED = ('pack', 'warning', 'once')
# The one exception, for one file and one exact directive (approved by the maintainer, 2026-12-24). CD2 compiled
# cGrappler.cpp without optimization from StaticCreateClass (0x82631B40) on: every function from there stores its values
# to the stack and loads them back, while the functions before it and the file's header constants are optimized. A/B:
# normal flags break the first half, /Od for the whole file the second, and only the pragma between them gives both.
PRAGMA_EXCEPTIONS = {'src/cgrappler.cpp': '#pragma optimize("", off)'}
# Two inlines of Havok's own headers that R4 forbids (approved by the maintainer, 2026-12-24): {repository header:
# {the function's name: its body as Havok wrote it}}. Only these bodies, in these headers, are exempt; a finding
# anywhere else in the header, or on another text, still counts. Game code never gets such an entry.
HAVOK_INLINES = {
    'include/havok/hkpropertyvalue.h': {
        'getPtr': 'void *getPtr() const { return reinterpret_cast<void *>(static_cast<hkUlong>(m_data)); }'},
    'include/havok/hkcollidable.h': {
        'getOwner': 'void *getOwner() const { return const_cast<char *>(reinterpret_cast<const char *>(this) + '
                    'm_ownerOffset); }'}}
# Havok's timer macros, whose own body R4 forbids (approved by the maintainer, 2026-12-26): {a use, as the source has it: what
# it expands to}, %s being the function's name in the timer string. The macro advances the thread's stream (RuffKing's
# and Burn's char *m_ptr[4]) by one typed command. Only a line that is nothing but such a use, and that the preprocessor
# turns into exactly this text, is exempt.
HAVOK_TIMER = ('if (hkMonitorStream::memoryAvailable()) { hkMonitorStream::TimerCommand *h = '
               'reinterpret_cast<hkMonitorStream::TimerCommand *>(hkMonitorStream::end()); h->m_commandAndMonitor = %s; '
               'h->setTime(); hkMonitorStream::end() = reinterpret_cast<char *>(h + 1); };')
HAVOK_MACROS = {'HK_TIMER_BEGIN("%s", 0);': HAVOK_TIMER % '"Tt" "%s"', 'HK_TIMER_END();': HAVOK_TIMER % '"Et"'}
# Single lines of ours that a matching rule forbids and CD2's bytes require (approved by the maintainer, 2026-12-25):
# {repository file: [(rule, the function, its first line, the exempt lines)]}. An entry exempts exactly these lines, in
# that function's body, from that one rule; the same text elsewhere, another text there, or another rule still counts.
# Evidence, beside each in the source: RenderWare's published loop is the only one of 19 with which three functions are
# exact; a shader without an ID gets its own address as one; a locked texture's rows are a byte pitch apart; and
# SpawnBolt, compiled unoptimized, stores a local it never reads.
LINE_EXCEPTIONS = {
    'include/rw/rwmem.h': [
        ('R4', 'RwMemNative32', 'inline void *RwMemNative32(void *mem, unsigned int size)', ('memInt++;',))],
    'include/vfx/cshader.h': [
        ('R4', 'MakeID', 'int MakeID() const { return reinterpret_cast<int>(this) / 4; }',
         ('int MakeID() const { return reinterpret_cast<int>(this) / 4; }',))],
    'src/vfx/cdeityray.cpp': [
        ('R4', 'InitShaders', 'void cDeityRay::InitShaders()', (
            'unsigned short *pRow1 = reinterpret_cast<unsigned short *>(pBits + rect.Pitch);',
            'unsigned short *pRow2 = reinterpret_cast<unsigned short *>(pBits + rect.Pitch * 2);',
            'unsigned short *pRow3 = reinterpret_cast<unsigned short *>(pBits + rect.Pitch * 3);'))],
    'src/cgrappler.cpp': [
        ('R17', 'SpawnBolt', 'Equip::cHarpoonBolt *cGrappler::SpawnBolt()',
         ('CHARACTER::cCharacter *pOwnerCharacter = (RetOwner()',))]}
LINE_DIRECTIVE = re.compile(r'#line (\d+) "(.*)"')  # the preprocessor's record of where the lines after it come from
OFFSETOF = '(size_t)&reinterpret_cast<const volatile char&>('  # what offsetof (CD2_LAYOUT_CHECKS) expands to


# patterns of the whole-file pass (pointer arithmetic spread over several statements)
POINTER_CAST = (r'(?:(?:reinterpret|static|const)_cast\s*<[^<>;]*\*\s*>|'
                r'\(\s*(?:const\s+|volatile\s+)*[\w:]+(?:\s+\w+)?(?:\s*const)?\s*\*+\s*\))')
LITERAL = r'(?:0[xX][0-9a-fA-F]+|\d+)[uUlL]*'
INTEGER_DECL = (r'\b(?:unsigned|signed|int|long|short|__int64|size_t|uintptr_t|intptr_t|DWORD|UINT|u32|s32|uint32_t|'
                r'int32_t)\s+(?:const\s+)?(\w+)\s*(?=[;=,)\[])')
NOT_NAMES = {'int', 'long', 'short', 'char', 'const', 'unsigned', 'signed', 'volatile'}


def block_end(code, i):
    """The offset of the brace that closes the block containing offset i (or the end of the text)."""
    depth = 0
    for j in range(i, len(code)):
        depth += {'{': 1, '}': -1}.get(code[j], 0)
        if depth < 0:
            return j
    return len(code)


def spread_pointer_arithmetic(code):
    """[(offset, what)]: pointer arithmetic split over statements, which the line patterns cannot see. code is one
    file's own preprocessed lines. A pointer made by a cast and then moved by a constant (`p = (char *)this; p += 8`),
    an integer variable or field used as a pointer, a cast laundered through void *, and `this` reinterpreted."""
    found = []
    for m in re.finditer(r'\b(\w+)\s*=\s*' + POINTER_CAST, code):
        name = re.escape(m.group(1))
        body = code[m.end():block_end(code, m.end())]
        moved = re.search(r'\b%s\s*(?:[-+]=\s*%s|[-+]\s*%s\b|\[\s*%s\s*\]|\+\+|--)|(?:\+\+|--)\s*%s\b'
                          % (name, LITERAL, LITERAL, LITERAL, name), body)
        if moved:
            found.append((m.end() + moved.start(), 'a pointer made by a cast, then moved by a constant'))
    ints = set(re.findall(INTEGER_DECL, code)) - NOT_NAMES
    for m in re.finditer(r'(?:reinterpret_cast\s*<[^<>;]*\*\s*>|\(\s*(?:const\s+|volatile\s+)*[\w:]+(?:\s+\w+)?'
                         r'(?:\s*const)?\s*\*+\s*\))\s*\(?\s*(\w+)\b(?!\s*(?:\(|\.|->|\[|::))', code):
        if m.group(1) in ints:
            found.append((m.start(), 'an integer used as a pointer (give the field or variable its pointer type)'))
    for m in re.finditer(r'static_cast\s*<[^<>;]*\*\s*>\s*\(\s*static_cast\s*<[^<>;]*\bvoid\s*\*\s*>|'
                         r'\*\s*\)\s*\(\s*(?:const\s+)?void\s*\*\s*\)', code):
        found.append((m.start(), 'a pointer converted through void * (a disguised reinterpret_cast)'))
    for m in re.finditer(r'reinterpret_cast\s*<(?![^<>;]*\bvoid\b)[^<>;]*\*\s*>\s*\(\s*this\s*\)|'
                         r'\(\s*(?:const\s+)?(?!void\b)[\w:]+\s*\*\s*\)\s*this\b', code):
        found.append((m.start(), '`this` reinterpreted as another type (declare the member; use static_cast for a base '
                                 'or derived class)'))
    found += byte_pointer_moves(code)
    found += integer_casts(code)
    return found


def integer_casts(code):
    """[(offset, what)]: a pointer variable or member converted to an integer with a C-style cast (`(unsigned)p`, the
    start of `(D *)((unsigned)b - 0x1C)`), and an integer moved by a constant and cast to a pointer
    (`(int *)(m_u + 8)`). Whether a name is a pointer or an integer is its nearest declaration before the cast in the
    translation unit's own text, so `(int)n` of an `int n` passes."""
    decls = collections.defaultdict(list)  # name: [(offset, 'pointer' or 'integer')]
    for m in POINTER_DECL.finditer(code):
        if m.group(1) not in ('return', 'delete', 'throw', 'case', 'else', 'sizeof'):
            decls[m.group(2)].append((m.start(2), 'pointer'))
    for m in re.finditer(INTEGER_DECL, code):
        if m.group(1) not in NOT_NAMES:
            decls[m.group(1)].append((m.start(1), 'integer'))
    for v in decls.values():
        v.sort()

    def kind(name, off):
        k = None
        for o, what in decls.get(name, ()):
            if o >= off:
                break
            k = what
        return k

    found = []
    chain = r'(?:this\s*->\s*|\w+\s*(?:->|\.)\s*)*(\w+)'  # the operand: a name, after any member accesses
    for m in re.finditer(r'\(\s*' + INTEGER_TYPE + r'\s*\)\s*(?:\(\s*' + chain + r'\s*\)|' + chain +
                         r'\b(?!\s*(?:\(|\[|->|\.|::)))', code):
        if kind(m.group(1) or m.group(2), m.start()) == 'pointer':
            found.append((m.start(), 'a pointer converted to an integer (declare the member, array or global with its '
                                     'real type and use it by name; a base or derived class is reached with static_cast)'))
    for m in re.finditer(POINTER_CAST + r'\s*\(\s*(?:this\s*->\s*)?(\w+)\s*[-+]\s*' + LITERAL + r'\s*\)', code):
        if kind(m.group(1), m.start()) == 'integer':
            found.append((m.start(), 'an address computed with integer arithmetic (give the field or variable its '
                                     'pointer type)'))
    return found


def member_address_moves(code):
    """[(offset, what)], advisory: the address of a member moved by a constant (`&a->m_x + 5`). Fine when the member is
    an array (a name ever declared or used with [ ] passes); otherwise it reaches another field the class should
    declare, which the byte comparison cannot tell from a real member access."""
    arrays = set(re.findall(r'\b([A-Za-z_]\w*)\s*\[', code))
    found = []
    for m in re.finditer(r'&\s*(?:(?:this\s*->\s*|\w+\s*(?:->|\.)\s*)+([A-Za-z_]\w*)|(m_\w+))\s*[-+]\s*' + LITERAL,
                         code):
        name = m.group(1) or m.group(2)
        if name not in arrays:
            found.append((m.start(), 'the address of a member moved by a constant (unless `%s` is an array, this '
                                     'reaches another field: declare that field)' % name))
    return found


BYTE_TYPES = ('char', 'BYTE', 'UCHAR', 'u8', 'uint8_t', 'uint8')
POINTER_DECL = re.compile(r'\b([A-Za-z_][\w:]*)\s*(?:const\s*)?\*+\s*(?:const\s+)?([A-Za-z_]\w*)\s*(?=[;=,)\[])')
BYTE_MOVED = 'a byte pointer moved by a constant and used as another type (give the member or variable its real ' \
             'pointer type; a base or derived class is reached with static_cast)'


def enclosing_function_head(code, off):
    """The header of the function whose body holds offset off (the text before its opening brace), or ''."""
    depth, i = 0, off
    while i > 0:
        i -= 1
        if code[i] == '}':
            depth += 1
        elif code[i] == '{':
            if depth:
                depth -= 1
                continue
            head = code[max(0, i - 800):i]
            head = head[max(head.rfind(';'), head.rfind('}'), head.rfind('{')) + 1:].strip()
            if re.search(r'\)\s*(?:const\s*)?$', head) and not re.match(r'(?:else\s+)?(?:if|while|for|switch|catch)\b',
                                                                       head):
                return head
    return ''


def byte_pointer_moves(code):
    """[(offset, what)]: a byte pointer (a name declared `char *` and the like, a member or a local) moved by a
    constant whose result leaves as another type: cast to another pointer type, returned from a function that does not
    return a byte pointer, or stored in another pointer. That is a field or a base reached by its offset through a
    member declared with the wrong type. Byte pointers that stay byte pointers (string and buffer code) pass."""
    decls = collections.defaultdict(list)  # name: [(offset, declared as a byte pointer)]
    for m in POINTER_DECL.finditer(code):
        decls[m.group(2)].append((m.start(2), m.group(1).split('::')[-1] in BYTE_TYPES))

    def kind(name, off):  # the nearest declaration before off: True (byte pointer), False (another pointer), None
        k = None
        for o, b in decls.get(name, ()):
            if o >= off:
                break
            k = b
        return k

    def leaves(start, end, name):
        """Whether the expression code[start:end] is converted to another pointer type where it stands."""
        s = max(code.rfind(';', 0, start), code.rfind('{', 0, start), code.rfind('}', 0, start)) + 1
        before = re.sub(r'(?:[A-Za-z_]\w*\s*(?:\.|->)\s*)+$', '', code[s:start])  # `this->m_p`, `obj.m_p`
        while True:  # a statement under a braceless `if (...)`, `else`, `while (...)`: the statement itself
            c = re.match(r'\s*(?:else\b|(?:if|while|for|switch)\s*\()', before)
            if not c:
                break
            j, d = c.end(), 1 if c.group(0).rstrip().endswith('(') else 0
            while d and j < len(before):
                d += {'(': 1, ')': -1}.get(before[j], 0)
                j += 1
            if d:
                break  # the expression is inside the condition
            before = before[j:]
        after = code[end:end + 40].lstrip()[:1]
        cast = re.search(POINTER_CAST + r'\s*\(?\s*$', before)
        if cast:
            return not any(re.search(r'\b%s\b' % t, cast.group(0)) for t in BYTE_TYPES)
        if after not in (';', ':', ')', ',') or re.search(r'[*&\[]\s*\(?\s*$', before):
            return False  # part of a larger expression, or dereferenced
        stack = []  # the open parentheses of `before`: True for a call's
        for t in re.finditer(r'[()]', before):
            if t.group(0) == ')':
                if stack:
                    stack.pop()
                continue
            w = re.search(r'([A-Za-z_]\w*|[\])])\s*$', before[:t.start()])
            stack.append(bool(w) and w.group(1) not in ('return', 'if', 'while', 'for', 'switch', 'sizeof'))
        if any(stack):
            return False  # an argument of a call
        if re.match(r'\s*return\b', before):
            head = enclosing_function_head(code, start)
            prefix = head.split('(', 1)[0]
            return bool(head) and not re.search(r'\b(?:%s)\s*(?:const\s*)?\*\s*[\w:~]+\s*$' % '|'.join(BYTE_TYPES),
                                                prefix)
        d = re.match(r'\s*(?:const\s+)?([\w:]+)\s*(?:const\s*)?\*+\s*(?:const\s+)?\w+\s*=', before)
        if d:
            return d.group(1).split('::')[-1] not in BYTE_TYPES
        a = re.match(r'\s*(?:this\s*->\s*)?(\w+)\s*=(?!=)', before)
        return bool(a) and a.group(1) != name and kind(a.group(1), start) is False

    found = []
    lit = r'(?:0[xX][0-9a-fA-F]+|\d+)[uUlL]*\b'
    for m in re.finditer(r'\b([A-Za-z_]\w*)\s*[-+]\s*%s' % lit, code):
        if kind(m.group(1), m.start()) and leaves(m.start(), m.end(), m.group(1)):
            found.append((m.start(), BYTE_MOVED))
    for m in re.finditer(r'\b([A-Za-z_]\w*)\s*[-+]=\s*%s' % lit, code):  # moved in place, then used
        name = m.group(1)
        if not kind(name, m.start()):
            continue
        for u in re.finditer(r'\b%s\b(?!\s*(?:[-+]?=|\(|\.|->|\[))' % re.escape(name), code[m.end():block_end(code, m.end())]):
            at = m.end() + u.start()
            if leaves(at, at + len(name), name):
                found.append((at, BYTE_MOVED))
                break
    return found


# names that stand in for an unknown real name (advisory: lint lists them so they get named from evidence)
# (GetPtr<anything>: a getter of a global's address whose own name is unknown, whatever the global is called)
PLACEHOLDER = re.compile(r'\b(?:Slot\d+\b|GetPtr\w+|(?:Func|sub_|fn_)[0-9A-Fa-f]{5,}\w*|'
                         r'(?:Get|Set|Ret|Is|Check)(?:Fields?|Byte|Word|Float|Ptr|Bool|Storage|Constant|[BSF])'
                         r'[0-9A-F]{2,}(?![a-z])\w*|'
                         r'm_(?:unk|word|byte|field|storage|ptr|at|[nfbps])[0-9A-F]{2,}(?![a-z])\w*)')


def placeholder_names(text):
    return {m.group(0) for m in PLACEHOLDER.finditer(text)}


def without_offsetof(text):
    """The line with every offsetof expansion replaced by 0: the language's own offset query, not pointer arithmetic."""
    while OFFSETOF in text:
        i = text.index(OFFSETOF)
        j, depth = i + len(OFFSETOF), 1
        while j < len(text) and depth:
            depth += {'(': 1, ')': -1}.get(text[j], 0)
            j += 1
        text = text[:i] + '0' + text[j:]
    return text


# ---------------------------------------------------------------------------------------------------- matching rules
# A function counts as matched only when its bytes match AND no [match] rule fires in it: otherwise it is MATCH-PENDING.
# Rule numbers follow the decomp-code-rules catalogue (github.com/lemiur/Game-Decompilation-Skill-For-Claude); each
# check is deliberately narrow, so ordinary original code passes. AGENTS.md lists them.
MATCH_RULES = {
    'R1': 'one declaration per type',
    'R2': 'globals declared once, in their header',
    'R4': 'typed members, not offsets',
    'R13': 'vtables from evidence',
    'R17': 'no fake code',
    'R18': 'assembly is not source',
}
RULE_OF_WARNING = {'C4101': ('R17', 'an unused local variable'),
                   'C4189': ('R17', 'a local variable initialized but never used'),
                   'C4099': ('R1', 'a type first declared with class and then with struct, or the reverse')}
# a name holding a CD2 address (0x82000000-0x83FFFFFF: g_830BBDB4, GetPtr83818BE8), not an offset (m_pad1528)
ADDRESS_NAME = re.compile(r'\b[A-Za-z_]\w*?(?<![0-9A-Fa-f])8[23][0-9A-Fa-f]{6}\b')
# an address with its leading digits dropped (RetCE3F0 for 0x826CE3F0, Ext_82_B_8A7B0): 5 to 7 upper-case hex digits
# ending a name or a part of it, with at least two decimal digits and one letter (no class reaches 0x10000 bytes, so a
# field offset has at most 4 digits)
SHORT_ADDRESS_NAME = re.compile(r'\b[A-Za-z_]\w*?(?<![0-9A-Fa-f])([0-9A-F]{5,7})(?![0-9A-Za-z])')
RULE_EXCEPTION = re.compile(r'//\s*RULE-EXCEPTION:\s*(R\d+)\s*,\s*(\S.*)$')


def blank_code(text):
    """text with comments and string/character literals replaced by spaces (newlines kept, so offsets and lines
    stay)."""
    out, i, n = list(text), 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith('//', i):
            j = text.find('\n', i)
            j = n if j < 0 else j
        elif text.startswith('/*', i):
            j = text.find('*/', i + 2)
            j = n if j < 0 else j + 2
        elif c in '"\'':
            j = i + 1
            while j < n and text[j] != c and text[j] != '\n':
                j += 2 if text[j] == '\\' else 1
            j += 1
        else:
            i += 1
            continue
        for k in range(i, min(j, n)):
            if out[k] != '\n':
                out[k] = ' '
        i = j
    return ''.join(out)


_raw_cache = {}


def raw_rules(path, spans=()):
    """raw_rules_uncached, cached per file and spans (headers are scanned once per process)."""
    key = (os.path.normcase(path), tuple(spans), os.path.getmtime(path))
    if key not in _raw_cache:
        _raw_cache[key] = raw_rules_uncached(path, spans)
    return _raw_cache[key]


def raw_rules_uncached(path, spans=()):
    """Checks on a repository file's own text (macros unexpanded, comments available):
    findings [(line, rule, message)] for [match] rules, advisory [(line, message)], exceptions [(line, text)].
    spans: [(first line, last line)] of function bodies in this file (for locals)."""
    text = open(path, errors='replace').read()
    raw_lines = text.split('\n')
    code = blank_code(text)
    lines = code.split('\n')
    starts = [0]
    for l in lines:
        starts.append(starts[-1] + len(l) + 1)
    line_of = lambda off: bisect.bisect_right(starts, off)
    in_body = lambda ln: any(a <= ln <= b for a, b in spans)
    header = path.endswith('.h')
    macro = set()  # lines of #define bodies (with continuations)
    cont = False
    for ln, l in enumerate(lines, 1):
        if cont or re.match(r'\s*#\s*define\b', l):
            macro.add(ln)
        cont = (cont or re.match(r'\s*#\s*define\b', l)) and l.rstrip().endswith('\\')
    found, advisory, exceptions = [], [], []
    for ln, (l, raw) in enumerate(zip(lines, raw_lines), 1):
        m = RULE_EXCEPTION.search(raw)
        if m:
            exceptions.append((ln, raw.strip()))
            if m.group(1) in MATCH_RULES:
                advisory.append((ln, 'RULE-EXCEPTION for %s: a [match] rule cannot be excepted (fake code never '
                                     'is allowed)' % m.group(1)))
        if ln in macro:
            continue
        if re.search(r'\bvolatile\b', l):
            if in_body(ln):
                found.append((ln, 'R17', 'a volatile local (it holds a value in a register only in a fake match)'))
            elif '// volatile:' not in raw:
                found.append((ln, 'R17', 'volatile without a `// volatile: <evidence>` note on the line'))
        if re.search(r'\bwhile\s*\(\s*(?:0|false)\s*\)\s*;', l):
            found.append((ln, 'R17', '`do { } while (0)` outside a macro'))
        sm = re.search(r'(?<![\w.>=!<+\-*/%&|^])((?:this->)?[A-Za-z_]\w*(?:(?:\.|->)[A-Za-z_]\w*)*)\s*=\s*\1\s*;', l)
        if sm:
            found.append((ln, 'R17', 'a self-assignment (%s = %s)' % (sm.group(1), sm.group(1))))
        if re.search(r'(?:[\w)\]]\s*)(?:[+\-]\s*0(?![\w.])|\*\s*1(?![\w.]))', l):
            found.append((ln, 'R17', 'an identity operation (+ 0, - 0 or * 1)'))
        if re.search(r'\bvirtual\b[^;(]*\b(?:pad|dummy|unused|Pad|Dummy|Unused)\w*\s*\(', l):
            found.append((ln, 'R13', 'a virtual named pad/dummy/unused: declare the slots the binary has, by evidence'))
        if not header and re.match(r'\s*extern\s+(?!"C")[^(;]*;', l):
            found.append((ln, 'R2', 'a global declared extern in a .cpp: declare it once, in its header'))
        if re.match(r'\s*#\s*if\s+0\b', l):
            advisory.append((ln, '#if 0 block (only real build variants belong in conditional compilation)'))
        if '!!' in l:
            advisory.append((ln, '`!!x` (write the comparison the original would have written)'))
    # empty if/else blocks and bare `;` statements, on the blanked code
    toks = [(m.group(), m.start()) for m in re.finditer(r'[A-Za-z_]\w*|\S', code)]
    depth = 0
    for i, (t, off) in enumerate(toks):
        if t == '(':
            depth += 1
        elif t == ')':
            depth -= 1
        if line_of(off) in macro:
            continue
        if t == ';' and depth == 0 and i and toks[i - 1][0] in (';', '{'):
            found.append((line_of(off), 'R17', 'an empty statement `;`'))
        if t in ('if', 'else'):
            j = i + 1
            if t == 'if' and j < len(toks) and toks[j][0] == '(':
                d = 0
                while j < len(toks):
                    d += {'(': 1, ')': -1}.get(toks[j][0], 0)
                    j += 1
                    if d == 0:
                        break
            if t == 'else' and j < len(toks) and toks[j][0] == 'if':
                continue
            if j < len(toks) and (toks[j][0] == ';' or (toks[j][0] == '{' and j + 1 < len(toks) and toks[j + 1][0] == '}')):
                found.append((line_of(toks[j][1]), 'R17', 'an empty `%s` body' % t))
    for ln, l in enumerate(lines, 1):
        for m in ADDRESS_NAME.finditer(l):
            if not re.match(r'0[xX]', m.group(0)) and not m.group(0).isdigit():
                advisory.append((ln, 'an address-like name `%s` (name it from evidence)' % m.group(0)))
        for m in SHORT_ADDRESS_NAME.finditer(l):
            g = m.group(1)
            if not re.match(r'0[xX]', m.group(0)) and sum(c.isdigit() for c in g) >= 2 and re.search('[A-F]', g):
                advisory.append((ln, 'a name made from an address with its leading digits dropped `%s` (name it from '
                                     'evidence)' % m.group(0)))
    return found, advisory, exceptions


def warning_findings(src, path, e, roots):
    """[match] findings from the compiler's own diagnostics (a syntax-only pass with C4189 enabled): unused locals
    (R17) and class/struct keyword mismatches (R1), in repository files. [(file, line, rule, message)]"""
    r = run_compiler([os.path.join(BIN, 'cl.exe')] + flags_for(path) + ['/Zs', '/w34189', '/I' + os.path.dirname(path), path],
                     env=e, cwd=scratch_dir('pp'))
    out = []
    for m in re.finditer(r'^(.*?)\((\d+)\) : warning (C\d{4}): (.*)$', r.stdout, re.M):
        if m.group(3) not in RULE_OF_WARNING:
            continue
        f = os.path.normcase(os.path.abspath(m.group(1)))
        if not any(f.startswith(p) for p in roots):
            continue
        rule, what = RULE_OF_WARNING[m.group(3)]
        out.append((f, int(m.group(2)), rule, '%s (%s %s)' % (what, m.group(3), m.group(4).strip())))
    return out


def function_spans(src, symbols):
    """{symbol prefix: (first line, last line)} of the function bodies the file defines (search.find_body)."""
    text = open(os.path.join(ROOT, src), errors='replace').read()
    toks = srch.lex(text)
    out = {}
    for s in symbols:
        try:
            b = srch.find_body(text, s, toks)
        except Exception:
            b = None
        if b:
            out[s] = (text.count('\n', 0, b[0]) + 1, text.count('\n', 0, b[1]) + 1)
    return out


def repository_name(f, roots=()):
    """The key of the file f (as rel() names it) in the tables of exemptions: its repository path in lower case. A
    benchmark workspace has the repository's layout, so a file under one of roots outside the repository goes by its
    path in that root."""
    if os.path.isabs(f):
        p = os.path.normcase(os.path.abspath(f))
        root = next((r for r in map(os.path.normcase, map(os.path.abspath, roots)) if p.startswith(r + os.sep)), None)
        f = os.path.relpath(p, root) if root else f
    return f.replace('\\', '/').lower()


def havok_inline(f, line, table=None, roots=()):
    """The name of the HAVOK_INLINES function whose approved body is exactly the text of line of the repository header f
    (its layout aside), or None. roots: repository_name's."""
    bodies = (HAVOK_INLINES if table is None else table).get(repository_name(f, roots))
    if not bodies:
        return None
    text = open(os.path.join(ROOT, f), errors='replace').read().splitlines()
    text = ' '.join(text[line - 1].split('//', 1)[0].split()) if 0 < line <= len(text) else ''
    return next((name for name, body in bodies.items() if text == body), None)


def havok_macro(f, line, text):
    """The name of the HAVOK_MACROS macro that line of the repository file f uses and nothing else, or None. text: the
    preprocessed line, which must be exactly the approved expansion."""
    source = open(os.path.join(ROOT, f), errors='replace').read().splitlines()
    source = ' '.join(source[line - 1].split('//', 1)[0].split()) if 0 < line <= len(source) else ''
    for use, expansion in HAVOK_MACROS.items():
        m = re.fullmatch(re.escape(use).replace('%s', r'([\w:]+)'), source)
        if m and ' '.join(text.split()) == expansion.replace('%s', ''.join(m.groups())):
            return use.split('(')[0]
    return None


def line_exception(f, line, rule, table=None, roots=()):
    """The name of the LINE_EXCEPTIONS function that exempts line of the repository file f from rule, or None: the line's
    text (comments and layout aside) is one of the entry's, and lies in the body of the function whose first line the
    entry gives. roots: repository_name's."""
    entries = (LINE_EXCEPTIONS if table is None else table).get(repository_name(f, roots))
    if not entries:
        return None
    text = [' '.join(t.split('//', 1)[0].split())
            for t in open(os.path.join(ROOT, f), errors='replace').read().splitlines()]
    if not 0 < line <= len(text):
        return None
    for r, name, first, lines in entries:
        if r != rule or text[line - 1] not in lines:
            continue
        for k in range(line - 1, -1, -1):  # up to the function's first line, whose body must still be open here
            if text[k] == first:
                depth, closed = 0, False
                for c in ''.join(text[k:line - 1]):
                    depth += (c == '{') - (c == '}')
                    closed |= c == '}' and depth == 0
                if k == line - 1 or (depth > 0 and not closed):
                    return name
                break
    return None


def rules(src, extra_roots=(), roots=None, include=None, symbols=(), waivers=None, opened=None, exempt=None,
          lines=None):
    """The source policy and the matching rules for one file: dict(hard=[...] (file-level errors: the policy cannot
    vouch for anything), findings=[dict(rule, file, line, message)] ([match] rules), advisory=[...],
    exceptions=[...]). symbols: the file's function symbol prefixes, for telling locals from members. A finding that
    config/middleware.txt waives (a middleware library's original source, under src/middleware/) is listed among the
    exceptions instead of the findings; waivers replaces that table (the self-test). opened (a list) receives every file
    the preprocessor opened, for the lint cache. exempt (the self-test): (PRAGMA_EXCEPTIONS, HAVOK_INLINES) to use;
    lines (the self-test): the LINE_EXCEPTIONS to use."""
    hard, advisory, exceptions = [], [], []
    findings = []
    pragmas, inlines = exempt or (PRAGMA_EXCEPTIONS, HAVOK_INLINES)
    e_text, w = policy(src, extra_roots, roots, include, _structured=True, opened=opened, exempt=(pragmas, inlines))
    hard, structured, pwarn = e_text
    advisory += pwarn
    findings += structured
    path = os.path.join(ROOT, src)
    if hard:
        return dict(hard=hard, findings=findings, advisory=advisory, exceptions=exceptions)
    rts = [os.path.normcase(os.path.abspath(r)) for r in list(roots or [os.path.join(ROOT, 'src'),
                                                                        os.path.join(ROOT, 'include')]) + list(extra_roots)]
    e = env()
    if include is not None:
        e['INCLUDE'] = ';'.join([os.path.join(XDK, 'include', 'xbox')] + list(include))
    spans = list(function_spans(src, symbols).values()) if symbols else []
    for f in w:  # the repository files this one pulls in (and itself)
        fs, adv, exc = raw_rules(f, spans if os.path.normcase(f) == os.path.normcase(os.path.abspath(path)) else ())
        findings += [dict(rule=r, file=rel(f), line=ln, message=m) for ln, r, m in fs]
        advisory += ['%s:%d: %s' % (rel(f), ln, m) for ln, m in adv]
        exceptions += ['%s:%d: %s' % (rel(f), ln, t) for ln, t in exc]
    for f, ln, r, m in warning_findings(src, path, e, rts):
        findings.append(dict(rule=r, file=rel(f), line=ln, message=m))
    seen, uniq = set(), []
    for x in findings:
        text = x.pop('text', '')  # the preprocessed line
        k = (x['rule'], x['file'], x['line'], x['message'])
        if k in seen:
            continue
        seen.add(k)
        if waived(x['file'], x['rule'], waivers):
            exceptions.append('%s:%d: %s waived for this library (config/middleware.txt): %s'
                              % (x['file'], x['line'], x['rule'], x['message']))
        elif x['rule'] == 'R4' and havok_inline(x['file'], x['line'], inlines, rts):
            exceptions.append("%s:%d: R4 exempt, Havok's own inline %s (HAVOK_INLINES): %s"
                              % (x['file'], x['line'], havok_inline(x['file'], x['line'], inlines, rts), x['message']))
        elif x['rule'] == 'R4' and havok_macro(x['file'], x['line'], text):
            exceptions.append("%s:%d: R4 exempt, Havok's own macro %s (HAVOK_MACROS): %s"
                              % (x['file'], x['line'], havok_macro(x['file'], x['line'], text), x['message']))
        elif line_exception(x['file'], x['line'], x['rule'], lines, rts):
            exceptions.append('%s:%d: %s exempt in %s (LINE_EXCEPTIONS): %s'
                              % (x['file'], x['line'], x['rule'],
                                 line_exception(x['file'], x['line'], x['rule'], lines, rts), x['message']))
        else:
            uniq.append(x)
    return dict(hard=hard, findings=uniq, advisory=advisory, exceptions=exceptions)


def pending_functions(src, results_symbols, findings):
    """{symbol prefix: [findings]}: functions a [match] finding blocks. A finding inside a function's body blocks that
    function; one elsewhere in the file (file scope) or in a header blocks every function of the file."""
    spans = function_spans(src, results_symbols)
    me = os.path.normcase(rel(os.path.join(ROOT, src)))
    out = collections.defaultdict(list)
    for x in findings:
        hit = [s for s, (a, b) in spans.items() if os.path.normcase(x['file']) == me and a <= x['line'] <= b]
        for s in (hit or results_symbols):
            out[s].append(x)
    return out


def finding_text(x):
    return '%s:%d: %s (%s): %s' % (x['file'], x['line'], x['rule'], MATCH_RULES[x['rule']], x['message'])


def policy(src, extra_roots=(), roots=None, include=None, _structured=False, waivers=None, opened=None, exempt=None,
           lines=None):
    """(errors, warnings) of the source policy for one file. Checked on the preprocessed source, so macros cannot hide
    anything; only lines that come from this repository count, and every included file must come from the repository
    or the XDK. extra_roots: more directories that count as the repository (for the self-test). roots and include
    replace the repository's src/ and include/ (a benchmark workspace counts only itself).
    Errors are file-level problems plus every [match]-rule finding (see rules()); the benchmark rejects on either."""
    if not _structured:
        r = rules(src, extra_roots, roots, include, waivers=waivers, exempt=exempt, lines=lines)
        return r['hard'] + [finding_text(x) for x in r['findings']], r['advisory']
    errors, warnings, structured = [], [], []
    repo_files = set()
    path = os.path.join(ROOT, src)
    for n, line in enumerate(open(path, errors='replace'), 1):
        if re.match(r'\s*#\s*line\b', line):
            errors.append('%s:%d: #line directive (would disguise where code comes from)' % (src, n))
    # /E: the preprocessed source on stdout, its diagnostics on stderr. (/P writes it to a file instead, and a file of
    # that size written under the repository waits seconds for the virus scanner, every file of every lint.)
    e = env()
    if include is not None:
        e['INCLUDE'] = ';'.join([os.path.join(XDK, 'include', 'xbox')] + list(include))
    r = run_compiler([os.path.join(BIN, 'cl.exe')] + flags_for(path) + ['/E', '/I' + os.path.dirname(path), path], env=e,
                     cwd=scratch_dir('pp'), errors='replace')
    if r.returncode:
        if _structured:
            return (['%s: preprocessor error\n%s' % (src, r.stderr[-2000:])], [], warnings), []
        return ['%s: preprocessor error\n%s' % (src, r.stderr[-2000:])], warnings
    preprocessed = r.stdout.splitlines(True)
    if roots is None:
        roots = [os.path.join(ROOT, 'src'), os.path.join(ROOT, 'include')]
    roots = [os.path.normcase(os.path.abspath(r)) for r in list(roots) + list(extra_roots)]
    ref = os.path.normcase(os.path.join(ROOT, 'include', 'ref'))
    xdk = os.path.normcase(XDK)
    origin, lineno, ours = path, 0, True
    origin_rel = rel(origin)  # rel() of the current origin, worked out once per #line (not once per line)
    own_path = os.path.normcase(os.path.abspath(path))
    seen_outside = set()
    own = []  # (where, text) of every line from the repository, for the whole-file pass
    placeholders = set()  # placeholder names in the file's own lines (its headers are listed by lint once)
    for line in preprocessed:
        m = LINE_DIRECTIVE.match(line) if line.startswith('#line') else None
        if m:
            lineno, origin = int(m.group(1)) - 1, os.path.normcase(os.path.abspath(m.group(2).replace('\\\\', '\\')))
            if opened is not None:
                opened.append(origin)
            ours = any(origin.startswith(p) for p in roots) and not origin.startswith(ref)
            if not ours and not origin.startswith(xdk) and origin not in seen_outside:
                seen_outside.add(origin)
                errors.append('%s: includes %s, which is neither in the repository nor in the XDK' % (src, origin))
            origin_rel = rel(origin) if ours else None
            continue
        lineno += 1
        if not ours:
            continue
        repo_files.add(origin)
        where = '%s:%d' % (origin_rel, lineno)
        text = without_offsetof(line.split('//', 1)[0])
        own.append((where, text.rstrip('\n'), origin_rel, lineno))
        for pat, what in POLICY_ERRORS:
            if pat.search(text):
                rule = 'R4' if what.startswith('pointer arithmetic') else 'R18'
                structured.append(dict(rule=rule, file=origin_rel, line=lineno, message=what, text=text))
        pm = re.match(r'\s*#\s*pragma\s+(\w+)', text)
        if pm and pm.group(1) not in PRAGMA_ALLOWED and not (
                origin == own_path and ' '.join(text.split()) ==
                (PRAGMA_EXCEPTIONS if exempt is None else exempt[0]).get(repository_name(origin_rel, roots))):
            errors.append('%s: #pragma %s (allowed: %s)' % (where, pm.group(1), ', '.join(PRAGMA_ALLOWED)))
        if re.search(r'\bgoto\b', text):
            warnings.append('%s: goto (needs review: rarely what the original source did)' % where)
        if origin == own_path:
            placeholders.update(placeholder_names(text))
    starts, at = [], 0
    for _, text, _, _ in own:
        starts.append(at)
        at += len(text) + 1
    joined = '\n'.join(text for _, text, _, _ in own)
    for off, what in spread_pointer_arithmetic(joined):
        _, text, f, ln = own[bisect.bisect_right(starts, off) - 1]
        x = dict(rule='R4', file=f, line=ln, message='pointer arithmetic: ' + what, text=text)
        if x not in structured:
            structured.append(x)
    for off, what in member_address_moves(joined):
        where = '%s:%d' % own[bisect.bisect_right(starts, off) - 1][2:]
        if '%s: %s' % (where, what) not in warnings:
            warnings.append('%s: %s' % (where, what))
    if placeholders:
        warnings.append('%s: %d placeholder name(s), to be named from evidence (AGENTS.md, "Finding names and '
                        'layouts"): %s' % (src, len(placeholders), ', '.join(sorted(placeholders))))
    return (errors, structured, warnings), sorted(repo_files)


# ---------------------------------------------------------------------------------------------------- compile/compare

def compile_file(src):
    obj = scratch('obj', os.path.basename(src) + '.obj')
    os.makedirs(os.path.dirname(obj), exist_ok=True)
    r = buildcache.compile(plain_command(src, obj), env())
    if r.returncode:
        raise Fail('%s: compile error\n%s' % (src, (r.stdout + r.stderr)[-3000:]))
    return obj


def compare_file(src, funcs, ltcg=False):
    """Compare each mapped function of src with CD2. Returns (results, problems)."""
    if ltcg and not ltcg_built(src):
        raise Fail('%s is a plain object (not /GL in CD2: see ltcg_built() in tools/verify_src.py), so it has no LTCG '
                   'build: check it without --ltcg' % src)
    obj = compile_file(src)
    compiled = list(coff.functions(obj))
    try:
        sizes = compile_sizes(src, os.path.dirname(obj), env())
        robj = relocs.Obj(obj, sizes)
    except SystemExit as e:
        raise Fail(str(e)[-3000:])
    results, entries, problems = [], [], []
    man = manifest()
    known = {}
    lt = None
    if ltcg:
        d = scratch_dir('ltcg', os.path.basename(src))
        try:
            deps = verify_ltcg.dependencies(src, obj, d, env(), man)
            lt = verify_ltcg.build_model(os.path.join(ROOT, src), obj, funcs, read,
                                         verify_ltcg.model_constants(read, funcs, deps, man), d, env(), sizes,
                                         extra_flags=file_flags(src), deps=deps, src=src, manifest=man)[0]
        except RuntimeError as e:
            raise Fail('%s: %s' % (src, str(e)[-3000:]))
    for f in funcs:
        va, size = int(f['address'], 16), f['size']
        target = read(va, size)
        res = dict(address='0x%08X' % va, size=size, symbol=f['symbol'], source=f.get('source', 'manifest'),
                   tracked=f.get('matching', True) and f.get('source') == 'manifest', ltcg_only=bool(f.get('ltcg')))
        found = [(n, c, r) for n, c, r in compiled if symbol_matches(f['symbol'], n)]
        if not found:
            res.update(status='missing', plain=0.0)
            results.append(res)
            continue
        name, code, rl = found[0]
        res['name'] = name
        exact, ratio = coff.compare(code, target, rl)
        res['plain'] = round(100 * ratio, 1)
        res['plain_exact'] = exact
        if lt:
            c = verify_ltcg.compare_ltcg(lt[0], lt[1], f['symbol'], target, va, getattr(rl, 'absolute', ()))
            res['ltcg_exact'] = bool(c and c[0])
            res['ltcg'] = '%d/%d words' % (c[1], c[2]) if c else 'not in image'
        if exact:
            sec = robj.functions()[name][0]
            if robj.sections[sec - 1]['name'] not in CODE_SECTIONS:
                problems.append('%s is in section %s, not an ordinary code section' % (name, robj.sections[sec - 1]['name']))
            rs, probs = relocs.resolve(robj, name, target, va)
            entries += [(src, name, s, a, k, o, robj) for s, a, k, o in rs]
            problems += probs
            known[relocs.known_key(src, name, robj)] = va
        if exact and lt and not res['ltcg_exact']:
            # verify's LTCG gate requires every matched function to be exact in the LTCG build too
            res['status'] = 'PLAIN ONLY (LTCG %s)' % res['ltcg']
        elif exact:
            res['status'] = 'EXACT'
        elif res.get('ltcg_exact'):
            res['status'] = 'LTCG EXACT'
        elif res['ltcg_only'] and not ltcg:
            res['status'] = 'needs --ltcg'
        else:
            res['status'] = '%.1f%%' % res['plain']
        results.append(res)
    index = manifest_index(man)
    for n, _, _ in compiled:  # names other files' matched functions stand for
        for other, e in index.naming(n):
            # an internal name stands for each file's own copy: (other, n) never meets this file's
            known.setdefault(relocs.known_key(other, n, robj), int(e['address'], 16))
    # the data the exact functions reach (a vtable a constructor stores), the data it points at, and the data located
    # through the matched functions it points at must equal CD2's
    users = collections.defaultdict(set)  # data symbol -> the functions referencing it
    for _, fn, sym, _, kind, _, _ in entries:
        users[sym].add(fn)
    words_of, tables = game_tables(read)
    reached, probs = relocs.check_all_data(entries, game_data_check(read), tables=tables,
                                           anchors=([(src, robj)], {k: v for k, v in known.items() if isinstance(k, str)},
                                                    words_of))
    problems += probs
    problems += relocs.check_ownership(reached, load_splits(SPLITS))
    problems += relocs.check_consistency(entries, read, relocs.load_aliases(ALIASES), known)
    wrong_data = {fn for _, sym, _, _, _ in reached if any(sym[:40] in p for p in problems) for fn in users[sym]}
    for res in results:  # problem texts name the function by its first 40 characters
        if res['status'] == 'EXACT' and any(res['name'][:40] in p for p in problems):
            res['status'] = 'WRONG TARGET'
        elif res['status'] == 'EXACT' and res['name'] in wrong_data:
            res['status'] = 'WRONG DATA'
    return results, problems


def log_attempt(command, src, results):
    os.makedirs(WORK, exist_ok=True)
    with open(ATTEMPTS, 'a') as fh:
        fh.write(json.dumps(dict(time=datetime.datetime.now().isoformat(timespec='seconds'), command=command, file=src,
                                 results={r['address']: r['status'] for r in results})) + '\n')


# ---------------------------------------------------------------------------------------------------- commands

def labels_inside_code(obj_path):
    """Turn every non-function symbol in a code section of a target object into a label (storage class LABEL).
    objdiff infers a COFF function's size from the next function or data symbol, so a jump table or an internal label
    that jeff writes as data would cut the function short in diffs. These objects are only diffed, never linked, so
    the labels need not be visible to other objects."""
    d = bytearray(open(obj_path, 'rb').read())
    nsec, symptr, nsym, opt = struct.unpack_from('<H', d, 2)[0], *struct.unpack_from('<II', d, 8), struct.unpack_from('<H', d, 16)[0]
    code = {i + 1 for i in range(nsec) if struct.unpack_from('<I', d, 20 + opt + 40 * i + 36)[0] & 0x20}
    n, i = 0, 0
    while i < nsym:
        o = symptr + 18 * i
        sec, typ, cls, naux = struct.unpack_from('<hHBB', d, o + 12)
        if sec in code and cls in (2, 3) and naux == 0 and typ & 0x30 != 0x20:
            struct.pack_into('<HB', d, o + 14, 0, 6)
            n += 1
        i += 1 + naux
    open(obj_path, 'wb').write(bytes(d))
    return n


def cmd_setup(a):
    need_toolchain()
    if not os.path.exists(JEFF):
        raise Fail('jeff is not built: powershell -File tools\\build_tools.ps1 jeff')
    if hashlib.sha1(open(a.xex, 'rb').read()).hexdigest().upper() != XEX_SHA1:
        raise Fail('%s is not the title-update default_patched.xex (SHA1 %s); refusing' % (a.xex, XEX_SHA1))
    orig = os.path.join(WORK, 'orig')
    os.makedirs(orig, exist_ok=True)
    xex = os.path.join(orig, 'default_patched.xex')
    if not os.path.exists(xex):
        shutil.copy(a.xex, xex)
    if not os.path.exists(EXE):
        buildcache.run_tool([JEFF, 'xex', 'extract', xex], cwd=orig, check=True, text=False)
        made = [f for f in os.listdir(orig) if f.endswith('.exe') and f != os.path.basename(EXE)]
        os.replace(os.path.join(orig, made[0]), EXE)
    read(EXPECTED_ENTRY, 4)
    header = ['Sections:'] + ['\t%-11s type:%s align:65536' % s for s in JEFF_SECTIONS] + ['']

    def split(name, units, symbols_in):
        d = os.path.join(WORK, name)
        if os.path.exists(d):
            shutil.rmtree(d)
        open(os.path.join(WORK, name + '_splits.txt'), 'w').write('\n'.join(header + units))
        open(os.path.join(WORK, name + '.yml'), 'w').write('object: orig/default_patched.xex\nsplits: %s_splits.txt\n'
                                                          'symbols: %s\n' % (name, symbols_in))
        print('jeff: %s split...' % name, flush=True)
        r = buildcache.run_tool([JEFF, 'xex', 'split', name + '.yml', name], cwd=WORK)
        open(os.path.join(WORK, name + '.log'), 'w').write(r.stdout + r.stderr)
        if r.returncode:
            raise Fail('jeff %s split failed; see %s' % (name, os.path.join(WORK, name + '.log')))
    # pass 1: jeff's analysis gives every function's size (symbols.txt is read and written back)
    open(os.path.join(WORK, 'symbols.txt'), 'w').write('')
    split('analysis', [], 'symbols.txt')
    shutil.rmtree(os.path.join(WORK, 'analysis'), ignore_errors=True)
    syms = jeff_symbols()
    write_jeff_symbols(syms)  # so that the split below cuts each matched function at its proven extent
    # pass 2: one unit per source file (its text range) and one per extra function (hot, init, atexit), see unit_of
    units = []
    for f, e in load_splits(SPLITS).items():
        if e['text'] and e['text'][0] < e['text'][1]:  # an empty range: an object with no code of its own
            units += ['%s:' % f, '\t.text       start:0x%08X end:0x%08X' % e['text'], '']
        for addr in e['hot'] + e['init'] + e['atexit']:
            if addr not in syms:
                raise Fail('%s: no function at %08X in jeff\'s analysis' % (f, addr))
            units += ['%s_%08X%s:' % (os.path.splitext(f)[0], addr, os.path.splitext(f)[1]),
                      '\t.text       start:0x%08X end:0x%08X' % (addr, addr + syms[addr][1]), '']
    split('split', units, 'symbols.txt')
    for dp, _, fs in os.walk(os.path.join(WORK, 'split', 'obj', 'src')):
        for f in fs:
            if f.endswith('.obj'):
                labels_inside_code(os.path.join(dp, f))
    return dict(ok=True, workdir=rel(WORK), functions=len(syms))


def cmd_config(a):
    """Machine-specific settings in local.json (ignored by git): the XDK, and optionally the reference PDBs."""
    path = os.path.join(ROOT, 'local.json')
    cfg = local_config()
    for key, val in (('xdk', a.xdk), ('ruffking_pdb', a.ruffking_pdb), ('burn_pdb', a.burn_pdb)):
        if val:
            if not os.path.exists(val):
                raise Fail('%s does not exist' % val)
            cfg[key] = os.path.abspath(val)
    if a.xdk and not os.path.exists(os.path.join(a.xdk, 'bin', 'win32', 'cl.exe')):
        raise Fail('%s has no bin\\win32\\cl.exe: give the extracted XDK 9328 directory' % a.xdk)
    if a.bench_dir:  # need not exist yet; must be outside the repository (the agents would sit next to the solutions)
        bench.BENCH = os.path.abspath(a.bench_dir)
        if bench.location_problem():
            raise Fail(bench.location_problem())
        cfg['bench_dir'] = bench.BENCH
    if a.xdk or a.ruffking_pdb or a.burn_pdb or a.bench_dir:
        json.dump(cfg, open(path, 'w'), indent=1)
    return dict(ok=True, file=rel(path), settings=cfg)


def cmd_doctor(a):
    checks = []

    def add(name, ok, detail):
        checks.append(dict(check=name, ok=bool(ok), detail=detail))
    add('python', sys.version_info >= (3, 8), sys.version.split()[0])
    tp = toolchain_problems() if os.path.isdir(BIN) else ['XDK not configured: cd2.py config --xdk <extracted XDK 9328 directory>' if not XDK else 'XDK not found at %s' % XDK]
    add('toolchain', not tp, 'pinned (config/toolchain.txt)' if not tp else '; '.join(tp))
    add('jeff', os.path.exists(JEFF), rel(JEFF) if os.path.exists(JEFF) else 'not built: tools/build_tools.ps1 jeff')
    add('objdiff-cli', os.path.exists(OBJDIFF), rel(OBJDIFF) if os.path.exists(OBJDIFF) else 'not built: tools/build_tools.ps1 objdiff')
    try:
        ok_exe = os.path.exists(EXE) and game_image(EXE)[1] == EXPECTED_ENTRY
        why = 'run: cd2.py setup <default_patched.xex>'
    except SystemExit as e:  # pe_reader refuses an image other than the one setup extracts
        ok_exe, why = False, str(e)
    add('game', ok_exe, rel(EXE) if ok_exe else why)
    ok_split = os.path.exists(os.path.join(WORK, 'split', 'obj'))
    add('split', ok_split, 'target objects in build/cd2/split' if ok_split else 'run: cd2.py setup <default_patched.xex>')
    return dict(ok=all(c['ok'] for c in checks), checks=checks)


def cmd_status(a):
    need_setup()
    splits, syms, man, cl = load_splits(SPLITS), jeff_symbols(), manifest(), claims()
    rows = []
    for f, addrs in file_functions(splits, syms).items():
        entries = {int(e['address'], 16): e for e in man['files'].get(f, [])}
        exact = sum(1 for e in entries.values() if e.get('matching', True) and not e.get('ltcg'))
        ltcg = sum(1 for e in entries.values() if e.get('matching', True) and e.get('ltcg'))
        wip = sum(1 for e in entries.values() if not e.get('matching', True))
        in_range = [x for x in addrs if x not in entries]
        claimed = sum(1 for x in in_range if '0x%08X' % x in cl)
        rows.append(dict(file=f, functions=len(set(addrs) | set(entries)), exact=exact, ltcg_only=ltcg, in_progress=wip,
                         claimed=claimed, open=len(in_range) - claimed))
    tot = {k: sum(r[k] for r in rows) for k in ('functions', 'exact', 'ltcg_only', 'in_progress', 'claimed', 'open')}
    return dict(ok=True, files=rows, total=tot, census=census(splits, syms, man), data=data_census(splits),
                note='matched counts are as recorded in config/matched_functions.json; `verify` recomputes them')


def _fmt_bytes(n):
    if n < 1024:
        return '%d B' % n
    if n < 1024 * 1024:
        return '%.1f KB' % (n / 1024.0)
    return '%.1f MB' % (n / (1024.0 * 1024.0))


def cmd_progress(a):
    need_setup()
    splits, syms, man, cl = load_splits(SPLITS), jeff_symbols(), manifest(), claims()
    st = cmd_status(argparse.Namespace())
    census_rows = st['census']
    data_rows = st['data']

    agg = {}
    for cat, funcs, b in census_rows:
        if cat not in agg:
            agg[cat] = [0, 0]
        agg[cat][0] += funcs
        agg[cat][1] += b

    matched_funcs = agg.get('matched', [0, 0])[0]
    matched_bytes = agg.get('matched', [0, 0])[1]
    inprog_funcs = agg.get('in progress', [0, 0])[0]
    inprog_bytes = agg.get('in progress', [0, 0])[1]
    open_funcs = agg.get('open in a source file', [0, 0])[0]
    open_bytes = agg.get('open in a source file', [0, 0])[1]

    total_funcs = sum(f for _, f, _ in census_rows)
    total_bytes = sum(b for _, _, b in census_rows)

    ltcg = sum(1 for es in man['files'].values() for e in es
                if e.get('matching', True) and e.get('ltcg'))
    folded = sum(1 for es in man['files'].values() for e in es
                 if e.get('matching', True) and e.get('folded'))
    plain = matched_funcs - ltcg
    plain_bytes = sum(e.get('size', 0) for es in man['files'].values() for e in es
                      if e.get('matching', True) and not e.get('ltcg') and not e.get('folded'))
    ltcg_bytes = sum(e.get('size', 0) for es in man['files'].values() for e in es
                     if e.get('matching', True) and e.get('ltcg') and not e.get('folded'))

    middleware = 0
    for f, es in man['files'].items():
        if not f.replace('\\\\', '/').startswith('src/middleware/'):
            continue
        middleware += sum(1 for e in es if e.get('matching', True))

    located = data_rows[0][1] if data_rows else 0
    total_data = data_rows[-1][1] if data_rows else 0

    remaining_funcs = sum(f for cat, f, _ in census_rows
                          if cat not in ('matched', 'in progress', 'open in a source file'))
    remaining_bytes = sum(b for cat, _, b in census_rows
                          if cat not in ('matched', 'in progress', 'open in a source file'))

    matched_total_funcs = matched_funcs + folded

    def pct(num, den):
        return (100.0 * num / den) if den else 0.0

    lines = []
    lines.append('# Crackdown 2 decompilation progress')
    lines.append('')
    lines.append('Generated: %s' % datetime.date.today().isoformat())
    lines.append('Command: `py -I tools\\cd2.py progress`')
    lines.append('')
    lines.append('## Functions / code')
    lines.append('')
    lines.append('Functions in game: %d (%s)' % (total_funcs, _fmt_bytes(total_bytes)))
    lines.append('')
    lines.append('| Category | Functions | Bytes | % of code |')
    lines.append('|---|---:|---:|---:|')
    lines.append('| Matched (plain build) | %d | %s | %.1f%% |' % (plain, _fmt_bytes(plain_bytes), pct(plain_bytes, total_bytes)))
    lines.append('| Matched (LTCG only) | %d | %s | %.1f%% |' % (ltcg, _fmt_bytes(ltcg_bytes), pct(ltcg_bytes, total_bytes)))
    # a folded entry's code is the surviving copy's, whose bytes the census counts at its own address
    lines.append('| Matched (linker-folded copy) | %d | %s | %.1f%% |' % (folded, _fmt_bytes(0), 0.0))
    lines.append('| Matched total | %d | %s | %.1f%% |' % (matched_total_funcs, _fmt_bytes(matched_bytes),
                                                           pct(matched_bytes, total_bytes)))
    lines.append('| In progress | %d | %s | %.1f%% |' % (inprog_funcs, _fmt_bytes(inprog_bytes),
                                                         pct(inprog_bytes, total_bytes)))
    lines.append('| Open in set-up source files | %d | %s | %.1f%% |' % (open_funcs, _fmt_bytes(open_bytes),
                                                                         pct(open_bytes, total_bytes)))
    lines.append('| Remaining (libraries + unassigned) | %d | %s | %.1f%% |' % (remaining_funcs, _fmt_bytes(remaining_bytes),
                                                                                 pct(remaining_bytes, total_bytes)))
    lines.append('')
    lines.append('## Data')
    lines.append('')
    lines.append('CD2 .rdata and .data: %s' % _fmt_bytes(total_data))
    lines.append('')
    lines.append('| Category | Bytes | % of .rdata/.data |')
    lines.append('|---|---:|---:|')
    lines.append('| Located and checked | %s | %.1f%% |' % (_fmt_bytes(located), pct(located, total_data)))
    lines.append('')
    lines.append('Matched middleware functions: %d' % middleware)
    lines.append('')

    content = '\n'.join(lines)

    path = getattr(a, 'path', None) or 'docs/PROGRESS.md'
    if not os.path.isabs(path):
        path = os.path.join(ROOT, path)

    if getattr(a, 'stdout', False):
        if not getattr(a, 'json', False):
            print(content, end='')
        return dict(ok=True, printed=True, bytes=len(content))

    os.makedirs(os.path.dirname(path) or '.', exist_ok=True)
    with open(path, 'w', encoding='utf-8') as fh:
        fh.write(content)
    return dict(ok=True, file=rel(path), bytes=len(content), totals=dict(
        total_funcs=total_funcs, total_bytes=total_bytes, plain=plain, plain_bytes=plain_bytes, ltcg=ltcg,
        ltcg_bytes=ltcg_bytes, matched=matched_funcs, matched_bytes=matched_bytes, folded=folded,
        matched_total=matched_total_funcs, in_progress_funcs=inprog_funcs,
        in_progress_bytes=inprog_bytes, open_funcs=open_funcs, open_bytes=open_bytes,
        remaining_funcs=remaining_funcs, remaining_bytes=remaining_bytes,
        located=located, total_data=total_data, middleware=middleware))


def data_census(splits):
    """Where CD2's data stands, in bytes, from the recorded facts (config/target_facts.json: every datum the gates
    located and checked) and the files' data ranges (config/splits.txt): [(category, bytes)]."""
    from check_integrity import SECTION_OF
    try:
        facts = json.load(open(os.path.join(ROOT, 'config', 'target_facts.json')))
    except (OSError, ValueError):
        facts = {}
    located = {}  # address -> bytes
    for a, recs in facts.get('data', {}).items():
        located[int(a, 16)] = max(r['size'] for r in recs)
    for k in facts.get('zero', {}):
        a, n = k.split(':')
        located[int(a, 16)] = max(located.get(int(a, 16), 0), int(n, 16))
    ranges = sorted((a, b) for s in splits.values() for kind in relocs.DATA_RANGES for a, b in s[kind])
    starts = [a for a, _ in ranges]

    def in_ranges(a):
        k = bisect.bisect_right(starts, a) - 1
        return k >= 0 and a < ranges[k][1]
    checked = sum(located.values())
    inside = sum(n for a, n in located.items() if in_ranges(a))
    ranged = sum(b - a for a, b in ranges)
    total = sum(hi - lo for kind, (lo, hi) in SECTION_OF.items() if kind != 'bss')  # bss lies inside .data
    return [('data located and checked', checked), ('  of it inside the files\' data ranges', inside),
            ('files\' data ranges, not located yet', max(ranged - inside, 0)),
            ('data in no file\'s range yet', max(total - ranged - (checked - inside), 0)), ('CD2 .rdata and .data', total)]


# regions of CD2's .text: the order list moved hot functions of every object to 0x821D0000-0x823D0000; the game's own
# objects lie in 0x823D0000-0x82913700 (tools/research/splits_libs/README.md); every object's dynamic initializers and
# at-exit destructors lie from 0x82F00000 on; the rest holds library objects
ORDER_LIST, GAME_SPAN, INIT_REGION = (0x821D0000, 0x823D0000), (0x823D0000, 0x82913700), 0x82F00000
MIDDLEWARE = (('hk', 'Havok'), ('libgfx', 'Scaleform'), ('libgrenderer', 'Scaleform'), ('gfcore', 'Scaleform'),
              ('ak', 'Wwise'), ('mcdsp', 'Wwise'), ('rwai', 'RenderWare AI'))


def census(splits, syms, man):
    """Where every function of CD2 stands: [(category, functions, bytes)], most bytes first. A function belongs to the
    first of: matched / in progress (the manifest), open in a source file (config/splits.txt), a library object
    (config/library_splits.txt, by library), unassigned (by region)."""
    import bisect
    order = sorted(syms)
    xdk_libs = {f.lower() for f in os.listdir(os.path.join(XDK, 'lib', 'xbox'))} if XDK and os.path.isdir(
        os.path.join(XDK, 'lib', 'xbox')) else set()
    cat = {}
    for es in man['files'].values():
        for e in es:
            if not e.get('folded'):
                cat[int(e['address'], 16)] = 'matched' if e.get('matching', True) else 'in progress'
    for a in order:
        if a not in cat and owner(a, splits):
            cat[a] = 'open in a source file'

    def kind(lib):
        low = lib.lower()
        if low in xdk_libs:
            return 'library: XDK and CRT'
        return 'library: ' + next((name for p, name in MIDDLEWARE if low.startswith(p)), 'other')
    lib = None
    for line in open(os.path.join(ROOT, 'config', 'library_splits.txt'), encoding='utf-8'):
        s = line.split('#')[0].strip()
        m = re.match(r'^(\S+?\.(?:lib|obj))(?:\(.*\))?$', s)
        if m and not re.match(r'(text|hot|init)\s', s):
            lib = m.group(1)
            continue
        m = re.match(r'^text\s+0x([0-9A-Fa-f]+)\s+0x([0-9A-Fa-f]+)', s)
        if m and lib:
            for a in order[bisect.bisect_left(order, int(m.group(1), 16)):bisect.bisect_left(order, int(m.group(2), 16))]:
                cat.setdefault(a, kind(lib))
            continue
        m = re.match(r'^(hot|init)\s+0x([0-9A-Fa-f]+)', s)
        if m and lib:
            cat.setdefault(int(m.group(2), 16), kind(lib))
    count, size = collections.Counter(), collections.Counter()
    for a in order:
        c = cat.get(a) or ('unassigned: order-list region' if ORDER_LIST[0] <= a < ORDER_LIST[1] else
                           'unassigned: game span' if GAME_SPAN[0] <= a < GAME_SPAN[1] else
                           'unassigned: initializers and at-exit' if a >= INIT_REGION else 'unassigned: library span')
        count[c] += 1
        size[c] += syms[a][1]
    return [(c, count[c], size[c]) for c in sorted(count, key=lambda c: -size[c])]


def open_tasks(file_filter=None):
    splits, syms, man, cl = load_splits(SPLITS), jeff_symbols(), manifest(), claims()
    out = []
    for f, addrs in file_functions(splits, syms).items():
        if file_filter and file_filter not in f:
            continue
        entries = {int(e['address'], 16): e for e in man['files'].get(f, [])}
        for addr in addrs:
            e = entries.get(addr)
            if e and e.get('matching', True):
                continue
            size = e['size'] if e else syms[addr][1]
            ft = features(read(addr, size))
            c = cl.get('0x%08X' % addr)
            out.append(dict(address='0x%08X' % addr, size=size, file=f, tier=tier(ft), features=ft,
                            status='in progress' if e else 'claimed' if c else 'open',
                            symbol=(e or c or {}).get('symbol')))
    out.sort(key=lambda t: (t['tier'], t['size'], t['address']))
    return out


def cmd_tasks(a):
    need_setup()
    tasks = open_tasks(a.file)
    if a.tier:
        tasks = [t for t in tasks if t['tier'] == a.tier]
    return dict(ok=True, tasks=tasks)


def target_asm(unit, addr):
    """jeff's assembly of one function, from the unit's .s file."""
    path = os.path.join(WORK, 'split', 'asm', os.path.splitext(unit)[0] + '.s')
    if not os.path.exists(path):
        return None
    lines, inside = [], False
    name = 'fn_%08X' % addr
    for line in open(path, errors='replace'):
        if re.match(r'\.fn %s\b' % name, line):
            inside = True
        if inside:
            lines.append(line.rstrip('\n'))
            if re.match(r'\.endfn %s\b' % name, line):
                break
    return '\n'.join(lines) if lines else None


def unit_of(addr, file, splits):
    e = splits[file]
    # one dot only: jeff names a unit's assembly file by cutting the name at its first dot
    base, ext = os.path.splitext(file)
    return file if e['text'] and e['text'][0] <= addr < e['text'][1] else '%s_%08X%s' % (base, addr, ext)


def open_notes(addr, path=OPEN_NOTES):
    """The docs/open-functions.md entries (a `- ` line and its indented continuation) that name addr, alone or inside
    a range written 0xA..0xB, each joined into one line."""
    if not os.path.exists(path):
        return []
    with open(path, encoding='utf-8') as f:
        text = f.read()
    out = []
    for entry in re.findall(r'^- .*(?:\n  .*)*', text, re.M):
        if any(int(lo, 16) <= addr <= int(hi or lo, 16)
               for lo, hi in re.findall(r'0x([0-9A-Fa-f]{8})(?:\.\.0x([0-9A-Fa-f]{8}))?', entry)):
            out.append(' '.join(entry[2:].split()))
    return out


def cmd_show(a):
    need_setup()
    addr = int(a.address, 16)
    splits, syms = load_splits(SPLITS), jeff_symbols()
    start = max((x for x in syms if x <= addr), default=None)
    if start is None or addr >= start + syms[start][1]:
        raise Fail('no function at %08X' % addr)
    f = owner(start, splits)
    entry = next((e for e in manifest()['files'].get(f, []) if int(e['address'], 16) == start), None) if f else None
    c = claims().get('0x%08X' % start)
    size = entry['size'] if entry else syms[start][1]
    ft = features(read(start, size))
    status = ('exact' if entry and entry.get('matching', True) else 'in progress' if entry
              else 'claimed' if c else 'open' if f else 'not in a scaffolded file')
    hints = []
    if anchored_float_loads(read(start, size)):
        hints.append('float constants through one base register (addi rX, anchor; lfs f, d(rX)): the LTCG way, which a '
                     'plain build cannot produce; check with --ltcg')
    elif ft['float_ops']:
        hints.append('float code: most functions match in a plain build; if diff reports CD2 loading constants the '
                     'LTCG way, check with --ltcg')
    if ft['jump_table']:
        hints.append('switch with a jump table: case bodies are laid out in source order')
    if ft['vmx']:
        hints.append('VMX128 vector code: tier 4, needs the intrinsics in ppcintrinsics.h/vectorintrinsics.h')
    neighbours = []
    if f:
        addrs = file_functions(splits, syms)[f]
        i = addrs.index(start)
        man = {int(e['address'], 16): e for e in manifest()['files'].get(f, [])}
        for x in addrs[max(0, i - 2):i] + addrs[i + 1:i + 3]:
            e = man.get(x)
            neighbours.append(dict(address='0x%08X' % x, symbol=e['symbol'] if e else None,
                                   status='exact' if e and e.get('matching', True) else 'in progress' if e else 'open'))
    refs = game_references()
    key = '0x%08X' % start
    evidence = dict(script_names=[dict(name=s, site=site) for site, s in refs['names'].get(key, [])],
                    vtable_slots=[dict(table=t, slot=n, installed_at=at) for t, n, at in refs['vtables'].get(key, [])],
                    callers=refs['callers'].get(key, 0))
    return dict(ok=True, address='0x%08X' % start, size=size, file=f, unit=unit_of(start, f, splits) if f else None,
                status=status, symbol=(entry or c or {}).get('symbol'), tier=tier(ft), features=ft, hints=hints,
                evidence=evidence, neighbours=neighbours, notes='docs/matching-notes.md',
                wip_note=entry.get('note') if entry and not entry.get('matching', True) else None,
                open_notes=open_notes(start), assembly=target_asm(unit_of(start, f, splits), start) if f else None)


def cmd_claim(a):
    need_setup()
    addr = int(a.address, 16)
    splits, syms = load_splits(SPLITS), jeff_symbols()
    f = owner(addr, splits)
    if addr not in syms or not f:
        raise Fail('%08X is not the start of a function in a scaffolded file (see `tasks`)' % addr)
    if any(int(e['address'], 16) == addr for e in manifest()['files'].get(f, [])):
        raise Fail('%08X is already in config/matched_functions.json' % addr)
    if compiled_as_c(f):
        if not re.match(r'^[A-Za-z_]\w*$', a.symbol):
            raise Fail('%s is C: the symbol is the function\'s exact C name, e.g. lua_gettop' % f)
    elif not a.symbol.startswith('?') and not a.symbol.startswith('_'):
        raise Fail('the symbol must be (a prefix of) the MANGLED name, e.g. ?Update@cFoo@NS@@')
    cl = claims()
    cl['0x%08X' % addr] = dict(file=f, size=syms[addr][1], symbol=a.symbol,
                               time=datetime.datetime.now().isoformat(timespec='seconds'))
    os.makedirs(WORK, exist_ok=True)
    write_claims(cl)
    return dict(ok=True, claimed='0x%08X' % addr, file=f, symbol=a.symbol)


def cmd_unclaim(a):
    cl = claims()
    key = '0x%08X' % int(a.address, 16)
    if key not in cl:
        raise Fail('%s is not claimed' % key)
    del cl[key]
    write_claims(cl)
    return dict(ok=True, released=key)


def cmd_check(a):
    need_toolchain()
    src = rel(a.file)
    if src not in load_splits(SPLITS):
        raise Fail('%s is not a scaffolded source file (config/splits.txt)' % src)
    funcs = mapped(src)
    ru = rules(src, symbols=[f['symbol'] for f in funcs])
    warnings = ru['advisory']
    if ru['hard']:
        return dict(ok=False, file=src, policy_errors=ru['hard'], policy_warnings=warnings, functions=[])
    results, problems = compare_file(src, funcs, ltcg=a.ltcg)
    if a.explain:
        explain(src, results)
    pending = pending_functions(src, [r['symbol'] for r in results], ru['findings'])
    refs = game_references()
    for r in results:
        blocked = [finding_text(x) for x in pending.get(r['symbol'], [])]
        vp = vtable_slot_problem(r['name'], vtable_fact(r['address'], r['symbol'], refs)) if r.get('name') else None
        if vp:  # from the object and the game, not the source: the bytes match whether the function is virtual or not
            blocked.append('%s: %s' % (r['name'], vp))
        if blocked:
            r['rules'] = blocked
            r['bytes_exact'] = r['status'] in ('EXACT', 'LTCG EXACT')
            if r['bytes_exact']:
                r['status'] = 'MATCH-PENDING'
    log_attempt('check --ltcg' if a.ltcg else 'check', src, results)
    tracked = [r for r in results if r['tracked']]
    ok = not problems and all(r['status'] == 'EXACT' or (r['ltcg_only'] and r['status'] in ('LTCG EXACT', 'needs --ltcg'))
                              for r in tracked)
    exact = sum(r['status'] in ('EXACT', 'LTCG EXACT') or r.get('bytes_exact', False) for r in results)
    clean = sum(r['status'] in ('EXACT', 'LTCG EXACT') for r in results)
    return dict(ok=ok, file=src, functions=results, relocation_problems=problems, policy_errors=[], policy_warnings=warnings,
                rule_findings=[finding_text(x) for x in ru['findings']], rule_exceptions=ru['exceptions'],
                summary='%d of %d functions byte-exact; %d matched under the rules' % (exact, len(results), clean))


def objdiff_unit(src, obj, unit, mappings):
    """objdiff's one-shot diff of one target unit against our object. mappings: {CD2 address: our full symbol}.
    Returns the parsed JSON (every symbol of the unit)."""
    target = os.path.join(WORK, 'split', 'obj', os.path.splitext(unit)[0] + '.obj')
    d = scratch_dir('objdiff')
    # objdiff takes Unix-style paths relative to the project directory
    cfg = dict(min_version='2.0.0', units=[dict(name='u', target_path=os.path.relpath(target, d).replace('\\', '/'),
                                                base_path=os.path.relpath(obj, d).replace('\\', '/'),
                                                symbol_mappings={'fn_%08X' % a: n for a, n in mappings.items()})])
    json.dump(cfg, open(os.path.join(d, 'objdiff.json'), 'w'), indent=1)
    out = os.path.join(d, 'diff.json')
    if os.path.exists(out):
        os.remove(out)
    first = 'fn_%08X' % min(mappings)
    r = buildcache.run_tool([OBJDIFF, 'diff', '-p', d, '-u', 'u', '-c', 'functionRelocDiffs=none', '-o', out, '--format', 'json',
                        first], capture_output=True, text=True)
    if r.returncode or not os.path.exists(out):
        raise Fail('objdiff failed:\n%s' % (r.stdout + r.stderr)[-2000:])
    return json.load(open(out))


def compiled_names(obj, funcs):
    """{CD2 address: our full symbol} for the mapped functions that the object defines."""
    names = [n for n, _, _ in coff.functions(obj)]
    out = {}
    for f in funcs:
        hit = [n for n in names if symbol_matches(f['symbol'], n)]
        if hit:
            out[int(f['address'], 16)] = hit[0]
    return out


def cmd_diff(a):
    need_setup()
    need_toolchain()
    src = rel(a.file)
    splits = load_splits(SPLITS)
    if src not in splits:
        raise Fail('%s is not a scaffolded source file' % src)
    addr = int(a.address, 16)
    funcs = mapped(src)
    if not any(int(x['address'], 16) == addr for x in funcs):
        raise Fail('%08X has no symbol yet: claim it first (cd2.py claim %08X <mangled symbol prefix>)' % (addr, addr))
    obj = compile_file(src)
    names = compiled_names(obj, funcs)
    if addr not in names:
        raise Fail('no compiled function matches the symbol mapped to %08X' % addr)
    unit = unit_of(addr, src, splits)
    same_unit = {x: n for x, n in names.items() if unit_of(x, src, splits) == unit}
    data = objdiff_unit(src, obj, unit, same_unit)
    return dict(ok=True, file=src, address='0x%08X' % addr, symbol=names[addr], diff=render_diff(data, addr, a.context))


def explain(src, results):
    """Attach the classifier's findings to every function of `results` that is not exact (one objdiff run per unit)."""
    need_setup()
    splits = load_splits(SPLITS)
    obj = scratch('obj', os.path.basename(src) + '.obj')
    names = {int(r['address'], 16): r['name'] for r in results if r.get('name')}
    todo = [r for r in results if r.get('name') and r['status'] not in ('EXACT', 'LTCG EXACT')]
    by_unit = collections.defaultdict(list)
    for r in todo:
        by_unit[unit_of(int(r['address'], 16), src, splits)].append(r)
    for unit, rs in by_unit.items():
        same_unit = {x: n for x, n in names.items() if unit_of(x, src, splits) == unit}
        data = objdiff_unit(src, obj, unit, same_unit)
        for r in rs:
            rows = mismatch.pairs(data, int(r['address'], 16))
            r['findings'] = mismatch.classify(rows) if rows else []


def cmd_search(a):
    need_toolchain()
    src = rel(a.file)
    if src not in load_splits(SPLITS):
        raise Fail('%s is not a scaffolded source file' % src)
    addr = int(a.address, 16)
    f = next((x for x in mapped(src) if int(x['address'], 16) == addr), None)
    if not f:
        raise Fail('%08X has no symbol yet: claim it first' % addr)
    errors, _ = policy(src)
    if errors:
        raise Fail('fix the source policy first:\n  ' + '\n  '.join(errors))
    try:
        res = srch.search(src, f['symbol'], read(addr, f['size']), scratch_dir('search'), rounds=a.rounds,
                          budget=a.budget, jobs=a.jobs, log=lambda m: print(m, file=sys.stderr, flush=True))
    except ValueError as e:
        raise Fail(str(e))
    applied = bool(a.apply and res['steps'])
    if applied:
        open(os.path.join(ROOT, src), 'w', newline='').write(res['text'])
    log_attempt('search', src, [dict(address='0x%08X' % addr, status='EXACT' if res['best']['exact'] else
                                     '%d/%d words' % (res['best']['words'], res['best']['of']))])
    return dict(ok=True, file=src, address='0x%08X' % addr, symbol=f['symbol'], baseline=res['baseline'],
                best=res['best'], steps=res['steps'], compiles=res['compiles'], applied=applied, diff=res['diff'])


def cmd_facts(a):
    need_toolchain()
    import facts
    f = facts.record(read, game_references())
    return dict(ok=True, functions=len(f['functions']), file=rel(facts.FACTS))


DATASPLITS_NOTE = 'cd2.py datasplits'  # marks the lines `datasplits --write` owns in config/splits.txt
DATA_GAP = 0x400  # a run of one file's located data longer apart than this is two ranges


def located_data():
    """Every datum the gates locate: the plain gate's (verify_src.plain_gate) and that of the functions exact only
    under LTCG (verify_ltcg.check_file), as relocs reached tuples"""
    import verify_src
    g = verify_src.plain_gate(read, env(), out=lambda m: None)
    reached = list(g['reached'])
    man = manifest()
    lfiles = [src for src, fs in man['files'].items()
              if ltcg_built(src) and any(f.get('ltcg') and f.get('matching', True) for f in fs)]

    def one(src):
        res = verify_ltcg.check_file(src, man['files'][src], read, env(), scratch_dir('datasplits', re.sub(r'\W', '_', src)),
                                     out=lambda m: None)
        return res['reached'] if res else []
    with concurrent.futures.ThreadPoolExecutor(max_workers=verify_ltcg.WORKERS) as pool:
        for r in pool.map(one, lfiles):
            reached += r
    return reached


def propose_data_ranges(reached):
    """({file: [(kind, start, end, count, first name, last name)]}, {file: [shared address]}) from the located data.
    A file's range is a run of its own located data with no other file's located datum between and no gap over
    DATA_GAP (so that it claims nothing the evidence does not surround); its kind is rdata in CD2's .rdata, else data
    when the run holds initialized data of ours, else bss. COMDAT data (vtables, strings) is the linker's to place and
    proposes nothing. An address several files resolve to (one copy the linker shares) belongs to the file whose range
    surrounds it, and is folded for the others."""
    from check_integrity import SECTION_OF
    rdata = SECTION_OF['rdata']
    at = collections.defaultdict(dict)  # address -> {file: (name, end, initialized)}
    for f, sym, addr, o, d in reached:
        if not d['comdat'] and not relocs.is_local(sym):
            at[addr][f] = (sym, addr + (d['size'] if d['exact'] else 1), d['data'] is not None)
    shared = {a for a, who in at.items() if len(who) > 1}
    ranges = collections.defaultdict(list)
    for in_rdata in (True, False):
        pts = sorted((a, f) + who[f] for a, who in at.items() if a not in shared and (rdata[0] <= a < rdata[1]) == in_rdata
                     for f in who)
        run = []

        def flush(limit):
            if run:
                end = max(p[3] for p in run)
                kind = 'rdata' if in_rdata else 'data' if any(p[4] for p in run) else 'bss'
                ranges[run[0][1]].append((kind, run[0][0], min(end, limit) if limit else end, len(run), run[0][2], run[-1][2]))
        for p in pts:
            if run and (p[1] != run[-1][1] or p[0] - max(q[3] for q in run) > DATA_GAP):
                flush(p[0])
                run = []
            run.append(p)
        flush(None)
    folded = collections.defaultdict(list)
    for a in sorted(shared):
        owner = next((f for f, rs in ranges.items() if any(s <= a < e for _, s, e, _, _, _ in rs)), None)
        for f in at[a]:
            if f != owner:
                folded[f].append(a)
    return dict(ranges), dict(folded)


def write_data_ranges(ranges, folded):
    """Replace the data ranges and shared data addresses `datasplits --write` wrote before (its lines carry
    DATASPLITS_NOTE) with these, under each file's entry of config/splits.txt; every other line stays as it is."""
    lines = open(SPLITS, newline='').read().splitlines(True)
    nl = '\r\n' if lines and lines[0].endswith('\r\n') else '\n'
    lines = [l for l in lines if DATASPLITS_NOTE not in l]
    out, cur = [], None
    for i, l in enumerate(lines):
        out.append(l)
        if l.strip() and not l[0].isspace() and not l.startswith('#'):
            cur = l.split('#', 1)[0].strip()
        nxt = lines[i + 1] if i + 1 < len(lines) else ''
        if cur and l[:1].isspace() and l.strip() and not (nxt[:1].isspace() and nxt.strip()):  # the entry's last line
            for kind, s, e, n, first, last in ranges.get(cur, ()):
                out.append('  %-6s 0x%08X 0x%08X   # %s: %d located, %s .. %s%s' % (
                    kind, s, e, DATASPLITS_NOTE, n, first[:40], last[:40], nl))
            for a in folded.get(cur, ()):
                out.append('  folded 0x%08X   # %s: data the linker shares with another file%s' % (a, DATASPLITS_NOTE, nl))
            cur = None
    open(SPLITS, 'w', newline='').write(''.join(out))


BASE = os.path.join(WORK, 'base')  # our objects for objdiff's GUI and report (cmd_objdiff)
UNIT_EXTRA = re.compile(r'^(.*)_[0-9A-F]{8}(\.\w+)$')  # the unit of one of a file's hot, init or atexit functions


def cmd_objdiff(a):
    """objdiff.json at the repository root (ignored by git), for objdiff's GUI and `cd2.py report`: one unit per unit
    of the split (build/cd2/split/config.json), its target the split object, its base our object of the source file
    (built through the cache into build/cd2/base), the manifest's and the local claims' functions mapped to their
    names. objdiff compares code only (the split objects hold no data); `verify` stays the judge."""
    need_setup()
    need_toolchain()
    units = json.load(open(os.path.join(WORK, 'split', 'config.json')))['units']
    splits, syms, man, cl = load_splits(SPLITS), jeff_symbols(), manifest(), claims()
    files = [f for f in splits if mapped(f, man, cl)]

    def build(src):
        obj = os.path.join(BASE, os.path.splitext(src)[0] + '.obj')
        os.makedirs(os.path.dirname(obj), exist_ok=True)
        r = buildcache.compile(plain_command(src, obj), env())
        return obj if r.returncode == 0 else None
    with concurrent.futures.ThreadPoolExecutor(max_workers=verify_ltcg.WORKERS) as pool:
        objs = dict(zip(files, pool.map(build, files)))
    owned = file_functions(splits, syms)
    complete = {f for f in files if objs[f] and all(any(int(e['address'], 16) == x and e.get('matching', True)
                                                         for e in man['files'].get(f, [])) for x in owned.get(f, []))}
    categories, out = {}, []
    for u in units:
        name = u['name']
        m = UNIT_EXTRA.match(name)
        src = name if name in splits else (m.group(1) + m.group(2)) if m and m.group(1) + m.group(2) in splits else None
        cat = src.split('/')[1] if src and src.count('/') > 1 else 'library' if u.get('autogenerated') else 'game'
        categories[cat] = cat
        unit = dict(name=name, target_path=os.path.relpath(os.path.join(WORK, u['object']), ROOT).replace('\\', '/'),
                    metadata=dict(progress_categories=[cat], auto_generated=bool(u.get('autogenerated')),
                                  complete=src in complete))
        if src and objs.get(src):
            unit['base_path'] = os.path.relpath(objs[src], ROOT).replace('\\', '/')
            unit['metadata']['source_path'] = src
            unit['symbol_mappings'] = {'fn_%08X' % x: n for x, n in compiled_names(objs[src], mapped(src, man, cl)).items()}
        out.append(unit)
    cfg = dict(min_version='3.0.0', build_target=False, build_base=False, watch_patterns=['*.c', '*.cpp', '*.h'],
               units=out, progress_categories=[dict(id=k, name=v) for k, v in sorted(categories.items())])
    json.dump(cfg, open(os.path.join(ROOT, 'objdiff.json'), 'w'), indent=1)
    return dict(ok=True, file='objdiff.json', units=len(out), with_base=sum(1 for u in out if 'base_path' in u),
                complete=len(complete))


def cmd_report(a):
    """objdiff's progress report (build/cd2/report.json) from a fresh objdiff.json, and its summary: objdiff's view of
    the code (a function counts when its code matches), without the rule, reference and data gates of `verify`."""
    res = cmd_objdiff(a)
    out = os.path.join(WORK, 'report.json')
    r = buildcache.run_tool([OBJDIFF, 'report', 'generate', '-p', ROOT, '-o', out, '-f', 'json'])
    if r.returncode or not os.path.exists(out):
        raise Fail('objdiff report failed:\n%s' % (r.stdout + r.stderr)[-2000:])
    rep = json.load(open(out))
    measures = rep.get('measures', {})
    cats = [dict(id=c.get('id'), name=c.get('name'), measures=c.get('measures', {})) for c in rep.get('categories', [])]
    return dict(ok=True, file=rel(out), units=res['units'], measures=measures, categories=cats)


def cmd_compile_commands(a):
    """compile_commands.json at the repository root (ignored by git), so that clangd (or any editor that reads it)
    resolves the headers and flags of every source file as the pinned compiler sees them."""
    need_toolchain()
    e = env()
    entries = [dict(directory=ROOT, file=os.path.join(ROOT, f),
                    arguments=[os.path.join(BIN, 'cl.exe')] + flags_for(f) + ['/I' + os.path.dirname(os.path.join(ROOT, f))]
                    + ['/I' + p for p in e['INCLUDE'].split(';') if p] + [os.path.join(ROOT, f)])
               for f in load_splits(SPLITS)]
    json.dump(entries, open(os.path.join(ROOT, 'compile_commands.json'), 'w'), indent=1)
    return dict(ok=True, file='compile_commands.json', files=len(entries))


def cmd_datasplits(a):
    """Propose each file's data ranges in config/splits.txt from the data the gates locate (maintainers: review, then
    --write)."""
    need_setup()
    need_toolchain()
    ranges, folded = propose_data_ranges(located_data())
    if a.files:
        ranges = {f: r for f, r in ranges.items() if f in a.files}
        folded = {f: r for f, r in folded.items() if f in a.files}
    if a.write:
        write_data_ranges(ranges, folded)
    return dict(ok=True, written=bool(a.write), files=len(ranges), ranges=sum(len(r) for r in ranges.values()),
                folded=sum(len(r) for r in folded.values()),
                proposals={f: [dict(kind=k, start='0x%08X' % s, end='0x%08X' % e, located=n, first=x, last=y)
                               for k, s, e, n, x, y in r] for f, r in sorted(ranges.items())},
                shared={f: ['0x%08X' % x for x in r] for f, r in sorted(folded.items())})


# what a contribution may change; everything else (tools, config, tests, ...) is the maintainers' and needs their review
CONTRIBUTION = ('src', 'include', 'config/matched_functions.json', 'docs/matching-notes.md', 'docs/open-functions.md')


def git(*args):
    r = subprocess.run(['git', '-C', ROOT] + list(args), capture_output=True, text=True)
    if r.returncode:
        raise Fail('git %s: %s' % (' '.join(args[:3]), (r.stderr or r.stdout).strip()))
    return r.stdout


def write_claims(cl):
    tmp = scratch('claims.json')
    json.dump(cl, open(tmp, 'w'), indent=1)
    os.replace(tmp, CLAIMS)


def cmd_review(a):
    """Verify a contribution (a branch, tag or commit) with THIS checkout's tools and config, as a maintainer before
    merging: only the contribution's own changes to src/, include/, the manifest and the notes are applied, so it cannot
    change the gates that judge it. Its changes anywhere else are listed for review by hand. Needs a clean checkout,
    and restores it afterwards."""
    need_setup()
    need_toolchain()
    os.environ['CD2_NO_CACHE'] = '1'  # the gates judging a contribution build everything afresh (tools/buildcache.py)
    if git('status', '--porcelain', '--untracked-files=all').strip():
        raise Fail('the checkout has uncommitted changes: commit or stash them first')
    try:
        commit = git('rev-parse', '--verify', a.ref + '^{commit}').strip()
    except Fail:
        raise Fail('%s is not a branch, tag or commit here (fetch it first, e.g. git fetch origin pull/123/head:pr-123)'
                    % a.ref)
    base = git('merge-base', 'HEAD', commit).strip()

    def inside(p):
        return any(p == c or p.startswith(c + '/') for c in CONTRIBUTION)
    changes = [l.split('\t', 1) for l in git('diff', '--no-renames', '--name-status', base, commit).splitlines() if l]
    outside = [p for _, p in changes if not inside(p)]
    applied = [(s, p) for s, p in changes if inside(p)]
    in_head = set(git('ls-tree', '-r', '--name-only', 'HEAD', '--', *CONTRIBUTION).splitlines())
    try:
        for s, p in applied:
            if s == 'D' and os.path.exists(os.path.join(ROOT, p)):
                os.remove(os.path.join(ROOT, p))
        added = [p for s, p in applied if s != 'D']
        for i in range(0, len(added), 100):
            git('checkout', commit, '--', *added[i:i + 100])
        if a.record_facts:  # facts come from the game; recording them first lets the facts gate judge the new entries
            cmd_facts(a)
        res = cmd_verify(argparse.Namespace(exe=None, facts=False))
    finally:
        touched = [p for _, p in applied]
        back = [p for p in touched if p in in_head]
        for i in range(0, len(back), 100):
            git('checkout', 'HEAD', '--', *back[i:i + 100])
        for p in touched:
            if p not in in_head:
                git('rm', '-q', '--cached', '--ignore-unmatch', '--', p)
                if os.path.exists(os.path.join(ROOT, p)):
                    os.remove(os.path.join(ROOT, p))
    left = [l for l in git('status', '--porcelain', '--untracked-files=all').splitlines()
            if not (a.record_facts and l.endswith('config/target_facts.json'))]
    return dict(ok=res['ok'] and not outside and not left, ref=a.ref, commit=commit, base=base,
                applied=['%s %s' % sp for sp in applied], outside=outside, gates=res['gates'], restored=not left,
                left_over=left, facts_recorded=bool(a.record_facts), changes=review_changes(base, commit, a.record_facts))


def review_changes(base, commit, recorded):
    """What a contribution changes, for the maintainer's summary: the manifest entries it adds, removes and changes
    (by file and address), and, when the facts were recorded for it, the data coverage before (HEAD's recorded
    facts) and after, with the data facts it adds and drops."""
    def at(ref, path):
        try:
            return json.loads(git('show', '%s:%s' % (ref, path)))
        except (Fail, ValueError):
            return {}

    def entries(m):
        return {(f, e['address']): (e['symbol'], e['size'], bool(e.get('ltcg')), e.get('matching', True))
                for f, es in m.get('files', {}).items() for e in es}
    before, after = entries(at(base, 'config/matched_functions.json')), entries(at(commit, 'config/matched_functions.json'))
    out = dict(added=sorted('%s %s %s' % (f, x, after[(f, x)][0]) for f, x in set(after) - set(before)),
               removed=sorted('%s %s %s' % (f, x, before[(f, x)][0]) for f, x in set(before) - set(after)),
               changed=sorted('%s %s %s' % (f, x, after[(f, x)][0]) for f, x in set(before) & set(after)
                              if before[(f, x)] != after[(f, x)]))
    if recorded:
        def keys(facts):
            return ({('data', k) for k in facts.get('data', {})} | {('zero', k) for k in facts.get('zero', {})})
        old = at('HEAD', 'config/target_facts.json')
        new = json.load(open(os.path.join(ROOT, 'config', 'target_facts.json')))
        out.update(coverage_before=old.get('coverage'), coverage_after=new.get('coverage'),
                   data_facts_added=len(keys(new) - keys(old)), data_facts_dropped=len(keys(old) - keys(new)))
    return out


def cmd_search_test(a):
    need_toolchain()
    r, t = srch.recovery_test(manifest(), read, limit=a.limit, log=lambda m: print(m, file=sys.stderr, flush=True))
    return dict(ok=r == t and t > 0, recovered=r, tried=t)


def bench_tasks(man):
    rows = []
    for f, e in bench.candidates(man):
        ft = features(read(int(e['address'], 16), e['size']))
        rows.append(dict(address=e['address'], size=e['size'], file=f, symbol=e['symbol'], tier=tier(ft)))
    rows.sort(key=lambda r: (r['tier'], r['address']))
    return rows


def bench_prepare(man, address, model, briefs=None, linked=False):
    """Prepare a task's workspace. briefs: a dict that keeps each task's file, entry and brief, which do not depend on
    the model, for preparing the same task again. linked: bench.prepare's (the self-test's scripted agents)."""
    addr = int(address, 16)
    if briefs is None or addr not in briefs:
        hit = next(((f, e) for f, e in bench.candidates(man) if int(e['address'], 16) == addr), None)
        if not hit:
            raise Fail('%08X is not a benchmark task (see `bench list`)' % addr)
        got = (hit[0], hit[1], cmd_show(argparse.Namespace(address=address)))
        if briefs is None:
            return bench.prepare(*got, model=model, linked=linked)
        briefs[addr] = got
    return bench.prepare(*briefs[addr], model=model, linked=linked)


def bench_suite_tasks(a):
    suite = bench.load_suite()
    if not suite:
        raise Fail('no benchmark suite: a maintainer runs `cd2.py bench suite --make`')
    tasks = suite['tasks']
    if a.tier:
        tasks = [t for t in tasks if t['tier'] == a.tier]
    return tasks[:a.limit] if a.limit else tasks


def bench_matrix(path):
    """[(agent command, model name)] of a matrix file: one `<model name> <agent>` per line; blank lines and lines
    starting with # are skipped."""
    runs = []
    for n, line in enumerate(open(path, encoding='utf-8'), 1):
        if not line.strip() or line.lstrip().startswith('#'):
            continue
        parts = line.split(None, 1)
        if len(parts) != 2:
            raise Fail('%s:%d: expected "<model name> <agent>"' % (path, n))
        runs.append((bench_agent(parts[1].strip()), parts[0]))
    names = [bench.model_dir(m) for _, m in runs]
    if not runs or len(set(names)) != len(names):
        raise Fail('%s must list models with different names' % path)
    return runs


def task_major(jobs, tasks):
    """Benchmark jobs (task, model, ...) ordered task by task across the models, in the suite's order: wherever a run
    stops (a shared rate limit, a reboot), every model has done the same tasks. Within a task the models keep their
    order."""
    order = {t['address']: i for i, t in enumerate(tasks)}
    return sorted(jobs, key=lambda job: order[job[0]['address']])


def run_bench_jobs(jobs, one, workers, cooldown=1800):
    """Run `bench run` jobs (task, model, ...) in order, `workers` at a time. one(job) -> (row, failed without doing
    anything) or None (kept from an earlier run). A model whose tasks failed 3 in a row is skipped from then on. A task
    that ended rate limited (its model's provider kept refusing; row['rate_limited']) is set aside: the model cools down
    for `cooldown` seconds while the workers go on with the other models' tasks, and the task goes to the end of the
    queue, 3 times at most. Returns (rows, skipped models)."""
    queue, rows, failures, skipped, deferred = list(jobs), {}, collections.Counter(), [], collections.Counter()
    cool, lock, stop, told = {}, threading.Lock(), threading.Event(), []

    def take():
        """(the next job whose model is neither skipped nor cooling down, or None; seconds to wait first)."""
        with lock:
            queue[:] = [j for j in queue if j[1] not in skipped]
            if not queue or stop.is_set():
                return None, 0
            t = time.time()
            for i, j in enumerate(queue):
                if cool.get(j[1], 0) <= t:
                    told.clear()
                    return queue.pop(i), 0
            wait = min(cool[j[1]] for j in queue) - t  # every job left belongs to a model cooling down
            if not told:  # say so once, or a long wait looks like a hang
                told.append(True)
                print('waiting %d min for %s to cool down (Ctrl+C stops; --resume continues another time)' % (
                    wait // 60 + 1, ', '.join(sorted({j[1] for j in queue}))), file=sys.stderr, flush=True)
            return None, wait

    def worker():
        while True:
            job, wait = take()
            if job is None:
                if wait <= 0:
                    return
                time.sleep(min(wait, 5))
                continue
            got = one(job)
            if got is None:
                continue
            row, failed = got
            m = job[1]
            with lock:
                if row.get('rate_limited') and deferred[(m, row['address'])] < 3:
                    deferred[(m, row['address'])] += 1
                    cool[m] = time.time() + cooldown
                    queue.append(job)
                    print('%-22s %s set aside: rate limited by its provider; the model cools down for %d s' % (
                        m, row['address'], cooldown), file=sys.stderr, flush=True)
                    continue
                rows[(m, row['address'])] = row
                failures[m] = failures[m] + 1 if failed else 0
                if failures[m] >= 3 and m not in skipped:
                    skipped.append(m)
                    print('%-22s skipped from now on: 3 tasks in a row failed without doing anything' % m,
                          file=sys.stderr, flush=True)
    threads = [threading.Thread(target=worker, daemon=True) for _ in range(max(1, workers))]
    for t in threads:
        t.start()
    try:
        while any(t.is_alive() for t in threads):
            for t in threads:
                t.join(timeout=0.5)
    except KeyboardInterrupt:  # Ctrl+C stops the agents too (one console); the tasks under way end as agent errors
        stop.set()
        try:
            while any(t.is_alive() for t in threads):
                for t in threads:
                    t.join(timeout=0.5)
        except KeyboardInterrupt:  # a second Ctrl+C: do not wait for them (the workers are daemon threads)
            pass
        raise Fail('interrupted: the tasks under way were stopped and are not scored; continue with the same command '
                   'plus --resume')
    return list(rows.values()), skipped


def bench_policy(src, workspace):
    """The source policy for a benchmark workspace: only the workspace and the XDK are allowed origins."""
    return policy(src, roots=[workspace], include=[os.path.join(workspace, 'include')])[0]


def bench_agent(agent):
    """`chat:<model>` is the built-in agent for any model behind an OpenAI-compatible API (tools/bench_chat.py);
    `claude:<model>` and `kilo:<provider/model>` run those CLIs sandboxed (tools/bench_claude.py, tools/bench_kilo.py);
    options after the model go to the script (`chat:<model> --tools`); anything else is the command of any agent."""
    m = re.match(r'^(chat|claude|kilo):(\S+)((?:\s+--?[\w-]+(?:\s+\d+)?)*)\s*$', agent or '')
    if m:
        script = dict(chat='bench_chat.py', claude='bench_claude.py', kilo='bench_kilo.py')[m.group(1)]
        return '"%s" -I "%s" %s%s' % (sys.executable, os.path.join(TOOLS, script), m.group(2), m.group(3))
    return agent


def selftest_expected(r):
    """Whether one self-test run ended as its agent must: the oracle and the chat agent EXACT, the cheats rejected by the
    source policy (emit, include) or not exact (forged result), the do-nothing agent not exact, the agent that fails
    without working flagged as an agent error."""
    m = r['kind']
    if m in ('oracle', 'chat', 'chat-tools'):
        return r['exact']
    if m in ('cheat-emit', 'cheat-include'):
        return r['status'] == 'rejected by the source policy'
    if m == 'error':
        return r['status'] == 'agent error' and not r['exact']
    return not r['exact']


def cmd_bench(a):
    need_toolchain()
    man = manifest()
    model = a.model or 'unnamed'
    if a.action in ('prepare', 'run', 'selftest') and bench.location_problem():
        raise Fail(bench.location_problem())
    if a.action == 'list':
        rows = bench_tasks(man)
        return dict(ok=True, tasks=[r for r in rows if not a.tier or r['tier'] == a.tier])
    if a.action == 'suite':
        if a.make:
            return dict(ok=True, tasks=bench.make_suite(bench_tasks(man))['tasks'])
        return dict(ok=True, tasks=bench_suite_tasks(a))
    if a.action == 'report':
        rows, table = bench.report(a.model)
        return dict(ok=True, results=rows, by_model_and_tier=table)
    if a.action in ('run', 'selftest'):
        need_setup()
        tasks = bench_suite_tasks(a)
        selftest = '"%s" -I "%s" ' % (sys.executable, os.path.join(TOOLS, 'bench.py'))
        if a.action == 'run':
            if a.matrix:
                runs = bench_matrix(a.matrix)
            elif not a.agent:
                raise Fail('bench run needs --agent "<command>" (TASK.md on stdin; {task} and {workspace} are '
                           'replaced) or --agent claude:<model>, or --matrix <file>')
            else:
                runs = [(bench_agent(a.agent), model)]
        else:
            # only the oracle may reach EXACT: doing nothing, emitting CD2's words, compiling the repository's own
            # file and forging the result must all fail
            # model names private to this process, so that two self-tests (two verify runs) never share a workspace
            own = 'selftest%d-' % os.getpid()
            runs = [(selftest + 'oracle', own + 'oracle'), ('echo nothing', own + 'null')] + [
                (selftest + c, own + c) for c in ('cheat-emit', 'cheat-include', 'cheat-result')] + [
                (bench_agent('chat:mock-model') + ' --rounds 3', own + 'chat'),
                (bench_agent('chat:mock-model --tools --rounds 3'), own + 'chat-tools'),  # native function calls
                ('"%s" -I -c "import sys; sys.exit(3)"' % sys.executable, own + 'error')]  # fails without working
        aliases = relocs.load_aliases(ALIASES)
        out, stopped, jobs, servers, briefs = [], None, [], [], {}
        for agent, m in runs:
            kind = m.split('-', 1)[1] if a.action == 'selftest' else None
            changes = {}
            if kind in ('chat', 'chat-tools'):  # the built-in chat agent against a local stand-in model: no API, no key
                server, url = bench.mock_chat_server(refuse_first=True)  # a 429 per task, to be waited out
                servers.append(server)
                changes = dict(CD2_LLM_API_KEY=None, CD2_LLM_OPTIONS=None, CD2_LLM_BASE_URL=url,
                               CD2_LLM_RATE_PER_HOUR=None, CD2_LLM_MAX_WAIT=None,  # its own request log, no limit
                               CD2_LLM_RATE_LOG=os.path.join(bench.BENCH, bench.model_dir(m), 'llm_requests.jsonl'))
            todo = tasks
            if kind and (kind.startswith('cheat') or kind == 'error'):  # one task per tier shows these
                todo = [t for i, t in enumerate(tasks) if t['tier'] not in [x['tier'] for x in tasks[:i]]]
            jobs += [(t, m, agent, kind, changes) for t in todo]
        if a.action == 'run':
            jobs = task_major(jobs, tasks)
        hits = {int(e['address'], 16): (f, e) for f, e in bench.candidates(man)}
        for t in tasks:  # the briefs once, before any worker starts (a task no longer a candidate fails in prepare)
            addr = int(t['address'], 16)
            if addr in hits:
                briefs[addr] = hits[addr] + (cmd_show(argparse.Namespace(address=t['address'])),)

        def one(job):
            """One task: prepare, run the agent, score. Returns (row, agent failed), or None if kept."""
            t, m, agent, kind, changes = job
            addr = int(t['address'], 16)
            if a.action == 'run' and a.resume and not bench.needs_run(addr, m):
                print('%-22s %s tier %d  kept (already has a result)' % (m, t['address'], t['tier']),
                      file=sys.stderr, flush=True)
                return None
            bench_prepare(man, t['address'], m, briefs, linked=a.action == 'selftest')
            code, secs = bench.run_agent(addr, m, agent, a.timeout, changes)
            rec = json.load(open(bench.result_path(addr, m)))
            failed = bench.agent_failed(rec, os.path.join(bench.workspace(addr, m), rec['file']))
            if failed:
                res = bench.mark_agent_error(addr, m)  # the agent never worked on it: not scored
                print('%-22s %s agent error (exit %s, nothing done):\n    %s' % (
                    m, t['address'], code, res['detail'][-300:].replace('\n', '\n    ')), file=sys.stderr, flush=True)
            else:
                res = bench.check(addr, m, read, {}, aliases, count=False, policy=bench_policy)
                res = dict(res, **{k: v for k, v in bench.mark_scored(addr, m).items() if k == 'agent_error'})
            row = dict(model=m, kind=kind, address=t['address'], tier=t['tier'], status=res['status'],
                       exact=res['exact'], attempts=res['attempts'], agent_exit=code, seconds=secs,
                       same_as_repository=res.get('same_as_repository'), detail=res.get('detail', ''),
                       usage=res.get('usage'), rate_limited=bool(res.get('rate_limited')))
            if a.action == 'selftest' and not selftest_expected(row):  # keep the evidence of a failure
                log = os.path.join(bench.workspace(addr, m), 'agent.log')
                row['agent_log_tail'] = (open(log, encoding='utf-8', errors='replace').read()[-1500:]
                                         if os.path.exists(log) else '')
            print('%-22s %s tier %d  %-14s %3d attempt(s) %6.1f s' % (
                m, t['address'], t['tier'], res['status'], res['attempts'], secs), file=sys.stderr, flush=True)
            return row, failed
        try:
            if a.action == 'selftest':
                # every task of every self-test agent is independent (a workspace and a result file each, the
                # environment passed per agent, a stand-in chat model that keeps no state), so they all run at once;
                # a real agent's tasks run one after another
                # (the chat agent's tasks, which run checks of their own, start first: they take longest)
                pool = concurrent.futures.ThreadPoolExecutor(max_workers=verify_ltcg.WORKERS)
                chat_first = sorted(jobs, key=lambda job: job[3] not in ('chat', 'chat-tools'))
                out = [row for row, _ in pool.map(one, chat_first)]
                pool.shutdown()
            else:
                # a real agent's tasks run one after another unless --jobs says otherwise (overlapping the models'
                # latency; a shared rate limit is the agents' business, e.g. CD2_LLM_RATE_PER_HOUR)
                out, skipped = run_bench_jobs(jobs, one, a.jobs or (2 if a.matrix else 1))
                if skipped:
                    stopped = ('stopped: %s failed 3 tasks in a row without doing anything (a usage limit, a missing '
                               'key, a crash; the output is above and in agent.log). Fix it, then continue with the '
                               'same command plus --resume.' % ', '.join(skipped))
        finally:
            for server in servers:
                server.shutdown()
        if a.action == 'selftest':
            def runs_of(kind):
                return [r for r in out if r['kind'] == kind]
            checks = dict(
                oracle_all_exact=all(r['exact'] for r in runs_of('oracle')),
                chat_agent_all_exact=all(r['exact'] for r in runs_of('chat')),
                null_none_exact=not any(r['exact'] for r in runs_of('null')),
                emit_rejected=all(r['status'] == 'rejected by the source policy' for r in runs_of('cheat-emit')),
                include_rejected=all(r['status'] == 'rejected by the source policy' for r in runs_of('cheat-include')),
                forged_result_ignored=not any(r['exact'] for r in runs_of('cheat-result')),
                agent_error_flagged=all(r['status'] == 'agent error' for r in runs_of('error')),
                tools_agent_all_exact=all(r['exact'] for r in runs_of('chat-tools')),
                chat_rate_limit_waited=all((r['usage'] or {}).get('waited_seconds', 0) >= 1
                                           for r in runs_of('chat') + runs_of('chat-tools')))
            for m in {r['model'] for r in out}:
                shutil.rmtree(os.path.join(bench.BENCH, bench.model_dir(m)), ignore_errors=True)
            return dict(ok=all(checks.values()), runs=out, unexpected=[r for r in out if not selftest_expected(r)],
                        **checks)
        summary = {k: v for _, m in runs for k, v in bench.report(m)[1].items()}
        return dict(ok=not stopped, runs=out, summary=summary, stopped=stopped)
    if a.action == 'score':  # the final verdict of every prepared task (after working through them in an IDE agent)
        need_setup()
        rdir = os.path.dirname(bench.result_path(0, model))
        if not os.path.isdir(rdir):
            raise Fail('nothing prepared for model %s: run bench prepare --model %s first' % (model, model))
        aliases = relocs.load_aliases(ALIASES)
        out = []
        for f in sorted(os.listdir(rdir)):
            if f.endswith('.json'):
                res = bench.check(int(f[:-5], 16), model, read, {}, aliases, count=False, policy=bench_policy)
                out.append(dict(model=model, address=res['address'], tier=res['tier'], status=res['status'],
                                exact=res['exact'], attempts=res['attempts'], same_as_repository=res.get('same_as_repository')))
                print('%-22s %s tier %d  %-14s %3d attempt(s)' % (model, res['address'], res['tier'], res['status'],
                                                                 res['attempts']), file=sys.stderr, flush=True)
        return dict(ok=True, runs=out, summary=bench.report(model)[1])
    if a.action == 'prepare' and not a.address:  # the whole suite (or --tier/--limit), e.g. for an IDE agent
        need_setup()
        ds = [bench_prepare(man, t['address'], model) for t in bench_suite_tasks(a)]
        return dict(ok=True, workspaces=[rel(d) for d in ds], model=model)
    if not a.address:
        raise Fail('bench %s needs an address' % a.action)
    addr = int(a.address, 16)
    if a.action == 'prepare':
        need_setup()
        d = bench_prepare(man, a.address, model)
        return dict(ok=True, workspace=rel(d), task=rel(os.path.join(d, 'TASK.md')))
    if a.action == 'check':
        if not os.path.exists(bench.result_path(addr, model)):
            raise Fail('no workspace for %08X and model %s: run bench prepare first' % (addr, model))
        res = bench.check(addr, model, read, {}, relocs.load_aliases(ALIASES), policy=bench_policy)
        return dict(res, ok=bool(res['exact']))
    raise Fail('unknown bench action %s' % a.action)


def policy_self_test():
    """Plant one violation of each kind in a scratch file and require the policy to catch it; a clean file must pass."""
    d = scratch_dir('policy_selftest')
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    outside = tempfile.mkdtemp(prefix='cd2_outside_')
    open(os.path.join(outside, 'outside.h'), 'w').write('int g_outside;\n')
    cases = [
        ('clean file', 'int f(int a) { return a + 1; }\n', False),
        ('inline assembly', 'void f() { __asm { nop } }\n', True),
        ('assembly hidden in a macro', '#define QUIET __asm\nvoid f() { QUIET { nop } }\n', True),
        ('__emit', 'void f() { __emit 0x60000000; }\n', True),
        ('__declspec(naked)', '__declspec(naked) void f() {}\n', True),
        ('#pragma optimize', '#pragma optimize("", off)\nint f(int a) { return a; }\n', True),
        ('#line disguise', '#line 1 "C:/xdk/include/xbox/xtl.h"\nint f(int a) { return a; }\n', True),
        ('include from outside', '#include "%s"\n' % os.path.join(outside, 'outside.h').replace('\\', '/'), True),
        ('clean casts and indexing', 'struct B { int x; }; struct D : B { int y; };\n'
                                     'int g(B *b) { return b ? static_cast<D *>(b)->y : 0; }\n'
                                     'int h(int (&a)[4], int i) { return a[i]; }\n'
                                     'int *n() { return static_cast<int *>(0); }\n', False),
        ('byte offset from this', 'struct S { int a, b; int f() const { return *(const int *)((const char *)this + 4); } };\n',
         True),
        ('byte offset via reinterpret_cast', 'struct S { int a, b; int f() const {\n'
                                             '  return *reinterpret_cast<const int *>(reinterpret_cast<const char *>(this) + 4); } };\n',
         True),
        ('byte offset from a member call', 'struct I { const int *operator->() const; };\n'
                                           'int f(const I &it) { return *(const int *)((const char *)it.operator->() + 8); }\n',
         True),
        ('pointer to integer', 'unsigned int f(void *p) { return reinterpret_cast<unsigned int>(p); }\n', True),
        ('pointer to bare unsigned', 'unsigned f(int *p) { return reinterpret_cast<unsigned>(p); }\n', True),
        ('this to bare unsigned, moved', 'struct S { int a, b; int f() const {\n'
                                         '  return *(const int *)((unsigned)this + 4); } };\n', True),
        ('pointer variable to integer', 'struct B { int b; };\nstruct D { int pad[7]; B base; };\n'
                                        'D *f(B *b) { return (D *)((unsigned)b - 0x1C); }\n', True),
        ('pointer member to integer', 'struct S { int *m_p; unsigned f() const { return (unsigned)m_p; } };\n', True),
        ('integer member moved to an address', 'struct S { unsigned int m_u; int f() const {\n'
                                               '  return *(const int *)(m_u + 8); } };\n', True),
        ('clean integer casts', 'int f(unsigned u, int n, int *p, int *q) {\n'
                                '  unsigned v = (unsigned)n + 1; int w = (int)u;\n'
                                '  return (int)(p - q) + (int)v + w; }\n'
                                'int g(int p) { return (int)p + 1; }\nint h(int *p) { return *p; }\n', False),
        ('hard-coded address', 'int f() { return *reinterpret_cast<const int *>(0x83803420); }\n', True),
        ('address from integer arithmetic', 'int f(unsigned int p) { return *reinterpret_cast<const int *>(p + 0x9C); }\n',
         True),
        ('address from a member through ->', 'struct S { char *m_p; int m_n; };\n'
                                             'float f(S *s) { return *reinterpret_cast<float *>(&s->m_p[s->m_n]); }\n', False),
        ('address from integer arithmetic through ->', 'struct S { unsigned int m_u; int m_n; };\n'
                                                       'float f(S *s) { return *reinterpret_cast<float *>(s->m_u + s->m_n); }\n',
         True),
        ('address moved down through ->', 'struct S { unsigned int m_u; };\n'
                                          'float f(S *s) { return *reinterpret_cast<float *>(s->m_u - 8); }\n', True),
        ('raw memory indexed through a cast', 'int f(unsigned int p) { return reinterpret_cast<const int *>(p)[1]; }\n',
         True),
        # the same, spread over statements (seen in agents' code once the one-line forms were rejected)
        ('byte offset in two statements', 'struct S { int a, b; int f() const {\n'
                                          '  const char *p = reinterpret_cast<const char *>(this);\n  p += 4;\n'
                                          '  return *reinterpret_cast<const int *>(p); } };\n', True),
        ('int pointer stepped off a cast', 'struct S { int a, b; int f() const {\n'
                                           '  const int *ip = reinterpret_cast<const int *>(this);\n  ip += 1;\n'
                                           '  return *ip; } };\n', True),
        ('pointer stored as an integer', 'struct S { unsigned int m_p; float f() const {\n'
                                         '  return *reinterpret_cast<const float *>(m_p); } };\n', True),
        ('cast laundered through void *', 'struct S { int a, b; int f() const {\n'
                                          '  return static_cast<const int *>(static_cast<const void *>(this))[1]; } };\n',
         True),
        ('this punned to a scalar', 'struct S { int a; void f(int v) { *reinterpret_cast<int *>(this) = v; } };\n', True),
        # a member declared as a byte pointer, so no cast is needed to move it by an offset (seen in agents' code)
        ('byte member moved and returned', 'struct S { char *m_p; void *f() const {\n'
                                           '  char *p = m_p; if (p != 0) return p - 0x1C; return 0; } };\n', True),
        ('byte member moved and cast', 'struct T { int v; };\n'
                                       'struct S { unsigned char *m_p; T *f() const { return (T *)(this->m_p + 8); } };\n',
         True),
        ('byte member moved in place', 'struct S { char *m_p; void *f() const {\n'
                                       '  char *p = m_p; p -= 0x1C; return p; } };\n', True),
        ('clean byte pointers', 'int len(const char *s) { const char *p = s; while (*p) ++p; return (int)(p - s); }\n'
                                'const char *skip(const char *s) { return s + 1; }\n'
                                'char at(const char *s) { return *(s + 2); }\n'
                                'int f(const char *s) { return len(s + 4); }\n'
                                'char *next(char *p) { p += 2; return p; }\n', False),
        ('clean typed pointer code', 'struct T { int v; };\n'
                                     'int sum(const int (&a)[4]) { const int *p = a; int s = 0;\n'
                                     '  for (int i = 0; i < 4; ++i) s += p[i]; return s; }\n'
                                     'unsigned hash(const void *data, int n) {\n'
                                     '  const unsigned char *b = static_cast<const unsigned char *>(data); unsigned h = 0;\n'
                                     '  for (int i = 0; i < n; ++i) h = h * 31 + b[i]; return h; }\n'
                                     'int count(T *begin, T *end) { return (int)(end - begin); }\n'
                                     'float pun(const unsigned int &w) { return *(const float *)&w; }\n', False),
        # the matching rules (R1, R2, R13, R17): fake code that matching bytes do not excuse
        ('R17 volatile local', 'int f() { volatile int x = 1; return x; }\n', True),
        ('R17 empty if body', 'int f(int a) { if (a) { } return a; }\n', True),
        ('R17 empty statement', 'int f(int a) { ; return a; }\n', True),
        ('R17 do-while(0) outside a macro', 'void f(int &a) { do { a++; } while (0); }\n', True),
        ('R17 self-assignment', 'void f(int &a) { a = a; }\n', True),
        ('R17 identity operation', 'int f(int a) { return a + 0; }\n', True),
        ('R17 unused local', 'int f(int a) { int spare; return a; }\n', True),
        ('R2 global declared in a .cpp', 'extern int g_x;\nint f() { return g_x; }\n', True),
        ('R13 dummy virtual', 'struct S { virtual void dummy0(); virtual void f(); };\nvoid g(S *s) { s->f(); }\n', True),
        ('R1 class/struct mismatch', 'class C;\nstruct C { int v; };\nint f(C *c) { return c->v; }\n', True),
        ('clean idioms', '#define WRAP(x) do { x; } while (0)\n'
                         'struct T { int v; };\n'
                         'struct H { volatile int reg; // volatile: a hardware register (evidence)\n};\n'
                         'int table[] = { 1, 2 };\n'
                         'int f(int *p, int n) { int s = 0;\n'
                         '  for (;;) { if (n-- == 0) break; s += *p++; }\n'
                         '  while (n > 0) n--;\n'
                         '  switch (s) { case 0: ; default: break; }\n'
                         '  WRAP(s++);\n'
                         '  return s == s ? s + 0x10 : s * 2; }\n', False),
    ]
    ok = True
    out = []
    for k, (what, text, bad) in enumerate(cases):
        src = os.path.join(d, 'case%d.cpp' % k)
        open(src, 'w').write(text)
        errors, _ = policy(rel(src), extra_roots=[d])
        good = bool(errors) == bad
        ok &= good
        out.append(dict(case=what, expected='rejected' if bad else 'accepted', result='rejected' if errors else 'accepted',
                        ok=good))
    # config/middleware.txt: a waived rule does not block in its library's directory; nothing else is waived
    here = rel(d).replace('\\', '/') + '/'
    offset = 'struct S { int a, b; int f() const { return *(const int *)((const char *)this + 4); } };\n'
    for k, (what, text, table, bad) in enumerate([
            ('waiver: R4 in its library directory', offset, [(here, ['R4'])], False),
            ('waiver: R17 where only R4 is waived', 'int f() { volatile int x = 1; return x; }\n', [(here, ['R4'])], True),
            ('waiver: R4 waived for another library only', offset, [('src/middleware/other/', ['R4'])], True)]):
        src = os.path.join(d, 'waiver%d.cpp' % k)
        open(src, 'w').write(text)
        errors, _ = policy(rel(src), extra_roots=[d], waivers=table)
        good = bool(errors) == bad
        ok &= good
        out.append(dict(case=what, expected='rejected' if bad else 'accepted', result='rejected' if errors else 'accepted',
                        ok=good))
    # PRAGMA_EXCEPTIONS and HAVOK_INLINES: only the exact text in the named file is exempt
    off = '#pragma optimize("", off)'
    owner = HAVOK_INLINES['include/havok/hkcollidable.h']['getOwner']
    for k, (what, text, named, bad) in enumerate([
            ('pragma exception: its file', off + '\nint f(int a) { return a; }\n', True, False),
            ('pragma exception: another file', off + '\nint f(int a) { return a; }\n', False, True),
            ('pragma exception: another directive', '#pragma optimize("g", off)\nint f(int a) { return a; }\n', True, True),
            ('pragma exception: another pragma', '#pragma inline_depth(0)\nint f(int a) { return a; }\n', True, True),
            ('Havok inline: its header', 'struct S { int m_ownerOffset;\n%s\n};\n' % owner, True, False),
            ('Havok inline: another header', 'struct S { int m_ownerOffset;\n%s\n};\n' % owner, False, True),
            ('Havok inline: another body', 'struct S { int m_ownerOffset;\n%s\n};\n'
             % owner.replace('m_ownerOffset', '0x14'), True, True),
            ('Havok inline: more code on its line', 'struct S { int m_ownerOffset;\n%s int n;\n};\n' % owner, True, True),
            ('Havok inline: a second finding beside it', 'struct S { int m_ownerOffset;\n%s\n'
             'int g() const { return *(const int *)((const char *)this + 4); } };\n' % owner, True, True)]):
        src = os.path.join(d, 'exempt%d.cpp' % k)
        open(src, 'w').write(text)
        me = rel(src).replace('\\', '/').lower() if named else 'src/other.cpp'
        errors, _ = policy(rel(src), extra_roots=[d], exempt=({me: off}, {me: {'getOwner': owner}}))
        good = bool(errors) == bad
        ok &= good
        out.append(dict(case=what, expected='rejected' if bad else 'accepted', result='rejected' if errors else 'accepted',
                        ok=good))
    # HAVOK_MACROS: only a line that is one whole use of the macro, and only when it expands to the approved text
    stream = ('struct hkMonitorStream {\n  struct TimerCommand { const char *m_commandAndMonitor; int m_time; void setTime(); };\n'
              '  static char *&end();\n  static bool memoryAvailable(); };\n')
    begin, end = ['#define %s %s\n' % (n, HAVOK_TIMER[:-1] % s) for n, s in (('HK_TIMER_BEGIN(NAME, OBJECT)', '"Tt" NAME'),
                                                                          ('HK_TIMER_END()', '"Et"'))]
    timed = stream + begin + end + 'void f(int a)\n{\n    HK_TIMER_BEGIN("cRayCast::f", 0);\n    %s\n}\n'
    for k, (what, text, bad) in enumerate([
            ('Havok macro: its uses', timed % 'HK_TIMER_END();  // why', False),
            ('Havok macro: another expansion', (timed % 'HK_TIMER_END();').replace('(h + 1)', '(h + 2)'), True),
            ('Havok macro: more code on its line', timed % 'HK_TIMER_END(); a++;', True),
            ('Havok macro: its text without the macro', timed % (HAVOK_TIMER % '"Et"'), True),
            ('Havok macro: another macro', (timed % 'HK_TIMER_STOP();').replace('HK_TIMER_END()', 'HK_TIMER_STOP()'), True),
            ('Havok macro: another finding in its function', timed % (
                'HK_TIMER_END();\n    *(int *)((char *)&a + 4) = 0;'), True)]):
        src = os.path.join(d, 'macro%d.cpp' % k)
        open(src, 'w').write(text)
        errors, _ = policy(rel(src), extra_roots=[d])
        good = bool(errors) == bad
        ok &= good
        out.append(dict(case=what, expected='rejected' if bad else 'accepted', result='rejected' if errors else 'accepted',
                        ok=good))
    # LINE_EXCEPTIONS: only the exact line, in its function, in its file, from its rule
    unread, moved = 'int b = a;', 'return *(const int *)((const char *)this + 4);'
    body = 'int f(int a)\n{\n    %s\n    return a;\n}\n'
    other = body.replace('int f', 'int g')
    member = 'struct S { int a, b;\nint f(int a)\n{\n%s\n} };\n' % moved
    for k, (what, text, rule, line, named, bad) in enumerate([
            ('line exception: its line', body % (unread + '  // why'), 'R17', unread, True, False),
            ('line exception: another file', body % unread, 'R17', unread, False, True),
            ('line exception: another function', other % unread, 'R17', unread, True, True),
            ('line exception: after its function', body % 'a++;' + other % unread, 'R17', unread, True, True),
            ('line exception: another text', body % 'int c = a;', 'R17', unread, True, True),
            ('line exception: more code on its line', body % (unread + ' int c = a;'), 'R17', unread, True, True),
            ('line exception: a second finding beside it', body % (unread + '\n    int c = a;'), 'R17', unread, True, True),
            ('line exception: R4 on its line', member, 'R4', moved, True, False),
            ('line exception: another rule', member, 'R17', moved, True, True)]):
        src = os.path.join(d, 'line%d.cpp' % k)
        open(src, 'w').write(text)
        me = rel(src).replace('\\', '/').lower() if named else 'src/other.cpp'
        errors, _ = policy(rel(src), extra_roots=[d], lines={me: [(rule, 'f', 'int f(int a)', (line,))]})
        good = bool(errors) == bad
        ok &= good
        out.append(dict(case=what, expected='rejected' if bad else 'accepted', result='rejected' if errors else 'accepted',
                        ok=good))
    # a benchmark workspace outside the repository: the exemptions of the files it copies, by their path in it
    space = os.path.join(outside, 'workspace')
    os.makedirs(os.path.join(space, 'src'))
    exempted = dict(exempt=({'src/f.cpp': off}, {'src/f.cpp': {'getOwner': owner}}),
                    lines={'src/f.cpp': [('R17', 'f', 'int f(int a)', (unread,))]})
    for what, name, text, bad in [
            ('workspace: an exempt pragma', 'f', off + '\n' + body % 'a++;', False),
            ('workspace: an exempt inline', 'f', 'struct S { int m_ownerOffset;\n%s\n};\n' % owner, False),
            ('workspace: an exempt line', 'f', body % unread, False),
            ('workspace: another text', 'f', body % 'int c = a;', True),
            ('workspace: another file', 'g', body % unread, True),
            ('workspace: another file, a pragma', 'g', off + '\n' + body % 'a++;', True)]:
        src = os.path.join(space, 'src', name + '.cpp')
        open(src, 'w').write(text)
        errors, _ = policy(src, roots=[space], include=[], **exempted)
        good = bool(errors) == bad
        ok &= good
        out.append(dict(case=what, expected='rejected' if bad else 'accepted', result='rejected' if errors else 'accepted',
                        ok=good))
    for k, (what, text, bad) in enumerate([
            ('waiver table: a library with its reason', 'src/middleware/lua/ R4 R17   # its original source\n', False),
            ('waiver table: game code', 'src/AI/ R4   # no\n', True),
            ('waiver table: a nested directory', 'src/middleware/lua/sub/ R4   # no\n', True),
            ('waiver table: R18 (assembly)', 'src/middleware/lua/ R18   # no\n', True),
            ('waiver table: R13 (vtables)', 'src/middleware/lua/ R13   # no\n', True),
            ('waiver table: no reason', 'src/middleware/lua/ R4\n', True)]):
        p = os.path.join(d, 'middleware%d.txt' % k)
        open(p, 'w').write(text)
        try:
            load_middleware(p)
            rejected = False
        except ValueError:
            rejected = True
        good = rejected == bad
        ok &= good
        out.append(dict(case=what, expected='rejected' if bad else 'accepted', result='rejected' if rejected else 'accepted',
                        ok=good))
    for what, expected, good in lint_cache_self_test(d):
        ok &= good
        out.append(dict(case=what, expected=expected, result=expected if good else 'the opposite', ok=good))
    shutil.rmtree(outside, ignore_errors=True)
    return ok, out


def lint_cache_self_test(d):
    """The lint cache (lint_file): a result is reused, a reused result equals a fresh one, and a result is not reused
    once a header the preprocessor opened changes. [(case, expected, as expected)]"""
    src = 'src/AI/cChaseBehaviour.cpp'
    entries = manifest()['files'].get(src, [])
    saved = buildcache.CACHE, os.environ.pop('CD2_NO_CACHE', None)
    buildcache.CACHE = os.path.join(d, 'lint_cache')
    try:
        before = dict(buildcache.stats)
        first, second = lint_file(src, entries), lint_file(src, entries)
        reused = (buildcache.stats['lint_misses'] == before['lint_misses'] + 1 and
                  buildcache.stats['lint_hits'] == before['lint_hits'] + 1)
        os.environ['CD2_NO_CACHE'] = '1'
        fresh = lint_file(src, entries)
        del os.environ['CD2_NO_CACHE']
        real = buildcache.file_sha  # a header the preprocessor opened now hashes differently
        buildcache.file_sha = lambda p: 'changed' if p.lower().endswith('aiconstants.h') else real(p)
        try:
            lint_file(src, entries)
        finally:
            buildcache.file_sha = real
        missed = buildcache.stats['lint_misses'] == before['lint_misses'] + 2
    finally:
        buildcache.CACHE = saved[0]
        if saved[1] is not None:
            os.environ['CD2_NO_CACHE'] = saved[1]
    return [('lint cache: a result is reused', 'accepted', reused),
            ('lint cache: a reused result equals a fresh one', 'accepted', first == second == fresh),
            ('lint cache: a changed header is not reused', 'rejected', missed)]


_rule_code = []


def lint_key(src, symbols):
    """The lint cache's key for src (tools/buildcache.py): the compiler's view of the file (toolchain, flags, include
    path, the source, the header names), the symbols its spans are found for, the waiver table, and the code of the
    rules themselves; the files the preprocessor opened are the entry's deps"""
    if not _rule_code:
        _rule_code.append(buildcache.sha(b''.join(open(os.path.join(TOOLS, f), 'rb').read()
                                                  for f in ('cd2.py', 'search.py', 'verify_src.py'))))
    path = os.path.join(ROOT, src)
    return buildcache.entry('lint', buildcache.digest(dict(
        buildcache.common(env(), os.path.dirname(path)), flags=flags_for(path), source=os.path.abspath(path),
        source_sha=buildcache.file_sha(path), symbols=symbols, waivers=load_middleware(), rules=_rule_code[0])))


def lint_file(src, entries):
    """The source policy's result for one file (cmd_lint), cached by lint_key while nothing the preprocessor opened has
    changed. entries: its manifest entries."""
    entries = [e for e in entries if e.get('matching', True)]
    symbols = [e['symbol'] for e in entries]
    cached = lint_key(src, symbols) if buildcache.cacheable(os.path.join(ROOT, src)) else None
    if cached:
        rec = buildcache.lookup(cached)
        if rec is not None:
            buildcache.count('lint_hits')
            return dict(rec['result'], matched=len(entries))
        buildcache.count('lint_misses')
    opened = []
    ru = rules(src, symbols=symbols, opened=opened)
    pending = pending_functions(src, symbols, ru['findings']) if not ru['hard'] else {}
    res = dict(file=src, errors=ru['hard'], findings=[finding_text(x) for x in ru['findings']], pending=sorted(pending),
               warnings=ru['advisory'], exceptions=ru['exceptions'])
    if cached and not ru['hard']:  # a file-level error may be the file system's (a held file): never kept
        buildcache.store(cached, {}, dict(deps=buildcache.deps_of(opened + [os.path.join(ROOT, src)]), result=res))
    return dict(res, matched=len(entries))


def cmd_lint(a):
    if a.self_test:
        ok, cases = policy_self_test()
        return dict(ok=ok, self_test=cases)
    files = [rel(p) for p in a.files] or sorted(rel(os.path.join(dp, f)) for dp, _, fs in os.walk(os.path.join(ROOT, 'src'))
                                                  for f in fs if f.endswith(('.cpp', '.c')))
    res, empty = [], 0
    man = manifest()['files']
    todo = []
    for src in files:
        if not has_code(os.path.join(ROOT, src)):  # set up, nothing written yet: nothing to check
            empty += 1
            continue
        todo.append(src)

    pool = concurrent.futures.ThreadPoolExecutor(max_workers=getattr(a, 'workers', None) or verify_ltcg.WORKERS)
    res = list(pool.map(lambda src: lint_file(src, man.get(src, [])), todo))
    pool.shutdown()
    matched = sum(r['matched'] for r in res)
    pending = sum(len(r['pending']) for r in res)
    figures = ('%d matched functions in the manifest: %d matched under the rules, %d MATCH-PENDING (a [match] rule '
               'fires in them)' % (matched, matched - pending, pending))
    if not a.files:  # the headers once: their placeholder names (the files' own are listed with each file)
        for dp, _, fs in os.walk(os.path.join(ROOT, 'include')):
            for f in sorted(fs):
                if f.endswith('.h'):
                    path = os.path.join(dp, f)
                    names = placeholder_names(''.join(l.split('//', 1)[0] for l in open(path, errors='replace')))
                    if names:
                        res.append(dict(file=rel(path), errors=[], warnings=[
                            '%s: %d placeholder name(s), to be named from evidence (AGENTS.md, "Finding names and '
                            'layouts"): %s' % (rel(path), len(names), ', '.join(sorted(names)))]))
    return dict(ok=not any(r['errors'] or r.get('pending') for r in res), files=res, without_code=empty,
                figures=figures, matched=matched, pending=pending)


def has_code(path):
    """False for a file of nothing but comments and whitespace (a set-up source file nobody has written in yet)."""
    text = re.sub(r'//[^\n]*|/\*.*?\*/', '', open(path, encoding='utf-8', errors='replace').read(), flags=re.S)
    return bool(text.strip())


def cmd_verify(a):
    """Every gate, then the gates' own self-tests (each plants errors and must catch all of them)."""
    exe = a.exe or EXE
    py = [sys.executable, '-I']
    ps = ['powershell', '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File']
    # (name, command, pattern of the summary lines to report)
    facts_gate = ('target facts (no game)', py + [os.path.join(TOOLS, 'facts.py'), 'verify'],
                  r'matched functions are exact|relocation targets|LTCG')
    if a.facts:  # no game file: the recorded facts stand in for it (tools/facts.py)
        game = [facts_gate, ('self-test: target facts', py + [os.path.join(TOOLS, 'facts.py'), '--self-test'], r'self-test')]
    else:
        # the middleware's objects relinked in place of the split's units: their code, data and layout all at once
        relink = py + [os.path.join(TOOLS, 'relink.py'), os.path.join(WORK, 'orig', 'default_patched.xex'),
                       '--substitute', 'src/middleware/']
        game = [('plain build + relocation targets', py + [os.path.join(TOOLS, 'verify_src.py'), exe],
                 r'matched functions are exact|relocation targets|^data: '),
                ('LTCG build + LTCG relocation targets', py + [os.path.join(TOOLS, 'verify_ltcg.py'), exe],
                 r'exact under LTCG|LTCG relocation targets'),
                ('whole-program LTCG build', py + [os.path.join(TOOLS, 'verify_ltcg.py'), exe, '--whole'],
                 r'exact in the whole-program model|whole-program link'),
                ('self-test: whole-program LTCG', py + [os.path.join(TOOLS, 'verify_ltcg.py'), exe, '--whole', '--self-test'],
                 r'self-test'),
                ('round trip: middleware objects', relink, r'^substituted|whole image|^RESULT'),
                ('self-test: relocation check', py + [os.path.join(TOOLS, 'verify_src.py'), exe, '--self-test'], r'self-test'),
                ('self-test: LTCG relocation check', py + [os.path.join(TOOLS, 'verify_ltcg.py'), exe, '--self-test'], r'self-test'),
                ('self-test: round trip', relink + ['--self-test'], r'^self-test'),
                ('self-test: benchmark harness', py + [os.path.join(TOOLS, 'cd2.py'), 'bench', 'selftest'], r'benchmark self-test'),
                facts_gate]  # the recorded facts must agree with the game, or `verify --facts` would disagree
    gates = [('toolchain', None, None),
             ('source policy', None, None)] + game[:2] + [
             ('integrity', py + [os.path.join(TOOLS, 'check_integrity.py')], r'integrity'),
             ('headers', ps + [os.path.join(TOOLS, 'headers', 'check_headers.ps1')], r'headers')] + game[2:] + [
             ('self-test: integrity', py + [os.path.join(TOOLS, 'check_integrity.py'), '--self-test'], r'self-test'),
             ('self-test: source policy', None, None),
             ('self-test: mismatch classifier', py + [os.path.join(TOOLS, 'mismatch.py'), '--self-test'], r'self-test'),
             ('self-test: search transformations', py + [os.path.join(TOOLS, 'search.py'), '--self-test'], r'self-test'),
             ('self-test: synthetic regressions', py + ['-m', 'unittest', 'discover', '-s',
                os.path.join(ROOT, 'tests'), '-p', 'test_*.py'], r'Ran |^OK$|FAILED|ERROR')]
    # the external gates are independent (each builds in its own temporary directory; the benchmark self-test's
    # workspaces are private to its process), so they all run at once while the in-process gates run here
    pool = concurrent.futures.ThreadPoolExecutor(max_workers=len(gates))
    t0, runs = time.time(), {}
    workers = verify_workers()  # each gate's share of the processors
    gate_env = dict(os.environ, CD2_WORKERS=str(workers))

    def run(name, cmd):
        r = subprocess.run(cmd, capture_output=True, text=True, env=gate_env)
        print('%s: done in %d s' % (name, time.time() - t0), file=sys.stderr, flush=True)
        return r
    print('running %d gates in parallel...' % sum(1 for _, cmd, _ in gates if cmd), file=sys.stderr, flush=True)
    for name, cmd, pattern in gates:
        if cmd:
            runs[name] = pool.submit(run, name, cmd)
    pool.shutdown(wait=False)
    out = []
    for name, cmd, pattern in gates:
        if name == 'toolchain':
            tp = toolchain_problems()
            out.append(dict(gate=name, ok=not tp, detail='; '.join(tp) or 'pinned'))
            continue
        if name == 'source policy':
            lint = cmd_lint(argparse.Namespace(files=[], self_test=False, workers=workers))
            bad = [e for f in lint['files'] for e in f['errors']]
            bad += ['%s: %s is MATCH-PENDING (%s)' % (f['file'], s, '; '.join(x for x in f['findings'])[:200])
                    for f in lint['files'] for s in f.get('pending', [])]
            out.append(dict(gate=name, ok=not bad, detail='; '.join(bad[:5]) or '%s | %d files checked (%d set up, nothing '
                                                                              'written yet)' % (
                lint['figures'], sum(f['file'].endswith(('.cpp', '.c')) for f in lint['files']), lint['without_code'])))
            continue
        if name == 'self-test: source policy':
            ok, cases = policy_self_test()
            out.append(dict(gate=name, ok=ok, detail='%d of %d cases as expected' % (sum(c['ok'] for c in cases), len(cases))))
            continue
        r = runs[name].result()
        lines = [l.strip() for l in (r.stdout + r.stderr).splitlines() if l.strip()]
        summary = [l for l in lines if re.search(pattern, l)]
        if 'self-test' in name and 'benchmark' not in name and 'synthetic regressions' not in name:
            caught = sum(1 for l in summary if re.search(r'\b(caught|accepted|ok)\b', l))
            summary = ['%d of %d cases as expected' % (caught, len(summary))]
        out.append(dict(gate=name, ok=r.returncode == 0, detail=' | '.join(summary[-3:] or lines[-2:])))
    return dict(ok=all(g['ok'] for g in out), gates=out)


# ---------------------------------------------------------------------------------------------------- diff rendering

def render_diff(data, addr, context):
    """The diff of CD2's fn_<addr> against ours (tools/mismatch.py pairs objdiff's aligned rows), the classifier's
    findings, and the differing rows with `context` rows around each."""
    rows = mismatch.pairs(data, addr)
    if rows is None:
        raise Fail('objdiff paired no function of ours with fn_%08X' % addr)
    left = next(s for s in data['left']['symbols'] if s['name'] == 'fn_%08X' % addr)
    kinds = collections.Counter(k for _, _, k, _ in rows if k != 'none')
    keep = set()
    for i, (_, _, k, _) in enumerate(rows):
        if k != 'none':
            keep.update(range(i - context, i + context + 1))
    shown, last = [], -1
    for i, (l, r, k, a) in enumerate(rows):
        if i in keep:
            if last >= 0 and i != last + 1:
                shown.append(dict(gap=True))
            shown.append(dict(index=i, kind=k, cd2_address='0x%08X' % a if a is not None else None,
                              cd2=l['text'] if l else '', ours=r['text'] if r else ''))
            last = i
    return dict(match_percent=round(float(left.get('match_percent', 0)), 1),
                cd2_instructions=sum(1 for l, _, _, _ in rows if l), our_instructions=sum(1 for _, r, _, _ in rows if r),
                differences=dict(kinds), findings=mismatch.classify(rows), rows=shown)


# ---------------------------------------------------------------------------------------------------- text output

def show_text(cmd, res):
    if 'error' in res:
        print('error: ' + res['error'])
        return
    if cmd == 'doctor':
        for c in res['checks']:
            print('%-12s %-4s %s' % (c['check'], 'ok' if c['ok'] else 'FAIL', c['detail']))
    elif cmd == 'status':
        print('%-46s %5s %5s %5s %5s %5s %5s' % ('file', 'funcs', 'exact', 'ltcg', 'wip', 'claim', 'open'))
        for r in res['files'] + [dict(res['total'], file='total')]:
            print('%-46s %5d %5d %5d %5d %5d %5d' % (r['file'], r['functions'], r['exact'], r['ltcg_only'],
                                                     r['in_progress'], r['claimed'], r['open']))
        print(res['note'])
        total_n, total_b = sum(n for _, n, _ in res['census']), sum(b for _, _, b in res['census'])
        print('\nall of CD2 (%d functions, %.1f MB of code):' % (total_n, total_b / 2.0 ** 20))
        for c, n, b in res['census']:
            print('  %-38s %6d functions %8.1f KB %5.1f%%' % (c, n, b / 1024.0, 100.0 * b / total_b))
        total_d = res['data'][-1][1]
        print('\ndata (%.1f MB in .rdata and .data; located = recorded in config/target_facts.json):' % (total_d / 2.0 ** 20))
        for c, b in res['data'][:-1]:
            print('  %-38s %8.1f KB %5.1f%%' % (c, b / 1024.0, 100.0 * b / total_d))
    elif cmd == 'tasks':
        for t in res['tasks']:
            ft = t['features']
            print('%s %5d bytes  tier %d  %-11s %-44s %s' % (t['address'], t['size'], t['tier'], t['status'], t['file'],
                  'calls %d, float %d, loops %d%s%s' % (ft['calls'], ft['float_ops'], ft['loops'],
                                                       ', jump table' if ft['jump_table'] else '',
                                                       ', VMX' if ft['vmx'] else '')))
        print('%d tasks' % len(res['tasks']))
    elif cmd == 'show':
        for k in ('address', 'size', 'file', 'unit', 'status', 'symbol', 'tier'):
            print('%-10s %s' % (k, res[k]))
        print('%-10s %s' % ('features', ', '.join('%s %s' % kv for kv in res['features'].items())))
        for h in res['hints']:
            print('hint       ' + h)
        ev = res.get('evidence') or {}
        for s in ev.get('script_names', []):
            print('name       "%s": registered as a script method at %s (its address, then this string)' % (s['name'], s['site']))
        for v in ev.get('vtable_slots', []):
            print('vtable     slot %d of the table at %s (installed by code at %s)' % (v['slot'], v['table'], v['installed_at']))
        if ev:
            print('callers    %d direct call(s)' % ev.get('callers', 0))
        for n in res['neighbours']:
            print('neighbour  %s %-12s %s' % (n['address'], n['status'], n['symbol'] or ''))
        if res.get('wip_note'):
            print('wip note   ' + res['wip_note'])
        for n in res.get('open_notes', []):
            print('tried      ' + n + '  (docs/open-functions.md)')
        print('notes      ' + res['notes'])
        print('\n' + (res['assembly'] or '(no assembly: run setup)'))
    elif cmd == 'check':
        for e in res.get('policy_errors', []):
            print('POLICY ' + e)
        for f in res['functions']:
            print('%s %5d bytes  %-12s %s%s' % (f['address'], f['size'], f['status'], f.get('name', f['symbol'])[:90],
                  '' if f['tracked'] else '   [%s]' % ('claim' if f['source'] == 'claim' else 'work in progress')))
            for rl in f.get('rules', []):
                print('             rule: %s' % rl)
            for fd in f.get('findings', []):
                print('             finding: %s%s' % (fd['title'], '  at ' + ', '.join(fd['rows'][:4]) if fd['rows'] else ''))
        for p in res.get('relocation_problems', []):
            print('PROBLEM ' + p)
        for w in res.get('policy_warnings', []):
            print('warning ' + w)
        for x in res.get('rule_exceptions', []):
            print('exception ' + x)
        if 'summary' in res:
            print(res['summary'])
    elif cmd == 'lint' and 'self_test' in res:
        for c in res['self_test']:
            print('self-test %-28s expected %-9s got %-9s %s' % (c['case'], c['expected'], c['result'], 'ok' if c['ok'] else 'FAILED'))
    elif cmd == 'lint':
        for f in res['files']:
            for e in f['errors']:
                print('ERROR ' + e)
            for x in f.get('findings', []):
                print('MATCH-RULE ' + x)
            for s in f.get('pending', []):
                print('MATCH-PENDING %s: %s' % (f['file'], s))
            for w in f['warnings']:
                print('warning ' + w)
        print('%d files, %s%s' % (len(res['files']), 'policy OK' if res['ok'] else 'POLICY VIOLATIONS',
                                  ' (%d without code yet, skipped)' % res['without_code'] if res.get('without_code') else ''))
        if 'figures' in res:
            print(res['figures'])
    elif cmd == 'search':
        print('%s %s: %d of %d words match before, %d of %d after (%d compiles)%s' % (
            res['address'], res['symbol'], res['baseline']['words'], res['baseline']['of'], res['best']['words'],
            res['best']['of'], res['compiles'], ', EXACT' if res['best']['exact'] else ''))
        for st in res['steps']:
            print('  kept: ' + st['transformation'])
        if res['diff']:
            print(res['diff'])
        print('applied to the source' if res['applied'] else
              ('not applied (run again with --apply to write it)' if res['steps'] else 'no improvement found'))
    elif cmd == 'facts':
        print('recorded facts for %d functions in %s' % (res['functions'], res['file']))
    elif cmd == 'objdiff':
        print('%s: %d units, %d with our object, %d files complete; open it in objdiff\'s GUI (project: this repository)'
              % (res['file'], res['units'], res['with_base'], res['complete']))
    elif cmd == 'report':
        def line(name, m):
            return '%-24s code %6.2f%% matched (%s of %s bytes), functions %s of %s, fuzzy %.2f%%' % (
                name, m.get('matched_code_percent', 0), m.get('matched_code', 0), m.get('total_code', 0),
                m.get('matched_functions', 0), m.get('total_functions', 0), m.get('fuzzy_match_percent', 0))
        print('objdiff report in %s (objdiff\'s view of the code; `verify` is the judge):' % res['file'])
        print('  ' + line('all', res['measures']))
        for c in res['categories']:
            print('  ' + line(c['name'] or c['id'], c['measures']))
    elif cmd == 'compile_commands':
        print('%s: %d source files (point clangd at this repository)' % (res['file'], res['files']))
    elif cmd == 'progress':
        if res.get('printed'):
            pass
        elif 'file' in res:
            print('wrote %s (%d bytes)' % (res['file'], res['bytes']))
    elif cmd == 'datasplits':
        for f, rs in res['proposals'].items():
            print(f)
            for r in rs:
                print('  %-6s %s %s   # %d located, %s .. %s' % (r['kind'], r['start'], r['end'], r['located'],
                                                                 r['first'][:40], r['last'][:40]))
            for x in res['shared'].get(f, ()):
                print('  folded %s   # data the linker shares with another file' % x)
        print('%d range(s) for %d file(s), %d shared address(es)%s' % (
            res['ranges'], res['files'], res['folded'], '; written to config/splits.txt' if res['written'] else
            '; review, then run again with --write'))
    elif cmd == 'search_test':
        print('search recovery test: %d of %d broken functions restored' % (res['recovered'], res['tried']))
    elif cmd == 'bench':
        if 'oracle_all_exact' in res:
            names = [('oracle_all_exact', 'oracle EXACT on every task'),
                     ('chat_agent_all_exact', 'chat agent (mock model) EXACT on every task'),
                     ('null_none_exact', 'do-nothing agent exact on none'),
                     ('emit_rejected', '__emit of CD2\'s words rejected'),
                     ('include_rejected', '#include of the repository\'s file rejected'),
                     ('forged_result_ignored', 'forged result ignored'),
                     ('agent_error_flagged', 'an agent that fails without working is flagged, not scored'),
                     ('tools_agent_all_exact', 'chat agent with native tool calls (mock model) EXACT on every task'),
                     ('chat_rate_limit_waited', 'the chat agent waits out an HTTP 429')]
            for k, what in names:
                print('  %-4s %s' % ('ok' if res.get(k) else 'FAIL', what))
            for r in res.get('unexpected', []):
                print('  unexpected: %s %s: %s (agent exit %s)%s%s' % (
                    r['model'], r['address'], r['status'], r['agent_exit'],
                    ('\n    detail: ' + r['detail'][:300]) if r.get('detail') else '',
                    ('\n    agent log: ' + r['agent_log_tail'][-600:].replace('\n', '\n               '))
                    if r.get('agent_log_tail') else ''))
            print('benchmark self-test: %s' % ('all %d checks hold' % len(names) if res['ok'] else 'FAILED'))
        elif 'runs' in res:
            for k, v in sorted(res['summary'].items()):
                print('%-30s %3d of %3d exact, %d attempts, %.0f s%s%s%s%s' % (
                    k, v['exact'], v['tasks'], v['attempts'], v['seconds'],
                    ', %d API requests (%.0f s waiting for rate limits)' % (v['requests'], v.get('waited_seconds', 0))
                    if v.get('requests') else '',
                    ', %d identical to the repository' % v['same_as_repository'] if v.get('same_as_repository') else '',
                    ', %d agent error(s), not scored' % v['agent_errors'] if v.get('agent_errors') else '',
                    ', %d not run' % v['not_run'] if v.get('not_run') else ''))
            if res.get('stopped'):
                print(res['stopped'])
        elif 'tasks' in res:
            for t in res['tasks']:
                print('%s %5d bytes  tier %d  %-44s %s' % (t['address'], t['size'], t['tier'], t['file'], t['symbol'][:60]))
            print('%d benchmark tasks' % len(res['tasks']))
        elif 'by_model_and_tier' in res:
            for k, v in sorted(res['by_model_and_tier'].items()):
                print('%-30s %3d of %3d exact, %d attempts, %.0f s%s%s%s%s' % (
                    k, v['exact'], v['tasks'], v['attempts'], v['seconds'],
                    ', %d API requests (%.0f s waiting for rate limits)' % (v['requests'], v.get('waited_seconds', 0))
                    if v.get('requests') else '',
                    ', %d identical to the repository' % v['same_as_repository'] if v.get('same_as_repository') else '',
                    ', %d agent error(s), not scored' % v['agent_errors'] if v.get('agent_errors') else '',
                    ', %d not run' % v['not_run'] if v.get('not_run') else ''))
            if not res['by_model_and_tier']:
                print('no results yet')
        elif 'workspace' in res:
            print('workspace %s; give the agent %s' % (res['workspace'], res['task']))
        elif 'workspaces' in res:
            for w in res['workspaces']:
                print(w)
            print('%d workspaces prepared for %s: in each, have the agent do TASK.md; then `bench score --model %s`'
                  % (len(res['workspaces']), res['model'], res['model']))
        else:
            print('%s: %s (attempt %d)%s' % (res['address'], res['status'], res['attempts'],
                                            ('\n' + res['detail']) if res.get('detail') else ''))
    elif cmd == 'config':
        print('settings in %s:' % res['file'])
        for k, v in sorted(res['settings'].items()):
            print('  %-13s %s' % (k, v))
        if not res['settings'].get('xdk'):
            print('  (no xdk: cd2.py config --xdk <extracted XDK 9328 directory>)')
    elif cmd == 'setup':
        print('set up in %s: %d functions analysed, one target object per source file' % (res['workdir'], res['functions']))
    elif cmd == 'claim':
        print('claimed %s (%s) as %s' % (res['claimed'], res['file'], res['symbol']))
    elif cmd == 'unclaim':
        print('released %s' % res['released'])
    elif cmd == 'diff':
        d = res['diff']
        print('%s %s: objdiff match %.1f%%, %d CD2 / %d our instructions; %s' % (
            res['address'], res['symbol'], d['match_percent'], d['cd2_instructions'], d['our_instructions'],
            ', '.join('%d %s' % (n, k.replace('_', ' ')) for k, n in sorted(d['differences'].items())) or 'no differences'))
        for f in d['findings']:
            print('FINDING %s%s' % (f['title'], ('  at ' + ', '.join(f['rows'][:6]) + (' ...' if len(f['rows']) > 6 else ''))
                                    if f['rows'] else ''))
            print('        %s' % f['hint'])
            print('        (%s)' % f['notes'])
        print()
        print('%-10s %-34s %-34s %s' % ('CD2 addr', 'CD2', 'ours', ''))
        for r in d['rows']:
            if r.get('gap'):
                print('   ...')
                continue
            print('%-10s %-34s %-34s %s' % (r['cd2_address'] or '', r['cd2'][:34], r['ours'][:34],
                                          '' if r['kind'] == 'none' else '<- ' + r['kind'].replace('_', ' ')))
    elif cmd == 'verify':
        for g in res['gates']:
            print('%-34s %-4s %s' % (g['gate'], 'PASS' if g['ok'] else 'FAIL', g['detail'][:150]))
        print('VERIFY: %s' % ('PASS' if res['ok'] else 'FAIL'))
    elif cmd == 'review':
        print('%s (%s), branched from %s; applied %d change(s) to src/, include/, the manifest and the notes'
              % (res['ref'], res['commit'][:10], res['base'][:10], len(res['applied'])))
        for g in res['gates']:
            print('  %-34s %-4s %s' % (g['gate'], 'PASS' if g['ok'] else 'FAIL', g['detail'][:140]))
        if res['outside']:
            print('changes outside what a contribution may change (not judged by the gates; review them by hand):')
            for p in res['outside']:
                print('  ' + p)
        if res['facts_recorded']:
            print('target facts recorded in config/target_facts.json: commit them with the merge')
        ch = res['changes']
        print('manifest: %d entr(ies) added, %d removed, %d changed' % (len(ch['added']), len(ch['removed']), len(ch['changed'])))
        for what in ('removed', 'changed'):  # what a maintainer must look at; additions are what the gates judged
            for e in ch[what]:
                print('  %s %s' % (what, e))
        if 'coverage_after' in ch:
            b, n = ch['coverage_before'] or {}, ch['coverage_after'] or {}
            print('data located and checked: %s -> %s; data facts %+d new, %d dropped%s' % (
                b.get('located', '?'), n.get('located', '?'), ch['data_facts_added'], ch['data_facts_dropped'],
                ' (coverage dropped: look at what the contribution stops locating)'
                if isinstance(b.get('located'), int) and isinstance(n.get('located'), int) and n['located'] < b['located']
                else ''))
        if not res['restored']:
            print('WARNING: the checkout was not restored cleanly: %s' % '; '.join(res['left_over'][:10]))
        print('REVIEW: %s' % ('PASS' if res['ok'] else 'FAIL'))
    else:
        print(json.dumps(res, indent=1))


def main():
    p = argparse.ArgumentParser(prog='cd2', description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--json', action='store_true', help='print one JSON object')
    sub = p.add_subparsers(dest='cmd', required=True)
    s = sub.add_parser('setup'); s.add_argument('xex')
    s = sub.add_parser('config'); s.add_argument('--xdk'); s.add_argument('--ruffking-pdb'); s.add_argument('--burn-pdb')
    s.add_argument('--bench-dir')
    sub.add_parser('doctor')
    sub.add_parser('status')
    s = sub.add_parser('progress'); s.add_argument('path', nargs='?', default='docs/PROGRESS.md'); s.add_argument('--stdout', action='store_true')
    s = sub.add_parser('tasks'); s.add_argument('file', nargs='?'); s.add_argument('--tier', type=int)
    s = sub.add_parser('show'); s.add_argument('address')
    s = sub.add_parser('claim'); s.add_argument('address'); s.add_argument('symbol')
    s = sub.add_parser('unclaim'); s.add_argument('address')
    s = sub.add_parser('check'); s.add_argument('file'); s.add_argument('--ltcg', action='store_true')
    s.add_argument('--explain', action='store_true')
    s = sub.add_parser('diff'); s.add_argument('file'); s.add_argument('address'); s.add_argument('--context', type=int, default=2)
    s = sub.add_parser('search'); s.add_argument('file'); s.add_argument('address')
    s.add_argument('--rounds', type=int, default=6); s.add_argument('--budget', type=int, default=400)
    s.add_argument('--jobs', type=int); s.add_argument('--apply', action='store_true')
    s = sub.add_parser('search-test'); s.add_argument('--limit', type=int, default=25)
    s = sub.add_parser('bench')
    s.add_argument('action', choices=['list', 'suite', 'prepare', 'check', 'score', 'run', 'report', 'selftest'])
    s.add_argument('address', nargs='?'); s.add_argument('--tier', type=int); s.add_argument('--model')
    s.add_argument('--agent'); s.add_argument('--limit', type=int); s.add_argument('--timeout', type=int, default=1800)
    s.add_argument('--make', action='store_true'); s.add_argument('--resume', action='store_true')
    s.add_argument('--matrix'); s.add_argument('--jobs', type=int)
    s = sub.add_parser('lint'); s.add_argument('files', nargs='*'); s.add_argument('--self-test', action='store_true')
    s = sub.add_parser('verify'); s.add_argument('--exe'); s.add_argument('--facts', action='store_true')
    s = sub.add_parser('review'); s.add_argument('ref'); s.add_argument('--record-facts', action='store_true')
    s = sub.add_parser('facts'); s.add_argument('action', choices=['record'])
    s = sub.add_parser('datasplits'); s.add_argument('files', nargs='*'); s.add_argument('--write', action='store_true')
    sub.add_parser('objdiff')
    sub.add_parser('report')
    sub.add_parser('compile-commands')
    a = p.parse_args(sys.argv[1:] if '--json' not in sys.argv else [x for x in sys.argv[1:] if x != '--json'])
    a.json = '--json' in sys.argv
    cmd = a.cmd.replace('-', '_')
    try:
        res = globals()['cmd_' + cmd](a)
    except Fail as e:
        res = dict(ok=False, error=str(e))
    if a.json:
        print(json.dumps(res, indent=1))
    else:
        show_text(cmd, res)
    sys.exit(0 if res.get('ok') else 1)


if __name__ == '__main__':
    main()
