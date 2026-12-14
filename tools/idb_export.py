"""Export what the matched code proves about Crackdown 2, for the IDA database (tools/ida/apply_decomp.py applies it).

usage: py -I tools/idb_export.py [--out DIR] [--no-pdb]

Every file of config/matched_functions.json is built as the gates build it (plain, and its /Z7 twin, through the
build cache), and for every matched function (not those marked work in progress):
  name      its compiled (mangled) name; an entry whose name is not found, or whose plain build is not exact where the
            manifest says it should be, is dropped and listed
  kind      plain (exact in the plain build, confirmed here), ltcg (exact only under LTCG, as `verify` gates it) or
            folded (the linker folded it into an identical copy another file owns: an alias at that address)
  proto     its prototype, parameters, stack locals and frame size (tools/cvsyms.py)
  source    the definition's span in its file: from the declarator to the closing brace
  lines     its line table, for a function whose plain code is CD2's (its offsets are CD2's)
The references of the exact functions (relocs.resolve) and the data they reach (relocs.check_all_data: vtables, their
slots, initialized globals) name the CD2 addresses they resolve to, with their types and defining file where an object
describes them. The enumerators of every enum the objects define go with them, for the constants the source writes by
name, and the layout of every class, struct and union (size; offsets of bases, members and bitfields), which the
applier holds IDA's PDB import to: it recomputes layouts and loses a 16-byte alignment the compiler kept.
Strings, float constants and labels are left to IDA. A name any data or reference check reports a problem for is left
out. --no-pdb skips the types PDB: every /Z7 object linked into a throwaway DLL whose PDB holds all their types, for
IDA's PDB loader to import with its names left out.
Output: DIR (default build/cd2/idb, ignored by git)/export.json and types.pdb. They hold addresses and our own source
and names, never the game's bytes: the image is identified by its entry point and hashes of some matched functions'
bytes, which the applier checks, so that it runs in any IDA database of default_patched.xex and in no other.
"""
import argparse, collections, concurrent.futures, functools, hashlib, json, os, re, struct, sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, TOOLS)
import buildcache  # noqa: E402
import coff  # noqa: E402
import cvsyms  # noqa: E402
import relocs  # noqa: E402
from facts import compile_plain, object_sizes, env  # noqa: E402
from verify_src import (ROOT, BIN, WORKERS, EXPECTED_ENTRY, symbol_matches, game_tables, game_data_check,  # noqa: E402
                        work_dir, check_toolchain)

MANIFEST = os.path.join(ROOT, 'config', 'matched_functions.json')
OUT = os.path.join(ROOT, 'build', 'cd2', 'idb')
EXPORT_VERSION = 1
IDENTITY_SAMPLES = 256  # matched functions whose bytes identify the image (image_identity)
SOURCE_DIRS = ('src', 'include')


def repo_files():
    """{absolute path, lower case: repository path} of the sources and headers (the line tables name files in lower
    case)"""
    out = {}
    for top in SOURCE_DIRS:
        for dp, _, fs in os.walk(os.path.join(ROOT, top)):
            for f in fs:
                p = os.path.join(dp, f)
                out[os.path.normcase(os.path.abspath(p))] = os.path.relpath(p, ROOT).replace('\\', '/')
    return out


class Sources:
    def __init__(self):
        self.paths, self.text = repo_files(), {}

    def rel(self, path):
        return self.paths.get(os.path.normcase(os.path.abspath(path)))

    def lines(self, rel):
        if rel not in self.text:
            self.text[rel] = open(os.path.join(ROOT, rel), encoding='utf-8', errors='replace').read().split('\n')
        return self.text[rel]

    def span(self, lines):
        """(file, first line, last line) of the definition a function's line table covers: its first line is the
        opening brace (or the line it shares with the declarator); the declarator, a constructor's initializer list
        and the comment right above go with it, up to a blank line or the end of the previous statement"""
        own = [(f, ln) for _, f, ln in lines if self.rel(f)]
        if not own:
            return None
        rel = self.rel(own[0][0])
        nums = [ln for f, ln in own if self.rel(f) == rel and ln > 0]
        if not nums:
            return None
        text = self.lines(rel)
        first, last = min(nums), max(nums)
        while first > 1:
            prev = text[first - 2].strip()
            if not prev or prev.startswith('#') or (prev.endswith((';', '}', '{')) and not prev.startswith('//')):
                break
            first -= 1
        return rel, first, min(last, len(text))


