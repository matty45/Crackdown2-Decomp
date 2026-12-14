"""Repository integrity gate: every function in the right file, no duplicate code.

usage: py -I tools/check_integrity.py [--no-compile] [--self-test]

Checks config/matched_functions.json and the sources against config/splits.txt (maintainer-owned ground truth).
Needs no game files; --no-compile skips check 7, the only one that needs the XDK compiler (for machines without
it). All checks must pass:
  1. files      every file in the manifest has a splits.txt entry, and every file there exists (a file may be set
                up before any of its functions is matched)
  2. ranges     no two files' text ranges overlap; no listed address belongs to two files or is listed twice; data
                ranges (data/bss in CD2's .data, rdata in its .rdata) lie in their section and overlap no other's
  3. ownership  every claimed function lies in its file's text range or is listed for that file (hot/init/atexit);
                entries marked "folded" must be listed as folded for that file and lie outside its range
  4. claims     no address is claimed by two files, and no file claims an address another file lists as folded
  5. order      the files' text ranges, initializers and at-exit destructors appear in the same (link) order
  6. types      no class/struct/union is defined in more than one place (include/ and src/)
  7. functions  no non-inline function is defined by more than one source file (COMDAT selection NODUPLICATES)
  8. binaries   no binary file anywhere git would track (by extension or NUL bytes): the repository holds source and
                text only; tools are submodules built from source (tools/build_tools.ps1)
  9. flags      config/file_flags.txt (per-file compiler settings) holds only allowed options, for paths in src/, and
                no function of a plain (non-/GL) object is marked "ltcg"
 10. middleware config/middleware.txt (rule waivers for middleware source) is well formed and names existing library
                directories; every directory in src/middleware/ is listed there and has a README.md

The same CD2 function declared under two names is caught by the relocation-target check (tools/verify_src.py).
"""
import collections, concurrent.futures, json, os, re, struct, subprocess, sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, TOOLS)
import buildcache  # noqa: E402
from verify_src import XDK, BIN, ROOT, WORKERS, flags_for, load_file_flags, ltcg_built, load_middleware, work_dir

HOT = (0x821D0000, 0x823D0000)
# CD2's sections that hold data (from its section table): .rdata, and .data, which also holds the zero-initialized data
SECTION_OF = {'rdata': (0x82000400, 0x8216F658), 'data': (0x83050000, 0x83A484FC), 'bss': (0x83050000, 0x83A484FC)}
DATA_KINDS = tuple(SECTION_OF)


BINARY_EXT = ('.exe', '.dll', '.lib', '.obj', '.o', '.a', '.so', '.pdb', '.ilk', '.exp', '.xdb', '.pe', '.xex', '.i64',
              '.idb', '.pyc', '.bin', '.zip', '.7z', '.rar', '.iso')


_scans = {}


def remembered_scan(scan):
    """scan(extra), done once per process for each extra: the self-test's cases that plant nothing elsewhere share the
    one scan of the repository (it reads every source and header)"""
    def once(extra=()):
        k = (scan.__name__, tuple(extra))
        if k not in _scans:
            _scans[k] = scan(extra)
        return _scans[k]
    once.__name__, once.__doc__ = scan.__name__, scan.__doc__
    return once


@remembered_scan
def binary_files(extra=()):
    """Binary files among those git would track (all files outside .git and build/ when git is unavailable)."""
    files = None
    try:
        r = subprocess.run(['git', '-C', ROOT, 'ls-files', '-co', '--exclude-standard'], capture_output=True, text=True)
        if r.returncode == 0:
            files = [os.path.join(ROOT, f) for f in r.stdout.splitlines()]
    except FileNotFoundError:
        pass
    if files is None:
        files = [os.path.join(dp, f) for dp, dn, fn in os.walk(ROOT) for f in fn
                 if not (os.sep + '.git' in dp or dp.startswith(os.path.join(ROOT, 'build'))
                         or os.sep + '__pycache__' in dp)]
    bad = []
    for p in list(files) + list(extra):
        if not os.path.isfile(p):  # e.g. submodule gitlinks
            continue
        if p.lower().endswith(BINARY_EXT):
            bad.append(rel(p))
            continue
        with open(p, 'rb') as fh:
            if b'\0' in fh.read(1 << 16):
                bad.append(rel(p))
    return bad


