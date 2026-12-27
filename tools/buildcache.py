"""A cache of compiled objects, so that a gate recompiles only the sources whose inputs changed.

Only the repository's own sources (under src/) are cached. An object is reused only when everything the compiler read
is unchanged:
  key   the pinned toolchain (config/toolchain.txt: every gate refuses any other compiler), the command line without
        its /Fo output path, the INCLUDE path and the compiler's own environment variables (CL, _CL_), the source's
        path and bytes, and the names of every header under include/ and src/ (and in the source's own folder): a
        header added or removed anywhere could be found first by some #include, so it invalidates every entry
  deps  the path and SHA-256 of every file the compiler opened (its /showIncludes list), checked again on each hit;
        a record names its set by its hash, and the set is stored once however many records share it
The LTCG gate's link results (tools/verify_ltcg.py) and the source policy's results (`cd2.py lint`) are kept the same
way, each under its own key, through entry(), lookup() and store().
Entries live in build/cd2/cache (ignored by git), at most CD2_CACHE_MB megabytes (default 6144, which holds every
gate's results for a few states of the tree; the least recently used go first, when a process that added entries exits).
CD2_NO_CACHE=1 turns every cache off for this process and the gates it starts: `cd2.py review` always runs without them,
so a maintainer's judgement never depends on a cached result.

A hit puts the entry's files in place as hard links, so nothing is copied; nothing may then write into a file in a
working folder (run_tool removes a command's outputs before it runs it). `cd2.py verify` runs its gates at once, and
they build the same files: building() lets one process build an entry while the others wait for it and reuse it, and
run_tool() lets at most CD2_JOBS compilers and linkers run on the machine at once.
"""
import atexit, contextlib, hashlib, json, os, shutil, subprocess, threading

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CACHE = os.path.join(ROOT, 'build', 'cd2', 'cache')  # the self-test points it elsewhere
INCLUDE_NOTE = 'Note: including file:'
HEADERS = ('.h', '.hpp', '.inl', '.hh')
TOOL_ENV = ('CL', '_CL_', 'LINK', '_LINK_')  # options cl.exe and link.exe read from the environment
# build tools running at once on the machine, across every process (run_tool): CD2_JOBS, else one per processor; and
# whole-program links at once (each holds the whole program): CD2_BIG_JOBS, else 2
JOBS = max(1, min(64, int(os.environ.get('CD2_JOBS') or os.cpu_count() or 4)))
BIG_JOBS = max(1, min(64, int(os.environ.get('CD2_BIG_JOBS') or 2)))
_memo, _lock, _names, _sets, _touched = {}, threading.Lock(), {}, {}, set()
_validated, _touched_bases = set(), set()  # records already validated / touched by this process
_folders = {}  # folder path -> name hash
_records = {}  # base path -> (record file stamp, parsed record)
stats = dict(hits=0, misses=0, ltcg_hits=0, ltcg_misses=0, lint_hits=0, lint_misses=0, whole_hits=0, whole_misses=0,
             sizes_hits=0, sizes_misses=0)


def count(what):
    with _lock:
        stats[what] += 1


def enabled():
    return os.environ.get('CD2_NO_CACHE') != '1'


def sha(b):
    return hashlib.sha256(b).hexdigest()


_norm_memo = {}


def norm(path):
    """One spelling of a file's path (/showIncludes mixes separators and letter case), so that a file is hashed once
    and a dependency set lists it once"""
    hit = _norm_memo.get(path)
    if hit is None:
        hit = _norm_memo[path] = os.path.normcase(os.path.abspath(path))
    return hit


def file_sha(path):
    """SHA-256 of a file's bytes, remembered per process while its size and time stay the same"""
    path = norm(path)
    st = os.stat(path)
    stamp = (st.st_mtime_ns, st.st_size)
    hit = _memo.get(path)
    if hit and hit[0] == stamp:
        return hit[1]
    h = hashlib.sha256()
    with open(path, 'rb') as fh:
        for block in iter(lambda: fh.read(1 << 20), b''):
            h.update(block)
    h = h.hexdigest()
    _memo[path] = (stamp, h)
    return h


_DEFAULT_FILE_SHA = file_sha


def header_names(directory):
    """SHA-256 of the sorted header file names below directory (once per process)"""
    with _lock:
        if directory in _names:
            return _names[directory]
    names = sorted(os.path.relpath(os.path.join(dp, f), directory) for dp, _, fs in os.walk(directory)
                   for f in fs if f.lower().endswith(HEADERS))
    h = sha('\n'.join(names).encode())
    with _lock:
        _names[directory] = h
    return h