def demangled_member(name):
    """(class, method) of a plain member function's mangled name ('?Tick@cBody@PHYSICS@@UAAXM@Z' -> 'PHYSICS::cBody',
    'Tick'; a destructor's method is '~cBody'); None for templates, operators and other special names"""
    if name.startswith('??1'):
        parts = name[3:].split('@@', 1)[0].split('@')
        method = '~' + parts[0]
    elif name.startswith('?') and not name.startswith('??'):
        parts = name[1:].split('@@', 1)[0].split('@')
        method, parts = parts[0], parts[1:]
    else:
        return None
    if not parts or any(not p or p.startswith(('?', '$')) or p[0].isdigit() for p in parts + [method.lstrip('~')]):
        return None
    return '::'.join(reversed(parts)), method


ACCESSOR = re.compile(r'\b(\w+)\s*\(\s*\)\s*(?:const\s*)?\{\s*return\s+(?:static_cast|reinterpret_cast)\s*<\s*([^<>]+?)'
                      r'\s*>\s*\(\s*(m_\w+)\s*\)\s*;\s*\}')


def cast_accessors():
    """{name: [[type, member]]} of the inline accessors the headers define whose whole body casts a member
    (RetChainGunPrototype() returns static_cast<const cChainGunPrototype *>(m_pPrototype)): inlined, the cast leaves
    no trace in the code, so the source's call of the accessor is what tells the applier which cast to put back"""
    out = collections.defaultdict(list)
    for dp, _, fs in os.walk(os.path.join(ROOT, 'include')):
        for f in fs:
            if f.lower().endswith(('.h', '.hpp', '.inl')):
                text = open(os.path.join(dp, f), encoding='utf-8', errors='replace').read()
                for name, typ, member in ACCESSOR.findall(text):
                    if [typ, member] not in out[name]:
                        out[name].append([typ, member])
    return dict(out)


class Described:
    """What the export reads of a /Z7 object's CodeView (cvsyms.CodeView), without its type records: its functions and
    data, enumerators and layouts, taken at once; the methods a class declares (prototype()) from the records, parsed
    again when asked, for a few objects at a time (code_view). Every object's records held to the end cost about a
    megabyte each."""

    def __init__(self, path):
        cv = cvsyms.CodeView(path)
        self.path, self.procs, self.data = path, cv.procs, cv.data
        self._enumerators, self._layouts, self._methods = cv.enumerators(), cv.layouts(), {}

    def enumerators(self):
        return self._enumerators

    def layouts(self):
        return self._layouts

    def methods(self, cls, name):
        if (cls, name) not in self._methods:
            self._methods[cls, name] = code_view(self.path).methods(cls, name)
        return self._methods[cls, name]


@functools.lru_cache(maxsize=32)
def code_view(path):
    return cvsyms.CodeView(path)