def rel(path):
    try:
        return os.path.relpath(path, ROOT)
    except ValueError:  # another drive (e.g. the self-test's temporary files)
        return path


def load_splits(path):
    files, cur = collections.OrderedDict(), None
    for n, line in enumerate(open(path), 1):
        body = line.split('#', 1)[0].rstrip()
        if not body.strip():
            continue
        if not line[0].isspace():
            cur = body.strip()
            files[cur] = dict(text=None, hot=[], init=[], atexit=[], folded=[], data=[], bss=[], rdata=[], line=n)
            continue
        parts = body.split()
        kind = parts[0]
        vals = [int(v, 16) for v in parts[1:]]
        if kind == 'text':
            files[cur]['text'] = (vals[0], vals[1])
        elif kind in DATA_KINDS:  # a range of the file's data in CD2 (cd2.py datasplits proposes them)
            files[cur][kind].append((vals[0], vals[1]))
        elif kind in ('hot', 'init', 'atexit', 'folded'):
            files[cur][kind].append(vals[0])
        else:
            raise SystemExit('splits.txt line %d: unknown entry %r' % (n, kind))
    return files


@remembered_scan
def type_definitions(extra_roots=()):
    defs = collections.defaultdict(set)
    roots = [os.path.join(ROOT, 'include'), os.path.join(ROOT, 'src')] + list(extra_roots)
    for root in roots:
        for dp, dn, fn in os.walk(root):
            for f in fn:
                if not f.endswith(('.h', '.cpp', '.c')):
                    continue
                path = os.path.join(dp, f)
                text = open(path, encoding='utf-8', errors='replace').read()
                text = re.sub(r'//[^\n]*|/\*.*?\*/', '', text, flags=re.S)
                text = re.sub(r'"(?:\\.|[^"\\])*"', '""', text)
                stack, depth = [], 0
                pat = (r'\bnamespace\s+(\w+)\s*\{|\b(class|struct|union)\s+(?:__declspec\([^)]*\)\s*)?(\w+)\s*'
                       r'(?::[^{;()]*)?\{|\{|\}')
                for tok in re.finditer(pat, text):
                    if tok.group(1):
                        stack.append((tok.group(1), depth))
                        depth += 1
                    elif tok.group(3):
                        q = '::'.join([s[0] for s in stack] + [tok.group(3)])
                        defs[q].add(rel(path))
                        stack.append((tok.group(3), depth))
                        depth += 1
                    elif tok.group(0) == '{':
                        depth += 1
                    else:
                        depth -= 1
                        while stack and stack[-1][1] >= depth:
                            stack.pop()
    return defs


def coff_function_defs(obj):
    """[(name, comdat_selection)] for external function definitions in a COFF object (selection 0 = not COMDAT)"""
    d = open(obj, 'rb').read()
    mach, nsec, _, symptr, nsym, opt, _ = struct.unpack('<HHIIIHH', d[:20])
    chars = [struct.unpack_from('<I', d, 20 + opt + 40 * i + 36)[0] for i in range(nsec)]
    strtab = symptr + nsym * 18
    sel, funcs, i = {}, [], 0
    while i < nsym:
        o = symptr + i * 18
        raw, val, sec, typ, cls, naux = struct.unpack_from('<8sIhHBB', d, o)
        name = (d[strtab + struct.unpack('<I', raw[4:])[0]:].split(b'\0', 1)[0] if raw[:4] == b'\0\0\0\0'
                else raw.rstrip(b'\0')).decode('latin-1')
        if cls == 3 and naux and val == 0 and sec > 0 and chars[sec - 1] & 0x1000:
            sel[sec] = d[o + 18 + 14]
        if cls == 2 and sec > 0 and typ & 0x20:
            funcs.append((name, sec))
        i += 1 + naux
    return [(n, sel.get(s, 0)) for n, s in funcs]


