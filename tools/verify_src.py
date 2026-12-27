"""Verify every source file in src/ against the original game code.

usage: py -I tools/verify_src.py <path to extracted default.exe>

Reads config/matched_functions.json, compiles each listed source file with the Crackdown 2 compiler and flags, and
compares each listed function with the original, read at run time from your own extracted executable (nothing from the
game is stored in this repository). The executable must come from the title-update XEX, default_patched.xex (SHA1
EC7B163617CD725F50B0CCA665AAF943F9BC6D8A); never the unpatched base default.xex. Extract it with
`build/tools/bin/jeff.exe xex extract default_patched.xex` (jeff is built from source by tools/build_tools.ps1). The XDK
location defaults to the extracted XDK 9328; override with XDK_DIR.

Linker-filled fields (call targets, addresses of globals and strings) are masked in the byte comparison, and then
checked separately (tools/relocs.py): every relocation of an exact function must resolve to the CD2 address its
symbol stands for, consistently across the whole repository (one name, one address; one address, one name unless
declared in config/symbol_aliases.txt; constants and strings by content). A function that calls the wrong function
or reads the wrong global fails here even though its bytes match.
"""
import atexit, bisect, hashlib, json, mmap, os, re, shutil, struct, sys, tempfile, threading

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import buildcache  # noqa: E402
import coff  # noqa: E402
import cvtypes  # noqa: E402
import relocs  # noqa: E402

# every tool's working folders: build/cd2/tmp/<pid>_<prefix>... (build/ is ignored by git)
WORK_TMP = os.path.join(ROOT, 'build', 'cd2', 'tmp')
_pruned = []


def pid_alive(pid):
    """Whether process pid still runs (on Windows through the kernel's process table; elsewhere with signal 0). A
    process of another user that cannot be opened counts as running."""
    if os.name != 'nt':
        try:
            os.kill(pid, 0)
        except ProcessLookupError:
            return False
        except PermissionError:
            return True
        return True
    import ctypes
    k32 = ctypes.windll.kernel32
    h = k32.OpenProcess(0x1000, False, pid)  # PROCESS_QUERY_LIMITED_INFORMATION
    if not h:
        return k32.GetLastError() == 5  # ERROR_ACCESS_DENIED: it exists
    try:
        code = ctypes.c_ulong()
        return bool(k32.GetExitCodeProcess(h, ctypes.byref(code))) and code.value == 259  # STILL_ACTIVE
    finally:
        k32.CloseHandle(h)


def prune_work_dirs():
    """Remove the working folders of processes that no longer run (killed ones never reach their atexit), and any
    older than a week (a process id the system has since given to another process)."""
    import time
    for name in os.listdir(WORK_TMP):
        path = os.path.join(WORK_TMP, name)
        pid = int(name.split('_', 1)[0]) if name.split('_', 1)[0].isdigit() else None
        if pid is None or pid == os.getpid():
            continue  # not a working folder (they are named <pid>_...), or this process's own
        try:
            stale = not pid_alive(pid) or time.time() - os.path.getmtime(path) > 7 * 86400
        except OSError:
            continue
        if stale:
            shutil.rmtree(path, ignore_errors=True)


def work_dir(prefix):
    """A working folder private to this process, removed when it exits; folders left by processes that were killed
    are removed by the next tool that makes one (prune_work_dirs). Every tool makes its folders here, never in the
    system's temporary folder, where nothing would ever remove a killed process's folders."""
    os.makedirs(WORK_TMP, exist_ok=True)
    if not _pruned:
        _pruned.append(True)
        prune_work_dirs()
    d = tempfile.mkdtemp(prefix='%d_%s' % (os.getpid(), prefix), dir=WORK_TMP)
    atexit.register(shutil.rmtree, d, ignore_errors=True)
    return d


def local_config():
    """Machine-specific settings in local.json at the repository root (ignored by git): xdk, ruffking_pdb, burn_pdb.
    `tools/cd2.py config --xdk <dir>` writes it; environment variables override it."""
    try:
        return json.load(open(os.path.join(ROOT, 'local.json')))
    except (OSError, ValueError):
        return {}