def folder_names(directory):
    """SHA-256 of the names in one folder (not below it), once per process"""
    hit = _folders.get(directory)
    if hit is None:
        try:
            hit = sha('\n'.join(sorted(os.listdir(directory))).encode())
        except OSError:
            hit = ''
        _folders[directory] = hit
    return hit


_toolchain = []
_common = {}


def common(env, folder):
    """The key parts every cached result shares: the toolchain, the include path, the tools' options from the
    environment, and the header names a #include could find (folder: the source's own folder)"""
    if not _toolchain:
        _toolchain.append(open(os.path.join(ROOT, 'config', 'toolchain.txt'), 'rb').read().decode('latin-1'))
    tool_env = tuple(env.get(k) for k in TOOL_ENV)
    ck = (folder, env.get('INCLUDE', ''), tool_env)
    hit = _common.get(ck)
    if hit is None:
        hit = _common[ck] = dict(toolchain=_toolchain[0], include=ck[1], tool_env=list(tool_env),
                                 headers=[header_names(os.path.join(ROOT, 'include')), header_names(os.path.join(ROOT, 'src'))],
                                 folder=folder_names(folder))
    return hit


def digest(parts):
    return sha(json.dumps(parts, sort_keys=True).encode())


def key(cmd, env):
    """The cache key of a compile command (its last argument is the source; one argument is /Fo<object>)"""
    src = cmd[-1]
    return digest(dict(common(env, os.path.dirname(os.path.abspath(src))), args=[a for a in cmd[1:-1] if not a.startswith('/Fo')],
                       source=os.path.abspath(src), source_sha=file_sha(src)))


def cacheable(path):
    """Whether results for this source may be cached: the cache is on, and the source is a repository file under src/
    (a self-test's copy or a generated file is never cached)"""
    return enabled() and os.path.abspath(path).startswith(os.path.join(ROOT, 'src') + os.sep)


def entry(kind, k):
    """The base path (without extension) of the entry of key k; kind: '' (objects), 'ltcg', 'lint', 'sizes', ... and
    'deps' (the dependency sets the records name)"""
    return os.path.join(CACHE, kind, k[:2], k)


def _touch(path):
    try:
        os.utime(path)
    except OSError:
        pass


def dependency_set(i):
    """The dependency set of id i ([[path, SHA-256]]), read once per process; None if it is gone"""
    with _lock:
        if i in _sets:
            return _sets[i]
    try:
        with open(entry('deps', i) + '.json') as fh:
            deps = json.load(fh)
    except (OSError, ValueError):
        return None
    with _lock:
        _sets[i] = deps
    return deps


def _deps_unchanged(deps):
    """Whether every file of a dependency set still has the recorded hash (the fast path skips file_sha's call and
    lock once a file's stat stamp is known; the self-tests' patched file_sha takes the general path)"""
    if file_sha is not _DEFAULT_FILE_SHA:
        try:
            return all(file_sha(p) == h for p, h in deps)
        except OSError:
            return False
    memo = _memo
    for p, h in deps:
        try:
            st = os.stat(p)
        except OSError:
            return False
        hit = memo.get(p)
        if hit is not None and hit[0] == (st.st_mtime_ns, st.st_size):
            if hit[1] != h:
                return False
        elif file_sha(p) != h:
            return False
    return True


def lookup(base):
    """The record of an entry (its .json) when every file it depends on is unchanged, else None. A hit marks the entry
    (and its dependency set, once per process) as recently used."""
    try:
        rpath = base + '.json'
        st = os.stat(rpath)
        stamp = (st.st_dev, st.st_ino, st.st_mtime_ns, st.st_size)
        cached = _records.get(rpath)
        if cached is not None and cached[0] == stamp:
            rec = cached[1]
        else:
            with open(rpath) as fh:
                rec = json.load(fh)
            if len(_records) > 12000:
                _records.clear()
            _records[rpath] = (stamp, rec)
        did = rec.get('deps_id')
        deps = rec['deps'] if 'deps' in rec else dependency_set(did)
        if deps is not None:
            if did is not None and file_sha is _DEFAULT_FILE_SHA and did in _validated:
                unchanged = True
            else:
                unchanged = _deps_unchanged(deps)
                if unchanged and did is not None and file_sha is _DEFAULT_FILE_SHA:
                    _validated.add(did)
            if unchanged:
                if base not in _touched_bases:
                    _touched_bases.add(base)
                    _touch(base + '.json')  # least recently used goes first
                if did is not None and did not in _touched:
                    _touched.add(did)
                    _touch(entry('deps', did) + '.json')
                return rec
    except (OSError, ValueError, KeyError, TypeError):
        pass
    return None