def run(manifest, splits, extra_type_roots=(), extra_sources=(), skip_compile=False, extra_files=(), flags_path=None,
        middleware_path=None):
    """Return an ordered dict check -> list of failure messages. flags_path, middleware_path: a file_flags.txt or
    middleware.txt to check instead of the one in config/ (the self-test)."""
    failures = collections.OrderedDict((k, []) for k in ('files', 'ranges', 'ownership', 'claims', 'order', 'types',
                                                          'functions', 'binaries', 'flags', 'middleware'))
    for b in binary_files(extra_files):
        failures['binaries'].append('%s is a binary file; the repository holds source and text only' % b)

    # 9. flags: config/file_flags.txt holds only allowed options, for source files and directories under src/, and no
    # function of a plain object is marked "ltcg" (it has no LTCG build to be exact in)
    try:
        flag_table = load_file_flags(flags_path)
    except ValueError as e:
        failures['flags'].append(str(e))
        flag_table = []
    for p, _ in flag_table:
        if not p.startswith('src/') or not os.path.exists(os.path.join(ROOT, p)):
            failures['flags'].append('file_flags.txt: %s is not a file or directory in src/' % p)
        elif not p.endswith('/') and p not in splits:
            failures['flags'].append('file_flags.txt: %s is not a source file in splits.txt' % p)
    for f, entries in manifest.items():
        if not ltcg_built(f, flag_table):
            for e in entries:
                if e.get('ltcg'):
                    failures['flags'].append('%s %s is marked "ltcg", but its object is plain (no LTCG build)'
                                             % (f, e['symbol']))

    # 10. middleware: the waiver table parses and names existing library directories, and every directory in
    # src/middleware/ is a listed library with a README.md (where its source comes from, its license, CD2's changes)
    try:
        waivers = load_middleware(middleware_path)
    except ValueError as e:
        failures['middleware'].append(str(e))
        waivers = []
    libraries = {d for d, _ in waivers}
    for d in sorted(libraries):
        if not os.path.isdir(os.path.join(ROOT, d)):
            failures['middleware'].append('middleware.txt: %s does not exist' % d)
    mroot = os.path.join(ROOT, 'src', 'middleware')
    for name in sorted(os.listdir(mroot)) if os.path.isdir(mroot) else []:
        d = 'src/middleware/%s/' % name
        if not os.path.isdir(os.path.join(mroot, name)):
            failures['middleware'].append('src/middleware/%s: only library directories belong in src/middleware/' % name)
            continue
        if d not in libraries:
            failures['middleware'].append('%s is not listed in config/middleware.txt' % d)
        if not os.path.isfile(os.path.join(mroot, name, 'README.md')):
            failures['middleware'].append("%s has no README.md (origin, version, license, CD2's changes)" % d)

    # 1. files (a file in splits.txt without manifest entries is set up but has no matched function yet)
    for f in set(manifest) - set(splits):
        failures['files'].append('%s is in the manifest but has no entry in splits.txt' % f)
    for f in splits:
        if not os.path.exists(os.path.join(ROOT, f)):
            failures['files'].append('%s does not exist' % f)
        if splits[f]['text'] is None:
            failures['files'].append('%s has no text range' % f)

    # 2. ranges
    rng = sorted((s['text'][0], s['text'][1], f) for f, s in splits.items() if s['text'])
    for (a0, a1, fa), (b0, b1, fb) in zip(rng, rng[1:]):
        if b0 < a1:
            failures['ranges'].append('%s [%08X, %08X) overlaps %s [%08X, %08X)' % (fa, a0, a1, fb, b0, b1))
    listed = collections.defaultdict(list)
    for f, s in splits.items():
        for kind in ('hot', 'init', 'atexit', 'folded'):
            for a in s[kind]:
                listed[a].append((f, kind))
                if kind == 'hot' and not HOT[0] <= a < HOT[1]:
                    failures['ranges'].append('%s: hot %08X is outside the order-list region' % (f, a))
    for a, who in listed.items():
        if len(who) != len(set(who)):  # jeff refuses to split a unit listed twice
            failures['ranges'].append('%08X is listed twice for one file: %s' % (a, who))
        owners = {f for f, k in who if k != 'folded'}
        if len(owners) > 1:
            failures['ranges'].append('%08X is listed for several files: %s' % (a, who))
        for f0, s0, f in rng:
            if f0 <= a < s0 and any(k != 'folded' and wf != f for wf, k in who):
                failures['ranges'].append('%08X is listed for %s but lies in %s\'s range' % (a, who, f))
    data_ranges = sorted((a, b, f, kind) for f, s in splits.items() for kind in DATA_KINDS for a, b in s[kind])
    for a, b, f, kind in data_ranges:
        lo, hi = SECTION_OF[kind]
        if not (lo <= a < b <= hi):
            failures['ranges'].append('%s: %s [%08X, %08X) is not a range inside CD2\'s %s section [%08X, %08X)'
                                      % (f, kind, a, b, '.rdata' if kind == 'rdata' else '.data', lo, hi))
    for (a0, a1, fa, ka), (b0, b1, fb, kb) in zip(data_ranges, data_ranges[1:]):
        if b0 < a1:
            failures['ranges'].append('%s %s [%08X, %08X) overlaps %s %s [%08X, %08X)' % (fa, ka, a0, a1, fb, kb, b0, b1))

    # 3. ownership, 4. claims
    claims = collections.defaultdict(list)
    for f, entries in manifest.items():
        s = splits.get(f)
        if not s:
            continue
        # a file without a text range (set up from its initializer run alone) owns only what it lists
        lo, hi = s['text'] or (0, 0)
        for e in entries:
            a = int(e['address'], 16)
            tag = '%s %08X %s' % (f, a, e['symbol'])
            if e.get('folded'):
                if a not in s['folded']:
                    failures['ownership'].append('%s is marked folded but splits.txt does not list it as folded for this file' % tag)
                if lo <= a < hi:
                    failures['ownership'].append('%s is marked folded but lies inside the file\'s own range' % tag)
                continue
            claims[a].append(f)
            if not (lo <= a < hi or a in s['hot'] or a in s['init'] or a in s['atexit']):
                where = [g for g0, g1, g in rng if g0 <= a < g1]
                failures['ownership'].append('%s lies outside the file\'s range [%08X, %08X)%s: wrong file?'
                                             % (tag, lo, hi, (' and inside %s' % where[0]) if where else ''))
    for a, fs in claims.items():
        if len(fs) > 1:
            failures['claims'].append('%08X is claimed by %s' % (a, ', '.join(fs)))
    for a, who in listed.items():
        for f, k in who:
            if k == 'folded' and a in claims:
                failures['claims'].append('%08X is claimed by %s but listed as folded for %s' % (a, claims[a], f))

    # 5. order
    by_text = [f for _, _, f in rng]
    for kind in ('init', 'atexit'):
        have = [(min(splits[f][kind]), f) for f in by_text if splits[f][kind]]
        order = [f for _, f in sorted(have)]
        expected = [f for f in by_text if splits[f][kind]]
        if order != expected:
            failures['order'].append('%s order %s differs from text order %s' % (kind, order, expected))

    # 6. types (a library whose R1 is waived may repeat its own declarations, such as the placeholder definitions its
    # headers keep for old compilers inside #if blocks; a type it shares with game code still fails)
    r1 = [d for d, rules in waivers if 'R1' in rules]
    for q, where in sorted(type_definitions(extra_type_roots).items()):
        if len(where) > 1:
            libs = {next((d for d in r1 if w.replace(os.sep, '/').startswith(d)), None) for w in where}
            if len(libs) == 1 and None not in libs:
                continue
            failures['types'].append('%s is defined in %s' % (q, ', '.join(sorted(where))))

    # 7. functions
    if not skip_compile:
        env = dict(os.environ, PATH=BIN + ';' + os.environ['PATH'],
                   INCLUDE=os.path.join(XDK, 'include', 'xbox') + ';' + os.path.join(ROOT, 'include'))
        tmp = work_dir('integrity_')
        owners = collections.defaultdict(list)
        sources = [os.path.join(ROOT, f) for f in manifest] + list(extra_sources)

        def build(job):
            n, path = job
            obj = os.path.join(tmp, '%d_%s.obj' % (n, os.path.basename(path)))
            return obj, buildcache.compile([os.path.join(BIN, 'cl.exe')] + flags_for(path, flag_table) +
                                           ['/I' + os.path.dirname(path), '/Fo' + obj, path], env)
        with concurrent.futures.ThreadPoolExecutor(max_workers=WORKERS) as pool:
            builds = list(pool.map(build, enumerate(sources)))
        for path, (obj, r) in zip(sources, builds):
            if r.returncode:
                failures['functions'].append('%s does not compile' % path)
                continue
            for name, selection in coff_function_defs(obj):
                if selection in (0, 1):  # not COMDAT, or COMDAT "no duplicates": a real (non-inline) definition
                    owners[name].append(rel(path))
        for name, fs in sorted(owners.items()):
            if len(fs) > 1:
                failures['functions'].append('%s is defined (non-inline) in %s' % (name, ', '.join(fs)))
    return failures