def export(read, out_dir, pdb=True):
    man = json.load(open(MANIFEST))
    tmp = work_dir('idb_')

    def build(src):
        d = os.path.join(tmp, re.sub(r'\W', '_', os.path.splitext(src)[0]))
        os.makedirs(d, exist_ok=True)
        obj = compile_plain(src, d)
        return obj, object_sizes(obj), Described(obj[:-len('.obj')] + '.z7.obj')
    files = list(man['files'])
    with concurrent.futures.ThreadPoolExecutor(max_workers=WORKERS) as pool:
        builds = dict(zip(files, pool.map(build, files)))
    sources = Sources()
    procs, data_types = {}, {}  # every function and datum any object describes: mangled name -> its record
    data_files, enumerators = {}, collections.defaultdict(set)  # datum -> a file defining it; name -> (enum, value)
    layouts, layout_conflicts = {}, set()  # class -> the compiler's layout of it
    for src in files:
        cv = builds[src][2]
        for n, p in cv.procs.items():
            procs.setdefault(n, p)
        for n, t in cv.data.items():
            data_types.setdefault(n, t)
            data_files.setdefault(n, src)
        for n, vals in cv.enumerators().items():
            enumerators[n].update(vals)
        for n, lay in cv.layouts().items():
            if layouts.setdefault(n, lay) != lay:  # two objects disagree: an ODR problem, no layout to trust
                layout_conflicts.add(n)
    functions, dropped, entries, file_objs, known, cv_of = [], [], [], [], {}, {}
    for src, funcs in man['files'].items():
        obj, sizes, cv = builds[src]
        compiled = list(coff.functions(obj))
        robj = relocs.Obj(obj, sizes)
        file_objs.append((src, robj))
        cv_of[id(robj)] = cv
        for f in funcs:
            if f.get('matching') is False:
                continue
            va, size = int(f['address'], 16), f['size']
            found = [(n, c, rl) for n, c, rl in compiled if symbol_matches(f['symbol'], n)]
            if not found:
                dropped.append(dict(address=f['address'], file=src, symbol=f['symbol'], why='not in the plain build'))
                continue
            name, code, rl = found[0]
            target = read(va, size)
            exact = coff.compare(code, target, rl)[0]
            kind = 'folded' if f.get('folded') else 'ltcg' if f.get('ltcg') else 'plain'
            if kind != 'ltcg' and not exact:
                dropped.append(dict(address=f['address'], file=src, symbol=name, why='not exact in the plain build'))
                continue
            known[relocs.known_key(src, name, robj)] = va
            if exact:
                res, _ = relocs.resolve(robj, name, target, va)
                entries += [(src, name, s, a, k, o, robj) for s, a, k, o in res]
            p = cv.procs.get(name)
            e = dict(ea=va, size=size, name=name, file=src, kind=kind, exact=exact)
            if p:
                e.update(proto=p['proto'], params=p['params'], locals=p['locals'], frame=p['frame'])
                span = sources.span(p['lines'])
                if span:
                    e['source'] = list(span)
                if exact:
                    e['lines'] = [[off, sources.rel(fn), ln] for off, fn, ln in p['lines'] if sources.rel(fn) and ln]
            functions.append(e)
    # the data the exact functions reach, as the plain gate finds it (cd2.py compare_file, facts.record)
    words_of, tables = game_tables(read)
    anchors = (file_objs, {k: v for k, v in known.items() if isinstance(k, str)}, words_of)
    reached, problems = relocs.check_all_data(entries, game_data_check(read), tables=tables, anchors=anchors)
    flagged = {p for p in problems}

    def doubtful(sym):
        return any(sym[:40] in p for p in flagged)
    matched = {e['ea'] for e in functions}
    names = collections.defaultdict(set)  # CD2 address -> the names the references give it
    kinds = collections.defaultdict(set)
    refs_cv = {}  # name -> the CodeView of an object that references it (for a member function's declaration)
    for f, fn, sym, addr, kind, off, obj in entries:
        if kind == 'local address' or relocs.is_string(sym) or relocs.is_constant(sym) or sym.startswith(('$', '.')):
            continue
        names[addr].add(sym)
        kinds[addr].add('code' if kind in ('call', 'branch') else kind)
        refs_cv.setdefault(sym, cv_of.get(id(obj)))
    vtables = []
    for f, sym, addr, obj, d in reached:
        names[addr].add(sym)
        kinds[addr].add('data')
        cv = cv_of.get(id(obj))
        if sym.startswith('??_7') and d['relocations'] and not doubtful(sym):
            slots = []
            for off, t, target, addend in d['relocations']:
                if t != relocs.ADDR32:
                    continue
                try:
                    word = struct.unpack('>I', read(addr + off, 4))[0]
                except (ValueError, struct.error):
                    continue
                slots.append(dict(off=off, name=target, ea=(word - addend) & 0xFFFFFFFF,
                                  proto=prototype(target, procs, cv, off)))
            vtables.append(dict(ea=addr, name=sym, size=d['size'], file=f, slots=slots))
    refs = []
    for addr in sorted(names):
        good = sorted(n for n in names[addr] if not doubtful(n))
        if not good or addr in matched:
            continue
        r = dict(ea=addr, name=good[0], alts=good[1:], kinds=sorted(kinds[addr]))
        p = prototype(good[0], procs, refs_cv.get(good[0]))
        if p:
            r['proto'] = p
        if good[0] in data_types and 'code' not in kinds[addr]:
            r['type'] = data_types[good[0]]
            r['file'] = data_files[good[0]]
        refs.append(r)
    for e in functions:  # the matched functions' own aliases (folded copies, symbol_aliases.txt)
        alts = sorted(n for n in names.get(e['ea'], ()) if n != e['name'] and not doubtful(n))
        if alts:
            e['alts'] = alts
    used = {e['source'][0] for e in functions if 'source' in e}
    used |= {ln[1] for e in functions for ln in e.get('lines', ())}
    out = dict(version=EXPORT_VERSION, note='generated by tools/idb_export.py; applied by tools/ida/apply_decomp.py',
               image=image_identity(read, functions), functions=functions, names=refs, vtables=vtables, dropped=dropped,
               sources={rel: '\n'.join(sources.lines(rel)) for rel in sorted(used)},
               enumerators={n: sorted(v) for n, v in sorted(enumerators.items())},
               layouts={n: v for n, v in sorted(layouts.items()) if n not in layout_conflicts},
               accessors=cast_accessors(),
               layout_conflicts=sorted(layout_conflicts), problems=sorted(flagged)[:200])
    os.makedirs(out_dir, exist_ok=True)
    if pdb:
        out['pdb'] = link_types([builds[src][0][:-len('.obj')] + '.z7.obj' for src in files], tmp, out_dir)
    path = os.path.join(out_dir, 'export.json')
    with open(path, 'w', encoding='utf-8', newline='\n') as fh:
        json.dump(out, fh, separators=(',', ':'))
    return out, path