def place(src, dst):
    """Put file src at dst as a hard link (a copy where no link can be made, as on another volume), replacing dst"""
    try:
        os.remove(dst)
    except FileNotFoundError:
        pass
    try:
        os.link(src, dst)
    except FileNotFoundError:
        raise
    except OSError:
        shutil.copyfile(src, dst)


def restore(base, outputs):
    """Put an entry's files in place (outputs: {extension: destination}), as hard links: nothing is copied, so nothing
    may write into them (run_tool removes a command's outputs first); False if one is gone"""
    try:
        for ext, path in outputs.items():
            place(base + ext, path)
        return True
    except OSError:
        return False


def deps_of(paths):
    """[[path, SHA-256]] of the files a result depends on"""
    return [[p, file_sha(p)] for p in sorted({norm(p) for p in paths})]


def _write(base, ext, text):
    """Write base+ext through a name of this thread's own, so that a reader never sees it half written"""
    tmp = '%s.%d.%d%s' % (base, os.getpid(), threading.get_ident(), ext)
    with open(tmp, 'w') as fh:
        fh.write(text)
    os.replace(tmp, base + ext)


def store(base, files, rec):
    """Store an entry: files ({extension: path of the file to keep}, linked into the cache) and rec (a dict with
    'deps', written as the .json, with the dependency set stored apart under its hash). The files are put in place
    before the record, so that a record always has its files."""
    try:
        os.makedirs(os.path.dirname(base), exist_ok=True)
        rec = dict(rec)
        if 'deps' in rec:
            text = json.dumps(rec.pop('deps'))
            rec['deps_id'] = sha(text.encode())
            dbase = entry('deps', rec['deps_id'])
            if not os.path.exists(dbase + '.json'):
                os.makedirs(os.path.dirname(dbase), exist_ok=True)
                _write(dbase, '.json', text)
        tmp = '%s.%d.%d' % (base, os.getpid(), threading.get_ident())
        for ext, path in files.items():
            place(path, tmp + ext)
        for ext in files:
            os.replace(tmp + ext, base + ext)
        _write(base, '.json', json.dumps(rec))
        _added()
    except OSError:
        pass


@contextlib.contextmanager
def _held(names):
    """Own the first free one of the machine-wide mutexes names while the block runs (Windows; elsewhere the block
    just runs). A process that dies holding one gives it up: the next waiter gets it back as abandoned."""
    if os.name != 'nt' or not names:
        yield
        return
    import ctypes
    from ctypes import wintypes
    k32 = ctypes.WinDLL('kernel32', use_last_error=True)
    k32.CreateMutexW.restype = wintypes.HANDLE
    k32.CreateMutexW.argtypes = (ctypes.c_void_p, wintypes.BOOL, wintypes.LPCWSTR)
    k32.WaitForMultipleObjects.argtypes = (wintypes.DWORD, ctypes.POINTER(wintypes.HANDLE), wintypes.BOOL,
                                           wintypes.DWORD)
    k32.ReleaseMutex.argtypes = k32.CloseHandle.argtypes = (wintypes.HANDLE,)
    handles = (wintypes.HANDLE * len(names))(*[k32.CreateMutexW(None, False, n) for n in names])
    try:
        if not all(handles):
            raise OSError('CreateMutexW failed (%d)' % ctypes.get_last_error())
        r = k32.WaitForMultipleObjects(len(names), handles, False, 0xFFFFFFFF)
        if r < len(names):
            got = r
        elif 0x80 <= r < 0x80 + len(names):  # WAIT_ABANDONED: its owner died, and it is ours now
            got = r - 0x80
        else:
            raise OSError('WaitForMultipleObjects failed (%d)' % ctypes.get_last_error())
        try:
            yield
        finally:
            k32.ReleaseMutex(handles[got])
    finally:
        for h in handles:
            if h:
                k32.CloseHandle(h)


def building(base):
    """Hold the lock of entry base while building it: the processes `cd2.py verify` runs at once build the same
    entries, and the one that holds the lock builds while the others wait and then find it in the cache (look the
    entry up again inside the block). No lock when the cache is off."""
    return _held(['Local\\cd2-build-' + sha(norm(base).encode())[:40]] if enabled() else [])


def outputs_of(cmd):
    """The files a compiler or linker command writes (/Fo, /OUT: with its .pe, /MAP:, /PDB:), its @response files
    included"""
    out = []
    for a in cmd:
        a = a.strip().strip('"')
        if a.startswith('@'):
            try:
                with open(a[1:]) as fh:
                    out += outputs_of(fh.read().split('\n'))
            except OSError:
                pass
        elif a.startswith('/Fo') and len(a) > 3:
            out.append(a[3:])
        elif a[:5].upper() in ('/OUT:', '/MAP:', '/PDB:'):
            out.append(a[5:])
            if a[:5].upper() == '/OUT:':
                out.append(os.path.splitext(a[5:])[0] + '.pe')  # the Xbox linker's PE beside its XEX
    return out