def self_test(no_compile=False):
    """Inject one violation of each kind into copies of the inputs; every check must catch its violation."""
    import copy
    manifest = json.load(open(os.path.join(ROOT, 'config', 'matched_functions.json')))['files']
    splits = load_splits(os.path.join(ROOT, 'config', 'splits.txt'))
    files = [f for f in splits if manifest.get(f) and splits[f]['init']]  # files with matches and initializers
    a_file, b_file = files[0], files[1]
    b_addr = '0x%08X' % splits[b_file]['text'][0]
    tmp = work_dir('integrity_selftest_')
    cases = []
    m = copy.deepcopy(manifest)
    m['src/SelfTest/NotInSplits.cpp'] = [{'address': b_addr, 'size': 4, 'symbol': 'SelfTest'}]
    cases.append(('files', 'a manifest file without a splits entry', m, splits, (), ()))
    m = copy.deepcopy(manifest)
    m[a_file].append({'address': b_addr, 'size': 4, 'symbol': 'SelfTest'})
    cases.append(('ownership', 'a function claimed by the wrong file', m, splits, (), ()))
    # a file set up from its initializer run alone (no text range) owns only the initializers it lists
    s = copy.deepcopy(splits)
    s[a_file]['text'] = None
    m = copy.deepcopy(manifest)
    m[a_file] = [e for e in m[a_file] if int(e['address'], 16) in s[a_file]['init']] + [
        {'address': b_addr, 'size': 4, 'symbol': 'SelfTest'}]
    cases.append(('ownership', 'an unlisted claim by a file without a range', m, s, (), ()))
    m = copy.deepcopy(manifest)
    m[a_file].append(dict(m[b_file][0]))
    cases.append(('claims', 'one address claimed by two files', m, splits, (), ()))
    m = copy.deepcopy(manifest)
    in_range = [e for e in m[a_file] if not e.get('folded') and splits[a_file]['text'][0] <= int(e['address'], 16) < splits[a_file]['text'][1]][0]
    in_range['folded'] = True
    cases.append(('ownership', 'an owned function disguised as folded', m, splits, (), ()))
    s = copy.deepcopy(splits)
    s[a_file]['init'], s[b_file]['init'] = s[b_file]['init'], s[a_file]['init']
    cases.append(('order', 'initializers assigned to the wrong files', manifest, s, (), ()))
    s = copy.deepcopy(splits)
    s[b_file]['text'] = (splits[a_file]['text'][0], splits[b_file]['text'][1])
    cases.append(('ranges', 'overlapping file ranges', manifest, s, (), ()))
    s = copy.deepcopy(splits)
    s[a_file]['init'] = s[a_file]['init'] + s[a_file]['init'][:1]
    cases.append(('ranges', 'one initializer listed twice for a file', manifest, s, (), ()))
    s = copy.deepcopy(splits)
    s[a_file]['bss'] = s[a_file]['bss'] + [(0x83900000, 0x83900040)]
    s[b_file]['data'] = s[b_file]['data'] + [(0x83900020, 0x83900060)]
    cases.append(('ranges', 'overlapping data ranges of two files', manifest, s, (), ()))
    s = copy.deepcopy(splits)
    s[a_file]['rdata'] = s[a_file]['rdata'] + [(0x83900000, 0x83900040)]
    cases.append(('ranges', 'an rdata range outside CD2\'s .rdata', manifest, s, (), ()))
    tdir = os.path.join(tmp, 'types')
    os.makedirs(tdir)
    open(os.path.join(tdir, 'dup.h'), 'w').write('namespace Fun_Runtime\n{\n    class Vec3 { float x; };\n}\n')
    cases.append(('types', 'a type defined twice', manifest, splits, (tdir,), ()))
    srcs = []
    for n in range(2):
        p = os.path.join(tmp, 'dup%d.cpp' % n)
        open(p, 'w').write('int SelfTestDuplicateFunction(int x) { return x + 1; }\n')
        srcs.append(p)
    cases.append(('functions', 'a non-inline function defined in two files', manifest, splits, (), srcs))
    disguised = os.path.join(tmp, 'notes.txt')  # binary content under a text name
    open(disguised, 'wb').write(b'MZ\x90\x00\x03\x00\x00\x00')
    cases.append(('binaries', 'a binary file disguised as .txt', manifest, splits, (), (disguised,)))
    flag_cases = []
    for n, text in enumerate(['%s /Ob2 /GL\n' % a_file, '%s plain\n' % a_file]):
        p = os.path.join(tmp, 'file_flags%d.txt' % n)
        open(p, 'w').write(text)
        flag_cases.append(p)
    m = copy.deepcopy(manifest)
    m[a_file][0] = dict(m[a_file][0], ltcg=True)
    cases.append(('flags', 'a compiler option outside the allowed ones', manifest, splits, (), flag_cases[0]))
    cases.append(('flags', 'an "ltcg" function in a plain object', m, splits, (), flag_cases[1]))
    mw = os.path.join(tmp, 'middleware.txt')
    open(mw, 'w').write('src/AI/   R4   # game code is never middleware\n')
    cases.append(('middleware', 'a rule waiver for game code', manifest, splits, (), mw))
    ok = True
    for check, what, m, s, roots, extra in cases:
        if check == 'functions' and no_compile:
            print('self-test %-10s %-45s %s' % (check, what, 'skipped (needs the XDK)'))
            continue
        if check == 'binaries':
            f = run(m, s, skip_compile=True, extra_files=extra)
        elif check == 'flags':
            f = run(m, s, skip_compile=True, flags_path=extra)
        elif check == 'middleware':
            f = run(m, s, skip_compile=True, middleware_path=extra)
        else:
            f = run(m, s, roots, extra, skip_compile=(check != 'functions'))
        caught = bool(f[check])
        ok &= caught
        print('self-test %-10s %-45s %s' % (check, what, 'caught' if caught else 'NOT CAUGHT'))
    return ok


def main():
    if '--self-test' in sys.argv:
        sys.exit(0 if self_test('--no-compile' in sys.argv) else 1)
    manifest = json.load(open(os.path.join(ROOT, 'config', 'matched_functions.json')))['files']
    splits = load_splits(os.path.join(ROOT, 'config', 'splits.txt'))
    no_compile = '--no-compile' in sys.argv
    failures = run(manifest, splits, skip_compile=no_compile)
    bad = 0
    for k, msgs in failures.items():
        print('%-10s %s' % (k, 'SKIPPED (needs the XDK)' if no_compile and k == 'functions' else 'PASS' if not msgs else 'FAIL'))
        for m in msgs:
            print('    ' + m)
        bad += len(msgs)
    print('\n%d files, %d claimed functions: %s' % (len(manifest), sum(len(v) for v in manifest.values()),
                                                     'integrity OK' if not bad else '%d problem(s)' % bad))
    print('%d source files set up in splits.txt' % len(splits))
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