def image_identity(read, functions, samples=IDENTITY_SAMPLES):
    """What the applier checks a database against, so that it runs in any database of this image and in no other:
    the entry point and a SHA-256 of CD2's bytes of matched functions spread over the code (hashes, not bytes)"""
    fs = sorted({(e['ea'], e['size']) for e in functions})
    step = max(1, len(fs) // samples)
    return dict(entry=EXPECTED_ENTRY, functions=[[ea, size, hashlib.sha256(read(ea, size)).hexdigest()]
                                                 for ea, size in fs[::step]])


def prototype(name, procs, cv, slot=None):
    """The prototype of the function called name: from an object that defines it, else from its class's declaration
    in cv (the CodeView of an object that references it): the one method of that name, or the virtual at vtable
    offset slot"""
    if name in procs:
        return procs[name]['proto']
    member = demangled_member(name)
    if member is None or cv is None:
        return None
    found = cv.methods(*member)
    if slot is not None and len(found) > 1:
        found = [m for m in found if m[1] == slot] or found
    return found[0][0] if len(found) == 1 else None


def link_types(objs, tmp, out_dir):
    """Link every /Z7 object into a throwaway DLL: its PDB holds all their types. Unresolved and repeated names are
    forced (only the types are wanted). Returns the PDB's path."""
    rsp = os.path.join(tmp, 'types.rsp')
    with open(rsp, 'w') as fh:
        fh.write('\n'.join('"%s"' % o for o in objs))
    pdb, dll = os.path.join(out_dir, 'types.pdb'), os.path.join(tmp, 'types.dll')
    for stale in (pdb,):
        if os.path.exists(stale):
            os.remove(stale)
    r = buildcache.run_tool([os.path.join(BIN, 'link.exe'), '/nologo', '/DLL', '/NOENTRY', '/NODEFAULTLIB',
                             '/FORCE:UNRESOLVED', '/FORCE:MULTIPLE', '/OPT:NOREF', '/OPT:NOICF', '/INCREMENTAL:NO', '/DEBUG',
                             '/PDB:' + pdb, '/OUT:' + dll, '@' + rsp], big=True, env=env())
    if not os.path.exists(pdb):
        raise SystemExit('types link failed\n%s' % (r.stdout + r.stderr)[-3000:])
    return pdb


def main():
    p = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    p.add_argument('--out', default=OUT)
    p.add_argument('--no-pdb', action='store_true')
    a = p.parse_args()
    check_toolchain()
    import cd2
    out, path = export(cd2.read, a.out, pdb=not a.no_pdb)
    fs = out['functions']
    count = collections.Counter(e['kind'] for e in fs)
    kinds = ', '.join('%d %s' % (n, k) for k, n in sorted(count.items()))
    print('%d functions (%s), %d with a prototype, %d with source, %d with lines; %d other names, %d vtables; '
          '%d dropped' % (len(fs), kinds, sum('proto' in e for e in fs), sum('source' in e for e in fs),
                          sum('lines' in e for e in fs), len(out['names']), len(out['vtables']), len(out['dropped'])))
    for d in out['dropped']:
        print('  dropped %s %s (%s): %s' % (d['address'], d['symbol'][:60], d['file'], d['why']))
    if out['problems']:
        print('%d reference or data problems: their names are left out' % len(out['problems']))
    print('wrote %s%s' % (path, (' and ' + out['pdb']) if out.get('pdb') else ''))


if __name__ == '__main__':
    main()