def run_tool(cmd, big=False, **kw):
    """subprocess.run of a build tool (the compiler, the linker, jeff), with its output captured as text unless kw says
    otherwise. Its outputs are removed first: one may be a hard link to a cache entry (restore), which a tool writing
    in place would change. It runs holding one of the machine's CD2_JOBS build slots (and, for big, a whole-program
    link, one of CD2_BIG_JOBS), so that the gates `cd2.py verify` runs at once never run more tools together than
    the machine has processors."""
    for path in outputs_of(cmd):
        try:
            os.remove(path)
        except OSError:
            pass
    kw.setdefault('capture_output', True)
    kw.setdefault('text', True)
    with _held(['Local\\cd2-big-%d' % i for i in range(BIG_JOBS)] if big else []):
        with _held(['Local\\cd2-job-%d' % i for i in range(JOBS)]):
            return subprocess.run(cmd, **kw)


class Result:
    def __init__(self, returncode, stdout, stderr):
        self.returncode, self.stdout, self.stderr = returncode, stdout, stderr


def compile(cmd, env, run=None):
    """Run compile command cmd (cl.exe argv: /Fo<object>, the source last) through the cache. run(cmd, env=env) runs
    the compiler (default: run_tool). Returns an object with returncode, stdout and stderr; on a hit the cached object
    is put at the /Fo path and the output is empty."""
    run = run or (lambda c, env: run_tool(c, env=env))
    if not cacheable(cmd[-1]):
        return run(cmd, env=env)
    out = next(a[3:] for a in cmd if a.startswith('/Fo'))
    base = entry('', key(cmd, env))
    if lookup(base) is not None and restore(base, {'.obj': out}):
        count('hits')
        return Result(0, '', '')
    with building(base):
        if lookup(base) is not None and restore(base, {'.obj': out}):  # another process built it meanwhile
            count('hits')
            return Result(0, '', '')
        count('misses')
        try:
            os.remove(out)  # possibly a link to another entry: never written into
        except OSError:
            pass
        r = run(cmd + ['/showIncludes'], env=env)
        included, stdout = split_includes(r.stdout)
        if r.returncode == 0 and os.path.exists(out):
            store(base, {'.obj': out}, dict(deps=deps_of(included), source=cmd[-1]))
    return Result(r.returncode, stdout, r.stderr)


def split_includes(stdout):
    """(the files a /showIncludes compile opened, its output without those notes)"""
    lines = (stdout or '').splitlines(True)
    return ([l.split(INCLUDE_NOTE, 1)[1].strip() for l in lines if INCLUDE_NOTE in l],
            ''.join(l for l in lines if INCLUDE_NOTE not in l))


_pruning = []


def _added():
    """An entry was added: keep the cache in its budget when this process exits (once per process)"""
    with _lock:
        if not _pruning:
            _pruning.append(True)
            atexit.register(prune)


def prune(limit=None):
    """Keep the cache under CD2_CACHE_MB, dropping the least recently used entries: a record's time is its use (each
    hit touches it); files without a record (a store a killed process left behind) go by their own time. Sizes and
    times come from the directory listings (os.scandir, which on Windows needs no call per file). A dependency set
    is touched by its records' hits, so it goes after them."""
    limit = limit if limit is not None else int(os.environ.get('CD2_CACHE_MB', 6144)) << 20
    groups, total = {}, 0  # base path -> [time, size, files]

    def walk(d):
        nonlocal total
        try:
            listing = os.scandir(d)
        except OSError:
            return
        with listing:
            for e in listing:
                try:
                    if e.is_dir(follow_symlinks=False):
                        walk(e.path)
                        continue
                    st = e.stat(follow_symlinks=False)
                except OSError:
                    continue
                base, ext = os.path.splitext(e.path)
                g = groups.setdefault(base, [None, 0, [], 0.0])
                g[1] += st.st_size
                g[2].append(e.path)
                g[3] = max(g[3], st.st_mtime)
                if ext == '.json':
                    g[0] = st.st_mtime
                total += st.st_size
    walk(CACHE)
    if total <= limit:
        return
    for when, size, files, newest in sorted(groups.values(), key=lambda g: g[0] if g[0] is not None else g[3]):
        if total <= limit:
            break
        for f in sorted(files, key=lambda f: not f.endswith('.json')):  # the record first: never a record without files
            try:
                os.remove(f)
            except OSError:
                pass
        total -= size
