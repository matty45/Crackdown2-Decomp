import collections, os, struct

ADDR32, REL24, REFHI, REFLO, PAIR = 0x02, 0x06, 0x10, 0x11, 0x12
_PARSED = collections.OrderedDict()  # file identity -> (sections, symbols), a small parse cache
_PARSED_MAX = 32
_FUNCTIONS = collections.OrderedDict()  # the same identity -> [(name, code, Relocations)], bounded LRU
_FUNCTIONS_MAX = 1200


def _file_key(path):
    """A file version's identity: hard links to one cache entry share it, so every gate's copy shares its parse"""
    st = os.stat(path)
    return st.st_dev, st.st_ino, st.st_size, st.st_mtime_ns, st.st_ctime_ns
# the bits of an instruction each relocation type patches; everything else in the word (opcode, registers, a branch's
# AA and LK bits) must match. A type not listed may change all but the opcode.
FIELDS = {REFHI: 0x0000FFFF, REFLO: 0x0000FFFF, REL24: 0x03FFFFFC}
OPERANDS = 0x03FFFFFF


class Relocations(set):
    """Word offsets, with the absolute data relocations kept separate from instructions, and per word the bits its
    relocations patch (`fields`)."""
    __slots__ = ('absolute', 'fields')

    def __init__(self, records):
        records = list(records)
        super().__init__(off & ~3 for off, typ in records if typ != PAIR)
        self.absolute = {off for off, typ in records if typ == ADDR32 and off % 4 == 0}
        self.fields = {}
        for off, typ in records:
            if typ != PAIR:
                self.fields[off & ~3] = self.fields.get(off & ~3, 0) | FIELDS.get(typ, OPERANDS)


def parse(path):
    key = _file_key(path)
    hit = _PARSED.get(key)
    if hit is not None:
        _PARSED.move_to_end(key)
        return hit
    d = open(path, 'rb').read()
    mach, nsec, _, symptr, nsym, opt, _ = struct.unpack('<HHIIIHH', d[:20])
    if mach == 0 and nsec == 0xFFFF:
        raise ValueError('anonymous/LTCG object: %s' % path)
    secs = []
    for i in range(nsec):
        o = 20 + opt + i * 40
        name, vs, va, size, praw, preloc, plin, nrel, nlin, ch = struct.unpack('<8sIIIIIIHHI', d[o:o + 40])
        relocs = []
        for r in range(nrel):
            ro = preloc + r * 10
            relocs.append(struct.unpack('<IIH', d[ro:ro + 10]))
        secs.append(dict(name=name.rstrip(b'\0'), data=d[praw:praw + size] if praw else b'', relocs=relocs, ch=ch))
    strtab = symptr + nsym * 18
    syms = []
    i = 0
    while i < nsym:
        o = symptr + i * 18
        raw, val, secno, typ, cls, naux = struct.unpack('<8sIhHBB', d[o:o + 18])
        if raw[:4] == b'\0\0\0\0':
            off = struct.unpack('<I', raw[4:])[0]
            nm = d[strtab + off:d.index(b'\0', strtab + off)]
        else:
            nm = raw.rstrip(b'\0')
        syms.append(dict(name=nm.decode('latin-1'), value=val, sec=secno, type=typ, cls=cls))
        i += 1 + naux
    _PARSED[key] = (secs, syms)
    if len(_PARSED) > _PARSED_MAX:
        _PARSED.popitem(last=False)
    return secs, syms

def functions(path):
    """[(name, code_bytes, Relocations word offsets)] (worked out once per file version)"""
    key = _file_key(path)
    hit = _FUNCTIONS.get(key)
    if hit is not None:
        _FUNCTIONS.move_to_end(key)
        return hit
    import relocs  # the shared object parser and its per-file cache
    o = relocs.Obj(path)
    secs = o.sections
    out = []
    for name, (sec, start, size) in o.functions().items():
        secdata = secs[sec - 1]
        rel = Relocations((off - start, typ) for off, _, typ in secdata['relocs']
                          if start <= off < start + size)
        out.append((name, secdata['data'][start:start + size], rel))
    _FUNCTIONS[key] = out
    if len(_FUNCTIONS) > _FUNCTIONS_MAX:
        _FUNCTIONS.popitem(last=False)
    return out

def compare(a, b, rel):
    """Compare code; a relocated word may differ only in the field its relocation patches (rel.fields; a plain set
    of offsets keeps just the opcode). Relocation targets and ADDR32 destinations must also pass relocs.resolve.
    Returns (exact, ratio)."""
    n = max(len(a), len(b)) // 4
    if n == 0:
        return False, 0.0
    fields = getattr(rel, 'fields', {})
    good = 0
    for w in range(min(len(a), len(b)) // 4):
        x, y = a[w * 4:w * 4 + 4], b[w * 4:w * 4 + 4]
        if x == y or w * 4 in getattr(rel, 'absolute', ()):
            good += 1
        elif w * 4 in rel:
            keep = ~fields.get(w * 4, OPERANDS) & 0xFFFFFFFF
            if int.from_bytes(x, 'big') & keep == int.from_bytes(y, 'big') & keep:
                good += 1
    return good == n and len(a) == len(b), good / n