# the extracted XDK 9328 (its bin\win32 holds the pinned compiler): XDK_DIR, else local.json's "xdk"
XDK = os.environ.get('XDK_DIR') or local_config().get('xdk') or ''
BIN = os.path.join(XDK, 'bin', 'win32')
# /Zp16: RuffKing's and Burn's PDBs record it for every game object. CD2's cAgencyBuggy::MakeNew (0x826E98D0) clears a
# 16-aligned member with a loop the compiler expands only when it knows that alignment; no other matched function changes
FLAGS = ['/nologo', '/c', '/Ox', '/Ob1', '/Zp16', '/Gy', '/GF', '/GR-', '/GS-', '/fp:fast', '/D_XBOX', '/DNDEBUG', '/W3']
EXPECTED_ENTRY = 0x823BF8C8  # title-update build
# builds a tool runs at once: CD2_WORKERS, else half the processors (at least 2). `cd2.py verify`, which runs every
# gate at the same time, sets CD2_WORKERS for them to their share (verify_workers)
WORKERS = max(1, int(os.environ.get('CD2_WORKERS') or max(2, (os.cpu_count() or 4) // 2)))


def verify_workers():
    """CD2_WORKERS for each of the gates `cd2.py verify` runs at once: as set, else a quarter of the processors (at
    least 2); about four of them build at the same time"""
    return int(os.environ.get('CD2_WORKERS') or max(2, (os.cpu_count() or 8) // 4))
# sections a matched function may be in: ordinary code, and the compiler's own sections for a file's dynamic
# initializers (.text$yc) and at-exit destructors (.text$yd). Code anywhere else did not come from ordinary source.
CODE_SECTIONS = ('.text', '.text$yc', '.text$yd')

# Compiler settings that differ from FLAGS for some objects (a library built with other settings, such as Lua with
# automatic inlining): maintainer-owned, one line per source file or directory (a path ending in /), each with its
# evidence. Only these options may appear; anything else is an error, so that no flag can change what a check proves.
FILE_FLAGS = os.path.join(ROOT, 'config', 'file_flags.txt')
# (a /D value is a name or number, or a quoted header name next to the file, for a library's configuration header such
# as Lua's LUA_USER_H; /O1 and /fp:precise are a library's optimization level and floating-point model, and /TP compiles
# a library's .c files as C++, as libjpeg's; /Oi enables the compiler's intrinsic implementations)
FILE_OPTION = re.compile(r'^(?:/Ob[012]|/O[12]|/Oi|/TP|/fp:(?:precise|fast|strict)|/D[A-Za-z_]\w*(?:=(?:[\w.]+|"\w+\.h"))?|plain)$')


_tables = {}


def remembered(path, parse):
    """parse(path), kept per process while the file's size and time stay the same: the gates ask for the flag and
    waiver tables for every file they check (reading them each time cost minutes per gate)"""
    try:
        st = os.stat(path)
    except OSError:
        return parse(path)
    key = (parse.__name__, os.path.abspath(path), st.st_mtime_ns, st.st_size)
    if key not in _tables:
        _tables[key] = parse(path)
    return list(_tables[key])


def load_file_flags(path=None):
    """[(repository path or directory ending in /, [options])] from config/file_flags.txt. Raises ValueError on an
    option outside FILE_OPTION or a line without options."""
    path = path or FILE_FLAGS
    if not os.path.exists(path):
        return []
    return remembered(path, _parse_file_flags)


def _parse_file_flags(path):
    out = []
    for n, line in enumerate(open(path), 1):
        body = line.split('#', 1)[0].split()
        if not body:
            continue
        if len(body) < 2:
            raise ValueError('%s line %d: a path without options' % (os.path.basename(path), n))
        bad = [o for o in body[1:] if not FILE_OPTION.match(o)]
        if bad:
            raise ValueError('%s line %d: option(s) not allowed: %s (allowed: /Ob0-2, /O1, /O2, /Oi, /TP, /fp:precise|fast|strict, /D<name>[=<value> or ="<header>.h"], plain)'
                             % (os.path.basename(path), n, ' '.join(bad)))
        out.append((body[0].replace('\\', '/'), body[1:]))
    return out


def _repo_path(src):
    p = os.path.abspath(os.path.join(ROOT, src))
    try:
        r = os.path.relpath(p, ROOT)
    except ValueError:  # another drive
        return None
    return None if r.startswith('..') else r.replace('\\', '/')


_file_options_cache = {}


def file_options(src, table=None):
    """The options config/file_flags.txt gives src (repository-relative or absolute): those of every directory entry
    that contains it, then its own entry. A file outside the repository (a self-test copy) has none."""
    r = _repo_path(src)
    if r is None:
        return []
    key = None
    if table is None:
        try:
            st = os.stat(FILE_FLAGS)
            key = (r, st.st_mtime_ns, st.st_size)
        except OSError:
            return []
        hit = _file_options_cache.get(key)
        if hit is not None:
            return list(hit)
        table = load_file_flags()
    out = []
    for p, opts in table:
        if r == p or (p.endswith('/') and r.startswith(p)):
            out += opts
    if key:
        if len(_file_options_cache) > 2048:
            _file_options_cache.clear()
        _file_options_cache[key] = tuple(out)
    return out


def file_flags(src, table=None):
    """The compiler flags src adds to FLAGS (later flags win, so /Ob2 replaces FLAGS' /Ob1)."""
    return [o for o in file_options(src, table) if o != 'plain']


def flags_for(src, table=None):
    return FLAGS + file_flags(src, table)


def compiled_as_c(src, table=None):
    """Whether src is compiled as C (a .c file without /TP in config/file_flags.txt): its symbols are exact C names."""
    return src.lower().endswith('.c') and '/TP' not in file_options(src, table)


def ltcg_built(src, table=None):
    """Whether CD2 built src's object with /GL. Not for C: CD2's Rich header lists objects of the 15.00.8153 C compiler
    but none of its LTCG C compiler. Not for a file marked plain in config/file_flags.txt. A plain object gets no LTCG
    gate, and its bodies are never shown to another file's LTCG model."""
    return not src.lower().endswith('.c') and 'plain' not in file_options(src, table)


# Middleware whose original source the repository holds (config/middleware.txt): maintainer-owned, one line per library
# directory under src/middleware/, naming the [match] rules that library's original source breaks, with the reason. A
# finding of a waived rule in a file of that directory does not block a match there; nothing else is waived, and no
# file outside src/middleware/ (game code) can be. R13 (vtables) and R18 (assembly) can never be waived.
MIDDLEWARE = os.path.join(ROOT, 'config', 'middleware.txt')
MIDDLEWARE_ROOT = 'src/middleware/'
WAIVABLE = ('R1', 'R2', 'R4', 'R17')


def load_middleware(path=None):
    """[(library directory ending in /, [waived rules])] from config/middleware.txt. Raises ValueError on a directory
    that is not one level below src/middleware/, a rule outside WAIVABLE, or a line without its reason."""
    path = path or MIDDLEWARE
    if not os.path.exists(path):
        return []
    return remembered(path, _parse_middleware)


def _parse_middleware(path):
    out = []
    for n, line in enumerate(open(path), 1):
        body, _, why = line.partition('#')
        body = body.split()
        if not body:
            continue
        where = '%s line %d' % (os.path.basename(path), n)
        d = body[0].replace('\\', '/')
        if not (d.startswith(MIDDLEWARE_ROOT) and d.endswith('/') and d.count('/') == MIDDLEWARE_ROOT.count('/') + 1):
            raise ValueError('%s: %s is not a library directory src/middleware/<library>/' % (where, body[0]))
        bad = [r for r in body[1:] if r not in WAIVABLE]
        if bad:
            raise ValueError('%s: rule(s) that cannot be waived: %s (allowed: %s)' % (where, ' '.join(bad),
                                                                                    ' '.join(WAIVABLE)))
        if not why.strip():
            raise ValueError('%s: a waiver without its reason (# why the original source breaks the rule)' % where)
        out.append((d, body[1:]))
    return out


def waived(src, rule, table=None):
    """Whether config/middleware.txt waives rule for src (a repository-relative path)."""
    r = _repo_path(src)
    if r is None:
        return False
    return any(r.startswith(d) and rule in rules for d, rules in (load_middleware() if table is None else table))


# the first character of a this-adjusting thunk's code after the function's scope: adjustors (private G/H, protected
# O/P, public W/X) and vtordisp thunks ($). The same characters also start template arguments (`H` int, `$0` a
# value), so a name is such a thunk only if dbghelp says so. A vcall thunk (`??_9`, "`vcall'") is not one: it is a
# thunk in its own right, not a copy of a named function.
THUNK_START = frozenset('GHOPWX$')
_thunks = {}


def is_thunk(name):
    """Whether name is an adjustor or vtordisp thunk of a function (dbghelp: "`adjustor{...}'", "`vtordisp{...}'")."""
    if name not in _thunks:
        try:
            u = undecorate(name)
            _thunks[name] = u.startswith('[thunk]:') and ('`adjustor{' in u or '`vtordisp' in u)
        except RuntimeError:
            _thunks[name] = False
    return _thunks[name]


def symbol_matches(symbol, name):
    """A manifest symbol names a compiled function: a mangled C++ name by its prefix (usually stopping before the
    argument list), a C name exactly (`resume` must not also name `resume_error` or `lua_resume`). A prefix that ends
    at `@@` (`?RetClass@cX@AI@@`) does not name the this-adjusting thunks of that function (`?RetClass@cX@AI@@WBA@...`),
    which a class with several vtables also compiles: a thunk is named only by a symbol that includes its code
    (`??_EcBloom@VFX@@WBI@`)."""
    if symbol[:1] != '?':
        return symbol == name
    if not name.startswith(symbol):
        return False
    return not (symbol[-2:] == '@@' and name[len(symbol):len(symbol) + 1] in THUNK_START and is_thunk(name))


class SymbolIndex:
    """Rows with a symbol column (or plain symbol strings) indexed for symbol_matches lookups, keeping their order"""

    def __init__(self, rows, name_at=1):
        self.by_name = {}
        for i, row in enumerate(rows):
            name = row if isinstance(row, str) else row[name_at]
            self.by_name.setdefault(name, []).append((i, row))
        self.names = sorted(self.by_name)
        self.hits = {}

    def matching(self, symbol):
        hit = self.hits.get(symbol)
        if hit is not None:
            return hit
        if symbol[:1] == '?':
            lo = bisect.bisect_left(self.names, symbol)
            hi = bisect.bisect_right(self.names, symbol + '\U0010ffff')
            out = []
            for name in self.names[lo:hi]:
                if symbol_matches(symbol, name):
                    out += self.by_name[name]
            out.sort(key=lambda p: p[0])
            hit = [row for _, row in out]
        else:
            hit = [row for _, row in self.by_name.get(symbol, ())]
        self.hits[symbol] = hit
        return hit


class ManifestIndex:
    """The symbols of a manifest's matched entries (those not marked work in progress), indexed for symbol_matches:
    a symbol names a compiled name only if it is a prefix of it, so naming() looks up the name's prefixes of each
    length some symbol has instead of testing all of the manifest's symbols (which, for every file's every
    reference, grew with the square of the manifest)."""

    def __init__(self, manifest):
        self.by_symbol = {}  # symbol -> [(place in the manifest, file, entry)]
        for i, (f, e) in enumerate((f, e) for f, entries in manifest['files'].items() for e in entries):
            if e.get('matching', True):
                self.by_symbol.setdefault(e['symbol'], []).append((i, f, e))
        self.lengths = sorted({len(s) for s in self.by_symbol})
        self._cache = {}

    def naming(self, name):
        """[(file, entry)] of the matched entries whose symbol names the compiled name (symbol_matches), in manifest
        order"""
        hit = self._cache.get(name)
        if hit is not None:
            return hit
        out = []
        for k in self.lengths:
            if k > len(name):
                break
            hits = self.by_symbol.get(name[:k])
            if hits and symbol_matches(name[:k], name):
                out += hits
        hit = self._cache[name] = [(f, e) for _, f, e in sorted(out, key=lambda h: h[0])]
        return hit


_indexes = []  # [(manifest, its ManifestIndex)], the most recent few


def manifest_index(manifest):
    """The ManifestIndex of a manifest dict, built once per dict (a caller that changes a manifest makes a new one)"""
    for m, index in _indexes:
        if m is manifest:
            return index
    index = ManifestIndex(manifest)
    _indexes[:] = [(manifest, index)] + _indexes[:7]
    return index


UNDECORATE_LOCK = threading.Lock()  # dbghelp is not thread-safe: every call of the process goes through undecorate()


def undecorate(name):
    """The C++ declaration a mangled name stands for (`public: virtual void __cdecl NS::cFoo::Bar(int)`), by Windows'
    own dbghelp.dll (the XDK ships no undname.exe; the project runs on Windows only). The only caller of
    UnDecorateSymbolName: with a second one behind a lock of its own (verify_ltcg.undecorated, until 2026-12-27) two
    threads could be in it at once, which gave a wrong name now and then (a virtual function taken for a plain one, so
    that the reference plan changed from run to run) or an access violation."""
    import ctypes
    buf = ctypes.create_string_buffer(4096)
    with UNDECORATE_LOCK:
        f = ctypes.windll.dbghelp.UnDecorateSymbolName
        f.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_uint32]
        n = f(name.encode('latin-1'), buf, len(buf), 0)
    if not n:
        raise RuntimeError('dbghelp cannot undecorate %s' % name)
    return buf.value.decode('latin-1')


def plain_member(name):
    """Whether a compiled function is a member function that is neither virtual nor static: the kind of function CD2
    cannot have put in a vtable."""
    return bool(name.startswith('?') and
                re.match(r'(?:public|protected|private): (?!virtual |static )', undecorate(name)))


def vtable_slot_problem(name, fact):
    """A matched function CD2 puts in a vtable (fact: the recorded `vtable` fact, or None) declared as a plain member
    function: its bytes match, but the class's vtable lacks the slot, or the function belongs to another class. None
    when there is nothing to report."""
    if not fact or not plain_member(name):
        return None
    return ('R13 (vtables from evidence): CD2 puts this function in a vtable (slot %d of the table at %s, %d table(s) '
            'in all), but it is declared as a plain member function: declare it virtual in that slot of the class that '
            'owns the table (AGENTS.md)' % (fact['slot'], fact['table'], fact['tables']))


def vtable_fact(address, symbol, references):
    """The `vtable` fact of a matched function, from the game's references (cd2.py game_references()): its lowest
    slot, that slot's table and how many tables hold it, or None when no vtable holds it. None as well for C
    functions, dynamic initializers and at-exit functions, which are never virtual (the tables that point at them, such
    as the CRT's initializer list, are not vtables), and for an address CD2 registers as a script method under the
    symbol's own name: a non-virtual method whose code was folded with a virtual's (cTimeOfDay::RetPeriod)."""
    if not symbol.startswith('?') or symbol.startswith('??__'):
        return None
    address = '0x%08X' % int(address, 16)
    tables = references['vtables'].get(address)
    if not tables:
        return None
    m = re.match(r'\?([A-Za-z_]\w*)@', symbol)
    if m and any(n == m.group(1) for _, n in references['names'].get(address, [])):
        return None
    table, slot, _ = min(tables, key=lambda t: t[1])
    return dict(table=table, slot=slot, tables=len(tables))


# a compiler failure that is about the file system, not the source: another process (a virus scanner, the indexer)
# briefly holding a file the compiler must open or write
TRANSIENT = ('C1083', 'C1085', 'Permission denied', 'being used by another process', 'Access is denied')


def run_compiler(cmd, **kw):
    """buildcache.run_tool of the compiler (capture_output, text), retried once after a transient file-system failure."""
    import time
    r = buildcache.run_tool(cmd, **kw)
    if r.returncode and any(t in r.stdout + r.stderr for t in TRANSIENT):
        time.sleep(1)
        r = buildcache.run_tool(cmd, **kw)
    return r


def toolchain_problems():
    """The XDK's files (named from BIN) whose SHA1 differs from config/toolchain.txt: empty when they are the pinned ones."""
    import hashlib
    if not XDK:
        return ['the XDK location is not set: run `py -I tools/cd2.py config --xdk <XDK dir>` '
                '(or set XDK_DIR to the extracted XDK 9328, the directory that holds bin\\win32)']
    problems = []
    for line in open(os.path.join(ROOT, 'config', 'toolchain.txt')):
        body = line.split('#', 1)[0].split()
        if len(body) != 2:
            continue
        want, name = body[0].upper(), body[1]
        path = os.path.normpath(os.path.join(BIN, name))
        if not os.path.exists(path):
            problems.append('%s is missing' % path)
        elif hashlib.sha1(open(path, 'rb').read()).hexdigest().upper() != want:
            problems.append('%s is not the pinned build (SHA1 %s expected)' % (path, want))
    return problems


def check_toolchain():
    """Exit unless the XDK compiler and linker are the pinned builds (config/toolchain.txt)."""
    problems = toolchain_problems()
    if problems:
        sys.exit('Wrong toolchain; results would not be comparable (set XDK_DIR to the extracted XDK 9328):\n  '
                 + '\n  '.join(problems))


# the image `cd2.py setup` extracts from default_patched.xex: SHA1 of every section's name, address and file bytes
# (what the tools read; the PE headers are left out), so that a damaged or different extraction is refused instead of
# compared against
IMAGE_SHA1 = '0C3091FF5BE77B8FC78D6474229193B598F6CC36'


def plain_command(src, obj, path=None, extra=()):
    """The command of the plain build of repository file src into obj, or of a modified copy of it at path: the same
    for every gate, so that they share its cached object. /I names src's own folder, where a copy's quoted #includes
    must still find the headers beside src (for src itself the compiler looks there first anyway)."""
    return ([os.path.join(BIN, 'cl.exe')] + flags_for(src) + ['/I' + os.path.dirname(os.path.join(ROOT, src))] + list(extra) +
            ['/Fo' + obj, path or os.path.join(ROOT, src)])


def compile_z7(src, out_dir, env, path=None):
    """A /Z7 build of src (or a modified copy at path) in out_dir, beside the gate's own (whose flags stay as pinned;
    /Z7 adds debug records only), for the sizes of its data (tools/cvtypes.py). Returns its path; exits on a compile
    error, as the gate's own build of the same source would have failed too."""
    obj = os.path.join(out_dir, os.path.basename(src) + '.z7.obj')
    r = buildcache.compile(plain_command(src, obj, path, ['/Z7']), env, run=run_compiler)
    if r.returncode:
        raise SystemExit('%s: compile error in the /Z7 build\n%s' % (src, r.stdout + r.stderr))
    return obj


def compile_sizes(src, out_dir, env, path=None):
    """{symbol: size} of the data src defines (compile_z7, tools/cvtypes.py). For a repository file the sizes are
    cached themselves (kind 'sizes', keyed as the /Z7 build and depending on the files it opened), so a hit needs
    neither the /Z7 object nor its parse."""
    cmd = plain_command(src, os.path.join(out_dir, os.path.basename(src) + '.z7.obj'), path, ['/Z7'])
    if not buildcache.cacheable(cmd[-1]):
        return cvtypes.data_sizes(compile_z7(src, out_dir, env, path))
    k = buildcache.key(cmd, env)
    base = buildcache.entry('sizes', k)
    rec = buildcache.lookup(base)
    if rec is None:
        with buildcache.building(base):
            rec = buildcache.lookup(base)
            if rec is None:
                buildcache.count('sizes_misses')
                sizes = cvtypes.data_sizes(compile_z7(src, out_dir, env, path))
                built = buildcache.lookup(buildcache.entry('', k))  # the /Z7 object's record: what its compile read
                if built is not None:
                    deps = built['deps'] if 'deps' in built else buildcache.dependency_set(built['deps_id'])
                    if deps is not None:
                        buildcache.store(base, {}, dict(deps=deps, source=cmd[-1], sizes=sizes))
                return sizes
    buildcache.count('sizes_hits')
    return rec['sizes']


def table_lookups(references):
    """(words_of, table_words) from the game's references (cd2.py game_references()): the CD2 words holding a
    function's address, and the number of words in CD2's table at an address (None if no table starts there)."""
    words = {int(a, 16): [int(t, 16) + 4 * slot for t, slot, _ in lst] for a, lst in references['vtables'].items()}
    tables = {int(t, 16): n for t, n in references.get('tables', {}).items()}
    return (lambda a: words.get(a, ())), tables.get


def game_tables(read):
    """(words_of, (table_words, own_slot)) for relocs.check_all_data, from the game: own_slot(file, word address) says
    the function CD2's word there points at lies in the file's text range (config/splits.txt)."""
    import cd2  # the game's tables and the split ranges
    words_of, table_words = table_lookups(cd2.game_references())
    splits = cd2.load_splits(cd2.SPLITS)

    def own_slot(f, a):
        try:
            return cd2.owner(struct.unpack('>I', read(a, 4))[0], splits) == f
        except (ValueError, struct.error):
            return False
    return words_of, (table_words, own_slot)


def coverage_figures(reached, file_objs, npointers, entries=(), splits=None):
    """How much of the data the files define is located in CD2 and checked (the rest no matched function, pointer or
    anchor reaches yet), and how many files have data ranges in splits.txt: dict(located, defined, pointers[, ranged,
    files])"""
    defined = {relocs.data_key(f, n, o) for f, o in file_objs for n in o.data_names()}
    located = {relocs.data_key(f, sym, o) for f, sym, addr, o, d in reached}
    located |= {relocs.data_key(f, sym, o) for f, fn, sym, addr, kind, off, o in entries
                if relocs.is_string(sym) or relocs.is_constant(sym)}
    out = dict(located=len(located & defined), defined=len(defined), pointers=npointers)
    if splits is not None:
        out.update(ranged=sum(1 for s in splits.values() if any(s[k] for k in relocs.DATA_RANGES)), files=len(splits))
    return out


def data_coverage(reached, file_objs, npointers, entries=(), splits=None):
    """The data line of a gate's summary (coverage_figures)"""
    c = coverage_figures(reached, file_objs, npointers, entries, splits)
    line = 'data: %(located)d of the %(defined)d data symbols the files define located in CD2 and checked (%(pointers)d ' \
           'pointers in them)' % c
    if splits is not None:
        line += '; %(ranged)d of %(files)d files have data ranges' % c
    return line


def data_splits():
    """config/splits.txt as tools/check_integrity.py reads it, for relocs.check_ownership"""
    from check_integrity import load_splits  # it imports this module
    return load_splits(os.path.join(ROOT, 'config', 'splits.txt'))


def game_data_check(read):
    """relocs.check_all_data's check against CD2's bytes"""
    return lambda f, sym, addr, obj, d: relocs.check_data(f, sym, addr, d, read, obj)


def pe_reader(exe):
    """(read(va, n), entry point) of the extracted game image (bytes, or a memory map of the file: game_image). Exits
    unless it is the image setup extracts."""
    pe = struct.unpack('<I', exe[0x3C:0x40])[0]
    nsec = struct.unpack('<H', exe[pe + 6:pe + 8])[0]
    optsz = struct.unpack('<H', exe[pe + 20:pe + 22])[0]
    base = struct.unpack('<I', exe[pe + 24 + 28:pe + 24 + 32])[0]
    entry = base + struct.unpack('<I', exe[pe + 24 + 16:pe + 24 + 20])[0]
    secs = []
    digest, view = hashlib.sha1(), memoryview(exe)
    for i in range(nsec):
        o = pe + 24 + optsz + i * 40
        vs, va, rs, ra = struct.unpack('<IIII', exe[o + 8:o + 24])
        secs.append((base + va, rs, ra))
        # the section's name, address and size, then its bytes (hashed in place: no copy of the section)
        digest.update(exe[o:o + 8] + struct.pack('<II', base + va, rs))
        digest.update(view[ra:ra + rs])
    view.release()
    if digest.hexdigest().upper() != IMAGE_SHA1:
        raise SystemExit('The extracted game image is not the one `py -I tools/cd2.py setup` extracts from '
                         'default_patched.xex (section digest %s, expected %s): delete build/cd2/orig and run setup '
                         'again with the patched XEX.' % (digest.hexdigest().upper(), IMAGE_SHA1))

    def read(va, size):
        for sva, rs, ra in secs:
            if sva <= va < sva + rs:
                return exe[ra + va - sva: ra + va - sva + size]
        raise ValueError('address %08X not in any section' % va)
    return read, entry


_images, _images_lock = {}, threading.Lock()


def game_file(path):
    """The extracted game at path, mapped into memory once per process: its pages are the system's file cache, which
    every process reading the game shares, instead of a copy of 21 MB in each"""
    path = os.path.abspath(path)
    with _images_lock:
        if path not in _images:
            with open(path, 'rb') as fh:
                _images[path] = mmap.mmap(fh.fileno(), 0, access=mmap.ACCESS_READ)
        return _images[path]


_readers = {}


def game_image(path):
    """pe_reader(game_file(path)), checked once per process"""
    path = os.path.abspath(path)
    image = game_file(path)
    with _images_lock:
        if path not in _readers:
            _readers[path] = pe_reader(image)
        return _readers[path]


def self_test(read, env):
    """Prove the relocation check catches what the byte comparison cannot. Returns True if every case is caught."""
    ok = True
    tmp = work_dir('verify_selftest_')
    # 1. end to end: a tail call to the wrong function with the same signature
    src = os.path.join(ROOT, 'src', 'VFX', 'cAmbientVFXSpawner.cpp')
    text = open(src).read()
    old = ('    void cAmbientVFXSpawner::OnBecomeRelevantToPlayer()\n    {\n        if (!RetAmbientVFXPrototype()->m_bRandSpawn)\n'
           '            return;\n        CalcRandInitSpawnTime();\n    }\n')
    if text.count(old) != 1:
        print('self-test: cannot find OnBecomeRelevantToPlayer in %s (update the self-test)' % src)
        return False
    bad = os.path.join(tmp, 'wrong_callee.cpp')
    open(bad, 'w').write(text.replace(old, old.replace('CalcRandInitSpawnTime();', 'CalcRandRespawnTime();')))
    obj = os.path.join(tmp, 'wrong_callee.obj')
    buildcache.run_tool([os.path.join(BIN, 'cl.exe')] + FLAGS + ['/I' + os.path.dirname(src), '/Fo' + obj, bad],
                        env=env, check=True)
    va, size = 0x827F9498, 24
    name = [n for n, c, rel in coff.functions(obj) if '?OnBecomeRelevantToPlayer@cAmbientVFXSpawner@' in n][0]
    code, rel = [(c, rel) for n, c, rel in coff.functions(obj) if n == name][0]
    bytes_exact = coff.compare(code, read(va, size), rel)[0]
    robj = relocs.Obj(obj)
    res, _ = relocs.resolve(robj, name, read(va, size), va)
    known = {n: a for n, a in ((x, 0x827F94C0) for x in robj.functions() if '?CalcRandInitSpawnTime@' in x)}
    known.update({x: 0x827F9598 for x in robj.functions() if '?CalcRandRespawnTime@' in x})
    probs = relocs.check_consistency([('selftest', name, s, a, k, o, robj) for s, a, k, o in res], read, {}, known)
    caught = bool(probs)
    print('self-test wrong callee (bytes %s): %s' % ('still match' if bytes_exact else 'differ', 'caught' if caught else 'NOT CAUGHT'))
    ok &= caught and bytes_exact
    # 1b. end to end: a relocated instruction whose register differs (CD2's lwz r3 made lwz r4: RetClass would return
    # garbage). The relocation patches only the 16-bit immediate, so the comparison must still see the register.
    src = os.path.join(ROOT, 'src', 'Audio', 'cVOAScheduler.cpp')
    obj = os.path.join(tmp, 'register.obj')
    buildcache.run_tool([os.path.join(BIN, 'cl.exe')] + flags_for('src/Audio/cVOAScheduler.cpp') + ['/Fo' + obj, src],
                        env=env, check=True)
    va, size = 0x82836DF0, 12
    hit = [(c, rel) for n, c, rel in coff.functions(obj) if n.startswith('?RetClass@cVOAScheduler@Audio@@')]
    target = bytearray(read(va, size))
    if len(hit) != 1 or target[4] >> 2 != 32 or (struct.unpack_from('>I', target, 4)[0] >> 21) & 31 != 3:
        print('self-test: cVOAScheduler::RetClass is not `lis; lwz r3; blr` at %08X (update the self-test)' % va)
        return False
    code, rel = hit[0]
    exact = coff.compare(code, bytes(target), rel)[0]
    struct.pack_into('>I', target, 4, struct.unpack_from('>I', target, 4)[0] & ~(31 << 21) | (4 << 21))
    caught = exact and not coff.compare(code, bytes(target), rel)[0]
    print('self-test %-32s %s' % ('register in a relocated word', 'caught' if caught else 'NOT CAUGHT'))
    ok &= caught
    # 2. synthetic cases
    class _O:
        def symbol_bytes(self, name, n):
            return None
    o = _O()
    cases = [
        ('one address under two names', [('a', 'f', '?Foo@@YAXXZ', 0x82000000, 'call', 0, o), ('b', 'g', '?Bar@@YAXXZ', 0x82000000, 'call', 0, o)]),
        ('one name at two addresses', [('a', 'f', '?Foo@@YAXXZ', 0x82000000, 'call', 0, o), ('b', 'g', '?Foo@@YAXXZ', 0x82000010, 'call', 0, o)]),
        ('Ext_ name with the wrong address', [('a', 'f', 'Ext_82000010', 0x82000000, 'call', 0, o)]),
        ('constant with the wrong value', [('a', 'f', '__real@3f800000', 0x827F9748, 'data', 0, o)]),
    ]
    for what, entries in cases:
        caught = bool(relocs.check_consistency(entries, read, {}, {}))
        ok &= caught
        print('self-test %-32s %s' % (what, 'caught' if caught else 'NOT CAUGHT'))
    # 3. not an error: a name with internal linkage (each file's own copy, like Ret_OK) at a different address per file
    class _S(_O):
        internal = {'?Ret_OK@@3VRetVal@Fun_Runtime@@B'}
    s = _S()
    entries = [('a', 'f', '?Ret_OK@@3VRetVal@Fun_Runtime@@B', 0x82000000, 'data', 0, s),
               ('b', 'g', '?Ret_OK@@3VRetVal@Fun_Runtime@@B', 0x82000010, 'data', 0, s)]
    accepted = not relocs.check_consistency(entries, read, {}, {})
    ok &= accepted
    print('self-test %-32s %s' % ('per-file static at two addresses', 'accepted' if accepted else 'WRONGLY REJECTED'))
    # 4. a matched function with internal linkage (a header static's at-exit destructor): each file's reference must
    # reach that file's own manifest entry (relocs.known_key), and within a file two internal names cannot share an address
    fn = '??__FgRandGen@CHARACTER@@YAXXZ'

    class _F(_O):
        internal = {fn, '?fSlopeDotLimit@CHARACTER@@3MB', '?fStepDotLimit@CHARACTER@@3MB'}
    s = _F()
    known = {relocs.known_key('a', fn, s): 0x83000000, relocs.known_key('b', fn, s): 0x83000010}
    own = [('a', 'f', fn, 0x83000000, 'address', 0, s), ('b', 'g', fn, 0x83000010, 'address', 0, s)]
    accepted = not relocs.check_consistency(own, read, {}, known)
    ok &= accepted
    print('self-test %-32s %s' % ('per-file function, own copies', 'accepted' if accepted else 'WRONGLY REJECTED'))
    for what, entries in (
            ('per-file function, other copy', [('a', 'f', fn, 0x83000010, 'address', 0, s)]),
            ('two statics at one address', [('a', 'f', '?fSlopeDotLimit@CHARACTER@@3MB', 0x83800000, 'store', 0, s),
                                            ('a', 'g', '?fStepDotLimit@CHARACTER@@3MB', 0x83800000, 'store', 0, s)])):
        caught = bool(relocs.check_consistency(entries, read, {}, known))
        ok &= caught
        print('self-test %-32s %s' % (what, 'caught' if caught else 'NOT CAUGHT'))
    # 5. one file's internal datum at two addresses (relocs.identical_copies, only for relocs.LTCG_SHARED_COPIES):
    # CD2's g_GlobalConstants copies at 0x830ACBD8 (every IsA reads it, LTCG having inlined cClass::HasAncestor from
    # one object), 0x830B7F30 (the inlined StopEmitters reads it), 0x830B0910 (the inlined cFaceAgent constructor reads
    # it), 0x830B1B30 (the inlined cRandGen::FRandx reads it), 0x830AE8B0, 0x832063EC,
    # 0x830AEA60 and 0x830AEEF0 (the script-method Invoke bodies read them) and 0x830ADF6C (cLongDistancePropManager's own) hold the
    # same 0x2C bytes, so the own copy with any of the
    # shared ones is one datum; a copy that differs, two
    # identical copies neither of them a shared one, a second unlisted copy, an unlisted name, a datum without an exact
    # size and a function are still caught
    gc = '?g_GlobalConstants@Fun_Runtime@@3UtGlobalConstants@1@A'
    other = '?fOther@@3UtGlobalConstants@Fun_Runtime@@A'

    class _D(_O):
        internal = {gc, other, fn}

        def __init__(self, size, exact=True):
            self.size, self.exact = size, exact

        def data_symbol(self, name):
            return dict(data=None, size=self.size, exact=self.exact, comdat=False, relocations=[]) \
                if name in (gc, other) else None
    pat = read(0x830ACBD8, 0x2C)
    third = next(a for a in range(0x83080000, 0x830AC000, 4) if read(a, 0x2C) == pat)  # another object's copy
    for what, name, obj, addrs, want in (
            ('static, identical copies', gc, _D(0x2C), (0x830ACBD8, 0x830ADF6C), False),
            ('static, second shared copy', gc, _D(0x2C), (0x830B7F30, 0x830ADF6C), False),
            ('static, both shared copies', gc, _D(0x2C), (0x830ACBD8, 0x830B7F30, 0x830ADF6C), False),
            ('static, third shared copy', gc, _D(0x2C), (0x830ACBD8, 0x830B0910, 0x830ADF6C), False),
            ('static, fourth shared copy', gc, _D(0x2C), (0x830B1B30, 0x830ADF6C), False),
            ('static, fifth shared copy', gc, _D(0x2C), (0x830AE8B0, 0x830ADF6C), False),
            ('static, sixth shared copy', gc, _D(0x2C), (0x832063EC, 0x830ADF6C), False),
            ('static, seventh shared copy', gc, _D(0x2C), (0x830AEA60, 0x830ADF6C), False),
            ('static, eighth shared copy', gc, _D(0x2C), (0x830AEEF0, 0x830ADF6C), False),
            ('static, shared and two others', gc, _D(0x2C), (0x830B7F30, 0x830ADF6C, third), True),
            ('static, copies that differ', gc, _D(0x2C), (0x830ACBD8, 0x830ACBDC), True),
            ('static, not the shared copy', gc, _D(0x2C), (third, 0x830ADF6C), True),
            ('static, three copies', gc, _D(0x2C), (0x830ACBD8, 0x830ADF6C, third), True),
            ('unlisted static, same bytes', other, _D(0x2C), (0x830ACBD8, 0x830ADF6C), True),
            ('static of unknown size', gc, _D(0x2C, exact=False), (0x830ACBD8, 0x830ADF6C), True)):
        entries = [('a', 'f%d' % k, name, x, 'data', 0, obj) for k, x in enumerate(addrs)]
        got = bool(relocs.check_consistency(entries, read, {}, {}))
        ok &= got == want
        print('self-test %-32s %s' % (what, ('caught' if got else 'NOT CAUGHT') if want else
                                       ('WRONGLY REJECTED' if got else 'accepted')))
    entries = [('a', 'f', fn, 0x830ACBD8, 'address', 0, _D(0x2C)), ('a', 'g', fn, 0x830ADF6C, 'address', 0, _D(0x2C))]
    caught = bool(relocs.check_consistency(entries, read, {}, {}))
    ok &= caught
    print('self-test %-32s %s' % ('per-file function at two addresses', 'caught' if caught else 'NOT CAUGHT'))
    data_ok = data_self_test(read, env, tmp)
    owner_ok = ownership_self_test(read, env, tmp)
    return cache_self_test(env, tmp) and owner_ok and data_ok and ok


def ownership_self_test(read, env, tmp):
    """Data ownership (relocs.check_ownership) against ranges proposed from a file's own located data (cd2.py
    datasplits): those ranges hold it; the same ranges moved past the data, or given to another file, must not."""
    import cd2
    src = 'src/AI/cChaseBehaviour.cpp'
    _, _, reached = file_checks(src, None, read, env, os.path.join(tmp, 'owner'), splits={})
    ranges, folded = cd2.propose_data_ranges(reached)

    def splits_with(owner, rs):
        entry = dict((k, [(s, e) for kind, s, e, _, _, _ in rs if kind == k]) for k in relocs.DATA_RANGES)
        entry['folded'] = folded.get(src, [])
        return {owner: entry, src: dict(entry) if owner == src else dict((k, []) for k in relocs.DATA_RANGES)}
    moved = [(k, s + 0x1000, e + 0x1000, n, x, y) for k, s, e, n, x, y in ranges.get(src, [])]
    results = [("the file's own data ranges", not relocs.check_ownership(reached, splits_with(src, ranges.get(src, []))),
                'accepted'),
               ('data ranges moved past the data', bool(relocs.check_ownership(reached, splits_with(src, moved))), 'caught'),
               ("its data in another file's range", bool(relocs.check_ownership(
                   reached, splits_with('src/SelfTest/Other.cpp', ranges.get(src, [])))), 'caught')]
    ok = bool(ranges.get(src))
    if not ok:
        print('self-test %-32s cannot plant it: %s has no located data (update the self-test)' % ('data ownership', src))
    for what, good, word in results:
        ok &= good
        print('self-test %-32s %s' % (what, word if good else 'WRONGLY REJECTED' if word == 'accepted' else 'NOT CAUGHT'))
    return ok


def cache_self_test(env, tmp):
    """The build cache (tools/buildcache.py) reuses an object only while nothing the compiler read has changed, and a
    reused object is the one a fresh build gives, but for what no gate reads: the COFF time stamp, and the .debug$S
    record naming the object file (a reused object keeps its first build's name)."""
    saved = buildcache.CACHE, os.environ.pop('CD2_NO_CACHE', None)
    buildcache.CACHE = os.path.join(tmp, 'cache')
    src = 'src/AI/cChaseBehaviour.cpp'

    def build(n):  # objects of equally long names, so that the sections lie at the same offsets
        obj = os.path.join(tmp, 'cache_%d.obj' % n)
        r = buildcache.compile([os.path.join(BIN, 'cl.exe')] + flags_for(src) + ['/Fo' + obj, os.path.join(ROOT, src)], env)
        with open(obj, 'rb') as fh:
            b = bytearray(fh.read())
        b[4:8] = bytes(4)
        nsec, opt = struct.unpack_from('<HH', b, 2)[0], struct.unpack_from('<H', b, 16)[0]
        for i in range(nsec):
            o = 20 + opt + 40 * i
            if b[o:o + 8].rstrip(b'\0') == b'.debug$S':
                size, raw = struct.unpack_from('<II', b, o + 16)
                b[raw:raw + size] = bytes(size)
        return r.returncode, bytes(b)
    try:
        before = dict(buildcache.stats)
        _, first = build(1)
        _, second = build(2)
        reused = buildcache.stats['hits'] == before['hits'] + 1 and buildcache.stats['misses'] == before['misses'] + 1
        os.environ['CD2_NO_CACHE'] = '1'
        _, fresh = build(3)
        del os.environ['CD2_NO_CACHE']
        same = first == second == fresh
        # a header the compiler read now hashes differently: the entry must not be reused
        real = buildcache.file_sha
        buildcache.file_sha = lambda p: 'changed' if p.lower().endswith('aiconstants.h') else real(p)
        try:
            build(4)
        finally:
            buildcache.file_sha = real
        missed = buildcache.stats['misses'] == before['misses'] + 2
    finally:
        buildcache.CACHE = saved[0]
        if saved[1] is not None:
            os.environ['CD2_NO_CACHE'] = saved[1]
    for what, good, word in (('cache reuses an unchanged build', reused, 'accepted'),
                             ('cached object equals a fresh one', same, 'accepted'),
                             ('cache misses a changed header', missed, 'caught')):
        print('self-test %-32s %s' % (what, word if good else 'WRONGLY REJECTED' if word == 'accepted' else 'NOT CAUGHT'))
    return reused and same and missed


# Data plants: a shadowing copy of a header beside a copy of the source (its quoted #include finds the copy first)
# changes only data that one of the file's matched functions reaches; that function's bytes stay exact. Each is
# (what, source, header (under include/, or beside the source), old, new, the matched function that must stay exact,
# and optionally an edit of the source copy (old, new)).
DATA_PLANTS = [
    # a header constant the matched fPOINT_LOCK_RADIUS_SQ initializer loads: only its initialized value changes
    ('a changed initial value', 'src/AI/cChaseBehaviour.cpp', 'AI/aiconstants.h',
     'static const float fPOINT_LOCK_RADIUS = fCHARACTER_HALF_HEIGHT;',
     'static const float fPOINT_LOCK_RADIUS = fCHARACTER_HALF_HEIGHT * 2.0f;', '??__EfPOINT_LOCK_RADIUS_SQ@'),
    # the same constant left zero-initialized: CD2 initializes it, the initializer still loads it the same way
    ('zero where CD2 initializes', 'src/AI/cChaseBehaviour.cpp', 'AI/aiconstants.h',
     'static const float fPOINT_LOCK_RADIUS = fCHARACTER_HALF_HEIGHT;', 'static float fPOINT_LOCK_RADIUS;',
     '??__EfPOINT_LOCK_RADIUS_SQ@'),
    # two virtuals of the spawner base swapped: the factory still stores the same table, whose slots now name the
    # matched CanSpawn and OnVFXFinished overrides at each other's places
    ('two virtual slots swapped', 'src/VFX/cLinkedVFXSpawner.cpp', 'VFX/cAmbientVFXSpawner.h',
     '        virtual bool CanSpawn() const { return m_bRelevantToPlayer != 0; }\n'
     '        virtual void OnVFXFinished() { ReleaseVFX(); }\n',
     '        virtual void OnVFXFinished() { ReleaseVFX(); }\n'
     '        virtual bool CanSpawn() const { return m_bRelevantToPlayer != 0; }\n', '?MakeNew@cLinkedVFXSpawner@'),
    # the updraft zone's last two virtuals dropped (RetClassName's body too): the factory stores a table two slots
    # shorter than CD2's, whose next word is this file's RetClassName
    ('a table missing its last slots', 'src/CHARACTER/cWingSuitUpdraftZone.cpp', 'CHARACTER/cWingSuitUpdraftZone.h',
     '        virtual const char *RetClassName() const;\n        virtual void Destruct();\n', '',
     '?MakeNew@cWingSuitUpdraftZone@',
     ('    const char *cWingSuitUpdraftZone::RetClassName() const\n    {\n        return "cWingSuitUpdraftZone";\n'
      '    }\n\n', '')),
    # a virtual inserted in the base before RetClass and IsA: the table no matched function stores is located only
    # through its own matched virtuals, and two of three now place it a slot early, where RetClassName's is wrong
    ('an anchored table shifted', 'src/cNetGameAIVehicleSpawnPoint.cpp', 'unknown/cNetGameAISpawnPoint.h',
     '        virtual const Fun_Runtime::cClass &RetClass() const;\n',
     '        virtual void VerifyDataPlant();\n        virtual const Fun_Runtime::cClass &RetClass() const;\n',
     '?RetClassName@cNetGameAIVehicleSpawnPoint@'),
    # a libjpeg message changed after its 64th byte, reached through the message table jpeg_std_error installs
    ('a long string changed late', 'src/middleware/libjpeg/jerror.c', 'src/middleware/libjpeg/jerror.h',
     '"Adobe APP14 marker: version %d, flags 0x%04x 0x%04x, transform %d"',
     '"Adobe APP14 marker: version %d, flags 0x%04x 0x%04x, transform %u"', '?jpeg_std_error@@'),
]


def plant_copy(d, src, hdr, old, new, src_edit=None):
    """A copy of src beside a copy of hdr (under include/, or a repository path beside the source) with old replaced
    by new, and src_edit (old, new) applied to the copy of src; returns the copy's path, or None if an old text is
    not there exactly once (the self-test needs updating)."""
    def edit(text, old, new):
        nl = '\r\n' if '\r\n' in text else '\n'  # a checkout may have either line ending
        old, new = old.replace('\n', nl), new.replace('\n', nl)
        return text.replace(old, new) if text.count(old) == 1 else None
    beside = hdr.startswith('src/')
    hpath = os.path.join(ROOT, hdr) if beside else os.path.join(ROOT, 'include', hdr)
    text = edit(open(hpath, newline='').read(), old, new)
    stext = open(os.path.join(ROOT, src), newline='').read()
    if src_edit:
        stext = edit(stext, *src_edit)
    if text is None or stext is None:
        return None
    target = os.path.join(d, os.path.basename(hdr) if beside else hdr)
    os.makedirs(os.path.dirname(target), exist_ok=True)
    open(target, 'w', newline='').write(text)
    path = os.path.join(d, os.path.basename(src))
    open(path, 'w', newline='').write(stext)
    return path


def file_checks(src, path, read, env, d, splits=None):
    """The plain gate's checks on one file's matched functions alone, compiled from path (a modified copy) or the
    repository: (names of its exact functions, problems, the data located). splits: data ranges to check ownership against (default
    config/splits.txt)."""
    manifest = json.load(open(os.path.join(ROOT, 'config', 'matched_functions.json')))
    os.makedirs(d, exist_ok=True)
    obj = os.path.join(d, os.path.basename(src) + '.obj')
    r = buildcache.compile(plain_command(src, obj, path), env)
    if r.returncode:
        return set(), ['compile error'], []
    compiled = coff.functions(obj)
    compiled_index = SymbolIndex(compiled, 0)
    robj = relocs.Obj(obj, compile_sizes(src, d, env, path))
    entries, known, exact = [], {}, set()
    for f in manifest['files'][src]:
        found = compiled_index.matching(f['symbol'])
        if f.get('ltcg') or not f.get('matching', True) or not found:
            continue
        name, code, rel = found[0]
        va, size = int(f['address'], 16), f['size']
        if coff.compare(code, read(va, size), rel)[0]:
            exact.add(name)
            known[relocs.known_key(src, name, robj)] = va
            res, _ = relocs.resolve(robj, name, read(va, size), va)
            entries += [(src, name, sym, addr, kind, off, robj) for sym, addr, kind, off in res]
    words_of, tables = game_tables(read)
    reached, problems = relocs.check_all_data(entries, game_data_check(read), tables=tables,
                                              anchors=([(src, robj)], {k: v for k, v in known.items() if isinstance(k, str)},
                                                       words_of))
    problems += relocs.check_ownership(reached, splits if splits is not None else data_splits())
    problems += relocs.check_consistency(entries, read, relocs.load_aliases(os.path.join(ROOT, 'config', 'symbol_aliases.txt')), known)
    return exact, problems, reached


def data_self_test(read, env, tmp):
    """Each data plant must add a problem to its file's own (the unmodified file's open problems do not count) while
    the function reaching the data stays byte-exact."""
    ok = True
    for k, (what, src, hdr, old, new, user, *src_edit) in enumerate(DATA_PLANTS):
        d = os.path.join(tmp, 'data_%d' % k)
        path = plant_copy(d, src, hdr, old, new, *src_edit)
        if path is None:
            print('self-test %-32s cannot plant it in %s (update the self-test)' % (what, hdr))
            ok = False
            continue
        _, before, _ = file_checks(src, None, read, env, os.path.join(d, 'clean'))
        exact, after, _ = file_checks(src, path, read, env, os.path.join(d, 'planted'))
        valid = any(n.startswith(user) for n in exact)
        caught = valid and bool(set(after) - set(before))
        ok &= caught
        print('self-test %-32s %s' % (what, 'caught' if caught else 'NOT CAUGHT' if valid else
                                      'NOT A VALID PLANT (%s no longer exact)' % user))
    return ok


def main():
    args = [a for a in sys.argv[1:] if a != '--self-test']
    if len(args) != 1:
        print(__doc__)
        sys.exit(2)
    check_toolchain()
    read, entry = game_image(args[0])
    if entry != EXPECTED_ENTRY:
        sys.exit('This executable has entry %08X, not the title-update build (%08X). Use the patched XEX only.' % (entry, EXPECTED_ENTRY))
    if '--self-test' in sys.argv:
        env = dict(os.environ, PATH=BIN + ';' + os.environ['PATH'],
                   INCLUDE=os.path.join(XDK, 'include', 'xbox') + ';' + os.path.join(ROOT, 'include'))
        sys.exit(0 if self_test(read, env) else 1)
    env = dict(os.environ, PATH=BIN + ';' + os.environ['PATH'],
               INCLUDE=os.path.join(XDK, 'include', 'xbox') + ';' + os.path.join(ROOT, 'include'))
    g = plain_gate(read, env)
    problems, entries, reached = g['problems'], g['entries'], g['reached']
    splits = data_splits()
    problems += relocs.check_ownership(reached, splits)
    problems += relocs.check_consistency(entries, read, relocs.load_aliases(os.path.join(ROOT, 'config', 'symbol_aliases.txt')),
                                         g['known'])
    print('\n%d of %d matched functions are exact; %d work-in-progress function(s) tracked' % (g['ok'], g['total'], g['pending']))
    print('relocation targets: %d references in %d exact functions checked; %s'
          % (g['nrefs'], g['nfuncs'], 'all consistent' if not problems else '%d PROBLEM(S):' % len(problems)))
    print(data_coverage(reached, g['file_objs'], len(entries) - g['nrefs'], entries, splits))
    for p in problems:
        print('  ' + p)
    sys.exit(0 if g['ok'] == g['total'] and not problems else 1)


def plain_gate(read, env, out=print):
    """The plain gate's builds and checks up to the data: every file of the manifest compiled (with the sizes of its
    data), its functions compared, the references of the exact ones resolved, and the data they reach located and
    checked (relocs.check_all_data). out prints the per-function lines. Returns dict(ok, total, pending, nfuncs,
    nrefs, entries, problems, known, file_objs, reached); the caller adds the ownership and consistency checks."""
    manifest = json.load(open(os.path.join(ROOT, 'config', 'matched_functions.json')))
    tmp = work_dir('verify_')
    total = ok = pending = 0
    entries, problems, known, nfuncs, file_objs = [], [], {}, 0, []

    def build(src):
        """The gate's build of src and the sizes of its data, in a directory of its own"""
        d = os.path.join(tmp, re.sub(r'\W', '_', os.path.splitext(src)[0]))
        os.makedirs(d)
        obj = os.path.join(d, os.path.basename(src) + '.obj')
        r = buildcache.compile(plain_command(src, obj), env)
        if r.returncode:
            return None, r.stdout + r.stderr
        return obj, compile_sizes(src, d, env)
    import concurrent.futures
    with concurrent.futures.ThreadPoolExecutor(max_workers=WORKERS) as pool:
        builds = dict(zip(manifest['files'], pool.map(build, manifest['files'])))
    for src, funcs in manifest['files'].items():
        obj, sizes = builds[src]
        if obj is None:
            out('%s: COMPILE ERROR\n%s' % (src, sizes))
            total += len(funcs)
            continue
        compiled = coff.functions(obj)
        compiled_index = SymbolIndex(compiled, 0)
        robj = relocs.Obj(obj, sizes)
        file_objs.append((src, robj))
        out(src)
        for f in funcs:
            va, size = int(f['address'], 16), f['size']
            found = compiled_index.matching(f['symbol'])
            if found and f.get('matching', True):
                known[relocs.known_key(src, found[0][0], robj)] = va
            if f.get('ltcg') and not ltcg_built(src):  # a plain object has no LTCG build to be exact in
                total += f.get('matching', True)
                out('  %08X  %4d bytes  %-8s %s' % (va, size, 'INVALID', f['symbol'] + '   [marked "ltcg" in a plain '
                                                    'object: see ltcg_built()]'))
                continue
            if f.get('ltcg'):  # exact only under LTCG: checked by tools/verify_ltcg.py
                out('  %08X  %4d bytes  %-8s %s' % (va, size, 'LTCG', f['symbol'] + '   [checked by verify_ltcg.py]'))
                continue
            tracked = f.get('matching', True)  # matching: false = work in progress, reported but not required
            if tracked:
                total += 1
            if not found:
                out('  %08X  %4d bytes  symbol not found: %s' % (va, size, f['symbol']))
                continue
            name, code, rel = found[0]
            exact, ratio = coff.compare(code, read(va, size), rel)
            if tracked:
                ok += exact
            else:
                pending += 1
            if tracked and exact:
                sec = robj.functions()[name][0]
                if robj.sections[sec - 1]['name'] not in CODE_SECTIONS:
                    problems.append('%s: %s is in section %s, not an ordinary code section' % (src, name, robj.sections[sec - 1]['name']))
                res, probs = relocs.resolve(robj, name, read(va, size), va)
                entries += [(src, name, sym, addr, kind, off, robj) for sym, addr, kind, off in res]
                problems += ['%s: %s' % (src, p) for p in probs]
                nfuncs += 1
            status = 'EXACT' if exact else '%.1f%%' % (100 * ratio)
            out('  %08X  %4d bytes  %-8s %s%s' % (va, size, status, name, '' if tracked else '   [work in progress]'))
    words_of, tables = game_tables(read)
    nrefs = len(entries)
    reached, probs = relocs.check_all_data(
        entries, game_data_check(read), tables=tables,
        anchors=(file_objs, {k: v for k, v in known.items() if isinstance(k, str)}, words_of))
    return dict(ok=ok, total=total, pending=pending, nfuncs=nfuncs, nrefs=nrefs, entries=entries,
                problems=problems + probs, known=known, file_objs=file_objs, reached=reached)


if __name__ == '__main__':
    main()

