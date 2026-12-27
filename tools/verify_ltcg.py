"""Check the functions in config/matched_functions.json under link-time code generation (LTCG).

usage: py -I tools/verify_ltcg.py <path to extracted default.exe> [source-substring] [--keep DIR] [--self-test]
       py -I tools/verify_ltcg.py <path to extracted default.exe> --whole [--keep DIR] [--self-test]
(--whole: the whole-program model, every /GL game source in one link; see "the whole-program model" below)

Crackdown 2's game code was compiled with /GL and linked with /LTCG (docs/feasibility.md section 4). Most functions
come out the same as a plain per-object compile, which tools/verify_src.py checks. This tool checks the LTCG build,
which matters for functions that use float constants or whose code depends on whole-program facts.

LTCG output depends on the rest of the program, so for each source file this builds a small model of it
(details in tools/research/compiler_re/README.md):
  - escapes: a copy of the source with an array appended that takes the address of every global the object refers to,
    since LTCG treats a global whose address no /GL code takes as unaliased. It is compiled with
    /Dprivate=public /Dprotected=public so non-public static members can be named; that changes symbol names only.
  - constant registrations: `const` globals holding every float/double constant that CD2 loads directly (not from
    its constant pool) in this file's functions, read by a function compiled first, so that the compiler loads
    those literals from a global instead of pooling them, as in CD2.
  - a pool seed, so that no real constant lands at offset 0 of the constant pool (offset 0 is addressed differently).
  - matched callees: another repository file is compiled with /GL and linked in when this file calls functions that
    file has matched, so that LTCG sees their bodies as it did in CD2's whole-program build (dependencies()). Only
    functions the gates prove exact are seen; every other external symbol is a stub.
  - reference counts: the model is linked /OPT:REF, as CD2 was, and phantom callers give each callee the number of
    references it has in CD2's program, which c2's inline decision reads ("/OPT:REF and reference counts" below; the
    reference plan is recorded by `py -I tools/cd2.py facts record`).

Comparison masks address immediates only: halves derived from a `lis`, loads/stores through such registers, and
calls that leave the function. Everything else (offsets, registers, opcodes, intra-function branches) must match.
The build and comparison functions (build_ltcg, compare_ltcg, direct_constants) are also used by agent harnesses.
"""
import array, bisect, collections, concurrent.futures, contextlib, itertools, json, math, os, re, shutil, struct, sys, threading, time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import buildcache
import coff
import relocs
from verify_src import (game_image, game_file, FLAGS, XDK, BIN, ROOT, EXPECTED_ENTRY, WORKERS, MIDDLEWARE_ROOT, check_toolchain,
                        file_flags, plain_command, ltcg_built, symbol_matches, SymbolIndex, manifest_index, compile_sizes,
                        undecorate, game_tables, game_data_check, data_splits, work_dir)

POOL_START, POOL_SIZE = 0x820F8C80, 0x8000  # CD2's LTCG constant pool (__pool@_0)
SELECT_TABLE = 0x820F8CE8  # the pool's {1.0f, -1.0f}: `x >= 0.0f ? a : b` without a branch loads fsel's operand from it
RDATA = (0x82000400, 0x8216F658)
# CD2's float constants that are internal consts for the whole program (direct_constants): each is the base, or is reached
# from the base, of a neighbour somewhere in CD2's matched code, which is how the whole-program model finds the same 23.
INTERNAL_FLOATS = frozenset((
    0x820E1A28, 0x820E2E4C, 0x820E3404, 0x820E7F34,  # 2.0, 32.0, -1.0, 2.5
    0x820E9B9C, 0x820EA99C, 0x820EA9B4, 0x820EAA44,  # 0.0001, 5.0, 0.1, 0.01
    0x820EAA48, 0x820EAE50, 0x820EAED8, 0x820EB0B8,  # 0.5, 0.001, 2 pi, 50.0
    0x820EBBDC, 0x820F02C4, 0x820F1D60, 0x820F1E2C,  # 15.0, 0.2, 100.0, 40.0
    0x820F2444, 0x820F2FF4, 0x820F7680, 0x820F7E44,  # 3.0, 70.0, 0.0, 60.0
    0x820F7E50, 0x820F7E54, 0x820F7E58))             # 30.0, 90.0, 181.0
LOADS = {32, 33, 34, 35, 40, 41, 42, 43, 46, 48, 49, 50, 51, 58}
STORES = {36, 37, 38, 39, 44, 45, 47, 52, 53, 54, 55, 62}
# stores, branches, compares; the VMX/VMX128 opcodes (4, 5, 6: a vector register or memory) and the FPU's (59, 63: a
# float register or CR)
NO_GPR_WRITE = STORES | {16, 18, 19, 10, 11, 4, 5, 6, 59, 63}
FLOAT_LOADS = {48: 4, 50: 8}  # lfs, lfd
LOGICAL_RA_DEST = {20, 21, 23, 24, 25, 26, 27, 28, 29, 30}  # rotates and logical immediates write rA, not rS
# Extended opcodes of primary opcode 31 that write no GPR: compares and traps, mtcrf, mtspr (whose rA field is half of
# the SPR number: mtctr's reads as r9), cache and sync operations, and the indexed stores without update.
X31_NO_GPR_WRITE = {0, 4, 32, 68, 144, 467, 54, 86, 246, 278, 982, 1014, 598, 854,
                    149, 151, 215, 231, 407, 487, 662, 663, 727, 918, 983}


STACK_STORE_SIZES = {36: 4, 37: 4, 38: 1, 39: 1, 44: 2, 45: 2, 52: 4, 53: 4, 54: 8, 55: 8, 62: 8}


def _file_key(path):
    st = os.stat(path)
    return st.st_dev, st.st_ino, st.st_size, st.st_mtime_ns, st.st_ctime_ns


_OBJECT_MEMO = collections.OrderedDict()  # key -> result of an object query, bounded LRU
_OBJECT_MEMO_MAX = 16384
_MISS = object()


def _object_memo(key, compute):
    """The result of compute() for an object file version, kept across models and threads; the same plain object is
    read by many helpers and linked into many models."""
    hit = _OBJECT_MEMO.get(key, _MISS)
    if hit is _MISS:
        hit = compute()
        _OBJECT_MEMO[key] = hit
        if len(_OBJECT_MEMO) > _OBJECT_MEMO_MAX:
            _OBJECT_MEMO.popitem(last=False)
    else:
        _OBJECT_MEMO.move_to_end(key)
    return hit


_OBJECTS = collections.OrderedDict()  # (abspath, mtime_ns, size) -> relocs.Obj without data sizes, bounded LRU
_OBJECTS_MAX = 256


def _obj(path, sizes=None):
    if sizes:
        return relocs.Obj(path, sizes)
    key = _file_key(path)
    hit = _OBJECTS.get(key)
    if hit is None:
        hit = relocs.Obj(path)
        _OBJECTS[key] = hit
        if len(_OBJECTS) > _OBJECTS_MAX:
            _OBJECTS.popitem(last=False)
    else:
        _OBJECTS.move_to_end(key)
    return hit


class _Prefixes:
    """A set of manifest symbol prefixes indexed for checking compiled function names"""

    def __init__(self, prefixes):
        self.exact = frozenset(p for p in prefixes if not p.startswith('?'))
        self.cpp = {p for p in prefixes if p.startswith('?')}
        self.lengths = sorted({len(p) for p in self.cpp})

    def __bool__(self):
        return bool(self.exact or self.cpp)

    def matches(self, name):
        if name in self.exact:
            return True
        for k in self.lengths:
            if k > len(name):
                break
            q = name[:k]
            if q in self.cpp and symbol_matches(q, name):
                return True
        return False


_SCRIPT_MATCHER = None
_VARIED_MATCHER = None


def stack_spill(slots, w, value):
    """Track the 32-bit stack slots (offsets from r1) that hold a spilled address half, for masked() and references():
    a stw to the stack records `value` (what the stored register holds, or None), any other store to the stack forgets
    the slots it overwrites (all of them for stwu, stmw and indexed stores, which move or hide the frame). Returns the
    slot a lwz from the stack reads (or None); the caller gives its value to the loaded register. GetState of
    cChaseBehaviour (0x824CF188) builds member pointers with lis, spills the high halves and reloads them before the
    addi that completes them: without this the addi's immediate is compared raw and its address goes unchecked."""
    op, rt, ra, rb = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
    sx = (w & 0xFFFF) - 0x10000 if w & 0x8000 else w & 0xFFFF
    if op == 36 and ra == 1:
        slots[sx] = value
    elif op == 32 and ra == 1:
        return slots.get(sx)
    elif op in STACK_STORE_SIZES and ra == 1:
        if op in (37, 39, 45, 53, 55):  # update forms move r1
            slots.clear()
        else:
            d, n = (sx & ~3 if op == 62 else sx), STACK_STORE_SIZES[op]
            for k in [k for k in slots if k < d + n and k + 4 > d]:
                del slots[k]
    elif op == 47 and ra == 1 or op in (4, 31) and 1 in (ra, rb):
        slots.clear()
    return None


def table_offsets(ws, start, absolute_offsets):
    """Where the function's jump tables lie in this code. absolute_offsets are those of the plain build, but link-time
    code can have more or fewer instructions before a table (an address both of two pool constants are reached from:
    cPulseRiflePrototype::HandleAttributes, 0x8260FFA8, has its table 4 bytes later). The code names the table itself:
    `lis r12; ...; addi r12; lwzx r0, r12, r0; mtctr r0; bctr`. Each run of the plain build's offsets moves to the table
    of the same rank; every entry is still compared, relative to the function. Any other shape keeps the offsets."""
    runs = []
    for off in sorted(absolute_offsets):
        if runs and off == runs[-1][-1] + 4:
            runs[-1].append(off)
        else:
            runs.append([off])
    tables = []
    for i, w in enumerate(ws):
        if w != 0x4E800420:  # bctr
            continue
        lo = hi = None
        for p in reversed(ws[max(0, i - 8):i]):
            if lo is None and p >> 16 == 0x398C:  # addi r12, r12, lo
                lo = (p & 0xFFFF) - (0x10000 if p & 0x8000 else 0)
            elif lo is not None and p >> 16 == 0x3D80:  # lis r12, hi
                hi = (p & 0xFFFF) << 16
                break
        if hi is not None:
            tables.append(hi + lo - start)
    if len(tables) != len(runs) or any(t % 4 or not 0 <= t <= 4 * (len(ws) - len(r)) for t, r in zip(tables, runs)):
        return absolute_offsets
    return {t + 4 * k for t, r in zip(tables, runs) for k in range(len(r))}


def masked(ws, start, absolute_offsets=()):
    """Mask address immediates; retain ADDR32 table destinations as function-relative offsets. absolute_offsets: the
    plain build's (table_offsets finds them in these words)."""
    if absolute_offsets:
        absolute_offsets = table_offsets(ws, start, absolute_offsets)
    out, hi, slots = [], set(), {}
    end = start + 4 * len(ws)
    for i, w in enumerate(ws):
        if i * 4 in absolute_offsets:
            out.append((w - start) & 0xFFFFFFFF)  # compare the destination, relative to the function
            continue
        op, rt, ra = w >> 26, (w >> 21) & 31, (w >> 16) & 31
        m = w
        spilled = None
        if ra == 1:
            sx = (w & 0xFFFF) - 0x10000 if w & 0x8000 else w & 0xFFFF
            if op == 36:
                slots[sx] = rt in hi or None
            elif op == 32:
                spilled = slots.get(sx)
            elif op in STACK_STORE_SIZES:
                if op in (37, 39, 45, 53, 55):  # update forms move r1
                    slots.clear()
                else:
                    d, n = (sx & ~3 if op == 62 else sx), STACK_STORE_SIZES[op]
                    for k in [k for k in slots if k < d + n and k + 4 > d]:
                        del slots[k]
            elif op == 47 or op in (4, 31):
                slots.clear()
        elif op in (4, 31) and 1 in (ra, (w >> 11) & 31):
            slots.clear()
        if op == 15 and ra == 0:
            m = w & 0xFFFF0000
            hi.add(rt)
        elif op == 14 and ra in hi and ra != 0:
            m = w & 0xFFFF0000
            hi.add(rt)
        elif op == 32 and ra == 1:  # a register reloaded from the stack holds a high half if one was spilled there
            if spilled:
                hi.add(rt)
            else:
                hi.discard(rt)
        elif (op in LOADS or op in STORES) and ra in hi and ra != 0:
            m = w & 0xFFFF0000
            if op in LOADS and op not in (48, 49, 50, 51):  # integer loads overwrite rt; float loads write an FPR
                hi.discard(rt)
        elif op == 18:
            disp = w & 0x03FFFFFC
            if disp & 0x02000000:
                disp -= 0x04000000
            tgt = disp if w & 2 else start + 4 * i + disp
            if not start <= tgt < end:
                m = w & 0xFC000003
        elif op in LOGICAL_RA_DEST:
            hi.discard(ra)
        elif op == 31:
            if (w >> 1) & 0x3FF not in X31_NO_GPR_WRITE:
                hi.discard(ra)
                if (w >> 1) & 0x3FF not in X_LOGICAL:  # these write rA only: rS keeps its high half
                    hi.discard(rt)
        elif op not in NO_GPR_WRITE and op not in LOADS:
            hi.discard(rt)
        elif op in LOADS and op not in (48, 49, 50, 51):
            hi.discard(rt)
        out.append(m)
    return out


def words(b):
    return list(struct.unpack('>%dI' % (len(b) // 4), b[:len(b) // 4 * 4]))


def code_words(b):
    """words(b) as an array, 4 bytes a word where a list holds an int object for each: for the scans of CD2's whole
    code and data"""
    a = array.array('I')
    a.frombytes(b[:len(b) // 4 * 4])
    if sys.byteorder == 'little':
        a.byteswap()
    return a


def direct_constants(read, funcs):
    """The float/double constants the model registers for the given functions, as (op, value, kind, address) with kind
    'laid', 'extern' or 'pool' and address CD2's.
    CD2's registered constants are `const` globals outside the pool: in .rdata, or in the initialized part of .data
    (CD2_DATA), where some literals live (cAgencySquadChopper::ReplicateInitialFields reads -180.0f at 0x832B6D70, which
    eight objects share; a zero in .data is a variable, not a literal). c2 loads a literal from a registered global of
    its value, and addresses one internal-linkage const global from another when both lie within 32K (lab 2026-12-06:
    `static const` neighbours share one base, the last one referenced; `extern const` ones each get their own lis). So
    CD2 reaches some through a base built from a neighbour (lis rA; addi rB, rA, lo; lfs f, d(rB)): CellTurret's -1.0f,
    2.5f and 5.0f, cGasCanister::MakeNew's 5.0f, 50.0f, 40.0f and 15.0f. A float CD2 reaches through such a base in
    any of the given functions is 'laid': env_source defines it as an internal const at CD2's distance from the others.
    INTERNAL_FLOATS are always 'laid', though a file's own functions may only reach them directly: a constant is one
    datum for the whole program, internal in every function if it is in one. c2 orders the loads of an internal constant
    and an extern one differently (cPlayer::SampleControlCurve, 0x8271F698: exact only with 5.0f internal), and turns
    `x <= 0.0f ? a : b` into a branch-free select only when the zero is internal (docs/matching-notes.md, "Float
    selection"; 271 of CD2's functions have the select). A/B over all 16314 matched functions (2026-12-26): none lost.
    Laying out every constant that any function of CD2 bases (111) lost six: the matched code is the evidence here.
    The rest are 'extern', as before. One global per value (c2 maps a literal to one): the copy CD2 bases most often,
    then the most used, then the lowest address.
    'pool' ones are the constants the functions load from CD2's pool, in address order. c2 pools a literal where the
    program first uses it, so in CD2 the pool's order comes from the whole program, and a function that bases one pool
    constant on another needs CD2's order of the two (cDeityRay::InitShaders, 0x82793710): env.cpp uses them in that
    order before any source does. SELECT_TABLE, the pair of floats c2 makes for a float select, is one of them, with the
    opcode of the addi that takes its address (14): c2 gives a select its own copy of the pool's address or the one the
    function's constants are based on by whether the constants lie after the table or before it (lab, 2026-12-27;
    SBitStream::WriteGlobalPosition, 0x828184D8, has three selects of each form).
    A float read through a register that an indexed load goes through too is an element of a table, not a constant:
    cNetworkLODManager::Update (0x82812478) starts with the first of its five rates (0x820E5D34) and then compares with
    each of them. Registered as a constant it stood beside the table, and the loop needed a second base register.
    A constant whose address is only taken is no base: cParticleEffectInstance::SetMatrix (0x824610F8) builds the
    address of 1.0f (0x8208E84C) for a vector load, and with that 1.0f laid cPickupProfile::MakeNew (0x8270CD10),
    cDeityRay::InitShaders (0x82793710) and cNoiseVolumesManager's constructor (0x8279A8D0) load their constants
    otherwise than CD2 in the whole-program model. A base counts once a float is loaded through it.
    funcs: iterable of dicts with 'address' (hex string or int) and 'size'."""
    loads, based, hi = {}, collections.Counter(), collections.Counter()
    elements = set()  # addresses loaded through a register that an indexed load also goes through: a table's elements

    def rdata(a):
        return RDATA[0] <= a < RDATA[1] and not POOL_START <= a < POOL_START + POOL_SIZE
    for f in funcs:
        va = f['address'] if isinstance(f['address'], int) else int(f['address'], 16)
        lis, base_of = {}, {}
        unused = set()  # registers holding a constant's address that no float load has gone through yet
        through = collections.defaultdict(set)  # base address -> the addresses loaded through it
        for w in words(read(va, f['size'])):
            op, rt, ra, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xFFFF
            sx = imm - 0x10000 if imm & 0x8000 else imm
            if op == 31 and (w >> 1) & 0x3FF in (535, 599):  # lfsx, lfdx
                elements.update(*(through[base_of[r]] for r in (ra, (w >> 11) & 31) if r in base_of))
            elif op == 15 and ra == 0:
                lis[rt] = imm << 16
                base_of.pop(rt, None)
            elif op == 14 and ra in lis and ra != 0:
                b = (lis[ra] + sx) & 0xFFFFFFFF
                if rdata(b):
                    base_of[rt] = b
                    unused.add(rt)
                lis.pop(rt, None)
            elif op in FLOAT_LOADS:
                if ra in base_of:
                    a = (base_of[ra] + sx) & 0xFFFFFFFF
                    if ra in unused:
                        unused.discard(ra)
                        based[base_of[ra]] += 1
                    if rdata(a):
                        loads[a] = op
                        based[a] += 1
                        through[base_of[ra]].add(a)
                elif ra in lis:
                    a = (lis[ra] + sx) & 0xFFFFFFFF
                    if rdata(a) or CD2_DATA[1][0] <= a < CD2_DATA[1][1]:
                        loads[a] = op
                        hi[a] += 1
            elif op not in NO_GPR_WRITE:
                lis.pop(rt, None)
                base_of.pop(rt, None)
    out, seen = [], set()
    pool = {}
    for f in funcs:
        va = f['address'] if isinstance(f['address'], int) else int(f['address'], 16)
        pool.update((a, op) for _, _, a, op in references(words(read(va, f['size'])), va)
                    if op in FLOAT_LOADS and POOL_START <= a < POOL_START + POOL_SIZE or op == 14 and a == SELECT_TABLE)
    for a in sorted(set(loads) - elements, key=lambda a: (-based[a], -(based[a] + hi[a]), a)):
        op = loads[a]
        raw = read(a, FLOAT_LOADS[op])
        v = struct.unpack('>f' if op == 48 else '>d', raw)[0]
        data = CD2_DATA[1][0] <= a < CD2_DATA[1][1]
        if math.isinf(v) or math.isnan(v) or data and not any(raw) or (op, v) in seen:
            continue
        seen.add((op, v))
        out.append((op, v, 'laid' if op == 48 and not data and (based[a] or a in INTERNAL_FLOATS) else 'extern', a))
    return out + [(op, struct.unpack('>d' if op == 50 else '>f', read(a, FLOAT_LOADS.get(op, 4)))[0], 'pool', a)
                  for a, op in sorted(pool.items())]


def model_constants(read, funcs, deps=(), manifest=None):
    """The constants a per-file model registers: direct_constants' of the file's functions (funcs), then those of the
    matched callees the model links in (deps, dependencies()'s list) whose value none of funcs loads. A linked callee's
    code is CD2's only if its literals are where CD2 has them. With them in the model's own pool its loads take other
    registers, and a caller's code depends on the registers its callee writes: cFixedVehicleTurret's constructor
    (0x826B7D50) writes r4..r11, but wrote only r7..r11 with its floats pooled, which reordered the vtable stores of
    cAgencyTank's constructor (0x826FCD08) before the call. The file's own functions keep their say: a value they load,
    from a constant or from the pool, stays as they need it. The callees' own pool constants are left to c2, which pools
    them where it first uses them. manifest: the one deps came from."""
    own = direct_constants(read, funcs)
    table = table_address(read, funcs, own)
    tables = [(0, 0.0, 'tables', table)] if table else []
    if not deps:
        return own + tables
    if manifest is None:
        manifest = json.load(open(os.path.join(ROOT, 'config', 'matched_functions.json')))
    files = {dependency_tag(f): f for f in manifest['files']}
    callees = []
    for obj, taken in deps:
        src = files.get(os.path.splitext(os.path.basename(obj))[0])
        callees += [f for f in manifest['files'].get(src, []) if f.get('matching', True) and
                    any(symbol_matches(f['symbol'], n) for n in taken)]
    values = {(op, v) for op, v, _, _ in own}
    theirs = [c for c in direct_constants(read, callees) if c[2] != 'pool' and (c[0], c[1]) not in values]
    pools = [c for c in own if c[2] == 'pool']
    return [c for c in own if c[2] != 'pool'] + theirs + pools + tables


_QUALIFIED = {}


def qualified(mangled):
    """'?name@s1@s2@@3...' -> '::s2::s1::name' for plain data symbols; None for templates, back-references, locals"""
    try:
        return _QUALIFIED[mangled]
    except KeyError:
        pass
    m = re.match(r'\?([A-Za-z_]\w*)@((?:[A-Za-z_]\w*@)*)@([0-3])', mangled)
    if not m:
        out = None
    else:
        scopes = [s for s in m.group(2).split('@') if s]
        out = '::' + '::'.join(list(reversed(scopes)) + [m.group(1)])
    _QUALIFIED[mangled] = out
    return out


def function_symbols(obj):
    """Qualified names of the static member and free functions defined in the object, excluding overloaded names.
    LTCG rewrites the calling convention of a function whose callers are all known (e.g. drops an unused parameter);
    in CD2 such functions are often reached through pointers (factories, callbacks), so the model takes their address."""
    key = ('function_symbols', _file_key(obj))
    hit = _OBJECT_MEMO.get(key, _MISS)
    if hit is not _MISS:
        return hit

    def compute():
        o = _obj(obj)
        secs = o.sections
        seen = {}
        for s in o.symbols.values():
            if s.cls != 2 or s.sec <= 0 or not secs[s.sec - 1]['ch'] & 0x20:
                continue
            m = re.match(r'\?([A-Za-z_]\w*)@((?:[A-Za-z_]\w*@)*)@([SKCY])', s.name)
            if not m:
                continue
            scopes = [x for x in m.group(2).split('@') if x]
            q = '::' + '::'.join(list(reversed(scopes)) + [m.group(1)])
            seen.setdefault(q, set()).add(s.name)
        return sorted(q for q, names in seen.items() if len(names) == 1)
    return _object_memo(key, compute)


_UNDECORATED = {}


def undecorated(name):
    """The C++ declaration a decorated name stands for (verify_src.undecorate), or '' if it cannot say"""
    hit = _UNDECORATED.get(name)
    if hit is None:
        try:
            hit = undecorate(name)
        except RuntimeError:
            hit = ''
        _UNDECORATED[name] = hit
    return hit


def virtual_functions(obj):
    """Decorated names of the virtual member functions defined in the object (not their adjustor thunks).
    A virtual function's address is in its class's vtable, which CD2's whole program emits wherever the class is
    constructed or destroyed. The model emits it only if one of the files it links has the class's constructor or
    destructor, and LTCG rewrites the calling convention of a function nothing takes the address of (an IsA that ignores
    `this` gets its class argument in r3, where CD2's, reached through the vtable, reads r4). The stubs object, which is
    not /GL code, refers to each of them (write_stubs), as the vtables CD2 emits do."""
    key = ('virtual_functions', _file_key(obj))
    hit = _OBJECT_MEMO.get(key, _MISS)
    if hit is not _MISS:
        return hit

    def compute():
        o = _obj(obj)
        secs = o.sections
        out = set()
        for s in o.symbols.values():
            if s.cls != 2 or s.sec <= 0 or not secs[s.sec - 1]['ch'] & 0x20 or not s.name.startswith('?'):
                continue
            if re.match(r'(public|protected|private): virtual ', undecorated(s.name)):
                out.add(s.name)
        return sorted(out)
    return _object_memo(key, compute)


_SCRIPT_METHOD_PREFIXES = None


def script_method_prefixes():
    """The manifest symbols (config/matched_functions.json, work-in-progress entries included) of the functions CD2
    registers as script methods: CD2's registration code builds the function's address (lis/addi) and then its name
    (cd2.py game_references()['names']), so the address escapes there."""
    global _SCRIPT_METHOD_PREFIXES
    if _SCRIPT_METHOD_PREFIXES is None:
        import cd2  # the game's references and the manifest
        names = cd2.game_reference_names()
        _SCRIPT_METHOD_PREFIXES = sorted({e['symbol'] for es in cd2.manifest()['files'].values() for e in es
                                          if '0x%08X' % int(e['address'], 16) in names})
    return _SCRIPT_METHOD_PREFIXES


def script_methods(obj):
    """Decorated names of the functions the object defines that CD2 registers as script methods
    (script_method_prefixes). Like a virtual function's (virtual_functions), such a function's address escapes in CD2,
    through the script registration the model does not have for most classes; without it LTCG treats a function only
    direct calls reach as its own: cCharacterEntityIF::FaceAndPrimaryFire (registered at 0x823ED36C) got the constant
    arguments of its one modelled caller (PedestrianGuard's slot 98) folded in and was expanded there. The stubs object
    refers to each of them (write_stubs), as CD2's registration code does."""
    global _SCRIPT_MATCHER
    prefixes = script_method_prefixes()
    if not prefixes:
        return []
    if _SCRIPT_MATCHER is None:
        _SCRIPT_MATCHER = _Prefixes(prefixes)
    if not _SCRIPT_MATCHER:
        return []
    key = ('script_methods', _file_key(obj))
    return _object_memo(key, lambda: sorted({n for n, _, _ in coff.functions(obj) if _SCRIPT_MATCHER.matches(n)}))


_CALL_ARGUMENTS = None
NO_ARGUMENT = -0x80000000  # call_arguments: a register no `li` set


def _writes_gpr(w, k):
    """Whether the PowerPC instruction w may write general register k (an over-approximation is safe: it only makes a
    value unknown). Branches are handled by the caller."""
    op, rd, ra = w >> 26, (w >> 21) & 31, (w >> 16) & 31
    if op in (7, 8, 12, 13, 14, 15, 32, 34, 40, 42, 58):  # mulli subfic addic addic. addi addis lwz lbz lhz lha ld/lwa
        return rd == k or (op == 58 and w & 3 == 1 and ra == k)
    if op in (33, 35, 41, 43):  # lwzu lbzu lhzu lhau
        return rd == k or ra == k
    if op in (37, 39, 45, 49, 51, 53, 55):  # stwu stbu sthu lfsu lfdu stfsu stfdu
        return ra == k
    if op == 62:  # std / stdu
        return w & 3 == 1 and ra == k
    if op in (20, 21, 23, 24, 25, 26, 27, 28, 29, 30):  # rlwimi rlwinm rlwnm ori oris xori xoris andi. andis. rld*
        return ra == k
    if op == 46:  # lmw
        return k >= rd
    if op == 31:
        xo = (w >> 1) & 0x3FF
        if xo in (0, 32, 4, 68, 144, 467, 54, 86, 246, 278, 1014, 598, 854, 470, 982, 146, 178,  # cmp tw mt* cache sync
                  151, 215, 407, 149, 662, 918, 150, 214, 663, 727, 983, 231, 487, 135, 167, 199):  # stores
            return False
        if xo in (183, 247, 439, 181, 695, 759, 567, 631):  # stores and float loads with update
            return ra == k
        if xo in (28, 60, 124, 284, 316, 412, 444, 476, 24, 536, 792, 824, 26, 58, 922, 954, 986, 27, 539, 794, 826, 827):
            return ra == k  # logical and shift: rA is the destination
        if xo in (55, 119, 311, 375, 53, 373):  # loads with update
            return rd == k or ra == k
        return rd == k
    return op not in (2, 3, 4, 5, 6, 10, 11, 19, 36, 38, 44, 47, 48, 50, 52, 54, 59, 63)  # traps, VMX, compares, CR, stores, FP


def call_arguments():
    """CD2's direct calls with what each passes, as arrays sorted by callee: (callees, sites, args), args holding 8
    values per call, those of r3..r10 at the call, each the constant an `li` loads in the call's block or NO_ARGUMENT
    (anything else: a register copy, a load, a value from before the block or from another call); calls_to() reads
    them. Computed once from the game; cached in build/cd2/call_arguments.bin (keyed by the executable's size and
    time)."""
    global _CALL_ARGUMENTS
    if _CALL_ARGUMENTS is not None:
        return _CALL_ARGUMENTS
    import cd2
    path = os.path.join(cd2.WORK, 'call_arguments.bin')
    key = '%d:%d:3' % (os.path.getsize(cd2.EXE), int(os.path.getmtime(cd2.EXE)))
    try:
        with open(path, 'rb') as fh:
            head = json.loads(fh.readline())
            if head.get('key') == key:
                arrays = tuple(array.array(t) for t in ('I', 'I', 'i'))
                for arr, n in zip(arrays, (head['n'], head['n'], 8 * head['n'])):
                    arr.fromfile(fh, n)
                _CALL_ARGUMENTS = arrays
                return arrays
    except (OSError, ValueError, EOFError, KeyError):
        pass
    exe = game_file(cd2.EXE)
    pe = struct.unpack_from('<I', exe, 0x3C)[0]
    nsec = struct.unpack_from('<H', exe, pe + 6)[0]
    opt = struct.unpack_from('<H', exe, pe + 20)[0]
    base = struct.unpack_from('<I', exe, pe + 24 + 28)[0]
    calls = []
    for i in range(nsec):
        name, vs, va, rs, rp = struct.unpack_from('<8sIIII', exe, pe + 24 + opt + 40 * i)
        if name.rstrip(b'\0') != b'.text':
            continue
        va += base
        ws = code_words(memoryview(exe)[rp:rp + min(vs, rs) // 4 * 4])
        targets = set()  # block starts: branch targets (a value set before one may come from another path)
        for j, w in enumerate(ws):
            op = w >> 26
            if op == 18 and not w & 2:
                off = w & 0x03FFFFFC
                targets.add((va + 4 * j + (off - 0x04000000 if off & 0x02000000 else off)) & 0xFFFFFFFF)
            elif op == 16 and not w & 2:
                off = w & 0xFFFC
                targets.add((va + 4 * j + (off - 0x10000 if off & 0x8000 else off)) & 0xFFFFFFFF)
        for j, w in enumerate(ws):
            if w >> 26 != 18 or w & 3 != 1:  # bl
                continue
            site = va + 4 * j
            off = w & 0x03FFFFFC
            callee = (site + (off - 0x04000000 if off & 0x02000000 else off)) & 0xFFFFFFFF
            args = []
            for k in range(3, 11):
                val = NO_ARGUMENT
                for b in range(1, 129):  # the block may be long (cPlayerTriggerBase's constructor sets r4 39 back)
                    if j - b < 0:
                        break
                    p = ws[j - b]
                    po = p >> 26
                    if po in (16, 17, 18) or (po == 19 and (p >> 1) & 0x3FF in (16, 528)):
                        break  # a branch or call: the value comes from elsewhere
                    if _writes_gpr(p, k):
                        if po == 14 and (p >> 16) & 31 == 0 and (p >> 21) & 31 == k:  # li rk, imm
                            imm = p & 0xFFFF
                            val = imm - 0x10000 if imm & 0x8000 else imm
                        break
                    if site - 4 * b in targets:
                        break
                args.append(val)
            calls.append((callee, site, args))
    calls.sort(key=lambda c: (c[0], c[1]))
    arrays = (array.array('I', (c for c, _, _ in calls)), array.array('I', (x for _, x, _ in calls)),
              array.array('i', (v for _, _, args in calls for v in args)))
    _CALL_ARGUMENTS = arrays
    os.makedirs(os.path.dirname(path), exist_ok=True)
    tmp = '%s.%d.%d' % (path, os.getpid(), threading.get_ident())
    with open(tmp, 'wb') as fh:
        fh.write(json.dumps(dict(key=key, n=len(calls))).encode() + b'\n')
        for arr in arrays:
            arr.tofile(fh)
    os.replace(tmp, path)
    return arrays


def calls_to(callee):
    """[(site, args)] of CD2's direct calls to callee in address order (call_arguments), args a tuple of 8, None where
    no constant is known"""
    callees, sites, args = call_arguments()
    lo, hi = bisect.bisect_left(callees, callee), bisect.bisect_right(callees, callee)
    return [(sites[i], tuple(None if v == NO_ARGUMENT else v for v in args[8 * i:8 * i + 8])) for i in range(lo, hi)]


_VARIED_ARGUMENT_PREFIXES = None


def varied_argument_prefixes():
    """The manifest symbols (work-in-progress entries included) of the functions whose arguments LTCG could not fold in
    CD2 although every call in their own file passes a constant: CD2's whole program also calls them from elsewhere
    (other objects, or functions of the file no manifest entry covers) with another value in that register
    (call_arguments). The model compiles only the file's own callers, so LTCG would fold the constant into the
    function and drop it from every caller (cAgencySquadChopper's TerminatePintleMounts while its only modelled
    callers passed `false`). Also those with no call in the file whose other callers pass two different constants in
    one register: the file may still use them through an inline expansion that CD2's code does not show as a call
    (cCharacterInterface::AddEquipment, expanded in AddDefaultEquipmentByName; its out-of-line copy's CD2 callers
    pass 0 and 1 in r5), and no LTCG could have folded that argument. Their address escapes as a script method's does
    (script_methods), unless the model calls them from a phantom, which passes arguments of its own: that varies them
    too, and leaves LTCG free to drop one the function never reads, as CD2's did (called_by_phantoms). Callers outside
    the file alone are not enough: CD2's LTCG saw them too, and dropped an argument none of them needed
    (cCharacterAnimSetManager::RetrieveAnimProfile's unused `this`). The functions of INSTANCE_ARGUMENTS and
    LOCAL_ARGUMENTS are left out: an address would keep the `this` that CD2's lost, or add a caller that passes any
    reference, and their phantoms vary every other argument."""
    global _VARIED_ARGUMENT_PREFIXES
    with _VARIED_LOCK:
        if _VARIED_ARGUMENT_PREFIXES is None:
            _VARIED_ARGUMENT_PREFIXES = _varied_argument_prefixes()
        return _VARIED_ARGUMENT_PREFIXES


_VARIED_LOCK = threading.Lock()


# Inline functions CD2 calls on another object than the one every modelled caller passes, though no `bl` shows it since
# all the calls are expanded: with the argument folded, the callee's own copy, whose size c2 weighs at each call, is two
# instructions longer than CD2's. NetP2P::RetLocalNodeID is expanded on the `this` of the method 0x828222F8
# (0x8282240C), where the modelled callers all pass g_NetP2P; IsNodeInGame (0x828244F0) then called it instead of
# expanding it, in the models of other files.
VARIED_INLINES = ('?RetLocalNodeID@NetP2P@Network@@',)


def _varied_argument_prefixes():
    """varied_argument_prefixes from the game's calls, kept in build/cd2/varied_prefixes.json for the executable and
    the manifest it comes from (so that most runs never read the calls)"""
    import cd2  # the manifest
    path = os.path.join(cd2.WORK, 'varied_prefixes.json')
    key = '%d:%d:5:%s' % (os.path.getsize(cd2.EXE), int(os.path.getmtime(cd2.EXE)), buildcache.file_sha(cd2.MANIFEST))
    try:
        with open(path) as fh:
            cached = json.load(fh)
        if cached.get('key') == key:
            return cached['prefixes']
    except (OSError, ValueError):
        pass
    out = set(VARIED_INLINES)
    for es in cd2.manifest()['files'].values():
        own = [(int(e['address'], 16), int(e['address'], 16) + e['size']) for e in es]
        for e in es:
            if any(r[0].search(e['symbol']) for r in INSTANCE_ARGUMENTS + LOCAL_ARGUMENTS):
                continue
            sites = calls_to(int(e['address'], 16))
            seen = [a for s, a in sites if any(lo <= s < hi for lo, hi in own)]
            unseen = [a for s, a in sites if not any(lo <= s < hi for lo, hi in own)]
            if not unseen:
                continue
            for k in range(8):
                vals = {a[k] for a in seen}
                if (len(vals) == 1 and None not in vals and any(a[k] not in vals for a in unseen) or
                        not seen and len({a[k] for a in unseen} - {None}) > 1):
                    out.add(e['symbol'])
                    break
    out = sorted(out)
    tmp = '%s.%d.%d' % (path, os.getpid(), threading.get_ident())
    with open(tmp, 'w') as fh:
        json.dump(dict(key=key, prefixes=out), fh)
    os.replace(tmp, path)
    return out


def varied_argument_functions(obj):
    """Decorated names of the functions the object defines whose arguments CD2's other callers vary
    (varied_argument_prefixes); the stubs object refers to each of them, as for script_methods."""
    global _VARIED_MATCHER
    prefixes = varied_argument_prefixes()
    if not prefixes:
        return []
    if _VARIED_MATCHER is None:
        _VARIED_MATCHER = _Prefixes(prefixes)
    if not _VARIED_MATCHER:
        return []
    key = ('varied_argument_functions', _file_key(obj))
    return _object_memo(key, lambda: sorted({n for n, _, _ in coff.functions(obj) if _VARIED_MATCHER.matches(n)}))


def data_symbols(obj):
    key = ('data_symbols', _file_key(obj))

    def compute():
        o = _obj(obj)
        secs = o.sections
        names = set()
        for s in o.symbols.values():
            if s.cls != 2 or s.type & 0x20:
                continue
            if s.sec > 0 and secs[s.sec - 1]['ch'] & 0x20:
                continue
            q = qualified(s.name)
            if q:
                names.add(q)
        return sorted(names)
    return _object_memo(key, compute)


def map_functions(path):
    """The functions of a link map with the object each came from: sorted [(address, symbol, object)]."""
    out = []
    for a, n, tail in _map_rows(path):
        parts = tail.split()
        if parts and parts[0] == 'f':
            out.append((a, n, parts[-1]))
    return sorted(out)


def map_funcs(path, exclude=()):
    """The functions of a link map: sorted [(address, symbol)], without those of the objects named in exclude."""
    return [(a, n) for a, n, o in map_functions(path) if o not in exclude]


def image_reader(path):
    d = open(path, 'rb').read()
    pe = struct.unpack_from('<I', d, 0x3C)[0]
    nsec = struct.unpack_from('<H', d, pe + 6)[0]
    opt = struct.unpack_from('<H', d, pe + 20)[0]
    base = struct.unpack_from('<I', d, pe + 24 + 28)[0]
    secs = [struct.unpack_from('<8sIIII', d, pe + 24 + opt + 40 * i) for i in range(nsec)]

    def rd(va, n):
        rva = va - base
        for name, vs, vaddr, rs, rp in secs:
            if vaddr <= rva < vaddr + max(vs, rs):
                return d[rp + rva - vaddr: rp + rva - vaddr + n]
        return b''
    return rd


def undefined_symbols(plain_obj):
    key = ('undefined_symbols', _file_key(plain_obj))
    hit = _OBJECT_MEMO.get(key, _MISS)
    if hit is not _MISS:
        return hit

    def compute():
        o = _obj(plain_obj)
        return {x.name for x in o.symbols.values()
                if x.sec == 0 and x.cls == 2 and x.value == 0 and x.name}
    return _object_memo(key, compute)


def defined_symbols(plain_obj):
    key = ('defined_symbols', _file_key(plain_obj))
    hit = _OBJECT_MEMO.get(key, _MISS)
    if hit is not _MISS:
        return hit

    def compute():
        o = _obj(plain_obj)
        return {x.name for x in o.symbols.values() if x.sec > 0 and x.cls == 2 and x.name}
    return _object_memo(key, compute)


EXPANDED_FUNCTIONS = os.path.join(ROOT, 'config', 'expanded_functions.txt')


def expanded_functions(path=None):
    """{repository path: [symbol prefix]} from config/expanded_functions.txt: functions CD2 expanded at every call site
    (no out-of-line copy, so no manifest entry can name them) whose bodies a dependent file's model may link
    (dependencies). Each line: <path in src/>   <symbol prefix>   # evidence."""
    path = path or EXPANDED_FUNCTIONS
    out = {}
    if os.path.exists(path):
        for line in open(path):
            body = line.split('#', 1)[0].split()
            if len(body) == 2:
                out.setdefault(body[0], []).append(body[1])
            elif body:
                raise ValueError('%s: a line needs a path and a symbol prefix: %s' % (path, line.strip()))
    return out


def dependencies(src, plain_obj, d, env, manifest=None, override=None):
    """The other repository files linked with /GL into src's model: direct_dependencies' and, by the same rule, those
    files' own, since a callee's size and register use depend on what c2 sees of its callees (0x82459BE0, 0x82775828,
    0x8264DF90, 0x827DB7A8 and 0x8224F3C8 are exact only with them; the next level changes nothing, 2026-12-26). A file
    defining a function src's code takes that is not proven there stays out; as in direct_dependencies, what only src's
    data reaches (the XDK's std exception deleting destructors) does not count."""
    out = direct_dependencies(src, plain_obj, d, env, manifest, override)
    if manifest is None:
        manifest = json.load(open(os.path.join(ROOT, 'config', 'matched_functions.json')))
    files = {dependency_tag(f): f for f in manifest['files']}
    needed = undefined_symbols(plain_obj) & code_symbols(plain_obj, unproven_functions(src, manifest))

    def tag(obj):
        return os.path.splitext(os.path.basename(obj))[0]
    have = {tag(obj) for obj, _ in out}
    for obj, _ in list(out):
        f = files.get(tag(obj))
        if f is None or f in (override or {}):
            continue
        for deeper, taken in direct_dependencies(f, os.path.splitext(obj)[0] + '_plain.obj', d, env, manifest, override):
            if tag(deeper) in have or files.get(tag(deeper)) == src:
                continue
            if needed & {n for n, _, _ in coff.functions(os.path.splitext(deeper)[0] + '_plain.obj')}:
                continue  # direct_dependencies left it out: src's code takes something unproven from it
            have.add(tag(deeper))
            out.append((deeper, taken))
    return out


def dependency_tag(src):
    """The base name of a dependency's objects."""
    return 'dep_' + re.sub(r'\W', '_', os.path.splitext(src)[0])


def direct_dependencies(src, plain_obj, d, env, manifest=None, override=None):
    """The files whose functions src itself calls, linked with /GL into its model: [(/GL object, symbols src takes)].

    CD2 was linked as one program, so LTCG saw the body of every function a file calls, and a callee's body can change
    the caller's code (VFX::cRopes::ShowRopeSegments has a 16-byte larger frame because LTCG sees GDb::ConsoleOutput's
    body). A file is linked in when src calls a function that file has matched (a manifest entry not marked work in
    progress, identified as the gates identify it), and only if every function src's code takes from it is such a
    function (its data may come along: a variable has no code to prove, and CD2's program defines it there too). So the
    code LTCG compiles src's functions against is code the gates prove identical to CD2's; unmatched functions and
    everything else src's code reaches stay stubs. What only src's own work in progress takes does not count: those
    functions prove nothing either way (cNetworkLODManager::Update, 0x82812478, calls the submanagers' Update, neither
    matched; the file's constructor needs the submanagers' constructor and Init). Symbols src reaches only from its
    data do not count: every object emits the XDK's std exception deleting destructors, header COMDATs its vtables
    name, and taking them from the dependency (cNonGameBase.cpp, for every `new` factory) changes no code of src. Its
    virtual functions and script methods escape as src's own do (build_ltcg). The rule is the same for every file; the
    one list kept by hand is config/expanded_functions.txt (expanded_functions): functions CD2 expanded at every call
    site, which have no out-of-line copy for a manifest entry to name, count as matched, their proof being the exact
    callers that expand them. A dependency's calls within its own file reach that file's /GL bodies, matched or not,
    since the whole file is linked in. Those bodies can shape only the dependency's code, and through
    it ours; the caller is still compared word for word with CD2. override: {repository path: path of a modified
    copy} (a branch under review)."""
    if manifest is None:
        manifest = json.load(open(os.path.join(ROOT, 'config', 'matched_functions.json')))
    override = override or {}
    cache_key = None
    if not override:
        cache_key = (src, _file_key(plain_obj), env.get('INCLUDE'), env.get('CL'), env.get('_CL_'))
        hit = _DEPS_CACHE.get(cache_key)
        if hit is not None and hit[0] is manifest:
            return list(hit[1])
    needed = undefined_symbols(plain_obj)
    code = code_symbols(plain_obj, unproven_functions(src, manifest))
    os.makedirs(d, exist_ok=True)
    deps = []
    index = manifest_index(manifest)
    calls_into = {other for n in needed for other, _ in index.naming(n)}  # files with a matched function src takes
    expanded = expanded_functions()
    calls_into |= {other for other, ps in expanded.items() if any(symbol_matches(p, n) for p in ps for n in needed)}
    for other in sorted(calls_into):
        funcs = manifest['files'].get(other, [])
        prefixes = [f['symbol'] for f in funcs if f.get('matching', True)] + expanded.get(other, [])
        if other == src or not ltcg_built(other):
            continue  # a plain object's bodies were not /GL code in CD2: they stay stubs
        tag = dependency_tag(other)

        def cl(extra, out):
            if other not in override:  # the repository's file: one object for every model this process links it into
                return shared_object(other, extra, os.path.basename(out), env)
            r = buildcache.compile(plain_command(other, out, override.get(other), extra), env)
            if r.returncode:
                raise RuntimeError('%s (a dependency): compile error\n%s' % (other, r.stdout + r.stderr))
            return out
        plain = cl([], os.path.join(d, tag + '_plain.obj'))
        compiled = coff.functions(plain)
        compiled_index = SymbolIndex(compiled, 0)
        proven = set()
        for p in prefixes:
            hit = compiled_index.matching(p)
            if hit:
                proven.add(hit[0][0])
        taken = needed & defined_symbols(plain)
        reached = taken & code & {n for n, _, _ in compiled}  # the functions
        if reached and reached <= proven:
            # spelled as the model copy that links it spells them (/Dprivate=public): a protected member it defines
            # (cGUIDEventHandlerBase::AddEntityToMap) is otherwise another symbol, and the copy gets a stub instead
            # /Z7: the link's PDB then names its static data too (StaticNames)
            deps.append((cl(['/GL', '/Z7', '/Dprivate=public', '/Dprotected=public'], os.path.join(d, tag + '.obj')),
                         taken))
    if cache_key is not None:
        if len(_DEPS_CACHE) > 2048:
            _DEPS_CACHE.clear()
        _DEPS_CACHE[cache_key] = (manifest, list(deps))
    return deps


_SHARED, _SHARED_LOCK = {}, threading.Lock()


def shared_object(src, extra, name, env):
    """The object of repository file src (plain_command with extra) under name in a folder all of this process's
    models share, put in place (usually from the cache) once: a dependency is linked into many models, and each placing
    its own costs a file (a hard link writes as much as a small file)"""
    k = (src, tuple(extra), name)
    with _SHARED_LOCK:
        if not _SHARED:
            _SHARED[None] = work_dir('deps_')
        entry = _SHARED.setdefault(k, [threading.Lock(), None])
    with entry[0]:
        if entry[1] is None:
            out = os.path.join(_SHARED[None], name)
            r = buildcache.compile(plain_command(src, out, None, extra), env)
            if r.returncode:
                raise RuntimeError('%s (a dependency): compile error\n%s' % (src, r.stdout + r.stderr))
            entry[1] = out
        return entry[1]


def unproven_functions(src, manifest):
    """The symbol prefixes of src's work in progress (manifest entries with "matching": false)"""
    return tuple(f['symbol'] for f in manifest['files'].get(src, []) if not f.get('matching', True))


def code_symbols(plain_obj, without=()):
    """The symbols the object's functions relocate against (its code's calls and references, not its data's), but for
    the functions named by the symbol prefixes without"""
    key = ('code_symbols', _file_key(plain_obj), tuple(without))
    hit = _OBJECT_MEMO.get(key, _MISS)
    if hit is not _MISS:
        return hit

    def compute():
        o = _obj(plain_obj)
        return {sym for fname in o.functions() if not any(symbol_matches(p, fname) for p in without)
                for _, _, sym, _ in o.relocations(fname)}
    return _object_memo(key, compute)


# The thread-local variables of other objects that our sources use: {decorated name: (its offset in CD2's .tls section,
# its size)}. c2 reaches one through its offset in that section (`li r10, offset`), so a stub in .text would not link.
# hkMonitorStream::m_ptr (its four pointers: include/Havok/hkMonitorStream.h) is Havok's; every timer in CD2 uses 8.
THREAD_LOCALS = {'?m_ptr@hkMonitorStream@@%dPAPADA' % access: (8, 16) for access in (0, 2)}  # private, or made public


def write_stubs(names, path, refs=()):
    """A plain object that defines the given symbols, each at its own address. Unresolved references would all land on
    0; with the stubs every external call and global in the LTCG image has a distinct, nameable target. The stubs are
    not /GL code, so link-time code generation cannot look into them. refs: symbols the LTCG objects define whose
    address the object's data takes (one word each, as a vtable holds a virtual function: virtual_functions). A
    THREAD_LOCALS variable lies in the object's .tls section, at CD2's offset."""
    names = sorted(set(names) - set(refs))
    refs = sorted(refs)
    if not names and not refs:
        return None
    local = [n for n in names if n in THREAD_LOCALS]
    sections = [(b'.text', b'\x4e\x80\x00\x20' * len(names), 0x60500020),  # blr
                (b'.data', b'\0\0\0\0' * len(refs), 0xC0300040)]
    if local:
        sections.append((b'.tls', b'\0' * max(sum(THREAD_LOCALS[n]) for n in local), 0xC0300040))
    strtab, syms, at = [], [], 4
    for k, n in enumerate(names + refs):
        nb = n.encode('latin-1')
        if len(nb) <= 8:
            raw = nb.ljust(8, b'\0')
        else:
            raw = b'\0\0\0\0' + struct.pack('<I', at)
            strtab.append(nb + b'\0')
            at += len(nb) + 1
        if n in local:
            value, section, kind = THREAD_LOCALS[n][0], 3, 0
        elif k < len(names):
            value, section, kind = 4 * k, 1, 0x20
        else:
            value, section, kind = 0, 0, 0x20  # external, defined by an LTCG object
        syms.append(struct.pack('<8sIhHBB', raw, value, section, kind, 2, 0))
    strtab, syms = b''.join(strtab), b''.join(syms)
    pos = 20 + 40 * len(sections)
    rel_at = pos + sum(len(b) for _, b, _ in sections)
    rels = b''.join(struct.pack('<IIH', 4 * i, len(names) + i, 0x0002) for i in range(len(refs)))  # IMAGE_REL_PPC_ADDR32
    head = struct.pack('<HHIIIHH', 0x1F2, len(sections), 0, rel_at + len(rels), len(names) + len(refs), 0, 0)
    for name, b, flags in sections:
        own = refs if name == b'.data' else ()
        head += struct.pack('<8sIIIIIIHHI', name, 0, 0, len(b), pos, rel_at if own else 0, 0, len(own), 0, flags)
        pos += len(b)
    with open(path, 'wb') as fh:
        fh.write(head + b''.join(b for _, b, _ in sections) + rels + syms + struct.pack('<I', 4 + len(strtab)) + strtab)
    return path


def unresolved_symbols(stdout):
    """The symbols a link's errors call unresolved. A C++ symbol is printed as `"<undecorated>" (<decorated>)`, a C one
    (the compiler's __savegprlr_N, say) bare: LTCG code generation can call one the plain object never named."""
    return {cpp or c for cpp, c in re.findall(r'error LNK20(?:01|19): unresolved external symbol '
                                              r'(?:"[^"]*" \((\S+)\)|(\S+))', stdout)}


MAP_ROW = re.compile(r'^[ \t]*[0-9a-f]{4}:[0-9a-f]+[ \t]+(\S+)[ \t]+([0-9a-f]{8})(?:[ \t](.*))?$', re.M)
_MAP_ROWS = collections.OrderedDict()  # file identity -> [(address, symbol, line tail)], bounded LRU
_MAP_ROWS_MAX = 64


def _map_rows(path):
    key = _file_key(path)
    hit = _MAP_ROWS.get(key)
    if hit is not None:
        _MAP_ROWS.move_to_end(key)
        return hit
    text = open(path).read()
    out = []
    for m in MAP_ROW.finditer(text):
        out.append((int(m.group(2), 16), m.group(1), m.group(3) or ''))
    _MAP_ROWS[key] = out
    if len(_MAP_ROWS) > _MAP_ROWS_MAX:
        _MAP_ROWS.popitem(last=False)
    return out


def map_symbols(path):
    """Every symbol of the LTCG link map (publics and statics): sorted [(address, name)]."""
    return sorted((a, n) for a, n, _ in _map_rows(path))


def map_stub_names(path):
    """The symbols the link map credits to the stubs object (write_stubs): they hold a `blr`, not the symbol's data"""
    return {n for _, n, tail in _map_rows(path) if tail.split()[-1:] == ['stubs.obj']}


def pdb_streams(path):
    """The streams of an MSF 7.00 file (the link's PDB): [bytes]."""
    d = open(path, 'rb').read()
    if not d.startswith(b'Microsoft C/C++ MSF 7.00\r\n\x1aDS\0\0\0'):
        raise RuntimeError('%s is not an MSF 7.00 PDB' % path)
    bs, _, _, ndir, _, bmap = struct.unpack_from('<6I', d, 32)
    blocks = lambda idx: b''.join(d[i * bs:(i + 1) * bs] for i in idx)
    directory = blocks(struct.unpack_from('<%dI' % -(-ndir // bs), d, bmap * bs))[:ndir]
    n = struct.unpack_from('<I', directory)[0]
    sizes, pos, out = struct.unpack_from('<%dI' % n, directory, 4), 4 + 4 * n, []
    for size in sizes:
        k = 0 if size == 0xFFFFFFFF else -(-size // bs)
        out.append(blocks(struct.unpack_from('<%dI' % k, directory, pos))[:size] if k else b'')
        pos += 4 * k
    return out


S_LDATA32, S_END = 0x110C, 0x0006
SCOPE_OPEN = {0x1102, 0x1103, 0x1104, 0x110F, 0x1110, 0x1132, 0x1146, 0x1147, 0x114D}  # thunk, block, with, procs, ...
SCOPE_CLOSE = {S_END, 0x114E, 0x114F}


def pdb_static_data(path, module):
    """The static data (S_LDATA32) of one object in the link's PDB: [(section, offset, name)]. module: the object's
    basename. A static inside a function is named '<function>::<name>'."""
    st = pdb_streams(path)
    dbi = st[3]
    modsize = struct.unpack_from('<i', dbi, 24)[0]
    out, pos = [], 64
    while pos < 64 + modsize:
        stream, symsize = struct.unpack_from('<HI', dbi, pos + 34)
        p = pos + 64
        name = dbi[p:dbi.index(b'\0', p)].decode('latin-1')
        p += len(name) + 1
        p = dbi.index(b'\0', p) + 1  # the object file name
        pos = (p + 3) & ~3
        if stream == 0xFFFF or os.path.basename(name).lower() != module.lower():
            continue
        data, i, scopes = st[stream][:symsize], 4, []
        while i + 4 <= len(data):
            ln, kind = struct.unpack_from('<HH', data, i)
            body = data[i + 4:i + 2 + ln]
            if kind in SCOPE_OPEN:
                # procedures name themselves after their fixed fields; other scopes keep the enclosing name
                scopes.append(body[35:body.index(b'\0', 35)].decode('latin-1') if kind in (0x110F, 0x1110) else
                              (scopes[-1] if scopes else ''))
            elif kind in SCOPE_CLOSE and scopes:
                scopes.pop()
            elif kind == S_LDATA32:
                _, off, sec = struct.unpack_from('<IIH', body)
                nm = body[10:body.index(b'\0', 10)].decode('latin-1')
                out.append((sec, off, '%s::%s' % (scopes[-1], nm) if scopes else nm))
            if ln < 2:
                break
            i += 2 + ln
    return out


def write_statics(path, statics):
    """Keep pdb_static_data's result at path (a link's t.statics), replacing the file (it may be a cache entry's link)"""
    tmp = '%s.%d.%d' % (path, os.getpid(), threading.get_ident())
    with open(tmp, 'w') as fh:
        json.dump(statics, fh)
    os.replace(tmp, path)


def read_statics(path):
    """write_statics' list: [(section, offset, name)]"""
    with open(path) as fh:
        return [tuple(x) for x in json.load(fh)]


class StaticNames:
    """The names of a file's LTCG image for the reference check: the link map's symbols, and the file's static data
    from the link's PDB (the map lists no static data, so a reference to one would otherwise be credited to the symbol
    before it). A static takes the decorated name of the plain object's static with the same qualified name, else its
    PDB name. `internal` (for relocs.check_consistency) is every name with internal linkage: each file has its own.
    sizes (tools/cvtypes.py, compile_sizes) give data_symbol the exact extents relocs.identical_copies needs, so the
    shared copies it accepts (relocs.LTCG_SHARED_COPIES) are accepted for the functions exact only under LTCG too."""

    def __init__(self, d, plain_obj, sizes=None):
        o = self._obj = relocs.Obj(plain_obj, sizes)
        self.internal = set(o.internal)
        decorated = {}
        for s in o.symbols.values():
            if s.cls == 3 and s.sec > 0 and not o.sections[s.sec - 1]['ch'] & 0x20:
                q = qualified(s.name)
                if q:
                    decorated.setdefault(q, set()).add(s.name)
        image = open(os.path.join(d, 't.pe'), 'rb').read()
        pe = struct.unpack_from('<I', image, 0x3C)[0]
        nsec, opt = struct.unpack_from('<H', image, pe + 6)[0], struct.unpack_from('<H', image, pe + 20)[0]
        base = struct.unpack_from('<I', image, pe + 24 + 28)[0]
        vas = [struct.unpack_from('<I', image, pe + 24 + opt + 40 * k + 12)[0] for k in range(nsec)]
        statics = []
        for sec, off, nm in read_statics(os.path.join(d, 't.statics')):
            if not 1 <= sec <= nsec:
                continue
            names = decorated.get('::' + nm, ())
            name = next(iter(names)) if len(names) == 1 else nm
            self.internal.add(name)
            statics.append((base + vas[sec - 1] + off, name))
        self.symbols = sorted(map_symbols(os.path.join(d, 't.map')) + statics)
        self.statics = statics
        self.stubs = map_stub_names(os.path.join(d, 't.map'))
        # the image's decorations of the plain object's private and protected members (/Dprivate=public), back to
        # the plain object's
        def public(name):  # publicized(), and also a special member (??0, ??1, ??_G ...) of a non-template class
            m = re.match(r'(\?\?_?[0-9A-Z][A-Za-z_]\w*(?:@[A-Za-z_]\w*)*@@)([A-Z])(.*)$', name)
            return m.group(1) + PUBLIC_ACCESS.get(m.group(2), m.group(2)) + m.group(3) if m else publicized(name)
        self.plain_spelling = {}
        for s in o.symbols.values():
            if not s.name:
                continue
            pub = public(s.name)
            if pub != s.name:
                self.plain_spelling[pub] = s.name

    def plain_object(self):
        """The plain object's relocs.Obj (parsed once for both)"""
        return self._obj

    def symbol_bytes(self, name, n):
        return None  # strings are compared by check_references itself

    def data_symbol(self, name):
        """The plain object's data of name (relocs.Obj.data_symbol): the image's statics are the plain object's"""
        return self._obj.data_symbol(name)

def references(ws, start):
    """[(index, kind, address, opcode)] of every address a function uses: calls and branches leaving it, and data
    addresses built with lis (the addi that completes one, and loads/stores through it). Mirrors masked(): exactly
    the immediates it masks are the ones resolved here."""
    return [r[:4] for r in _walk_references(ws, start)]


def reference_origins(ws, start):
    """{index: address} for the address references (reference indices as references() gives them) that offset an
    address already complete rather than complete a lis half: a loop's `base - 4` for its stwu. The address is the
    complete one it derives from, which names the symbol: `base - 4` lies before the array, in whatever the image puts
    there. A load or store through such a register reaches real data, so its own address names it (LTCG's base
    register for neighbouring globals)."""
    return {r[0]: r[4] for r in _walk_references(ws, start) if r[4] is not None and r[1] == 'address'}


def stub_bases(ws, start):
    """{index: address} for the loads and stores through a register that holds a complete address (an addi built it):
    that address, for check_references' stub rule"""
    return {r[0]: r[4] for r in _walk_references(ws, start) if r[4] is not None and r[1] in ('load', 'store')}


def _walk_references(ws, start):
    """references() with each reference's origin: the complete address its register derives from, or None"""
    out, base, origin, slots = [], {}, {}, {}
    end = start + 4 * len(ws)

    def drop(r):
        base.pop(r, None)
        origin.pop(r, None)
    for i, w in enumerate(ws):
        op, rt, ra = w >> 26, (w >> 21) & 31, (w >> 16) & 31
        sx = (w & 0xFFFF) - 0x10000 if w & 0x8000 else w & 0xFFFF
        spilled = None
        if ra == 1:
            if op == 36:
                slots[sx] = base.get(rt)
            elif op == 32:
                spilled = slots.get(sx)
            elif op in STACK_STORE_SIZES:
                if op in (37, 39, 45, 53, 55):
                    slots.clear()
                else:
                    d, n = (sx & ~3 if op == 62 else sx), STACK_STORE_SIZES[op]
                    for k in [k for k in slots if k < d + n and k + 4 > d]:
                        del slots[k]
            elif op == 47 or op in (4, 31):
                slots.clear()
        elif op in (4, 31) and 1 in (ra, (w >> 11) & 31):
            slots.clear()
        if op == 15 and ra == 0:
            base[rt] = (w & 0xFFFF) << 16
            origin.pop(rt, None)
        elif op == 14 and ra in base and ra != 0:
            source = origin.get(ra)
            base[rt] = (base[ra] + sx) & 0xFFFFFFFF
            origin[rt] = base[rt] if source is None else source
            out.append((i, 'address', base[rt], op, source))
        elif op == 32 and ra == 1:  # see masked()
            origin.pop(rt, None)
            if spilled is not None:
                base[rt] = spilled
            else:
                base.pop(rt, None)
        elif (op in LOADS or op in STORES) and ra in base and ra != 0:
            out.append((i, 'load' if op in LOADS else 'store', (base[ra] + sx) & 0xFFFFFFFF, op, origin.get(ra)))
            if op in LOADS and op not in (48, 49, 50, 51):
                drop(rt)
        elif op == 18:
            disp = w & 0x03FFFFFC
            if disp & 0x02000000:
                disp -= 0x04000000
            tgt = (disp if w & 2 else start + 4 * i + disp) & 0xFFFFFFFF
            if not start <= tgt < end:
                out.append((i, 'call' if w & 1 else 'branch', tgt, op, None))
        elif op in LOGICAL_RA_DEST:
            drop(ra)
        elif op == 31:
            if (w >> 1) & 0x3FF not in X31_NO_GPR_WRITE:
                drop(ra)
                if (w >> 1) & 0x3FF not in X_LOGICAL:  # see masked()
                    drop(rt)
        elif op not in NO_GPR_WRITE and op not in LOADS:
            drop(rt)
        elif op in LOADS and op not in (48, 49, 50, 51):
            drop(rt)
    return out


# ---- whose address CD2 takes
#
# LTCG treats a global whose address no /GL code takes as unaliased: a store through a pointer cannot change it. So CD2
# loads such a global before a destructor's vptr stores (cSkillProfile's G_pDLCSkillProfile) and keeps a counter read
# once across the stores of a constructor. The model's escape array (escape_copy) takes the address of a global, so it
# must hold exactly the globals whose address CD2's program takes. That is read from CD2 itself (taken_addresses): an
# address is taken where code builds it in a register (lis + addi/ori) and then uses the register otherwise than as the
# base of a load or store (passes it to a function, stores it, compares it), or where data holds it. LTCG also builds
# the address of one global as a base for its neighbours (`addi r31, r11, 0xFF0` then `stw r30, 0xB2C(r31)`), which
# takes nothing. A global is matched to its CD2 address through the functions that are exact (model_escapes). Havok's
# libraries (config/library_splits.txt) came as VS2005-era objects without /GL (docs/feasibility.md), so what their code
# takes, LTCG never saw: hkVehicleInstance's update (0x82C18718) keeps the address of Havok's performance counter
# (0x83083B68) in its frame, and every game function with a Havok timer still reads that counter as unaliased.

CD2_CODE = ((0x821D0000, 0x8304906C), (0x83049200, 0x8304E2F4))  # .text and PSFD00 (the image is pinned: IMAGE_SHA1)
CD2_DATA = (RDATA, (0x83050000, 0x832B7400))  # .rdata and the initialized part of .data
CD2_PDATA = (0x8216F800, 0x821C2B90)  # .pdata: each function with a frame, (start, length in words << 8 | ...)
FLOAT_STORES = {52, 53, 54, 55}  # stfs, stfsu, stfd, stfdu: rS is a floating-point register
GPR_LOADS = {32, 33, 34, 35, 40, 41, 42, 43, 46, 58}
UPDATE_FORMS = {33, 35, 37, 39, 41, 43, 45, 49, 51, 53, 55}
X_LOGICAL = {24, 26, 27, 28, 58, 60, 124, 284, 316, 412, 444, 476, 536, 539, 792, 794, 824, 826, 827, 922, 954, 986}
X_UNARY = {26, 58, 824, 826, 827, 922, 954, 986}  # rA = f(rS) only (shift immediates, counts, sign extensions)
X_LOADS = {6, 7, 20, 21, 23, 38, 39, 53, 55, 71, 84, 87, 103, 119, 279, 311, 341, 343, 359, 373, 375, 534, 535, 567,
           599, 631, 790}
# the compiler's register save and restore helpers (__savegprlr_N, __savefpr_N, __savevmx_N and their __rest halves):
# they take r12 and the stack pointer, no argument
REGISTER_HELPERS = ((0x82F1E3D0, 0x82F1E474), (0x82F223C0, 0x82F22458), (0x82F22460, 0x82F22990))
X_STORES = {135, 149, 150, 151, 167, 181, 183, 199, 214, 215, 231, 247, 407, 439, 455, 487, 662, 663, 695, 727, 759,
            918, 983}
NATIVE_LIBRARY = re.compile(r'hk\w+\.lib\(')  # built without /GL
_TAKEN, _TAKEN_LOCK = None, threading.Lock()


def native_code(frames, path=None):
    """The [start, end) ranges of the libraries' code that LTCG did not see (NATIVE_LIBRARY, in library_splits.txt's
    form), sorted. frames: {function start: its size}, for the entries that give a function's start only."""
    out, native = [], False
    with open(path or os.path.join(ROOT, 'config', 'library_splits.txt'), encoding='utf-8') as fh:
        lines = fh.read().splitlines()
    for line in lines:
        f = line.split('#')[0].split()
        if not f:
            continue
        if not line[0].isspace():
            native = bool(NATIVE_LIBRARY.match(f[0]))
        elif native:
            start = int(f[1], 16)
            out.append((start, int(f[2], 16) if f[0] == 'text' else start + frames.get(start, 4)))
    return sorted(out)


def taken_addresses(read):
    """The sorted addresses CD2's code or data takes (see above), computed once per process from the game's code and
    data. Every judgement errs towards taken: an instruction it cannot place reads the register."""
    global _TAKEN
    with _TAKEN_LOCK:
        if _TAKEN is None:
            _TAKEN = sorted(_scan_taken(read))
        return _TAKEN


def _scan_taken(read):
    code = [(lo, code_words(read(lo, hi - lo))) for lo, hi in CD2_CODE]
    pdata = code_words(read(CD2_PDATA[0], CD2_PDATA[1] - CD2_PDATA[0]))
    frames = sorted((pdata[k], 4 * ((pdata[k + 1] >> 8) & 0x3FFFFF)) for k in range(0, len(pdata) - 1, 2) if pdata[k])
    starts = [s for s, _ in frames]
    taken, entry = set(), {}

    def section(a):
        return next(((lo, ws) for lo, ws in code if lo <= a < lo + 4 * len(ws)), (None, None))

    def end_of(a):
        """the end of the function holding a, or the next function's start (a leaf has no .pdata entry)"""
        k = bisect.bisect_right(starts, a) - 1
        if k >= 0 and a < frames[k][0] + frames[k][1]:
            return frames[k][0] + frames[k][1]
        return starts[k + 1] if k + 1 < len(starts) else a + 0x1000

    def reads_on_entry(tgt):
        """r3..r10 the code at tgt may read before writing them (straight-line, its first 64 instructions)"""
        if any(lo <= tgt < hi for lo, hi in REGISTER_HELPERS):
            return set()
        if tgt not in entry:
            lo, ws = section(tgt)
            out, written = (set(range(3, 11)), set()) if ws is None else (set(), set())
            for i, w in enumerate([] if ws is None else ws[(tgt - lo) // 4:(tgt - lo) // 4 + 64]):
                op, rt, ra, rb, xo = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, (w >> 1) & 0x3FF
                rd, wr = {rt, ra, rb}, set()  # by default every field is read
                if op in GPR_LOADS:
                    rd, wr = {ra}, {rt}
                elif op in LOADS or op in STORES or op in (10, 11):
                    rd = {ra, rt} if op in STORES else {ra}
                elif op in (7, 8, 12, 13, 14, 15):
                    rd, wr = ({ra} if ra or op not in (14, 15) else set()), {rt}
                elif op in LOGICAL_RA_DEST:
                    rd, wr = ({rt, rb} if op == 23 else {rt}), {ra}
                elif op == 31 and xo in X_LOGICAL:
                    rd, wr = ({rt} if xo in X_UNARY else {rt, rb}), {ra}
                elif op == 31 and xo in X_LOADS:
                    rd, wr = {ra, rb}, {rt}
                elif op == 31 and xo in (339, 467):  # mfspr, mtspr: the other two fields number the special register
                    rd, wr = (set(), {rt}) if xo == 339 else ({rt}, set())
                elif op in (4, 5, 6):
                    rd = {ra, rb}
                elif op == 18:
                    disp = (w & 0x03FFFFFC) - (0x04000000 if w & 0x02000000 else 0)
                    helper = any(a <= (tgt + 4 * i + disp) & 0xFFFFFFFF < b for a, b in REGISTER_HELPERS)
                    rd = set(range(3, 11)) if w & 1 and not helper else set()
                elif op == 19:
                    rd = {3, 4} if xo == 16 else set(range(3, 11)) if xo == 528 else set()
                elif op == 16:
                    rd = set()
                out |= {r for r in rd if 3 <= r <= 10} - written
                written |= wr
                if op == 19 and xo == 16 and (w >> 21) & 0x14 == 0x14:
                    break  # an unconditional blr
            entry[tgt] = out
        return entry[tgt]

    def spill(ws, lo, k, slot, value, end, depth):
        """Whether the store of an address to slot(r1) is c2's own spill: the function reloads the slot, and forms no
        address at or below it in its frame (a local or an argument block could hold it). The reloads' uses are
        followed as the register's own are."""
        n = bisect.bisect_right(starts, lo + 4 * k) - 1
        if n < 0 or not frames[n][0] <= lo + 4 * k < frames[n][0] + frames[n][1]:
            return False
        reloads = []
        for j in range((frames[n][0] - lo) // 4, min(len(ws), (end - lo) // 4)):
            w = ws[j]
            op, rt, ra, rb, xo = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, (w >> 1) & 0x3FF
            sx = (w & 0xFFFF) - 0x10000 if w & 0x8000 else w & 0xFFFF
            if op == 14 and ra == 1 and rt != 1 and 0 <= sx <= slot:  # (below r1: the prologue's save area)
                return False
            if op == 31 and (xo in X_LOGICAL and rt == 1 or xo == 266 and 1 in (ra, rb)):
                return False
            if op == 32 and ra == 1 and sx == slot:
                reloads.append((j, rt))
        for j, rt in reloads:
            follow(ws, lo, j, rt, value, end, depth + 1)
        return bool(reloads)

    def follow(ws, lo, k, reg, value, end, depth=0):
        """The uses of reg, which holds the address value after instruction k: taken unless each is a base"""
        for j in range(k + 1, min(len(ws), (end - lo) // 4)):
            w = ws[j]
            op, rt, ra, rb, xo = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, (w >> 1) & 0x3FF
            sx = (w & 0xFFFF) - 0x10000 if w & 0x8000 else w & 0xFFFF
            if op in LOADS or op in STORES:
                if op in STORES and op not in FLOAT_STORES and rt == reg:
                    if op == 36 and ra == 1 and depth < 4 and spill(ws, lo, j, sx, value, end, depth):
                        continue
                    break  # the address itself is stored
                if ra == reg and (op in UPDATE_FORMS or op in GPR_LOADS and rt == reg) or op in GPR_LOADS and rt == reg:
                    return
                continue
            if op == 14:  # addi: a base plus an offset is another address, followed in its turn
                if ra == reg and depth < 4:
                    follow(ws, lo, j, rt, (value + sx) & 0xFFFFFFFF, end, depth + 1)
                if rt == reg:
                    return
                continue
            if op == 15:
                if ra == reg:
                    break
                if rt == reg:
                    return
                continue
            if op == 18:
                if 3 <= reg <= 10:
                    disp = (w & 0x03FFFFFC) - (0x04000000 if w & 0x02000000 else 0)
                    tgt = (disp if w & 2 else lo + 4 * j + disp) & 0xFFFFFFFF
                    if (w & 1 or not lo + 4 * k < tgt < end) and reg in reads_on_entry(tgt):
                        break  # an argument
                    if w & 1:
                        return  # the call clobbers it
                continue
            if op == 16:
                continue
            if op == 19:
                if xo == 16 and reg in (3, 4) or xo == 528 and 3 <= reg <= 10:
                    break  # returned, or passed to a callee this cannot see
                continue
            if op == 31:
                if xo in X_LOGICAL:
                    if xo == 444 and rt == rb == reg and ra != reg:  # mr: follow the copy too
                        if depth < 4:
                            follow(ws, lo, j, ra, value, end, depth + 1)
                        continue
                    if reg in ({rt} if xo in X_UNARY else {rt, rb}):
                        break
                    if ra == reg:
                        return
                    continue
                if xo in X_LOADS:
                    if rt == reg and reg not in (ra, rb):
                        return
                    continue  # a base or an index
                if xo in X_STORES:
                    if rt == reg:
                        break
                    continue
                if reg in (ra, rb) or rt == reg and xo in (144, 467):  # mtcrf, mtspr read rS
                    break
                if rt == reg:
                    return
                continue
            if op in (10, 11, 7, 8, 12, 13):
                if ra == reg:
                    break
                if rt == reg and op not in (10, 11):
                    return
                continue
            if op in LOGICAL_RA_DEST:
                if rt == reg or op == 23 and rb == reg:
                    break
                if ra == reg:
                    return
                continue
            if op in (4, 5, 6, 59, 63) or reg not in (rt, ra, rb):  # VMX and floats: a GPR is only a base or an index
                continue
            break  # anything else that names it
        else:
            return
        taken.add(value)

    native = native_code(dict(frames))
    for lo, ws in code:
        hi, slots = {}, {}
        skip = iter([n for n in native if n[0] >= lo] + [(1 << 32, 1 << 32)])
        start, end = next(skip)
        for k, w in enumerate(ws):
            while lo + 4 * k >= end:
                start, end = next(skip)
            if lo + 4 * k >= start:
                hi, slots = {}, {}
                continue
            op, rt, ra = w >> 26, (w >> 21) & 31, (w >> 16) & 31
            sx = (w & 0xFFFF) - 0x10000 if w & 0x8000 else w & 0xFFFF
            spilled = None
            if ra == 1:
                if op == 36:
                    slots[sx] = hi.get(rt)
                elif op == 32:
                    spilled = slots.get(sx)
                elif op in STACK_STORE_SIZES:
                    if op in (37, 39, 45, 53, 55):
                        slots.clear()
                    else:
                        d, n = (sx & ~3 if op == 62 else sx), STACK_STORE_SIZES[op]
                        for k in [k for k in slots if k < d + n and k + 4 > d]:
                            del slots[k]
                elif op == 47 or op in (4, 31):
                    slots.clear()
            elif op in (4, 31) and 1 in (ra, (w >> 11) & 31):
                slots.clear()
            if op == 15 and ra == 0:
                hi[rt] = (w & 0xFFFF) << 16
            elif op == 14 and ra in hi and ra != 0:
                follow(ws, lo, k, rt, (hi[ra] + sx) & 0xFFFFFFFF, end_of(lo + 4 * k))
                hi.pop(rt, None)
            elif op == 24 and rt in hi:  # ori rA, rS, lo
                follow(ws, lo, k, ra, hi[rt] | (w & 0xFFFF), end_of(lo + 4 * k))
                hi.pop(ra, None)
            elif op == 32 and ra == 1 and spilled is not None:
                hi[rt] = spilled
            elif op in GPR_LOADS or op in (7, 8, 12, 13, 14, 15):
                hi.pop(rt, None)
            elif op in LOGICAL_RA_DEST:
                hi.pop(ra, None)
            if op in UPDATE_FORMS:
                hi.pop(ra, None)
    for lo, hi_ in CD2_DATA:
        taken.update(w for w in code_words(read(lo, hi_ - lo)) if 0x82000000 <= w < 0x84000000)
    return taken


def is_taken(taken, addr, n):
    """Whether CD2 takes any address in [addr, addr + n) (taken: taken_addresses)"""
    k = bisect.bisect_left(taken, addr)
    return k < len(taken) and taken[k] < addr + n


NEAR_EXACT = 0.9  # the share of equal words from which build_model tries the escapes a function names

_FN_ESCAPES_CACHE = {}
_MODEL_ESCAPES_CACHE = {}
_DEPS_CACHE = {}
_FILE_ESCAPES_CACHE = {}


def _escapes_cache_key(src, plain, env, optref):
    return (src, _file_key(plain), optref, env.get('INCLUDE'), env.get('CL'), env.get('_CL_'), tuple(file_flags(src)))


def _file_escapes_cached(key, funcs, manifest, read):
    hit = _FILE_ESCAPES_CACHE.get(key)
    if hit is not None and hit[0] is funcs and hit[1] is manifest and hit[2] is read:
        return set(hit[3])
    return None


def _store_file_escapes(key, funcs, manifest, read, escapes):
    if len(_FILE_ESCAPES_CACHE) > 2048:
        _FILE_ESCAPES_CACHE.clear()
    _FILE_ESCAPES_CACHE[key] = (funcs, manifest, read, set(escapes))


def model_escapes(funcs, plain_obj, read, sizes=None, image=None, near=False):
    """The data globals (qualified, as data_symbols names them) the file's escape array keeps: those that an exact
    function of the file (funcs: its manifest entries, work in progress included) pairs with an address CD2 takes.
    A function exact in the plain build pairs each relocation with CD2's address (relocs.resolve). With image = (read
    function, [(address, symbol)] of the file's functions, link map path) of the file's LTCG model, a function exact
    only there pairs each address of our image with CD2's at the same instruction; an address that could be more than
    one global's (external data are 4-byte stubs, side by side) is judged for each of them, at the CD2 address it gives
    that one: the right one gets its own (g_pActiveReplicationClass, 0x838015D8, which CD2 only loads and stores, is
    also g_NetP2P+0x20 in NetReplicationCD2.cpp's model). A global that no exact function
    reaches stays unescaped: only functions that are not exact use it. near: read a nearly exact function (NEAR_EXACT)
    of the image too, at the instructions that already agree; build_model keeps what it names only when proven."""
    if image is None:
        key = _file_key(plain_obj)
        hit = _MODEL_ESCAPES_CACHE.get(key)
        if hit is not None and hit[0] is funcs and hit[1] is read and hit[2] == sizes:
            return set(hit[3])
    candidates = set(data_symbols(plain_obj))
    if not candidates:
        return set()
    taken = taken_addresses(read)
    sizes = sizes or {}
    robj = relocs.Obj(plain_obj, sizes)
    out = set()

    def size_of(sym):
        d = sizes.get(sym) or (robj.data_symbol(sym) or {}).get('size')
        return max(d or 4, 4)

    def judge(sym, addr):
        q = qualified(sym)
        if q in candidates and is_taken(taken, addr, size_of(sym)):
            out.add(q)
    compiled = coff.functions(plain_obj)
    compiled_index = SymbolIndex(compiled, 0)
    positions = None
    fs_index = None
    for f in funcs:
        va, target = int(f['address'], 16), read(int(f['address'], 16), f['size'])
        found = compiled_index.matching(f['symbol'])
        if not found:
            continue
        name, code, rel = found[0]
        if coff.compare(code, target, rel)[0]:
            res, _ = relocs.resolve(robj, name, target, va)
            for sym, addr, kind, _ in res:
                if kind == 'data':
                    judge(sym, addr)
            continue
        if image is None:
            continue
        ltcg_read, fs, mappath = image
        cmp = compare_ltcg(ltcg_read, fs, f['symbol'], target, va, getattr(rel, 'absolute', ()))
        if not cmp or not (cmp[0] or near and cmp[1] >= NEAR_EXACT * cmp[2]):
            continue
        if positions is None:
            positions = [(a, n) for a, n in map_symbols(mappath) if qualified(n) in candidates]
        # where the function's plain build reaches each global (qualified: the model compiles with private and protected
        # as public, so its symbol for a private static has another access letter)
        offsets = collections.defaultdict(set)
        for _, _, sym, add in robj.relocations(name):
            offsets[qualified(sym)].add(add)
        if fs_index is None:
            fs_index, _ = _fs_view(fs)
        a = fs_index.matching(f['symbol'])[0][0]
        theirs = {(i, k): addr for i, k, addr, _ in references(words(target), va)}
        ours = words(ltcg_read(a, len(target)))
        derived = reference_origins(ours, a)  # pointer arithmetic on an address another reference pairs
        for i, kind, x, _ in references(ours, a):
            if kind not in ('load', 'store', 'address') or (i, kind) not in theirs or i in derived:
                continue
            # the globals the function reaches at this offset, else any global whose extent covers the address
            cands = ([(s, n) for s, n in positions if x - s in offsets.get(qualified(n), ())] or
                     [(s, n) for s, n in positions if s <= x < s + size_of(n)])
            for s, n in cands:
                judge(n, (theirs[(i, kind)] - (x - s)) & 0xFFFFFFFF)
    if image is None:
        if len(_MODEL_ESCAPES_CACHE) > 2048:
            _MODEL_ESCAPES_CACHE.clear()
        _MODEL_ESCAPES_CACHE[_file_key(plain_obj)] = (funcs, read, sizes, set(out))
    return out


MODEL = re.compile(r'^(\?g_vl_c\d+@|__pool@|VerifyLtcg|\?VerifyLtcg|\?g_verify_ltcg)')


def cstring(read, addr, limit=4096):
    """The C string at addr in read's image (with its NUL; at most limit bytes), or None."""
    out = b''
    while len(out) < limit:
        try:
            b = read(addr + len(out), 64)
        except ValueError:
            return None
        if b'\0' in b:
            return out + b.split(b'\0', 1)[0] + b'\0'
        if not b:
            return None
        out += b
    return None


def check_references(ours, cd2, symbols, our_read, cd2_read, src, fname, cd2_bytes=None, cd2_string=None, obj=None,
                     origins=None, bases=None):
    """Pair our references with CD2's (same positions, as the function is exact under LTCG). Returns (consistency
    entries [(file, function, symbol, CD2 address, kind, offset, None)], problems). Calls must reach a named symbol;
    float constants and strings are compared by content (the model's own constant symbols, g_vl_c* and the pool,
    only by content). cd2_bytes(address, n) and cd2_string(address) default to reading CD2 (the facts mode passes
    recorded values instead). obj: the file's StaticNames, whose `internal` names relocs.check_consistency keeps per
    file. origins: reference_origins() of our words; a reference derived from another address is named by the symbol
    that address lies in, unless it lies outside that symbol and starts another initialized datum of the file: CD2 may
    keep the two further apart (between cScatter's vertex declarations 0x820E67C0 and 0x820E6838 lies a table that only
    a function we do not have reads), and a wrong name fails the data check. bases: stub_bases() of our words; a load or
    store through a register holding a stub's address is named by that stub: the stubs are plain code a word apart, which
    c2 cannot base another global off, so the load reaches a member of the stub's object (cPulse's constructor reads
    ZAxis's y and z at +4 and +8, which would otherwise fall on the next stubs). A name is reported as the plain object spells it (obj.plain_spelling): the
    model copy is compiled /Dprivate=public, which changes a private member's decoration."""
    origins = origins or {}
    bases = bases or {}
    stubs = getattr(obj, 'stubs', ())
    spelling = getattr(obj, 'plain_spelling', {})
    cd2_bytes = cd2_bytes or cd2_read
    cd2_string = cd2_string or (lambda addr: cstring(cd2_read, addr))
    starts = [a for a, _ in symbols]
    entries, problems = [], []
    theirs = {(i, k): (addr, op) for i, k, addr, op in cd2}
    for i, kind, addr, op in ours:
        if (i, kind) not in theirs:
            problems.append('%s %s+%X: reference not found in CD2\'s code' % (src, fname, 4 * i))
            continue
        caddr = theirs[(i, kind)][0]
        k = bisect.bisect_right(starts, origins.get(i, addr)) - 1
        name, off = (symbols[k][1], addr - symbols[k][0]) if k >= 0 else (None, 0)
        if i in origins and off and obj is not None:
            j = bisect.bisect_left(starts, addr)
            inside = 0 < off < ((obj.data_symbol(name) or {}).get('size') or 0)
            if (not inside and j < len(starts) and starts[j] == addr
                    and (obj.data_symbol(symbols[j][1]) or {}).get('data')):
                name, off = symbols[j][1], 0
        member = False
        if kind in ('load', 'store') and i in bases:
            j = bisect.bisect_right(starts, bases[i]) - 1
            if j >= 0 and symbols[j][1] in stubs:
                name, off, member = symbols[j][1], addr - symbols[j][0], True
        stub = name in stubs and (member or not off)  # an external global the model stubs: no data of its own
        name = spelling.get(name, name)
        if kind in ('call', 'branch'):
            if name is None or off:
                problems.append('%s %s+%X: call to an unnamed address' % (src, fname, 4 * i))
            else:
                entries.append((src, fname, name, caddr, kind, 4 * i, obj))
            continue
        # a float constant: the values must agree. A load from CD2's .bss (no initialized bytes: CellTurret's copy of
        # ZeroVec at 0x8383A850) reads a variable, not a constant, and is checked by name below
        if op in FLOAT_LOADS and any(lo <= caddr < hi for lo, hi in CD2_DATA):
            n = FLOAT_LOADS[op]
            theirs_v = cd2_bytes(caddr, n)
            # an external global the model stubs holds a `blr`, not its value: it is checked by name below (the
            # consistency check), and its data where its own file defines it
            if not stub and our_read(addr, n) != theirs_v:
                problems.append('%s %s+%X: float constant %s, CD2 holds %s at %08X' % (src, fname, 4 * i,
                                our_read(addr, n).hex(), (theirs_v or b'').hex(), caddr))
            if name is None or MODEL.match(name):
                continue
        if name is None or MODEL.match(name):
            continue
        if name.startswith('??_C@'):  # a string: compare the text
            if cstring(our_read, addr) != cd2_string(caddr):
                problems.append('%s %s+%X: string %s differs from CD2 at %08X' % (src, fname, 4 * i, name[:40], caddr))
            continue
        if name.startswith('__real@'):
            continue  # its value was compared above
        entries.append((src, fname, name, (caddr - off) & 0xFFFFFFFF, kind, 4 * i, obj))
    return entries, problems


def escape_copy(text, globs, name='g_verify_ltcg_escapes'):
    """A source's text with an array appended that takes the address of each of globs (the globals whose address CD2
    takes, model_escapes, and the static/free functions it refers to or defines): LTCG treats a global whose address no
    /GL code takes as unaliased"""
    return text + ('\n\n// ---- appended by tools/verify_ltcg.py: take the address of the globals CD2 takes the address\n'
                   '// of and of every static/free function this file refers to or defines\n'
                   'void *%s[] = {\n%s\n    0\n};\n' % (name, ''.join('    (void *)&%s,\n' % g for g in globs)))


# env.obj goes after the sources on both models' link lines: c2 generates the objects' code last first, so env.cpp's
# functions are compiled before any source's. Only then does the pool seed take the start of the constant pool (with
# VerifyLtcgConstRegs' folded sum) and the constant registrations get read first. With env.obj first a source's own
# constant could land at offset 0 and be loaded without the pool base (cTimeOfDay::SetPeriod's 1440.0f).
# The constants the whole-program model has behind the tables (high_source) go before the sources, but after those that
# define a constant of the same value themselves (own_floats): c2 loads a literal from the registered or internal
# constant of its value with the lowest address, and CD2's copy is the one the matched code reads. With high.obj first,
# cCharacterEntityIF's `static const float` 30.0f, 90.0f and 181.0f (0x823EEF80, 0x82552490) and cSucknBlowGun's
# EPSILON (0x8260FEA8) took the loads of the whole program.
LINK_ORDER = 'constants after the tables, sources, dependencies, env, stubs with thread locals'


LAID_GAP_CAP = 0x8004  # a gap of 32K or more between laid constants gives c2 the same decision as any larger one


# c2 lays out .bss in two parts: the variables without an initializer, file by file, then those initialized to zero (a
# lab link of four files, 2026-12-26: `static int n;` stays with the file's arrays, `static int n = 0;` goes behind the
# last file's). In CD2 0x82000 bytes and more lie between the two for the game's files (cPostProcess's array 0x8377D190 and
# its pointer 0x838012E0), too far for one base register. env.cpp, linked after the sources, defines this much
# uninitialized data, so that a small model has the gap too.
BSS_GAP = 0x10000


def table_address(read, funcs, consts):
    """The lowest CD2 address of a constant table of our sources that one of funcs addresses from a 'laid' constant of
    consts (direct_constants) or the reverse (`addi rB, rA, lo`; `addi rD, rB, distance`), or None. cDeityRay::InitShaders
    (0x82793710) and cDepthOfField's constructor (0x827958B0) reach their vertex declarations from 0.5f and 50.0f."""
    laid = {c[3] for c in consts if c[2] == 'laid'}
    found = set()
    for f in funcs:
        va = f['address'] if isinstance(f['address'], int) else int(f['address'], 16)
        lis, base_of = {}, {}
        for w in words(read(va, f['size'])):
            op, rt, ra, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xFFFF
            sx = imm - 0x10000 if imm & 0x8000 else imm
            if op == 15 and ra == 0:
                lis[rt] = imm << 16
                base_of.pop(rt, None)
            elif op == 14 and ra in lis and ra != 0:
                base_of[rt] = (lis[ra] + sx) & 0xFFFFFFFF
                lis.pop(rt, None)
            elif op == 14 and ra in base_of and ra != 0:
                pair = {base_of[ra], (base_of[ra] + sx) & 0xFFFFFFFF}
                if len(pair & laid) == 1:
                    found |= {a for a in pair - laid if RDATA[0] <= a < RDATA[1]}
                base_of.pop(rt, None)
            elif op not in NO_GPR_WRITE and op not in FLOAT_LOADS:
                lis.pop(rt, None)
                base_of.pop(rt, None)
    return min(found) if found else None


def table_bytes(plain_objects):
    """The size of the (plain) objects' own constant tables: their .rdata without COMDATs (strings and vtables, which the
    link places behind it)"""
    return sum((s['size'] + 3) & ~3 for p in plain_objects for s in _obj(p, {}).sections
               if s['name'] == '.rdata' and not s['ch'] & 0x1000)


def own_floats(plain_obj):
    """The values (4 bytes) of the scalar constants with internal linkage the object defines: the symbols that own 4
    bytes of its .rdata without COMDATs. Zero is left out: every table has zero words, and env.cpp's 0.0f is never one of
    high_source's."""
    def compute():
        o = _obj(plain_obj)
        out = set()
        for n, s in enumerate(o.sections, 1):
            if s['name'] != '.rdata' or s['ch'] & 0x1000 or not s['data']:
                continue
            at = sorted({y.value: y.cls for y in o.symbols.values() if y.sec == n and not y.name.startswith(('.', '$'))}.items())
            for (a, cls), (b, _) in zip(at, at[1:] + [(s['size'], 0)]):
                if cls == 3 and b - a == 4:
                    out.add(bytes(s['data'][a:b]))
        return sorted(out - {bytes(4)})
    return set(_object_memo(('own_floats', _file_key(plain_obj)), compute))


def laid_lines(laid, prefix='', start=None, end=None):
    """(lines, pads, terms) defining the 'laid' constants (a list in address order) at CD2's distances from each other,
    with int pads; also from start to the first and from the last to end, when given"""
    lines, pads, terms = [], [], []

    def pad(gap):
        for _ in range(min(gap, LAID_GAP_CAP) // 4 - 1):
            lines.append('static const int g_vl_%sp%d = %d;' % (prefix, len(pads), len(pads)))
            pads.append('&g_vl_%sp%d' % (prefix, len(pads)))
    prev = start
    for k, (op, v, kind, a) in enumerate(laid):
        if prev is not None:
            pad(a - prev)
        lines.append('static const float g_vl_%ss%d = %sf;   // CD2 0x%08X' % (
            prefix, k, repr(float(struct.unpack('>f', struct.pack('>f', v))[0])), a))
        terms.append('(double)g_vl_%ss%d' % (prefix, k))
        prev = a
    if end is not None and prev is not None:
        pad(end - prev)
    return lines, pads, terms


# c2 lays out the objects' own constants object by object, the last one on the link line first, each object's scalars
# before its arrays. In CD2 our sources' tables (6 KB, all from 0x820E67C0 on) lie between the constants, near enough to
# some that one register serves both; in a whole-program link behind env.cpp they lay behind all of them and their pads,
# more than 32K away. So the constants CD2 has behind the tables (table_address) get an object of their own, first on
# the link line; env.cpp calls its function, which c2 therefore compiles before any source's. A per-file model does the
# same when one of its functions needs it (model_constants): cNetworkLODSubManager::Update (0x823C2270) reaches its
# table from the 0.025f behind it, and with 0.0f between the two on env.cpp's side the table lay more than 32K away.
def high_source(consts, tables):
    """The text of that object, or None when no constant lies there. tables: (the tables' CD2 address, their size in our
    link, table_bytes), so that the constants keep CD2's distances from the ones before the tables."""
    high = sorted((c for c in consts if c[2] == 'laid' and c[3] > tables[0]), key=lambda c: c[3])
    if not high:
        return None
    lines, pads, terms = laid_lines(high, 'high_', start=sum(tables))
    if pads:
        lines.append('extern const int *const g_vl_keep_high[] = {%s};' % ', '.join(pads))
    return '\n'.join(['// generated by tools/verify_ltcg.py: the constants CD2 has behind our sources\' tables'] + lines + [
        'double VerifyLtcgConstRegsHigh(void) { return %s; }' % ' + '.join(terms)]) + '\n'


def env_source(what, consts, probe=False, tables=None):
    """The model's env.cpp: the entry stub, the pool seed, and a `const` global for each of consts (direct_constants'
    (op, value, kind, address); a recorded (op, value) is 'extern'), read by a function compiled first so that the
    compiler loads those literals from a global instead of pooling them. 'laid' floats are internal consts in CD2's
    address order, with int pads that reproduce CD2's distances between them (c2 keeps scalar consts in definition
    order; arrays are placed after them), so that c2 bases them off one another where CD2's did. The pool seed uses the
    'pool' constants in their CD2 order, with a select where CD2 has its SELECT_TABLE. probe: end with the
    threshold probe (probe_source; an /OPT:REF model's, rooted by PROBE_ROOTS). BSS_GAP bytes of uninitialized data
    keep the two parts of .bss apart. tables (the whole-program model's, high_source): only the constants CD2 has before
    our sources' tables, with pads up to these; the pointers that keep the pads then lie in .data, out of the way."""
    lines = ['// generated by tools/verify_ltcg.py for %s' % what,
             'char g_vl_bss_gap[%d];' % BSS_GAP,
             'extern "C" void *VerifyLtcgStub(void) { return g_vl_bss_gap; }',
             'float VerifyLtcgPoolSeed(float x, void *p)', '{']
    consts = [c if len(c) == 4 else (c[0], c[1], 'extern', None) for c in consts]
    for k, (op, v, kind, a) in enumerate(c for c in consts if c[2] == 'pool'):
        if op == 14:
            lines.append('    float s = ((float *)p)[%d]; ((float *)p)[%d] = s >= 0.0f ? s : x;   // CD2 0x%08X' % (k, k, a))
            continue
        lines.append('    ((%s *)p)[%d] *= %s;   // CD2 0x%08X' % (
            'float' if op == 48 else 'double', k, repr(v) + ('f' if op == 48 else ''), a))
    lines += ['    return x * 12345.678f;', '}']
    terms = []
    for k, (op, v, kind, a) in enumerate(c for c in consts if c[2] == 'extern'):
        if op == 48:
            lines.append('extern const float g_vl_c%d = %sf;' % (k, repr(float(struct.unpack('>f', struct.pack('>f', v))[0]))))
        else:
            lines.append('extern const double g_vl_c%d = %s;' % (k, repr(v)))
        terms.append('(double)g_vl_c%d' % k)
    laid = sorted((c for c in consts if c[2] == 'laid' and not (tables and c[3] > tables[0])), key=lambda c: c[3])
    more, keep, floats = laid_lines(laid, end=tables[0] if tables else None)
    lines += more
    terms += floats
    if keep:
        lines.append('%s g_vl_keep[] = {%s};' % ('const int *' if tables else 'extern const int *const', ', '.join(keep)))
    if tables and high_source(consts, tables):
        lines.append('double VerifyLtcgConstRegsHigh(void);')
        terms.append('VerifyLtcgConstRegsHigh()')
    lines.append('double VerifyLtcgConstRegs(void) { return %s; }' % (' + '.join(terms) or '0.0'))
    return '\n'.join(lines) + '\n' + (probe_source() if probe else '')


# CD2's inlining threshold. Under LTCG, c2.dll adjusts its threshold (-inlT, 104 by default) by the size of the program
# (sub_10B53857: IL size <= 50,000 +32, <= 100,000 +24, <= 500,000 +16, <= 1,500,000 -8, <= 2,500,000 -16, else -24),
# so whether a function is inlined depends on the size of the link. CD2's inline decisions fit only thresholds 136..147
# (a sweep over the whole-program model, 2026-11-23: below 136 the vector _Insert of cRopes and cCWWeapon's
# RetReloadDuration differ, from 148 cPlayer's SpawnFromPrototype), and 136, the smallest bracket's value, is the only
# bracket value among them; cScriptManager's destructor, which CD2 expands its m_ScriptNames[32] array destructor into,
# needs 137 in its per-file model, and both models stay exact there (2026-12-06; why CD2 sits in this range at all:
# tools/research/compiler_re/README.md, "CD2 was linked with /OPT:REF"). A model link passes the -inlT that brings its own
# bracket back to CD2_INLT. c2 sizes the IL of
# the reachable functions, which no tool output reports, so the size is estimated from the plain objects' code (0.238
# IL per byte, measured against c2's value for the whole-program model, 556,430). These values are the NOREF model's
# (now only reference_plan's pairing image); the /OPT:REF models, which give c2 CD2's reference counts, use
# CD2_INLT_REF.
CD2_INLT = 137
INLT_BRACKETS = ((50000, 32), (100000, 24), (500000, 16), (1500000, -8), (2500000, -16))
IL_PER_CODE_BYTE = 0.238


def code_bytes(obj):
    """The size of the object's code sections, from its section table (coff.parse's data lengths, without reading
    the rest of the file)"""
    def compute():
        with open(obj, 'rb') as fh:
            head = fh.read(20)
            mach, nsec = struct.unpack_from('<HH', head)
            opt = struct.unpack_from('<H', head, 16)[0]
            if mach == 0 and nsec == 0xFFFF:
                raise ValueError('anonymous/LTCG object: %s' % obj)
            fh.seek(20 + opt)
            table = fh.read(40 * nsec)
        total = 0
        for i in range(nsec):
            size, praw = struct.unpack_from('<II', table, 40 * i + 16)
            if praw and struct.unpack_from('<I', table, 40 * i + 36)[0] & 0x20:
                total += size
        return total
    try:
        return _object_memo(('code_bytes', _file_key(obj)), compute)
    except OSError:
        return 0


def inline_option(plain_objects, inlt=None):
    """The link option that gives a model made of these (plain) objects CD2's inlining threshold (inlt: the threshold
    to give, default CD2_INLT; an /OPT:REF model's is CD2_INLT_REF)"""
    size = IL_PER_CODE_BYTE * sum(code_bytes(o) for o in plain_objects if os.path.exists(o))
    adjust = next((a for limit, a in INLT_BRACKETS if size <= limit), -24)
    return '/d2:-inlT%d' % ((CD2_INLT if inlt is None else inlt) - adjust)


# The threshold probe. The estimate above misses c2's own count of a per-file link by a factor of 0.3..1.7 (traced
# 2026-12-11: cCharacterEntityIF's model 55,321 IL against 14,737 estimated, so its links ran 8 below the threshold they
# passed), so the /OPT:REF models measure what c2 did. env.cpp ends with inline leaf functions VerifyLtcgProbe<k> (/Ob1
# expands only inline functions), a chain of k multiplications and xors of one loaded int (one register, so a leaf of
# 4 * (k + 3) bytes or so), each called once, at its caller's entry, by VerifyLtcgProbeCall<k>; all of them are roots,
# which cancels the once-referenced bonus. c2 expands such a call when its value, the callee's compiled size less
# PROBE_BENEFIT, is below the link's threshold (traced 2026-12-11 in c2's inline test, sub_10B58209: all 32 probe calls
# that reached the threshold compare had value = size - 49; those of a value below 65 c2 accepts at any threshold), so
# the calls the image keeps give the threshold, and a link whose threshold is not the one wanted is linked again with
# -inlT corrected by the difference (c2 sizes the program before it inlines anything, so -inlT does not move the
# bracket).
def link_options(inline):
    """The link's own inlining option for inline (inline_option's /d2:-inlT<n>): the program-size bracket adds to c2's
    inlfcsw as well as to inlT (tools/research/compiler_re/README.md: +24 with inlT's +32, +16 with its +24), and the
    CD2_INLT_REF models are smaller programs than CD2, so their share is taken off again and c2 keeps its own 32. One
    argument: a link takes one /d2."""
    share = {32: 24, 24: 16}.get(CD2_INLT_REF - int(inline[len('/d2:-inlT'):]), 0)
    return inline + (' -inlfcsw%d' % (32 - share) if share else '')


PROBE_OPS = range(1, 49)
PROBE_BENEFIT = 49
PROBE_ALWAYS = 65  # c2 expands a call of a lower value at any threshold
PROBE_ROOTS = tuple('?VerifyLtcgProbe%d@@YAHXZ' % k for k in PROBE_OPS) + tuple(
    '?VerifyLtcgProbeCall%d@@YAXXZ' % k for k in PROBE_OPS)


def probe_source():
    """env.cpp's threshold probe (probe_threshold reads it)"""
    lines = ['int g_vl_probe_in;', 'int g_vl_probe_out[%d];' % len(PROBE_OPS)]
    for i, k in enumerate(PROBE_OPS):
        chain = 'g_vl_probe_in'
        for j in range(k):
            chain = '(%s %s)' % (chain, '^ 5' if j % 2 else '* 3')
        lines.append('inline int VerifyLtcgProbe%d(void) { return %s; }' % (k, chain))
        lines.append('void VerifyLtcgProbeCall%d(void) { g_vl_probe_out[%d] = VerifyLtcgProbe%d(); }' % (k, i, k))
    return '\n'.join(lines) + '\n'


def probe_threshold(read, mapfile, passed):
    """The inlining threshold of a link with the probe that passed /d2:-inlT<passed>: the one value passed plus a
    bracket's adjustment that lies above the largest value of a probe call c2 expanded and at or below the smallest of
    one it kept. When c2 expanded only calls that it always expands (PROBE_ALWAYS), the threshold is too low to be
    measured, and the highest one possible is returned: it is below CD2_INLT_REF, so the caller links again with a higher
    -inlT, whose threshold can be. Raises RuntimeError when the probe is not in the image as built or no single value
    fits."""
    at = {n: a for a, n, _ in map_functions(mapfile)}
    starts = sorted(at.values())
    expanded, kept = [], []
    for k in PROBE_OPS:
        callee, caller = at.get('?VerifyLtcgProbe%d@@YAHXZ' % k), at.get('?VerifyLtcgProbeCall%d@@YAXXZ' % k)
        if callee is None or caller is None:
            raise RuntimeError('threshold probe: VerifyLtcgProbe%d is not in the image' % k)
        body = words(read(callee, next((a for a in starts if a > callee), callee + 4096) - callee))
        if 0x4E800020 not in body or any(w >> 26 == 18 for w in body[:body.index(0x4E800020)]):
            raise RuntimeError('threshold probe: VerifyLtcgProbe%d is not a leaf' % k)
        value = 4 * (body.index(0x4E800020) + 1) - PROBE_BENEFIT
        calls = False
        for i, w in enumerate(words(read(caller, next((a for a in starts if a > caller), caller + 4096) - caller))):
            if w >> 26 == 18 and w & 3 == 1:
                disp = w & 0x03FFFFFC
                calls |= (caller + 4 * i + (disp - 0x04000000 if disp & 0x02000000 else disp)) & 0xFFFFFFFF == callee
        (kept if calls else expanded).append(value)
    lo, hi = max(expanded or [-1]), min(kept or [1 << 30])
    fits = [t for t in sorted({passed + a for _, a in INLT_BRACKETS} | {passed - 24}) if t <= hi and (
        lo < t or lo < PROBE_ALWAYS)]
    if len(fits) > 1 and lo < PROBE_ALWAYS and hi < CD2_INLT_REF:
        return fits[-1]
    if len(fits) != 1:
        raise RuntimeError('threshold probe: expanded values up to %d, kept from %d: %s fits -inlT%d' % (
            lo, hi, fits or 'no bracket', passed))
    return fits[0]


# ---- libraries of /GL code
#
# CD2 links the XDK's d3d9ltcg.lib, whose objects are /GL code: c2 expands D3D functions into the game's, drops their
# unused and constant parameters and reads which registers they leave alone (cGodRaysManager::Render 0x82797D58 is exact
# only with the library on the model's link line, cDeityRay::InitShaders 0x82793710 too). Both models link it, so its
# symbols get no stubs. Its functions' reference counts matter as our own functions' do (reference_plan), but an /INCLUDE
# root would mark them as referenced from outside and no undecorated C name tells a phantom its parameters, so their
# callers are made here, from the XDK header's prototypes and in an object of their own: for each function our sources
# call and CD2 keeps as a call, as many as CD2 has b/bl sites (counted by the self-test), at most REF_CAP.

LTCG_LIBRARIES = ('d3d9ltcg.lib',)  # in the XDK's lib/xbox
LIBRARY_HEADER = 'd3d9.h'  # in the XDK's include/xbox
LIBRARY_CALLERS = (  # (CD2 address, CD2's sites, the functions that share them, {parameter: the constant all pass})
    # a function on LIBRARY_EXTERNAL also gets an /INCLUDE root
    # the 7 callers pass the tile count where the type would be: LTCG dropped a type that is always the same
    (0x82925E00, 7, ('D3DDevice_CreateQueryTiled',), {1: 'D3DQUERYTYPE_OCCLUSION'}),
    (0x8291B158, 31, ('D3DDevice_CreateTexture',), {}),
    (0x823621C8, 40, ('D3DDevice_SetRenderTarget',), {}),
    (0x82362518, 30, ('D3DDevice_SetDepthStencilSurface',), {}),
    (0x82924E78, 15, ('D3DDevice_ClearF',), {}),
    (0x8223B6A0, 46, ('D3DDevice_Resolve',), {}),
    (0x8291D338, 101, ('D3DDevice_SetPixelShaderConstantFN',), {}),
    # its 5 callers set r3 and r4 only: Size and GetDataFlags are always the same, those of an occlusion query
    (0x821EDE10, 5, ('D3DQuery_GetData',), {2: 'sizeof(D3DOCCLUSIONSTATS)', 3: '0'}),
    (0x82926130, 11, ('D3DQuery_Issue',), {}),
    (0x82917C98, 126, ('D3DResource_AddRef',), {}),
    (0x82917D10, 281, ('D3DResource_Release',), {}),
    # CD2 expands these three everywhere: the sites are those of D3D::LockSurface and D3D::UnlockResource, which they call
    (0x8291A6A8, 20, ('D3DTexture_LockRect', 'D3DCubeTexture_LockRect'), {}),
    (0x82917A80, 62, ('D3DTexture_UnlockRect',), {}))
# Those that D3DX or Scaleform code calls (0x82964CC8, 0x82D93D6C and 9 more; 0x82D9577C; 0x82973E5C; 0x82964D28): those
# libraries are not /GL, so LTCG keeps every parameter. CD2's callers of CreateTexture do load its UnusedPool.
LIBRARY_EXTERNAL = ('D3DDevice_CreateTexture', 'D3DDevice_SetPixelShaderConstantFN', 'D3DResource_AddRef',
                    'D3DResource_Release')
_LIBRARY_SYMBOLS = []
_LIBRARY_LOCK = threading.Lock()


def library_paths():
    return [os.path.join(XDK, 'lib', 'xbox', n) for n in LTCG_LIBRARIES]


def library_symbols():
    """The symbols LTCG_LIBRARIES define: the first linker member of each archive"""
    with _LIBRARY_LOCK:
        if not _LIBRARY_SYMBOLS:
            out = set()
            for path in library_paths():
                with open(path, 'rb') as fh:
                    if fh.read(8) != b'!<arch>\n':
                        raise RuntimeError('%s is not a library' % path)
                    body = fh.read(int(fh.read(60)[48:58]))
                n = struct.unpack('>I', body[:4])[0]
                out |= {s.decode('latin-1') for s in body[4 + 4 * n:].split(b'\0') if s}
            _LIBRARY_SYMBOLS.append(frozenset(out))
        return _LIBRARY_SYMBOLS[0]


def library_callers():
    """The C++ source of LIBRARY_CALLERS' phantoms, each an /INCLUDE root of its own object"""
    header = open(os.path.join(XDK, 'include', 'xbox', LIBRARY_HEADER), errors='replace').read()
    out = ['// generated by tools/verify_ltcg.py: phantom callers of the /GL libraries (LIBRARY_CALLERS)',
           '#include <xtl.h>', '#pragma inline_depth(0)']
    for _, sites, names, constants in LIBRARY_CALLERS:
        for name in names:
            m = re.search(r'^(?:__out )?([\w ]+?\*?)\s+WINAPI %s\((.*)\);' % name, header, re.M)
            if not m:
                raise RuntimeError('%s declares no %s' % (LIBRARY_HEADER, name))
            params = [p.strip() for p in _split_top(m.group(2), ',')]
            args = [constants.get(i) or re.search(r'(\w+)$', p).group(1) for i, p in enumerate(params)]
            call = '%s(%s);' % (name, ', '.join(args))
            if name in LIBRARY_EXTERNAL:
                out.append('#pragma comment(linker, "/include:%s")' % name)
            for k in range(min(REF_CAP, sites // len(names))):
                fn = 'VerifyLtcgLibrary_%s_%d' % (name, k)
                out.append('extern "C" %s %s(%s) { %s%s }' % (
                    m.group(1), fn, ', '.join(params), '' if m.group(1) == 'void' else 'return ', call))
                out.append('#pragma comment(linker, "/include:%s")' % fn)
    return '\n'.join(out) + '\n'


_LIBRARY_OBJECT = []


def library_objects(env):
    """What the libraries add to a model's link line: the libraries, and their callers' /GL object, which every model of
    this process shares"""
    with _LIBRARY_LOCK:
        if not _LIBRARY_OBJECT:
            d = work_dir('library_')
            src, obj = os.path.join(d, 'library_callers.cpp'), os.path.join(d, 'library_callers.obj')
            with open(src, 'w') as fh:
                fh.write(library_callers())
            r = buildcache.run_tool([os.path.join(BIN, 'cl.exe')] + FLAGS + ['/GL', '/Fo' + obj, src], env=env)
            if r.returncode:
                raise RuntimeError('library_callers.cpp: compile error\n%s' % (r.stdout + r.stderr))
            _LIBRARY_OBJECT.append(obj)
    return library_paths() + _LIBRARY_OBJECT


_LIBRARY_KEY = []


def library_key():
    """The libraries' part of a model's cache key: their contents and their callers' source"""
    if not _LIBRARY_KEY:
        _LIBRARY_KEY.append([[n, buildcache.file_sha(p)] for n, p in zip(LTCG_LIBRARIES, library_paths())] +
                            [buildcache.sha(library_callers().encode())])
    return _LIBRARY_KEY[0]


# ---- /OPT:REF and reference counts
#
# CD2 was linked with /OPT:REF, which turns on c2's once-referenced inline bonus, and c2's inline test reads each
# callee's reference count: the number of IL references to it in the whole program, counted once, before any
# inlining (tools/research/compiler_re/README.md, "The LTCG inline decision, read in c2.dll"). A model links /OPT:REF
# and gives every callee the count it has in CD2's program with phantom callers: generated /GL functions, each an
# /INCLUDE root nothing calls, that call one function once and return its result (c2 deletes a call whose result is
# unused when the callee has no side effects, and merges identical calls; an /INCLUDE root or a native reference
# instead would mark the callee as referenced from outside, which cancels the bonus and keeps LTCG from dropping its
# unused parameters). The counts form the reference plan (reference_plan): each callee's references in the program's
# own code, counted per function body from /Ob0 compiles (an /Ob1 build repeats an inline body's calls in every
# caller, c2 counts the body once), plus what CD2 has more of: its b/bl sites to the callee's address beyond the
# program's count. A callee's address comes from pairing calls: by relocation in a function exact in the plain build,
# by position in a function exact in the NOREF whole-program image (LTCG-only functions; folded bodies too). The plan
# is recorded in config/target_facts.json (`facts record`), and both models read it from there; `verify` checks it
# against the game. Measured 2026-12-08 against the NOREF models: both models keep every matched function exact and
# RemoveTimeOfDayEvent becomes exact (research README, "Final model and conclusion").
# The threshold is 80 = c2's inlT 104 with the -24 bracket (above 2.5M IL), from CD2's own decisions: CD2 expands
# cClass::IsA into the classes' IsA (value 75, as c2's inline test computes it, traced) and
# cCharacterInterface::AddEquipment into cCharacterEntityIF's (79, traced), and calls out of line the inline
# script-method factory where a registrar uses it more than once (a lab link reproduces that split at 80..86 and expands
# them from 88) and cVehicle::CreateDynamicObstacle's cStringc constructor (95, traced), so its threshold lies in
# 80..86, and 80 is the one bracket value there. The earlier 128 was needed only by model errors and a header: a
# by-order pair that gave a destructor the base destructor's count, a keep-alive phantom on every kept function, where
# CD2's count is the program's (both models now give one only to a kept function their first link discards, and link
# again), a destructor declared virtual by hand (c2 marks a user-declared virtual as referenced from outside, which
# cancels its bonus; CD2's is virtual only through its base), and the size estimate, which put large per-file links 8
# below the threshold they passed (the threshold probe now corrects every /OPT:REF link). 2026-12-11, research README
# "The threshold is CD2's own bracket".

OPT_REF = True
REF_CAP = 16  # a count above inlcrmax (10) gives no bonus; phantoms beyond a few more change nothing
CD2_INLT_REF = 80
PHANTOM_DECL = re.compile(r'^(?:(public|private|protected): )?(?:(static|virtual) )?(?:(.*?) )?__cdecl (.+?)\((.*)\)'
                          r'( ?const ?)?$')
PUBLIC_ACCESS = dict(zip('ABCDEFIJKLMN', 'QRSTUVQRSTUV'))  # private/protected access codes -> public (/Dprivate=public)
ENV_ROOTS = ('?VerifyLtcgConstRegs@@YANXZ', '?VerifyLtcgPoolSeed@@YAMMPAX@Z', '?g_vl_keep@@3QBQBHB')  # env.cpp's
WHOLE_ENV_ROOTS = ENV_ROOTS[:2] + ('?g_vl_keep@@3PAPBHA', '?g_vl_keep_high@@3QBQBHB')  # with tables: high_source's too
_NORM, _NORM_LOCK = {}, threading.Lock()
_REF_LOCK, _TARGETS_LOCK = threading.Lock(), threading.Lock()
_BRANCH_COUNTS = {}
_PLAN = None  # the reference plan in use (set_reference_plan), default the recorded one
_TARGETS = {}  # {(env's INCLUDE, deficits' identity): reference_targets()}


def ref_norm(name):
    """A key for a decorated name that ignores member access (the model copies are compiled /Dprivate=public, the
    plain objects are not): its undecorated declaration without the access keyword"""
    k = _NORM.get(name)
    if k is None:
        k = re.sub(r'^(?:public|protected|private): ', '', undecorated(name) or name)
        with _NORM_LOCK:
            _NORM[name] = k
    return k


_PUBLICIZED = {}


def publicized(name):
    """name as the model copy (/Dprivate=public /Dprotected=public) mangles it, for a plain qualified member"""
    hit = _PUBLICIZED.get(name)
    if hit is not None:
        return hit
    m = re.match(r'(\?[^@?][^@]*(?:@[^@]+)*@@)([A-Z])(.*)$', name)
    hit = m.group(1) + PUBLIC_ACCESS.get(m.group(2), m.group(2)) + m.group(3) if m else name
    _PUBLICIZED[name] = hit
    return hit


def ob0_command(src, obj, path=None):
    """src's plain build command with inline expansion off (config/file_flags.txt's /Ob2 too): every call stays in its
    own caller's body"""
    return [('/Ob0' if a in ('/Ob1', '/Ob2') else a) for a in plain_command(src, obj, path)]


def body_references(obj):
    """(Counter {ref_norm key: REL24 references}, {key: a decorated name}) over the object's function bodies"""
    def compute():
        o = _obj(obj, {})
        counts, names = collections.Counter(), {}
        for n, _, _ in coff.functions(obj):
            for off, t, sym, add in o.relocations(n):
                if t == relocs.REL24:
                    k = ref_norm(sym)
                    counts[k] += 1
                    names.setdefault(k, sym)
        return counts, names
    return _object_memo(('body_references', _file_key(obj)), compute)


_PROGRAM_REFS, _PROGRAM_REFS_LOCK = {}, threading.Lock()


def program_references(env):
    """{ref_norm key: references in the program's own code}: every /GL game source compiled /Ob0 (usually from the
    cache), each function body counted once (an inline function's COMDAT copies in many objects are one body).
    Counted once per process (the reference plan and the per-file models both need it)."""
    with _PROGRAM_REFS_LOCK:
        k = env.get('INCLUDE', '')
        if k not in _PROGRAM_REFS:
            _PROGRAM_REFS[k] = _program_references(env)
        return _PROGRAM_REFS[k]


def _program_references(env):
    d = work_dir('ob0_')

    def one(src):
        obj = os.path.join(d, whole_tag(src) + '.obj')
        r = buildcache.compile(ob0_command(src, obj), env)
        if r.returncode:
            raise RuntimeError('%s: compile error (/Ob0)\n%s' % (src, r.stdout + r.stderr))
        return obj
    with concurrent.futures.ThreadPoolExecutor(max_workers=WORKERS) as pool:
        objs = list(pool.map(one, whole_sources()))
    counts, seen = collections.Counter(), set()
    for obj in objs:
        o = _obj(obj, {})
        for n, _, _ in coff.functions(obj):
            if n in seen:
                continue
            seen.add(n)
            for off, t, sym, add in o.relocations(n):
                if t == relocs.REL24:
                    counts[ref_norm(sym)] += 1
    shutil.rmtree(d, ignore_errors=True)
    return counts


def cd2_branches(read):
    """(address, target) of every b/bl instruction in CD2's code"""
    for lo, hi in CD2_CODE:
        for i, w in enumerate(code_words(read(lo, hi - lo))):
            if w >> 26 == 18 and not w & 2:
                disp = w & 0x03FFFFFC
                disp = disp - 0x04000000 if disp & 0x02000000 else disp
                yield lo + 4 * i, (lo + 4 * i + disp) & 0xFFFFFFFF


def cd2_branch_counts(read):
    """{address: number of b/bl instructions (calls and tail calls) in CD2's code that target it}"""
    with _REF_LOCK:
        if read not in _BRANCH_COUNTS:
            _BRANCH_COUNTS[read] = dict(collections.Counter(target for _, target in cd2_branches(read)))
        return _BRANCH_COUNTS[read]


_ADDRESSES = []


def framed_functions(read):
    """{address: end} of CD2's functions with a frame, from .pdata"""
    ws = code_words(read(CD2_PDATA[0], CD2_PDATA[1] - CD2_PDATA[0]))
    return {ws[i]: ws[i] + 4 * (ws[i + 1] >> 8 & 0x3FFFFF) for i in range(0, len(ws) - 1, 2) if ws[i]}


def outside_branch_counts(read, manifest, named=()):
    """{address: b/bl instructions in CD2's code that target it from outside every manifest function and every function
    at a named address}: references from functions the repository has no source for. named: addresses of functions its
    sources define that the manifest does not list (an instance of a template, say), whose references the program's own
    count already holds"""
    ends = framed_functions(read) if named else {}
    bounds = sorted([(int(e['address'], 16), int(e['address'], 16) + e['size'])
                     for es in manifest['files'].values() for e in es] + [(a, ends[a]) for a in named if a in ends])
    starts = [a for a, _ in bounds]
    out = collections.Counter()
    for site, target in cd2_branches(read):
        k = bisect.bisect_right(starts, site) - 1
        if k < 0 or site >= bounds[k][1]:
            out[target] += 1
    return out


def manifest_addresses(manifest):
    """{CD2 address: [manifest symbol prefixes]} (the last manifest's, remembered)"""
    with _REF_LOCK:
        if _ADDRESSES and _ADDRESSES[0] is manifest:
            return _ADDRESSES[1]
    out = _manifest_addresses(manifest)
    with _REF_LOCK:
        _ADDRESSES[:] = [manifest, out]
    return out


def _manifest_addresses(manifest):
    out = {}
    for fl in manifest['files'].values():
        for e in fl:
            out.setdefault(int(e['address'], 16), []).append(e['symbol'])
    return out


def other_function(by_address):
    """A test of (callee symbol, CD2 address): the address holds a manifest function (by_address: manifest_addresses) of
    another name that config/symbol_aliases.txt does not declare folded with the callee"""
    aliases = relocs.load_aliases(os.path.join(ROOT, 'config', 'symbol_aliases.txt'))
    return lambda sym, addr: (addr in by_address and sym not in aliases.get(addr, ())
                              and not any(symbol_matches(p, sym) for p in by_address[addr]))


def plain_pairs(funcs, plain_obj, read, by_address):
    """[(callee symbol, CD2 address)] from the calls of the file's manifest functions: by relocation in a function exact
    in the plain build; otherwise by order, when both have as many calls. Neither pairs a callee with other_function: the
    plain build may expand that function and call what it calls (image_pairs' example, under /Ob2)"""
    robj = _obj(plain_obj, {})
    other = other_function(by_address)
    compiled = coff.functions(plain_obj)
    compiled_index = SymbolIndex(compiled, 0)
    out = []
    for f in funcs:
        found = compiled_index.matching(f['symbol'])
        if not found:
            continue
        name, code, rel = found[0]
        va = int(f['address'], 16)
        target = read(va, f['size'])
        if coff.compare(code, target, rel)[0]:
            out += [(sym, addr) for sym, addr, kind, _ in relocs.resolve(robj, name, target, va)[0]
                    if kind in ('call', 'branch') and not other(sym, addr)]
            continue
        theirs = []
        for i, w in enumerate(words(target)):
            if w >> 26 == 18 and w & 1:
                disp = w & 0x03FFFFFC
                disp = disp - 0x04000000 if disp & 0x02000000 else disp
                theirs.append((disp if w & 2 else va + 4 * i + disp) & 0xFFFFFFFF)
        ours = [sym for off, t, sym, add in sorted(robj.relocations(name))
                if t == relocs.REL24 and off + 4 <= len(code) and code[off + 3] & 1]
        if len(ours) == len(theirs):
            # a callee the file defines is an inline candidate CD2 may have expanded where the plain build calls it, or
            # the reverse, and the call at its position is then another function's (??_GcObjectInstigatorEvent calls
            # ~cObjectInstigatorEvent where CD2's expands it and calls the base destructor): only callees defined
            # elsewhere pair by order
            defined = {n for n, _, _ in compiled}
            out += [(sym, addr) for sym, addr in zip(ours, theirs) if sym not in defined and not other(sym, addr)]
    return out


def image_pairs(image_read, fs, manifest, read):
    """[(callee symbol, CD2 address, source)] from an LTCG image: every manifest function exact there pairs each call and
    tail branch with CD2's at the same offset (functions exact only under LTCG, and folded bodies, included), unless
    CD2's target is another function (other_function), as in plain_pairs: this image may expand that function in the
    caller and call what it calls (cGameModeManager's initializers: cMap's constructor 0x82841818 and its _Tree::_Init)"""
    other = other_function(manifest_addresses(manifest))
    byaddr = {a: n for a, n, *_ in fs}
    starts = sorted(byaddr)
    fs_index = SymbolIndex(fs, 1)
    out = []
    for src, fl in manifest['files'].items():
        for e in fl:
            hits = [r[0] for r in fs_index.matching(e['symbol'])]
            if not hits:
                continue
            a = hits[0]
            k = bisect.bisect_right(starts, a)
            va = int(e['address'], 16)
            target = read(va, e['size'])
            if not compare_at(image_read, a, starts[k] if k < len(starts) else None, target, va)[0]:
                continue
            for i, (w, t) in enumerate(zip(words(image_read(a, len(target))), words(target))):
                if w >> 26 != 18 or w & 2 or t >> 26 != 18:
                    continue
                dw, dt = w & 0x03FFFFFC, t & 0x03FFFFFC
                mt = (a + 4 * i + (dw - 0x04000000 if dw & 0x02000000 else dw)) & 0xFFFFFFFF
                ct = (va + 4 * i + (dt - 0x04000000 if dt & 0x02000000 else dt)) & 0xFFFFFFFF
                if not a <= mt < a + len(target) and byaddr.get(mt) and not other(byaddr[mt], ct):
                    out.append((byaddr[mt], ct, src))
    return out


def fold_references(here, folded, k):
    """The program's references (here, program_references) to key k's function and to the ones folded with it at its CD2
    address (folded: their decorated names, from config/symbol_aliases.txt). CD2's branches to the address are to all of
    them: a tree iterator's operator-- and the _Dec it calls have one body (0x824E1DC0, four calls), and with all four
    calls given to _Dec, c2 expanded operator-- in the map's hinted insert (0x824791A8), where CD2 calls it."""
    return sum(here.get(x, 0) for x in {k} | {ref_norm(n) for n in folded})


def reference_plan(read, env, manifest, d):
    """The reference plan from the game: {key: [phantom calls, hosting source, decorated name]}. A callee whose CD2
    address a pair names gets CD2's b/bl count minus the program's own count (fold_references; at most REF_CAP), hosted
    by the source the pair came from. A manifest function exact in the plain build gets its count from outside every function the
    repository has where that is more: CD2 has no b/bl for a call it expanded (cShader's DestroyDefines, 0x827B01D8, is
    expanded at both calls in Compile and called at 0x8276A128: three references). One exact only under LTCG may have
    lost an argument that all its callers pass alike, and a phantom would bring that back (dependency_roots). A kept
    (non-virtual) manifest function the program's own code never references gets at least one, so that /OPT:REF keeps it
    (one the program references keeps CD2's count: a phantom beyond it is a reference CD2 does not have: ~cTimeOfDay is
    exact at CD2_INLT_REF only without the one its set's _Erase got). A function on the expanded list
    (expanded_functions) gets none: CD2 has no copy of it, so the address a pair gives it is another function's
    (cFollowAgent's constructor, where the image calls it and CD2's CreateAgent calls the base's, 0x8240E728)."""
    os.makedirs(d, exist_ok=True)
    gone = [p for prefixes in expanded_functions().values() for p in prefixes]
    here = program_references(env)
    refs = cd2_branch_counts(read)
    by_address = manifest_addresses(manifest)
    aliases = relocs.load_aliases(os.path.join(ROOT, 'config', 'symbol_aliases.txt'))
    want = {}

    def plain_known(src):
        funcs = manifest['files'].get(src, [])
        if not funcs:
            return None
        plain = os.path.join(d, whole_tag(src) + '_plain.obj')
        r = buildcache.compile(plain_command(src, plain), env)
        if r.returncode:
            raise RuntimeError('%s: compile error\n%s' % (src, r.stdout + r.stderr))
        names = [n for n, _, _ in coff.functions(plain)]
        names_index = SymbolIndex(names)
        virt = set(virtual_functions(plain))
        known = {}
        for f in funcs:
            hit = names_index.matching(f['symbol'])
            if hit:
                n = hit[0]
                if n not in virt or n.startswith('??1'):
                    known[n] = (int(f['address'], 16), True, not f.get('ltcg'))
        for sym, addr in plain_pairs(funcs, plain, read, by_address):
            known.setdefault(sym, (addr, False, False))
        return src, known
    sources = [s for s in whole_sources() if manifest['files'].get(s)]
    with concurrent.futures.ThreadPoolExecutor(max_workers=WORKERS) as pool:
        made = [item for item in pool.map(plain_known, sources) if item is not None]
    # the functions exact only under LTCG pair through the NOREF whole-program image (the model before /OPT:REF: its
    # verdicts need no plan)
    lt = build_whole(whole_sources(), whole_constants(read, manifest), os.path.join(d, 'noref'), env, optref=False,
                     escapes=whole_escapes(read, env, manifest, os.path.join(d, 'esc'), optref=False))
    pairs = image_pairs(lt[0], lt[1], manifest, read)
    defined = {n for _, n, obj in lt[1] if obj != 'stubs.obj'}
    outside = outside_branch_counts(read, manifest, {addr for sym, addr in itertools.chain(
        ((sym, addr) for _, known in made for sym, (addr, _, _) in known.items()),
        ((sym, addr) for sym, addr, _ in pairs)) if sym in defined})

    def missing(addr, k, plain=False):
        own = fold_references(here, aliases.get(addr, ()), k)
        return min(REF_CAP, max(refs.get(addr, 0) - own, outside.get(addr, 0) if plain else 0))
    for src, known in made:
        for sym, (addr, kept, plain) in known.items():
            k = ref_norm(sym)
            n = missing(addr, k, plain)
            if kept and not here.get(k, 0):
                n = max(n, 1)
            if n > 0 and k not in want:
                want[k] = [n, src, sym]
    for sym, addr, src in pairs:
        k = ref_norm(sym)
        n = missing(addr, k)
        if n > 0 and k not in want:
            want[k] = [n, src, sym]
    return {k: v for k, v in want.items() if not any(symbol_matches(p, v[2]) for p in gone)}


def set_reference_plan(plan):
    """Use plan (reference_plan's result) instead of the recorded one, in this process (`facts record`, which records
    it)"""
    global _PLAN
    with _REF_LOCK:
        _PLAN = plan
        _TARGETS.clear()


def current_reference_plan():
    """The reference plan in use: set_reference_plan's, else the one `facts record` stored in config/target_facts.json
    (empty when none is)"""
    global _PLAN
    with _REF_LOCK:
        if _PLAN is None:
            _PLAN = recorded_reference_plan()
        return _PLAN


def recorded_reference_plan():
    """config/target_facts.json's reference plan. It is a small part of a large file, so it is kept apart in
    build/cd2/reference_plan.json for the facts file's size and time, and the facts are parsed only when they change."""
    path = os.path.join(ROOT, 'config', 'target_facts.json')
    if not os.path.exists(path):
        return {}
    st = os.stat(path)
    stamp = '%d:%d' % (st.st_size, st.st_mtime_ns)
    kept = os.path.join(ROOT, 'build', 'cd2', 'reference_plan.json')
    try:
        with open(kept) as fh:
            cached = json.load(fh)
        if cached.get('stamp') == stamp:
            return cached['plan']
    except (OSError, ValueError):
        pass
    with open(path) as fh:
        plan = json.load(fh).get('reference_plan') or {}
    os.makedirs(os.path.dirname(kept), exist_ok=True)
    tmp = '%s.%d.%d' % (kept, os.getpid(), threading.get_ident())
    with open(tmp, 'w') as fh:
        json.dump(dict(stamp=stamp, plan=plan), fh)
    os.replace(tmp, kept)
    return plan


def plan_phantoms(plan):
    """{hosting source: {decorated name: phantom calls}}: the whole-program model's phantoms"""
    out = {}
    for k, (n, src, sym) in sorted(plan.items()):
        out.setdefault(src, {})[sym] = n
    return out


def reference_targets(env):
    """{ref_norm key: references a per-file model gives the callee}: its count in the program's own code
    (program_references, from the sources as they are) plus the plan's deficit, at most REF_CAP"""
    plan = current_reference_plan()
    k = (env.get('INCLUDE', ''), id(plan))
    with _TARGETS_LOCK:  # computed once, while the gate's other threads wait
        if k not in _TARGETS:
            here = program_references(env)
            targets = {key: min(REF_CAP, v) for key, v in here.items()}
            for key, (n, src, sym) in plan.items():
                targets[key] = min(REF_CAP, here.get(key, 0) + n)
            _TARGETS[k] = targets
        return _TARGETS[k]


def instance_globals(plain_obj):
    """{class: [qualified name]} of the global objects of class type the object defines, static members included
    (phantom_call's instances)"""
    key = ('instance_globals', _file_key(plain_obj))

    def compute():
        o = _obj(plain_obj)
        secs = o.sections
        out = {}
        for s in o.symbols.values():
            if s.cls != 2 or s.type & 0x20 or s.sec <= 0 or secs[s.sec - 1]['ch'] & 0x20:
                continue
            m = re.match(r'^(?:(?:public|protected|private): static )?(?:class|struct) (.+) ([A-Za-z_][\w:]*)$',
                         undecorated(s.name) or '')
            if m and not m.group(1).endswith(('const', '*', '&')):
                out.setdefault(m.group(1), []).append(m.group(2))
        return out
    return _object_memo(key, compute)


# Arguments CD2's callers all pass as one constant: (callee pattern, argument index, the constant). VC9's <vector> calls
# _Insert_n with a count of 1 from push_back and the one-element insert, and CD2's only instantiation the models compile
# (0x827A52E0, 7 callers) has no count parameter left: LTCG folded it, so no caller passed another value. Its <xtree>
# allocates a map's or set's nodes one at a time, and CD2's copies have no count either (0x824E5C08, 16 callers). D3DDevice's
# inline CreateQuery hands its type to D3DDevice_CreateQueryTiled, which has lost it the same way (LIBRARY_CALLERS).
# cNetworkLODManager::Update's one call of PreUpdate (0x821FCD98) and PreUpdate's of UpdateLOD (0x82812630) set no
# register for bForceInit, and neither callee reads one. Its caller 0x82814A60 passes Update (0x82812478) no time step
# either, which passes none on to the submanagers' Update (0x823C2270): that loads 1/30 itself (0x823C239C).
# The three callers of BroadcastTermPacket by object ID (0x82815098) set r3 and r4 only, and its body writes the
# bForceDelete bit as the constant 1. FreakBase::StartReaction (0x824AD648, three callers) stores 1 as the flags.
CONSTANT_ARGUMENTS = ((re.compile(r'^\?_Insert_n@\?\$vector@'), 1, '1'),
                      (re.compile(r'^\?allocate@\?\$cAllocator@U_Node@\?\$_Tree_nod@'), 0, '1'),
                      (re.compile(r'^\?allocate@\?\$cAllocator@U_Node@\?\$_List_nod@'), 0, '1'),
                      (re.compile(r'^\?CreateQuery@D3DDevice@@'), 0, 'D3DQUERYTYPE_OCCLUSION'),
                      (re.compile(r'^\?BroadcastTermPacket@cReplicationManager@Network@@SAXII_N@Z'), 2, 'true'),
                      (re.compile(r'^\?StartReaction@FreakBase@AI@@'), 3, '1'),
                      (re.compile(r'^\?PreUpdate@cNetworkLODSubManager@Network@@'), 0, 'false'),
                      (re.compile(r'^\?UpdateLOD@cNetworkLODManager@Network@@'), 3, 'false'),
                      (re.compile(r'^\?Update@cNetworkLOD(Sub)?Manager@Network@@'), 0, '(1.0f / 30.0f)'))
DELETING_DESTRUCTOR = re.compile(r"^(?:(?:public|protected|private): )?void \* __cdecl (.+)::"
                                 r"`scalar deleting destructor'\(unsigned int\)$")


# The object CD2's callers all pass as `this`, when it is a global or what a global pointer holds: (callee pattern, the
# pointer to it, the header that declares it if the callee's file does not include it). LTCG then drops the parameter
# and loads the pointer in the callee (lab 2026-12-27: three callers of `g->M(x, y)` in another object: M's first
# instructions load g, and x comes in r3; a second method that one caller calls on its own object keeps its `this`).
# CD2's copies of these writers load g_pActiveReplicationClass (0x838015D8) and take the field in r3 or r4;
# _AllocateUInt16, _AllocateUInt32 and _AllocateBool, which some callers call on another object, keep `this`. The
# stream's two writers below (0x82817FD0, 0x828183B8) address cReplicatedClass::m_BitStream (0x832A6D90) themselves; the
# other writers, which are also called on the managers' streams, keep `this`. The session has one NetP2P: IsNodeInGame
# (0x828244F0, 45 callers), RetNumConnectedNodes (0x82824578), RetQueueSizeBytes (0x82824788) and RetAvgRTT (0x828248D0)
# address g_NetP2P (0x8392A830) themselves. So does the one replay system's IsRecording (0x828FB348, four callers) with
# g_ReplaySystemCD2 (0x83A05414). AddNetAuthDynamicPickup (0x8270C9D8) loads g_pPickupManager (0x83800E20) and takes the
# position in r3, as its ten callers pass it.
INSTANCE_ARGUMENTS = ((re.compile(r'^\?_Allocate(UInt8|UInt8Bits|UInt32Bits|Float|16BitVector3|Orientation|'
                                  r'GlobalPosition)@cReplicatedClass@@'), '::g_pActiveReplicationClass', None),
                      (re.compile(r'^\?Write(XMVECTOR|FlatOrientation)@SBitStream@@'),
                       '(&::cReplicatedClass::m_BitStream)', 'network/cReplicatedClass.h'),
                      (re.compile(r'^\?(IsNodeInGame|RetNumConnectedNodes|RetQueueSizeBytes|RetAvgRTT)'
                                  r'@NetP2P@Network@@'), '(&::Network::g_NetP2P)', None),
                      (re.compile(r'^\?IsRecording@cReplaySystemCD2@@'),
                       '(&::cReplaySystemCD2::g_ReplaySystemCD2)', None),
                      (re.compile(r'^\?AddNetAuthDynamicPickup@cPickupManager@PICKUP@PHYSICS@@'),
                       '::PHYSICS::PICKUP::g_pPickupManager', None))


# Arguments for which every CD2 caller passes the address of one of its locals: (callee pattern, argument index). LTCG
# then knows that the callee's reference reaches nothing else, and moves its store across the object's (lab 2026-12-27:
# the same source with one caller passing a local has CD2's order, `stw m_CurrentRecentBufferNode; lwzx; stw nOut; stw
# m_pRecentPtr`; without a known caller the store to nOut stays first). All 30 callers of GetRecentValueXMVECTOR
# (0x8282CC18) and all 8 of GetRecentValueUInt32 (0x8282CC98) set r6 with `addi r6, r1, N`. A phantom caller passes a
# local too, copied from and to its own parameter; the argument's type must be a reference to a type that copies.
LOCAL_ARGUMENTS = ((re.compile(r'^\?GetRecentValue(XMVECTOR|UInt32)@cReplicatedClass@@'), 2),)


def phantom_call(name, instances=None):
    """(return type, parameter list, call statement) calling decorated name directly with the phantom's own
    parameters, or None when no such call can be written. instances (instance_globals of the hosting file): a member
    of a class the hosting file defines exactly one global of is called on that global, not through the phantom's
    pointer: the program can call it on no other object, and LTCG removes the `this` of a function every caller passes
    the same object (the GUID map's Insert, 0x82886380, whose 22 callers in CD2 all pass Editor::g_GUIDToEntityMap).
    A non-virtual class's scalar deleting destructor is called as every caller does, by `delete` (cLoadStream's,
    0x82767C38, whose second caller 0x828FEFC8 has no source yet). CONSTANT_ARGUMENTS are passed as constants,
    INSTANCE_ARGUMENTS are called on, LOCAL_ARGUMENTS are locals of the phantom."""
    if re.match(r'\?\?_G.*@@[QAI]AAPAXI@Z$', name):
        m = DELETING_DESTRUCTOR.match(undecorated(name) or '')
        return ('void', '%s *p' % m.group(1), 'delete p;') if m else None
    if name.startswith(('??_', '??__')):
        return None
    m = PHANTOM_DECL.match(undecorated(name) or '')
    if not m:
        return None
    access, kind, ret, fname, params, const = m.groups()
    if '`' in fname or 'operator new' in fname or 'operator delete' in fname:
        return None
    if 'operator ' in fname and not re.search(r'operator\W', fname):
        return None  # a conversion operator
    args, decls, before, after = [], ['void *p'], '', ''
    plist = [x.strip() for x in _split_top(params, ',') if x.strip()]
    for i, t in enumerate([] if plist == ['void'] else plist):
        if '(' in t or t == '...':
            return None
        decls.append('%s a%d' % (t, i))
        if t.endswith('&') and any(k == i and rx.search(name) for rx, k in LOCAL_ARGUMENTS):
            before += '%s v%d = a%d; ' % (t[:-1].strip(), i, i)
            after += ' a%d = v%d;' % (i, i)
            args.append('v%d' % i)
            continue
        args.append(next((c for rx, k, c in CONSTANT_ARGUMENTS if k == i and rx.search(name)), 'a%d' % i))
    parts = _split_top(fname, '::')
    rtype = re.sub(r'^(?:virtual|static) ', '', (ret or 'void').strip())
    base = lambda s: s.split('<', 1)[0]
    structor = len(parts) > 1 and (base(parts[-1]) == base(parts[-2]) or parts[-1].startswith('~'))
    if access and kind != 'static':
        cls = '::'.join(parts[:-1])
        single = (instances or {}).get(cls, [])
        pointer = next((p for rx, p, _ in INSTANCE_ARGUMENTS if rx.search(name)), None)
        if pointer:
            call = '%s->%s::%s(%s)' % (pointer, cls, parts[-1], ', '.join(args))
        elif len(single) == 1 and not structor:
            call = '%s.%s::%s(%s)' % (single[0], cls, parts[-1], ', '.join(args))
        else:
            call = '((%s%s *)p)->%s::%s(%s)' % ('const ' if const and const.strip() else '', cls, cls, parts[-1],
                                                ', '.join(args))
    else:
        call = '%s(%s)' % (fname, ', '.join(args))
    if rtype == 'void' or structor:
        return 'void', ', '.join(decls), before + call + ';' + after
    if after:
        return rtype, ', '.join(decls), '%s%s r = %s;%s return r;' % (before, rtype, call, after)
    return rtype, ', '.join(decls), 'return ' + call + ';'


def _split_top(s, sep):
    out, depth, cur, i = [], 0, '', 0
    while i < len(s):
        ch = s[i]
        if ch in '<(':
            depth += 1
        elif ch in '>)':
            depth -= 1
        if depth == 0 and s.startswith(sep, i):
            out.append(cur)
            cur, i = '', i + len(sep)
            continue
        cur += ch
        i += 1
    out.append(cur)
    return out


PHANTOM_HEAD = '\n// ---- appended by tools/verify_ltcg.py: phantom callers (reference counts)\n#pragma inline_depth(0)\n'
PHANTOM_CALLEE = re.compile(r'VerifyLtcgPhantom\w+\(.*//\s*(\S+)$', re.M)
PHANTOM_ROUNDS = 40  # compiles until the phantoms that do not compile are dropped (cl reports at most 100 errors each)
_PHANTOM_CACHE = {}


def phantom_text(counts, tag, srcpath, cl_cmd, path, env, instances=None):
    """(text to append to the model copy of srcpath, phantom function names, names that need an /INCLUDE root instead)
    for counts {decorated name: calls}: one phantom function per call, each returning its call's result (c2 deletes a
    call whose result nothing uses when the callee has no side effects, and merges identical calls), under
    `#pragma inline_depth(0)`. An inline copy of each phantom, which nothing calls, comes before that pragma: the
    compiler generates an implicit member (a destructor, an assignment) under the inline_depth in force where it is
    first used, and one first used by a phantom would otherwise keep its own calls, which no caller in CD2 has.
    Phantoms that do not compile (cl_cmd /Zs on a copy at path) are dropped, and their callee falls back to a root. A
    function of LTCG_LIBRARIES gets neither: its callers are library_callers(). The check of a repository source is
    cached (tools/buildcache.py). instances: phantom_call's (instance_globals of srcpath's plain object)."""
    counts = {n: c for n, c in counts.items() if n not in library_symbols()}
    pkey = (srcpath, tag, _file_key(srcpath), tuple(sorted(counts.items())), tuple(cl_cmd))
    if len(_PHANTOM_CACHE) > 2048:
        _PHANTOM_CACHE.clear()
    phit = _PHANTOM_CACHE.get(pkey)
    if phit is not None and phit[0] is instances:
        return phit[1], list(phit[2]), list(phit[3])

    def keep_result(result):
        _PHANTOM_CACHE[pkey] = (instances, result[0], list(result[1]), list(result[2]))
        return result
    lines, roots, fallback, k = [], [], [], 0
    heads = sorted({h for rx, _, h in INSTANCE_ARGUMENTS if h and any(rx.search(n) for n in counts)})
    for name in sorted(counts):
        c = phantom_call(name, instances)
        if c is None:
            fallback.append(name)
            continue
        for _ in range(counts[name]):
            fn = 'VerifyLtcgPhantom%s%d' % (tag, k)
            k += 1
            lines.append('extern "C" %s %s(%s) { %s }  // %s' % (c[0], fn, c[1], c[2], name))
            roots.append(fn)
    if not lines:
        return keep_result(('', roots, fallback))
    src_text = open(srcpath).read()
    cached = None
    if buildcache.cacheable(srcpath):
        cached = buildcache.entry('phantom', buildcache.digest(dict(
            buildcache.common(env, os.path.dirname(os.path.abspath(srcpath))), args=cl_cmd[1:],
            layout='inline copies first, %d rounds' % PHANTOM_ROUNDS,
            source=os.path.abspath(srcpath), source_sha=buildcache.sha(src_text.encode('utf-8', 'surrogateescape')),
            lines=lines, fallback=fallback, **(dict(heads=heads) if heads else {}))))
        rec = buildcache.lookup(cached)
        if rec is not None:
            return keep_result(rec['result'])
    with buildcache.building(cached) if cached else contextlib.nullcontext():
        rec = buildcache.lookup(cached) if cached else None
        if rec is not None:  # another process checked them meanwhile
            return keep_result(rec['result'])
        included = []
        for _ in range(PHANTOM_ROUNDS):
            uses = [re.sub(r'^extern "C" (.*?)(VerifyLtcgPhantom\w+)\(', r'inline \1\2Use(', line) for line in lines]
            text = ('\n' + ''.join('#include "%s"\n' % h for h in heads) + '\n'.join(uses) + PHANTOM_HEAD +
                    '\n'.join(lines) + '\n#pragma inline_depth()\n')
            open(path, 'w').write(src_text + text)
            r = buildcache.run_tool(cl_cmd + ['/Zs', '/showIncludes', path], env=env)
            files, stdout = buildcache.split_includes(r.stdout)
            included += files
            if r.returncode == 0:
                result = text, roots, fallback
                break
            first = src_text.count('\n') + 2 + len(heads)  # the file line of uses[0]
            base = first + len(lines) - 1 + PHANTOM_HEAD.count('\n')  # and of lines[0]
            at = [int(n) for n in re.findall(r'\((\d+)\) : (?:fatal )?error', stdout)]
            bad = {n - base for n in at if n >= base} | {n - first for n in at if first <= n < first + len(lines)}
            if not any(0 <= b < len(lines) for b in bad):
                result = '', [], fallback + [re.search(r'//\s*(\S+)$', line).group(1) for line in lines]
                break
            keep = []
            for i, line in enumerate(lines):
                if i in bad:
                    m = re.search(r' (VerifyLtcgPhantom\w+)\(.*//\s*(\S+)$', line)
                    roots = [x for x in roots if x != m.group(1)]
                    fallback.append(m.group(2))
                else:
                    keep.append(line)
            lines = keep
        else:
            result = '', [], fallback + [re.search(r'//\s*(\S+)$', line).group(1) for line in lines]
        if cached:
            buildcache.store(cached, {}, dict(deps=buildcache.deps_of(included), source=srcpath, result=list(result)))
    return keep_result(result)


def called_by_phantoms(text):
    """The functions (publicized) that the phantoms in text (phantom_text's) call. None of them needs its address taken
    for its varied arguments (varied_argument_functions): cReplicationManager::SendReplicationData (0x82814BE8), which
    three CD2 functions call without its unused `this`, kept it while the stubs referred to it."""
    return {publicized(n) for n in PHANTOM_CALLEE.findall(text)}


def ref_keep(srcpath, src, plain_obj, funcs, targets, flags, d, env, force=()):
    """The per-file model's phantoms: (text to append to the copy, /INCLUDE roots). Every callee the file's code
    references gets targets[key] minus the file's own count of phantom calls; a kept manifest function (one the file
    defines and does not reference itself, or one a first link discarded) gets at least one; a kept virtual is rooted
    (a vtable takes its address in CD2, which cancels its bonus anyway). funcs None keeps every function the file
    defines."""
    obj0 = os.path.join(d, 'ob0.obj')
    r = buildcache.compile(ob0_command(src, obj0, srcpath), env)
    if r.returncode:
        raise RuntimeError('%s: compile error (/Ob0)\n%s' % (srcpath, r.stdout + r.stderr))
    mine, name_of = body_references(obj0)
    names = [n for n, _, _ in coff.functions(plain_obj)]
    names_index = SymbolIndex(names)
    virt = set(virtual_functions(plain_obj))
    keep, roots = [], []
    for n in (names if funcs is None else
              [row[0] if (row := names_index.matching(f['symbol'])) else None for f in funcs]):
        if n is None:
            continue
        if n in virt and not n.startswith('??1'):
            roots.append(publicized(n))
        else:
            keep.append(n)
    counts = {}
    for k, name in name_of.items():
        c = targets.get(k, 0) - mine[k]
        if c > 0:
            counts[name] = c
    for n in keep:
        k = ref_norm(n)
        c = max(targets.get(k, 0) - mine[k], 0)
        if mine[k] == 0 or n in force:
            c = max(c, 1)
        name = name_of.get(k, n)
        if c > 0:
            counts[name] = max(counts.get(name, 0), c)
    cl_cmd = [os.path.join(BIN, 'cl.exe')] + flags + ['/Dprivate=public', '/Dprotected=public']
    text, proots, fallback = phantom_text(counts, '', srcpath, cl_cmd, os.path.join(d, 'phantoms.cpp'), env,
                                          instance_globals(plain_obj))
    return text, proots + [publicized(n) for n in fallback] + roots + list(ENV_ROOTS)


def data_sharers(obj, taken):
    """The functions of the (plain) object that touch writable data that the functions in taken, or those they reach
    within the object, touch as well, without being reached themselves"""
    def compute():
        o = _obj(obj, {})
        calls, data = {}, {}
        writable = {x.name for x in o.symbols.values()
                    if x.sec > 0 and o.sections[x.sec - 1]['ch'] & 0x80000000 and not x.name.startswith(('.', '$'))}
        for n in o.functions():
            rels = o.relocations(n)
            calls[n] = {sym for _, t, sym, _ in rels if t == relocs.REL24}
            data[n] = {sym for _, _, sym, _ in rels if sym in writable}
        reached, todo = set(), [n for n in taken if n in calls]
        while todo:
            n = todo.pop()
            if n not in reached:
                reached.add(n)
                todo += [c for c in calls[n] if c in calls]
        shared = set().union(*[data[n] for n in reached])
        return {n for n in calls if n not in reached and data[n] & shared}
    return _object_memo(('data_sharers', _file_key(obj), frozenset(taken)), compute)


def dependency_roots(deps, mine, targets):
    """The /INCLUDE roots of a per-file model's dependencies: first, the functions that share a variable with those the
    model takes (data_sharers), which /OPT:REF would drop when nothing in the model calls them, and with them what they
    store (RetDataFileCount's count became the constant 2 without AddDataFile). Second, their functions that CD2 calls
    from REF_CAP places or more and the file's own code (mine: its body_references) does not call. The file cannot
    declare them, so no phantom of its own can call them (ref_keep), and with only the model's few calls c2 would give
    them the bonus of a function with few references: it expanded dlmalloc_usable_size (170 calls in CD2) into operator new's own copy, which made that too
    large to be expanded in a loop, as CD2 does (0x827DB7A8, 0x8224F3C8). A root cancels the bonus, which is what that
    many references do; it also keeps every argument, so a function exact only under LTCG, which may have lost one in
    CD2 (the GUID map's Insert 0x82886380 its constant `this`), gets none. A virtual's address is taken already."""
    out, ltcg_only = set(), ltcg_only_prefixes()
    for obj, taken in deps:
        plain = os.path.splitext(obj)[0] + '_plain.obj'
        virt, sharers = set(virtual_functions(plain)), data_sharers(plain, taken)
        internal = _obj(plain, {}).internal
        for n, _, _ in coff.functions(plain):
            k = ref_norm(n)
            if mine.get(k) or n in virt or n in internal:
                continue
            if n in sharers or targets.get(k, 0) >= REF_CAP and not ltcg_only.matches(n):
                out.add(publicized(n))
    return sorted(out)


def dependency_calls(deps, mine, targets):
    """{decorated name: calls}: the calls that phantoms of the file add to its dependencies' functions, so that these have
    CD2's count too. They are the functions that the ones the model takes reach within their object and that the file's
    own code (mine) does not call: ref_keep counts only what the file calls, so cShapeHelper::GetMoppSubPartNumber (eight
    calls in CD2) had one caller in cRaycast.cpp's model, and its bonus had c2 expand it into RetCustomMaterial_MOPP. Not
    those of dependency_roots, nor one exact only under LTCG (for its reason) unless its arguments vary in CD2: such a
    function's address would escape (varied_argument_functions), which keeps every argument too, and a call leaves LTCG
    free to drop one it never reads (called_by_phantoms). cReplicationManager::SendInitPacket passed its `this` on to
    SendReplicationData, which never reads it, in cNetworkLODManager.cpp's model."""
    out, ltcg_only = {}, ltcg_only_prefixes()
    for obj, taken in deps:
        plain = os.path.splitext(obj)[0] + '_plain.obj'
        o, own = _obj(plain, {}), body_references(plain)[0]
        virt, defined = set(virtual_functions(plain)), {n for n, _, _ in coff.functions(plain)}
        reached, todo = set(), [n for n in taken if n in defined]
        while todo:
            n = todo.pop()
            if n not in reached:
                reached.add(n)
                todo += [sym for _, t, sym, _ in o.relocations(n) if t == relocs.REL24 and sym in defined]
        varied = set(varied_argument_functions(plain))
        for n in reached - set(taken) - virt - set(o.internal):
            k = ref_norm(n)
            c = targets.get(k, 0) - own[k]
            if not mine.get(k) and 0 < c and targets.get(k, 0) < REF_CAP and (n in varied or not ltcg_only.matches(n)):
                out[n] = c
    return out


_LTCG_ONLY = None


def ltcg_only_prefixes():
    """The manifest symbols of the functions exact only under LTCG, as a matcher"""
    global _LTCG_ONLY
    if _LTCG_ONLY is None:
        import cd2  # the manifest
        _LTCG_ONLY = _Prefixes([e['symbol'] for es in cd2.manifest()['files'].values() for e in es if e.get('ltcg')])
    return _LTCG_ONLY


def function_escapes(funcs, plain_obj, read, manifest=None):
    """The static and free functions an /OPT:REF model takes the address of (the escape array): those whose CD2
    address is known (a manifest entry of the file, or a call paired with CD2's: plain_pairs, guarded by manifest's
    addresses) and taken in CD2 (code builds it or data holds it, taken_addresses). Taking every one's address would
    mark them referenced from outside, which cancels c2's once-referenced bonus (UI::ApplyVoiceVolume expands
    Audio::SetVoiceVolume)."""
    if manifest is None:
        manifest = json.load(open(os.path.join(ROOT, 'config', 'matched_functions.json')))
    key = _file_key(plain_obj)
    hit = _FN_ESCAPES_CACHE.get(key)
    if hit is not None and hit[0] is funcs and hit[1] is read and hit[2] is manifest:
        return list(hit[3])
    taken = taken_addresses(read)
    names = [n for n, _, _ in coff.functions(plain_obj)]
    names_index = SymbolIndex(names)
    addr_of = {}
    for f in funcs:
        hit = names_index.matching(f['symbol'])
        if hit:
            addr_of[hit[0]] = int(f['address'], 16)
    addr_of.update(plain_pairs(funcs, plain_obj, read, manifest_addresses(manifest)))
    keep = set()
    for n, a in addr_of.items():
        m = re.match(r'\?([A-Za-z_]\w*)@((?:[A-Za-z_]\w*@)*)@([SKCY])', n)
        if m and is_taken(taken, a, 4):
            scopes = [x for x in m.group(2).split('@') if x]
            keep.add('::' + '::'.join(list(reversed(scopes)) + [m.group(1)]))
    out = [q for q in function_symbols(plain_obj) if q in keep]
    if len(_FN_ESCAPES_CACHE) > 2048:
        _FN_ESCAPES_CACHE.clear()
    _FN_ESCAPES_CACHE[key] = (funcs, read, manifest, list(out))
    return out


def build_ltcg(srcpath, plain_obj, consts, d, env, extra_flags=(), deps=(), escapes=None, funcs=None, fn_escapes=None,
               optref=None, src=None):
    """Build an LTCG image of one source file with the generated program model (escapes, constant registrations,
    pool seed, and deps: the matched callees' files from dependencies()) in directory d. plain_obj is the file's
    plain-compiled object (for its data symbols). escapes: the data globals whose address the model takes
    (model_escapes); None takes every one's. optref (default OPT_REF): link /OPT:REF, with the reference plan's
    phantom callers (ref_keep) for the file's callees and for funcs, the manifest entries the model keeps (None: every
    function the file defines); fn_escapes: the functions whose address the model takes (function_escapes; None takes
    every one's, as the NOREF model does). A kept function a link discards gets a phantom, and the model is
    linked again, until none is. src: the repository file srcpath is (a copy of), default srcpath's own name.
    Returns (read function for the image, sorted [(address, symbol)] of the file's functions, number of escaped
    globals).
    The link's outputs (t.pe, t.map, t.pdb) of a repository file are cached (tools/buildcache.py), keyed by everything
    the model is built from: the toolchain, flags and environment, the generated copy and env.cpp, the stub names, the
    roots, the dependencies' /GL objects, and every file the copy's compile opened (checked again on each hit)."""
    optref = OPT_REF if optref is None else optref
    lt = _build_ltcg(srcpath, plain_obj, consts, d, env, extra_flags, deps, escapes, funcs, fn_escapes, optref, src)
    if optref and funcs:
        names = [n for n, _, _ in coff.functions(plain_obj)]
        names_index = SymbolIndex(names)
        missing = set()
        while True:  # keeping one can leave another without callers
            have_index = SymbolIndex([n for _, n in lt[1]])
            gone = set()
            for f in funcs:
                hit = names_index.matching(f['symbol'])
                if hit and not have_index.matching(f['symbol']):
                    gone.add(hit[0])
            if gone <= missing:
                break
            missing |= gone
            lt = _build_ltcg(srcpath, plain_obj, consts, d, env, extra_flags, deps, escapes, funcs, fn_escapes, optref,
                             src, missing)
    return lt


def _build_ltcg(srcpath, plain_obj, consts, d, env, extra_flags, deps, escapes, funcs, fn_escapes, optref, src,
                force=()):
    flags = FLAGS + ['/I' + os.path.dirname(os.path.abspath(srcpath))] + list(extra_flags)
    included = []  # what the copy's compile opened (/showIncludes), for the cache

    def cl(extra, out, path):
        r = buildcache.run_tool([os.path.join(BIN, 'cl.exe')] + flags + extra + ['/Fo' + out, path], env=env)
        files, stdout = buildcache.split_includes(r.stdout)
        included.extend(files)
        if r.returncode:
            raise RuntimeError('%s: compile error\n%s' % (path, stdout + r.stderr))
    os.makedirs(d, exist_ok=True)
    globs = [g for g in data_symbols(plain_obj) if escapes is None or g in escapes] + [
        q for q in function_symbols(plain_obj) if fn_escapes is None or q in fn_escapes]
    tag = os.path.splitext(os.path.basename(srcpath))[0]
    copy = os.path.join(d, tag + '_ltcg.cpp')
    text = escape_copy(open(srcpath).read(), globs)
    roots = []
    if optref:
        src = src or os.path.relpath(srcpath, ROOT).replace(os.sep, '/')
        targets = reference_targets(env)
        extra, roots = ref_keep(srcpath, src, plain_obj, funcs, targets, flags, d, env, force)
        text += extra
        mine = body_references(os.path.join(d, 'ob0.obj'))[0]
        # the callee of a phantom that does not compile (the file does not declare it) keeps the model's few calls
        extra, proots, _ = phantom_text(
            dependency_calls(deps, mine, targets), '_dep_', srcpath,
            [os.path.join(BIN, 'cl.exe')] + flags + ['/Dprivate=public', '/Dprotected=public'],
            os.path.join(d, 'phantoms_dep.cpp'), env)
        text += extra
        roots += proots + dependency_roots(deps, mine, targets) + list(PROBE_ROOTS)
    envsrc = os.path.join(d, 'env.cpp')
    # a file that reaches its own table from a constant CD2 has behind it (table_address) needs the constants on both
    # sides of its tables, as in the whole program
    plains = [plain_obj] + [os.path.splitext(obj)[0] + '_plain.obj' for obj, _ in deps]
    tables = next((c[3] for c in consts if c[2] == 'tables'), None)
    tables = tables and (tables, table_bytes(plains))
    env_text = env_source(srcpath, consts, probe=optref, tables=tables)
    high_text = high_source(consts, tables) if tables else None
    if tables and optref:
        roots += WHOLE_ENV_ROOTS[2:]
    for stale in ('t.pe', 't.map', 't.pdb', 't.statics'):
        if os.path.exists(os.path.join(d, stale)):
            os.remove(os.path.join(d, stale))
    # the file's external symbols get stubs, except what the dependencies define; the linker reports which of them the
    # LTCG build defines itself (drop those) and what else it needs (add those), so link at most three times. The
    # dependencies come after src.obj, so src.obj keeps the inline and template functions both define.
    names = undefined_symbols(plain_obj) - set().union(*[taken for _, taken in deps])
    # the virtual functions and script methods of the file and its dependencies: CD2's vtables and registration code
    # take their addresses (a dependency's plain object sits beside its /GL object: dependencies()); and the functions
    # CD2's unmodelled callers pass other arguments (varied_argument_functions)
    refs = set().union(*[set(virtual_functions(o)) | set(script_methods(o)) for o in plains])
    called = called_by_phantoms(text) if optref else set()
    refs |= {n for o in plains for n in varied_argument_functions(o) if publicized(n) not in called}
    refs = sorted(refs)
    if optref:  # a destructor is kept by its phantom (a stub's reference would cancel its bonus)
        refs = [x for x in refs if not x.startswith('??1')]
    outputs = {ext: os.path.join(d, 't' + ext) for ext in ('.pe', '.map', '.statics')}
    # a dependency's plain object sits beside its /GL object (dependencies())
    inline = inline_option(plains, CD2_INLT_REF if optref else None)
    cached = None
    if buildcache.cacheable(srcpath):
        cached = buildcache.entry('ltcg', buildcache.digest(dict(
            buildcache.common(env, os.path.dirname(os.path.abspath(srcpath))), flags=flags,
            inline=link_options(inline) if optref else inline, libraries=library_key(),
            outputs=sorted(outputs), source=os.path.abspath(srcpath), model=buildcache.sha(text.encode('utf-8', 'surrogateescape')),
            env_model=buildcache.sha(env_text.encode('utf-8', 'surrogateescape')), link_order=LINK_ORDER,
            link=LINK_OUTPUT,
            stubs=sorted(names), refs=refs, deps=[[os.path.basename(obj), buildcache.file_sha(obj), sorted(taken)]
                                       for obj, taken in deps], **(dict(roots=roots) if optref else {}),
            **(dict(high_model=buildcache.sha(high_text.encode())) if high_text else {}))))
    # one process builds a model the gates running at once all need; the others wait and reuse it
    with buildcache.building(cached) if cached else contextlib.nullcontext():
        if cached:
            if buildcache.lookup(cached) is not None and buildcache.restore(cached, outputs):
                buildcache.count('ltcg_hits')
                return (image_reader(outputs['.pe']), map_funcs(outputs['.map'], {os.path.basename(obj) for obj, _ in deps}),
                        len(globs))
            buildcache.count('ltcg_misses')
        return _link_ltcg(d, env, cl, (copy, text), (envsrc, env_text, high_text), names, refs, roots, deps, inline,
                          optref, outputs, cached, included, srcpath, len(globs))


def _link_ltcg(d, env, cl, model, env_model, names, refs, roots, deps, inline, optref, outputs, cached, included, srcpath,
               nglobs):
    """_build_ltcg's compile and link, when its result is not in the cache: model is the (path, text)
    of the copy, env_model env.cpp's and high.cpp's text (high_source's, or None), written only now (a cache hit needs
    none of them)"""
    (copy, text), (envsrc, env_text, high_text) = model, env_model
    open(copy, 'w').write(text)
    open(envsrc, 'w').write(env_text)
    # /Z7: the file's debug records name its static data in the link's PDB (static_symbols); the code is the same
    cl(['/GL', '/Z7', '/Dprivate=public', '/Dprotected=public', '/showIncludes'], os.path.join(d, 'src.obj'), copy)
    cl(['/GL', '/Z7'], os.path.join(d, 'env.obj'), envsrc)
    high = []
    if high_text:
        high = [os.path.join(d, 'high.obj')]
        open(os.path.join(d, 'high.cpp'), 'w').write(high_text)
        cl(['/GL', '/Z7'], high[0], os.path.join(d, 'high.cpp'))
    libraries = library_objects(env)
    names = set(names) - library_symbols()
    passes = 0
    while True:
        for attempt in range(LINK_ATTEMPTS):
            for stale in ('t.pe', 't.map', 't.pdb', 't.statics'):
                if os.path.exists(os.path.join(d, stale)):
                    os.remove(os.path.join(d, stale))
            stubs = write_stubs(names, os.path.join(d, 'stubs.obj'), refs)
            rsp = os.path.join(d, 'roots.rsp')
            open(rsp, 'w').write(''.join('/INCLUDE:%s\n' % n for n in roots))
            r = buildcache.run_tool([os.path.join(BIN, 'link.exe'), '/nologo', '/LTCG', '/NODEFAULTLIB', '/FORCE:UNRESOLVED',
                                '/ENTRY:VerifyLtcgStub', '/OPT:REF' if optref else '/OPT:NOREF', '/OPT:NOICF',
                                '/MAP:' + os.path.join(d, 't.map'), '/DEBUG', '/INCREMENTAL:NO', '/XEX:NO',
                                '/PDB:' + os.path.join(d, 't.pdb'), link_options(inline) if optref else inline] +
                               (['@' + rsp] if optref else []) +
                               ['/OUT:' + os.path.join(d, 't.pe')] + high + [os.path.join(d, 'src.obj')]
                               + [obj for obj, _ in deps] + [os.path.join(d, 'env.obj')] + ([stubs] if stubs else [])
                               + libraries, env=env)
            dup = set(re.findall(r'stubs\.obj : error LNK2005: .*?\((\S+)\) already defined', r.stdout))
            unres = unresolved_symbols(r.stdout)
            if not dup and not unres:
                break
            # a root nothing defines (a phantom's fallback the copy lacks): dropped, never stubbed
            bad = unres & set(roots)
            roots = [x for x in roots if x not in bad]
            if not bad and names == (names - dup) | unres:
                break  # another attempt would link the same
            names = (names - dup) | (unres - bad)
        image = os.path.join(d, 't.pe')
        if not os.path.exists(image):
            raise RuntimeError('LTCG link failed\n%s' % r.stdout[-2000:])
        if not optref:
            break
        # the probe gives the threshold c2 used; a bracket other than the estimated one is corrected by linking again
        passed = int(inline[len('/d2:-inlT'):])
        got = probe_threshold(image_reader(image), os.path.join(d, 't.map'), passed)
        if got == CD2_INLT_REF:
            break
        passes += 1
        if passes > 2:
            raise RuntimeError('LTCG link: the threshold probe still reads %d, not %d' % (got, CD2_INLT_REF))
        inline = '/d2:-inlT%d' % (passed + CD2_INLT_REF - got)
    # the static data of the file's object, from the link's PDB: all the gates read of it (StaticNames), kept in its
    # place (t.statics), so that neither the working folder nor the cache keeps the PDB
    pdb = os.path.join(d, 't.pdb')
    # and the environment's internal constants and the dependencies' static data, named the same way
    objects = ['src.obj', 'env.obj'] + [os.path.basename(obj) for obj in high + [obj for obj, _ in deps]]
    write_statics(outputs['.statics'], [x for o in objects for x in pdb_static_data(pdb, o)])
    os.remove(pdb)
    if cached and all(os.path.exists(p) for p in outputs.values()):
        buildcache.store(cached, outputs, dict(deps=buildcache.deps_of(included), source=srcpath))
    return (image_reader(image), map_funcs(os.path.join(d, 't.map'), {os.path.basename(obj) for obj, _ in deps}),
            nglobs)


_FS_VIEWS = collections.OrderedDict()  # id(fs) -> (fs, SymbolIndex, sorted addresses), a few recent link images


def _fs_view(fs):
    """The symbol index and sorted addresses of a link image's function list, built once while it is in use"""
    key = id(fs)
    hit = _FS_VIEWS.get(key)
    if hit is not None and hit[0] is fs:
        _FS_VIEWS.move_to_end(key)
        return hit[1], hit[2]
    hit = (fs, SymbolIndex(fs, 1), sorted(a for a, _ in fs))
    _FS_VIEWS[key] = hit
    if len(_FS_VIEWS) > 32:
        _FS_VIEWS.popitem(last=False)
    return hit[1], hit[2]


def compare_ltcg(ltcg_read, fs, symbol, target, va, absolute_offsets=()):
    """Compare the LTCG image's function matching `symbol` with target bytes at CD2 address va.
    Returns (exact, good_words, target_words), or None if the symbol is not in the image."""
    index, starts = _fs_view(fs)
    lt = index.matching(symbol)
    if not lt:
        return None
    a = lt[0][0]
    k = bisect.bisect_right(starts, a)
    return compare_at(ltcg_read, a, starts[k] if k < len(starts) else None, target, va, absolute_offsets)


def compare_at(ltcg_read, a, nxt, target, va, absolute_offsets=()):
    """Compare the LTCG image's function at a (nxt: where the next function starts, or None) with target bytes at CD2
    address va. Returns (exact, good_words, target_words)."""
    lw = words(ltcg_read(a, (nxt if nxt else a + len(target) + 64) - a))
    while lw and lw[-1] == 0:
        lw.pop()
    tw = words(target)
    if len(lw) > len(tw) and ends_function(tw):
        # the map gives no end for the last function of a section; words after a target that cannot fall through
        # (and has no branch past its end) are not part of it
        lw = lw[:len(tw)]
    mt, ml = masked(tw, va, absolute_offsets), masked(lw, a, absolute_offsets)
    good = sum(1 for x, y in zip(ml, mt) if x == y)
    return len(lw) == len(tw) and good == len(tw), good, len(tw)


def ends_function(ws):
    """True if the code ends in an unconditional b/blr/bctr and no branch inside it targets beyond its end."""
    if not ws or not (ws[-1] in (0x4E800020, 0x4E800420) or (ws[-1] >> 26 == 18 and not ws[-1] & 3)):
        return False
    for i, w in enumerate(ws):
        op = w >> 26
        if op == 16 and not w & 2:
            disp = w & 0xFFFC
            disp = disp - 0x10000 if disp & 0x8000 else disp
        elif op == 18 and not w & 3:
            disp = w & 0x03FFFFFC
            disp = disp - 0x04000000 if disp & 0x02000000 else disp
        else:
            continue
        tgt = 4 * i + disp
        if 4 * len(ws) <= tgt < 4 * len(ws) + 64:  # a branch just past the end: the function continues
            return False
    return True


def build_model(srcpath, plain_obj, funcs, read, consts, d, env, sizes=None, extra_flags=(), deps=(), optref=None,
                src=None, manifest=None):
    """build_ltcg with the escapes model_escapes finds: the plain build's exact functions name the first, a function
    exact only in the LTCG model names more, and the model is rebuilt until they stop growing (a global CD2 takes the
    address of stays escaped). An /OPT:REF model (optref, default OPT_REF) keeps funcs and takes the address of the
    functions function_escapes names (manifest: the one whose addresses guard its pairing, default
    config/matched_functions.json). A function may need the very escape that only it can name (cRayCast's
    FillInResults copies TORSO_MATERIAL, which nothing else in its file reads, a word at a time, as CD2 takes that
    global's address elsewhere): the escapes a nearly exact function names are tried, and kept when they make a
    function exact that pairs them all, and leave every other verdict as it was. Returns (build_ltcg's result,
    escapes)."""
    optref = OPT_REF if optref is None else optref
    fn_escapes = function_escapes(funcs, plain_obj, read, manifest) if optref else None

    def build(where, escapes):
        lt = build_ltcg(srcpath, plain_obj, consts, where, env, extra_flags, deps, escapes, funcs, fn_escapes, optref,
                        src)
        return lt, (lt[0], lt[1], os.path.join(where, 't.map'))
    escapes = model_escapes(funcs, plain_obj, read, sizes)
    while True:
        lt, image = build(d, escapes)
        more = escapes | model_escapes(funcs, plain_obj, read, sizes, image)
        if more != escapes:
            escapes = more
            continue
        near = model_escapes(funcs, plain_obj, read, sizes, image, near=True) - escapes
        if not near:
            return lt, escapes
        where = os.path.join(d, 'near')
        os.makedirs(where, exist_ok=True)
        _, trial = build(where, escapes | near)
        before, after = (exact_functions(funcs, plain_obj, read, i) for i in (image, trial))
        if not (before < after and near <= model_escapes(funcs, plain_obj, read, sizes, trial)):
            return lt, escapes
        escapes |= near


def exact_functions(funcs, plain_obj, read, image):
    """The addresses of the functions of funcs that are exact in image (model_escapes' triple)"""
    compiled = SymbolIndex(coff.functions(plain_obj), 0)
    out = set()
    for f in funcs:
        va, found = int(f['address'], 16), compiled.matching(f['symbol'])
        absolute = getattr(found[0][2], 'absolute', ()) if found else ()
        cmp = compare_ltcg(image[0], image[1], f['symbol'], read(va, f['size']), va, absolute)
        if cmp and cmp[0]:
            out.add(va)
    return out


def check_file(src, funcs, read, env, d, srcpath=None, out=print, manifest=None):
    """Build one source file under LTCG (srcpath: a modified copy, for the self-test) and compare its functions.
    manifest: the one dependencies() reads (default: config/matched_functions.json).
    Returns dict(results [(entry, plain_exact, ltcg_exact)], entries, problems, known, nref, escapes) or None on a build
    error; escapes: the data globals the model took the address of (build_model);
    entries/problems: the reference check of the functions exact only under LTCG."""
    os.makedirs(d, exist_ok=True)
    srcpath = srcpath or os.path.join(ROOT, src)
    if manifest is None:
        manifest = json.load(open(os.path.join(ROOT, 'config', 'matched_functions.json')))
    plain = os.path.join(d, 'plain.obj')
    r = buildcache.compile(plain_command(src, plain, srcpath), env)
    if r.returncode:
        out('%s: COMPILE ERROR\n%s' % (src, r.stdout + r.stderr))
        return None
    sizes = compile_sizes(src, d, env, srcpath)
    try:
        deps = dependencies(src, plain, d, env, manifest)
        consts = model_constants(read, funcs, deps, manifest)
        (ltcg_read, fs, nglobs), escapes = build_model(
            srcpath, plain, funcs, read, consts, d, env, sizes,
            extra_flags=['/I' + os.path.dirname(os.path.join(ROOT, src))] + file_flags(src), deps=deps, src=src,
            manifest=manifest)
        _store_file_escapes(_escapes_cache_key(src, plain, env, OPT_REF), funcs, manifest, read, escapes)
    except RuntimeError as e:
        out('%s: %s' % (src, e))
        return None
    compiled = coff.functions(plain)
    compiled_index = SymbolIndex(compiled, 0)
    names = StaticNames(d, plain, sizes)
    syms = names.symbols
    robj = names.plain_object()
    res = dict(results=[], entries=[], problems=[], known={}, nref=0, reached=[], escapes=sorted(escapes))
    for f in funcs:
        hit = compiled_index.matching(f['symbol'])
        if hit and f.get('matching', True):
            res['known'][relocs.known_key(src, hit[0][0], names)] = int(f['address'], 16)
    out('%s  (%d globals escaped, %d constants registered, %d matched callee(s) from %d file(s))'
        % (src, nglobs, len(consts), sum(len(taken) for _, taken in deps), len(deps)))
    fs_index, _ = _fs_view(fs)
    for f in funcs:
        va, size = int(f['address'], 16), f['size']
        target = read(va, size)
        found = compiled_index.matching(f['symbol'])
        plain_exact = bool(found) and coff.compare(found[0][1], target, found[0][2])[0]
        absolute = getattr(found[0][2], 'absolute', ()) if found else ()
        cmp = compare_ltcg(ltcg_read, fs, f['symbol'], target, va, absolute)
        if cmp is None:
            lt_exact, status = False, 'not found in LTCG image'
        else:
            lt_exact, good, n = cmp
            status = 'EXACT' if lt_exact else '%d/%d words' % (good, n)
        if lt_exact and f.get('ltcg') and f.get('matching', True):
            # exact only under LTCG: the plain gate cannot check its references, so check them here
            a = fs_index.matching(f['symbol'])[0][0]
            lw = words(ltcg_read(a, len(target)))
            e, pr = check_references(references(lw, a), references(words(target), va), syms, ltcg_read, read,
                                     src, f['symbol'], obj=names, origins=reference_origins(lw, a),
                                     bases=stub_bases(lw, a))
            res['entries'] += e
            res['problems'] += pr
            res['nref'] += 1
        res['results'].append((f, plain_exact, lt_exact))
        out('  %08X %4d bytes  plain %-5s  ltcg %-14s %s%s' % (va, size, 'EXACT' if plain_exact else 'diff', status,
            found[0][0][:70] if found else f['symbol'], '' if f.get('matching', True) else '   [work in progress]'))
    data_entries = plain_names(res['entries'], robj)
    n = len(data_entries)
    res['reached'], pr = relocs.check_all_data(data_entries, game_data_check(read), extents=False)
    res['entries'] += data_entries[n:]  # the pointers found in the data
    res['problems'] += pr
    return res


def plain_names(entries, plain_obj):
    """The references of the functions exact only under LTCG, with the plain object (whose names the link map uses)
    as the definer of the data they reach, for relocs.check_all_data"""
    return [(f, fn, sym, addr, kind, off, plain_obj) for f, fn, sym, addr, kind, off, _ in entries]


# ---- the whole-program model: every /GL game file in one /LTCG link
#
# CD2's LTCG saw the whole program at once. The per-file model (build_ltcg) sees one file, the stubs of everything else,
# and the matched callees of other files one level deep, so a verdict there can depend on which other functions happen
# to be matched. The whole-program model links every game source CD2 built with /GL into one image, each with its own
# escape array, one env.cpp with the constant registrations of every file's functions, and stubs only for the symbols
# no source defines; each function is then compared with CD2 as check_file compares it.

_WHOLE_SOURCES = None


def whole_sources():
    """The repository's game sources CD2 built with /GL (ltcg_built), outside the middleware, in a stable order"""
    global _WHOLE_SOURCES
    if _WHOLE_SOURCES is None:
        out = []
        for dirpath, _, files in os.walk(os.path.join(ROOT, 'src')):
            for n in files:
                src = os.path.relpath(os.path.join(dirpath, n), ROOT).replace(os.sep, '/')
                if src.endswith('.cpp') and not src.startswith(MIDDLEWARE_ROOT) and ltcg_built(src):
                    out.append(src)
        _WHOLE_SOURCES = sorted(out)
    return list(_WHOLE_SOURCES)


def whole_tag(src):
    """The base name of src's objects in the whole-program model, unique in the link (its map and PDB name objects by
    their base name)"""
    return re.sub(r'\W', '_', os.path.splitext(src)[0])


# a non-const global of arithmetic type, as cl decorates it (`3`: a global, `0`..`2`: a static member)
SCALAR_GLOBAL = re.compile(r'@@[0-3](?:[CDEFGHIJKMN]|_[JKN])A$')
SCALAR_LOADS = {32, 34, 40, 42, 48, 50}  # lwz lbz lhz lha lfs lfd


def unwritten_globals(plains, manifest, cd2_references):
    """{source: [qualified name]}: the initialized global scalars of the program that nothing in it writes or takes the
    address of, though a matched function loads them. c2 replaces such a global by its value in the whole program. CD2's
    code loads it, so CD2 has a writer our sources lack: cVehicleWeaponProfile's m_fRocketGunCarCrosshairHeight
    (0x8309AA88), which its HandleAttributes stores, is 0.25f in cAgencyTank::SetupTurret (0x82700238) otherwise. plains:
    {source: plain object}. The evidence is a matched function that loads the global in the plain build: an exact one's
    loads are CD2's, and one exact only under LTCG counts when CD2's code loads from its initialized data with the same
    instruction (cd2_references: manifest entry -> references() of CD2's code, from the game or as recorded)."""
    defined, loads, used = {}, collections.defaultdict(list), set()
    for src, plain in plains.items():
        o = relocs.Obj(plain)
        for s in o.symbols.values():
            if s.cls == 2 and s.sec > 0 and SCALAR_GLOBAL.search(s.name):
                sec = o.sections[s.sec - 1]
                if sec['ch'] & 0x80000000 and not sec['ch'] & 0x80:  # writable, and initialized
                    defined[s.name] = src
        for name, (sec, start, _) in o.functions().items():
            for off, t, sym, _ in o.relocations(name):
                if t == relocs.REFLO and SCALAR_GLOBAL.search(sym):
                    op = o.sections[sec - 1]['data'][start + off] >> 2
                    if op in SCALAR_LOADS:
                        loads[sym].append((src, name, op))
                    else:
                        used.add(sym)
        used.update(o.symbols[si].name for sec in o.sections for _, si, t in sec['relocs'] if t == relocs.ADDR32)
    index = manifest_index(manifest)  # its matched entries

    def evidence(entry, op):
        return not entry.get('ltcg') or any(o == op and CD2_DATA[1][0] <= a < CD2_DATA[1][1]
                                            for _, _, a, o in cd2_references(entry))
    out = collections.defaultdict(list)
    for sym in sorted(set(defined) & set(loads) - used):
        if any(f == src and evidence(e, op) for src, name, op in loads[sym] for f, e in index.naming(name)):
            out[defined[sym]].append(sym)
    return dict(out)


def writer_text(names, name):
    """The function, named name, that writes the scalars names (decorated) of the source it is appended to; the link
    keeps it as a root"""
    return '\n// a writer CD2 has and this program lacks (unwritten_globals)\nextern "C" void %s(int n)\n{\n%s}\n' % (
        name, ''.join('    %s = n%s;\n' % (qualified(n), ' != 0' if n.endswith('_NA') else '') for n in names))


def whole_object(src, d, env, escapes=None, ref=None):
    """src's objects for the whole-program model, in d: its plain object (the plain gate's command, so usually from the
    cache) and the /GL object of a copy with an escape array of its own name, as build_ltcg compiles it (escapes: the
    data globals whose address the model takes; None takes every one's). ref: None for the NOREF model, else the
    /OPT:REF model's dict(phantoms=plan_phantoms(), fn_escapes={source: function_escapes()}, manifest,
    plains={source: its plain object, if built already}, unwritten=unwritten_globals()): src's copy takes the address of its fn_escapes only and gets the phantoms the plan
    hosts in it, and a writer for its unwritten globals. The /GL object is cached, keyed by
    the copy's text, the flags and every file its compile opened. Returns (plain, /GL object, the /INCLUDE roots the
    copy needs: its phantoms, the fallback roots of the phantoms that cannot be written, its kept virtuals)."""
    tag = whole_tag(src)
    plain = (ref or {}).get('plains', {}).get(src) or whole_plains([src], env, d)[src]
    path = os.path.join(ROOT, src)
    fn_escapes = None if ref is None else set(ref['fn_escapes'].get(src, ()))
    globs = [g for g in data_symbols(plain) if escapes is None or g in escapes] + [
        q for q in function_symbols(plain) if fn_escapes is None or q in fn_escapes]
    text = escape_copy(open(path).read(), globs, 'g_verify_ltcg_escapes_' + tag)
    copy, obj = os.path.join(d, tag + '.cpp'), os.path.join(d, tag + '.obj')
    roots = []
    if ref is not None:
        own = os.path.join(d, 'ph_' + tag)
        os.makedirs(own, exist_ok=True)
        cl_cmd = ([os.path.join(BIN, 'cl.exe')] + FLAGS + ['/I' + os.path.dirname(path)] + file_flags(src) +
                  ['/Dprivate=public', '/Dprotected=public'])
        extra, proots, fallback = phantom_text(ref['phantoms'].get(src, {}), '_%s_' % tag, path, cl_cmd,
                                               os.path.join(own, 'phantoms.cpp'), env, instance_globals(plain))
        text += extra
        names = [n for n, _, _ in coff.functions(plain)]
        names_index = SymbolIndex(names)
        virt = set(virtual_functions(plain))
        roots = proots + [publicized(n) for n in fallback]
        if ref.get('unwritten', {}).get(src):
            writer = 'VerifyLtcgWriter_' + tag
            text += writer_text(ref['unwritten'][src], writer)
            roots.append(writer)
        for f in ref['manifest']['files'].get(src, []):
            hit = names_index.matching(f['symbol'])
            n = hit[0] if hit else None
            if n in virt and not n.startswith('??1'):
                roots.append(publicized(n))  # a vtable takes its address in CD2
    flags = (FLAGS + ['/I' + os.path.dirname(path)] + file_flags(src) +
             ['/GL', '/Dprivate=public', '/Dprotected=public'])
    cached = None
    if buildcache.cacheable(path):
        cached = buildcache.entry('whole', buildcache.digest(dict(
            buildcache.common(env, os.path.dirname(path)), flags=flags, source=path,
            model=buildcache.sha(text.encode('utf-8', 'surrogateescape')))))
    with buildcache.building(cached) if cached else contextlib.nullcontext():
        if cached:
            if buildcache.lookup(cached) is not None and buildcache.restore(cached, {'.obj': obj}):
                buildcache.count('whole_hits')
                return plain, obj, roots
            buildcache.count('whole_misses')
        open(copy, 'w').write(text)  # only for the compile: a cache hit needs no copy
        r = buildcache.run_tool([os.path.join(BIN, 'cl.exe')] + flags + ['/showIncludes', '/Fo' + obj, copy], env=env)
        included, stdout = buildcache.split_includes(r.stdout)
        if r.returncode:
            raise RuntimeError('%s: compile error in the whole-program model\n%s' % (src, stdout + r.stderr))
        if cached:
            buildcache.store(cached, {'.obj': obj}, dict(deps=buildcache.deps_of(included), source=src))
    return plain, obj, roots


# what a model's link writes, part of its cache key: the PE itself (/XEX:NO: no XEX, which nothing reads), and for
# the whole-program model no debug information (nothing reads it; its objects are compiled without /Z7)
LINK_OUTPUT = 'pe'
WHOLE_LINK_OUTPUT = 'pe, no debug information'
LINK_ATTEMPTS = 8  # links until every stub is needed and every need is met: a library's object brings needs of its own


def build_whole(sources, consts, d, env, inline=None, escapes=None, optref=None, ref=None):
    """Build the whole-program model in d: every source's objects (whole_object), one env.cpp (env_source) with the
    constant registrations consts, and stubs for the symbols no source defines, linked with /LTCG as one program.
    inline: the inlining-threshold option (default inline_option(); '' leaves c2's own, for the self-test). escapes:
    the data globals whose address the model takes (whole_escapes; None takes every one's). optref (default OPT_REF):
    link /OPT:REF, with ref (whole_object's) and its roots.
    Returns (read function for the image, sorted [(address, symbol, object)] of its functions, {source: plain object},
    {'compile': seconds, 'link': seconds}). Raises RuntimeError on a compile error, and when two sources define the same
    symbol: that is an ownership error (AGENTS.md rule 5), never something to force through the link."""
    os.makedirs(d, exist_ok=True)
    t0 = time.time()
    optref = OPT_REF if optref is None else optref
    with concurrent.futures.ThreadPoolExecutor(max_workers=WORKERS) as pool:
        made = dict(zip(sources, pool.map(lambda s: whole_object(s, d, env, escapes, ref if optref else None), sources)))
    built = {s: (p, o) for s, (p, o, _) in made.items()}
    tables = next((a for _, _, kind, a in consts if kind == 'tables'), None)
    tables = tables and (tables, table_bytes([p for p, _ in built.values()]))
    texts = {'env': env_source('the whole program', consts, probe=optref, tables=tables),
             'high': high_source(consts, tables) if tables else None}
    envobjs = {}
    for name, text in texts.items():
        if text:
            envsrc, envobjs[name] = os.path.join(d, name + '.cpp'), os.path.join(d, name + '.obj')
            open(envsrc, 'w').write(text)
            r = buildcache.run_tool([os.path.join(BIN, 'cl.exe')] + FLAGS + ['/GL', '/Fo' + envobjs[name], envsrc], env=env)
            if r.returncode:
                raise RuntimeError('%s.cpp: compile error\n%s' % (name, r.stdout + r.stderr))
    high = {struct.pack('>f', c[1]) for c in consts if tables and c[2] == 'laid' and c[3] > tables[0]}
    first = [s for s in sources if high & own_floats(built[s][0])]  # linked before high.obj (LINK_ORDER)
    t1 = time.time()
    roots = (sorted({n for _, _, rs in made.values() for n in rs}) + list(WHOLE_ENV_ROOTS if tables else ENV_ROOTS) +
             list(PROBE_ROOTS) if optref else [])
    defined = set().union(*(defined_symbols(p) for p, _ in built.values()))
    names = set().union(*(undefined_symbols(p) for p, _ in built.values())) - defined
    refs = set().union(*(set(virtual_functions(p)) | set(script_methods(p)) for p, _ in built.values()))
    # the phantoms' callees, but for those whose phantom could not be written (a root takes its place)
    called = {publicized(n) for counts in ref['phantoms'].values() for n in counts} - set(roots) if ref else set()
    refs |= {n for p, _ in built.values() for n in varied_argument_functions(p) if publicized(n) not in called}
    refs = sorted(refs)
    if optref:  # a destructor is kept by its phantom (a stub's reference would cancel its bonus)
        refs = [x for x in refs if not x.startswith('??1')]
    outputs = {ext: os.path.join(d, 't' + ext) for ext in ('.pe', '.map')}
    target = CD2_INLT_REF if optref and inline is None else None  # the probe corrects only our own
    if inline is None:
        inline = inline_option([p for p, _ in built.values()], CD2_INLT_REF if optref else None)
    # the link is cached, keyed by everything it reads: its objects (each cached by its own inputs), env.cpp, the stub
    # names and the options
    cached = None
    if buildcache.enabled():
        cached = buildcache.entry('whole', buildcache.digest(dict(
            buildcache.common(env, os.path.join(ROOT, 'src')), inline=inline, stubs=sorted(names), refs=refs,
            env_model=[t and buildcache.sha(t.encode()) for t in texts.values()], link_order=LINK_ORDER, link=WHOLE_LINK_OUTPUT, libraries=library_key(),
            objects=[[os.path.basename(o), buildcache.file_sha(o)] for _, o in built.values()], first=first,
            **(dict(roots=roots) if optref else {}))))
    # the gate, its self-test and `facts.py verify` link the same program at once: one links, the others reuse it
    with buildcache.building(cached) if cached else contextlib.nullcontext():
        if cached:
            if buildcache.lookup(cached) is not None and buildcache.restore(cached, {'.pe': outputs['.pe'], '.map': outputs['.map']}):
                buildcache.count('whole_hits')
                return (image_reader(outputs['.pe']), map_functions(outputs['.map']), {s: p for s, (p, _) in built.items()},
                        dict(compile=round(t1 - t0, 1), link=0.0, inline=inline or 'c2 default'))
            buildcache.count('whole_misses')
        return _link_whole(d, env, built, first, envobjs, names, refs, roots, inline, target, optref, outputs, cached,
                           t0, t1)


def link_line(built, first, envobjs, stubs):
    """The whole-program model's objects in link order (LINK_ORDER). first: the sources before high.obj"""
    return ([built[s][1] for s in first] + ([envobjs['high']] if 'high' in envobjs else []) +
            [o for s, (_, o) in built.items() if s not in first] + [envobjs['env']] + ([stubs] if stubs else []))


def _link_whole(d, env, built, first, envobjs, names, refs, roots, inline, target, optref, outputs, cached, t0, t1):
    """build_whole's link, when its result is not in the cache. first: the sources to link before high.obj"""
    libraries = library_objects(env)
    names = set(names) - library_symbols()
    passes = 0
    while True:
        for attempt in range(LINK_ATTEMPTS):
            for stale in outputs.values():
                if os.path.exists(stale):
                    os.remove(stale)
            stubs = write_stubs(names, os.path.join(d, 'stubs.obj'), refs)
            args = ['/nologo', '/LTCG', '/NODEFAULTLIB', '/FORCE:UNRESOLVED', '/ENTRY:VerifyLtcgStub',
                    '/OPT:REF' if optref else '/OPT:NOREF', '/OPT:NOICF', '/MAP:' + outputs['.map'],
                    '/INCREMENTAL:NO', '/XEX:NO'] + ([inline] if inline else []) + [
                    '/OUT:' + outputs['.pe']] + link_line(built, first, envobjs, stubs) + libraries
            args += ['/INCLUDE:%s' % n for n in roots]
            rsp = os.path.join(d, 'link.rsp')
            open(rsp, 'w').write('\n'.join('"%s"' % a for a in args) + '\n')  # 491 objects overrun a command line
            r = buildcache.run_tool([os.path.join(BIN, 'link.exe'), '@' + rsp], big=True, env=env)
            clash = sorted(set(m for m in re.findall(
                r'^\s*(\S+\.obj) : error LNK2005: (.*?) already defined in (\S+\.obj)', r.stdout, re.M)
                if m[0] != 'stubs.obj'))
            if clash:
                raise RuntimeError('whole-program link: %d symbol(s) defined by two sources\n%s' % (
                    len(clash), '\n'.join('  %s and %s: %s' % (a, c, s[:160]) for a, s, c in clash[:40])))
            dup = set(re.findall(r'stubs\.obj : error LNK2005: .*?\((\S+)\) already defined', r.stdout))
            unres = unresolved_symbols(r.stdout)
            if not dup and not unres:
                break
            # a root nothing defines (a phantom's fallback no copy has): dropped, never stubbed
            bad = unres & set(roots)
            roots = [x for x in roots if x not in bad]
            if not bad and names == (names - dup) | unres:
                break  # another attempt would link the same
            names = (names - dup) | (unres - bad)
        if not os.path.exists(outputs['.pe']):
            raise RuntimeError('whole-program link failed\n%s' % r.stdout[-3000:])
        if target is None:
            break
        # the probe gives the threshold c2 used; a bracket other than the estimated one is corrected by linking again
        passed = int(inline[len('/d2:-inlT'):])
        got = probe_threshold(image_reader(outputs['.pe']), outputs['.map'], passed)
        if got == target:
            break
        passes += 1
        if passes > 2:
            raise RuntimeError('whole-program link: the threshold probe still reads %d, not %d' % (got, target))
        inline = '/d2:-inlT%d' % (passed + target - got)
    if cached:
        buildcache.store(cached, {'.pe': outputs['.pe'], '.map': outputs['.map']}, dict(deps=[], source='whole program'))
    return (image_reader(outputs['.pe']), map_functions(outputs['.map']), {s: p for s, (p, _) in built.items()},
            dict(compile=round(t1 - t0, 1), link=round(time.time() - t1, 1), inline=inline or 'c2 default'))


def game_judge(read):
    """check_whole's judge from CD2's bytes"""
    def judge(f, ltcg_read, a, nxt, absolute):
        va = int(f['address'], 16)
        exact, good, n = compare_at(ltcg_read, a, nxt, read(va, f['size']), va, absolute)
        return exact, '%d/%d words' % (good, n)
    return judge


def game_references(read):
    """check_whole's cd2_references from CD2's bytes"""
    return lambda f: references(words(read(int(f['address'], 16), f['size'])), int(f['address'], 16))


def whole_constants(read, manifest):
    """The constant registrations of the whole-program model: those of every source's matched functions, and with kind
    'tables' the CD2 address of our sources' constant tables, when a function's code depends on it (table_address).
    Work in progress has no say: the model has one place for all the tables, where CD2 has several, and
    cNetworkLODSubManager::Update (0x823C2270, not exact) needs its table at 0x820E5CF4 with 0.025f behind it, which
    took the tables from where cDeityRay::InitShaders and cDepthOfField's constructor have them. Its own per-file model
    still reads it."""
    funcs = [f for s in whole_sources() for f in manifest['files'].get(s, []) if f.get('matching', True)]
    consts = direct_constants(read, funcs)
    tables = table_address(read, funcs, consts)
    return consts + ([(0, 0.0, 'tables', tables)] if tables else [])


def file_escapes(src, funcs, read, env, d, manifest=None, optref=None):
    """The escapes of src's per-file model, as check_file builds it (build_model; optref: the /OPT:REF model, default
    OPT_REF). A file whose functions are all exact in the plain build names them without an LTCG build."""
    if manifest is None:
        manifest = json.load(open(os.path.join(ROOT, 'config', 'matched_functions.json')))
    optref = OPT_REF if optref is None else optref
    os.makedirs(d, exist_ok=True)
    plain = os.path.join(d, 'plain.obj')
    r = buildcache.compile(plain_command(src, plain), env)
    if r.returncode:
        raise RuntimeError('%s: compile error\n%s' % (src, r.stdout + r.stderr))
    key = _escapes_cache_key(src, plain, env, optref)
    cached = _file_escapes_cached(key, funcs, manifest, read)
    if cached is not None:
        return cached
    sizes = compile_sizes(src, d, env)
    compiled = coff.functions(plain)
    compiled_index = SymbolIndex(compiled, 0)

    def plain_exact(f):
        found = compiled_index.matching(f['symbol'])
        return bool(found) and coff.compare(found[0][1], read(int(f['address'], 16), f['size']), found[0][2])[0]
    if all(plain_exact(f) for f in funcs):
        out = model_escapes(funcs, plain, read, sizes)
        _store_file_escapes(key, funcs, manifest, read, out)
        return out
    deps = dependencies(src, plain, d, env, manifest)
    out = build_model(os.path.join(ROOT, src), plain, funcs, read, model_constants(read, funcs, deps, manifest), d, env,
                      sizes,
                      extra_flags=['/I' + os.path.dirname(os.path.join(ROOT, src))] + file_flags(src), deps=deps,
                      optref=optref, src=src, manifest=manifest)[1]
    _store_file_escapes(key, funcs, manifest, read, out)
    return out


def whole_escapes(read, env, manifest, d, optref=None):
    """The whole-program model's escapes: those of every source's per-file model (file_escapes). An escape array takes
    a global's address for the whole program, so one file's evidence holds for all."""
    srcs = [s for s in whole_sources() if manifest['files'].get(s)]
    with concurrent.futures.ThreadPoolExecutor(max_workers=WORKERS) as pool:
        found = pool.map(lambda s: file_escapes(s, manifest['files'][s], read, env, os.path.join(d, 'escapes_' + whole_tag(s)),
                                                manifest, optref), srcs)
        return set().union(*found)


def whole_function_escapes(read, env, manifest, d):
    """{source: the functions its /OPT:REF model takes the address of (function_escapes)}, for the sources with
    manifest entries (another source's model takes none's)"""
    plains = whole_plains([s for s in whole_sources() if manifest['files'].get(s)], env, d)
    with concurrent.futures.ThreadPoolExecutor(max_workers=WORKERS) as pool:
        return dict(zip(plains, pool.map(lambda s: function_escapes(manifest['files'][s], plains[s], read, manifest),
                                         plains)))


def whole_plains(sources, env, d):
    """{source: its plain object, built in d}"""
    os.makedirs(d, exist_ok=True)

    def one(src):
        plain = os.path.join(d, whole_tag(src) + '_plain.obj')
        r = buildcache.compile(plain_command(src, plain), env)
        if r.returncode:
            raise RuntimeError('%s: compile error\n%s' % (src, r.stdout + r.stderr))
        return plain
    with concurrent.futures.ThreadPoolExecutor(max_workers=WORKERS) as pool:
        return dict(zip(sources, pool.map(one, sources)))


def whole_discarded(manifest, sources, fs, plains):
    """[(source, decorated name)]: the manifest functions the whole-program model keeps by phantoms (not the virtuals
    it roots) that its image fs lacks"""
    fs_index = SymbolIndex(fs, 1)
    out = []
    for src in sources:
        compiled = list(coff.functions(plains[src]))
        names = SymbolIndex(compiled, 0)
        virt = set(virtual_functions(plains[src]))
        for f in manifest['files'].get(src, []):
            hit = names.matching(f['symbol'])
            n = hit[0][0] if hit else None
            if n is None or (n in virt and not n.startswith('??1')):
                continue
            if not fs_index.matching(f['symbol']):
                out.append((src, n))
    return out


def check_whole(env, d, manifest, consts, judge, cd2_references, inline=None, escapes=None, optref=None, fn_escapes=None):
    """Build the whole-program model and judge every manifest function of its sources: judge(entry, read function for
    our image, our address, the next function's address or None, absolute offsets) -> (exact, words). cd2_references:
    entry -> references() of CD2's code (unwritten_globals). escapes: the data globals whose address the model takes
    (whole_escapes; None takes every one's). optref (default OPT_REF): the /OPT:REF model, with the reference plan in
    use (current_reference_plan) and fn_escapes ({source: the functions its copy takes the address of},
    whole_function_escapes). Returns dict(rows [dict(source, address, size, symbol, tracked,
    ltcg_only, whole, words, object)], times, sources, constants)."""
    sources = whole_sources()
    optref = OPT_REF if optref is None else optref
    ref = dict(phantoms=plan_phantoms(current_reference_plan()), fn_escapes=fn_escapes or {}, manifest=manifest)
    if optref:
        ref['plains'] = whole_plains(sources, env, d)
        ref['unwritten'] = unwritten_globals(ref['plains'], manifest, cd2_references)
    ltcg_read, fs, plains, times = build_whole(sources, consts, d, env, inline, escapes, optref, ref)
    lost = whole_discarded(manifest, sources, fs, plains) if optref else []
    # a kept function a link discards gets a phantom, and the model is linked again until none is, as build_ltcg does:
    # CD2 keeps it out of line, so CD2's program referenced it more than the model's (cLOD4Environment's ~cVectorip:
    # one call in CD2 and in the program, which the once-referenced bonus expands)
    phantoms, forced = {s: dict(p) for s, p in ref['phantoms'].items()}, set()
    while set(lost) - forced:
        forced |= set(lost)
        for src, name in lost:
            phantoms.setdefault(src, {})[name] = 1
        ltcg_read, fs, plains, again = build_whole(sources, consts, d, env, inline, escapes, optref,
                                                   dict(ref, phantoms=phantoms))
        times = dict(again, compile=times['compile'] + again['compile'], link=times['link'] + again['link'])
        lost = whole_discarded(manifest, sources, fs, plains)
    starts = sorted({a for a, _, _ in fs})
    fs_index = SymbolIndex(fs, 1)
    rows = []
    for src in sources:
        own = (whole_tag(src) + '.obj').lower()
        compiled = list(coff.functions(plains[src]))
        compiled_index = SymbolIndex(compiled, 0)
        for f in manifest['files'].get(src, []):
            found = compiled_index.matching(f['symbol'])
            absolute = getattr(found[0][2], 'absolute', ()) if found else ()
            # a COMDAT appears once, under the object whose copy the linker kept: the file's own copy first
            hits = fs_index.matching(f['symbol'])
            own_hits = [h for h in hits if h[2].lower() == own]
            if own_hits:
                hits = own_hits
            row = dict(source=src, address=f['address'], size=f['size'], symbol=f['symbol'],
                       tracked=f.get('matching', True), ltcg_only=bool(f.get('ltcg')))
            if hits:
                a, _, obj = hits[0]
                k = bisect.bisect_right(starts, a)
                exact, words_ = judge(f, ltcg_read, a, starts[k] if k < len(starts) else None, absolute)
                row.update(whole=exact, words=words_, object=obj)
            else:
                row.update(whole=False, words='not in image', object=None)
            rows.append(row)
    return dict(rows=rows, times=times, sources=len(sources), constants=len(consts))


def whole_main(read, env, manifest, keep=None, report=None):
    """`verify_ltcg.py <exe> --whole`: every matched function must be exact in the whole-program model too (the
    per-file gate checks their references and data). Writes the rows as JSON to report (default
    build/cd2/whole_ltcg.json). Returns the exit status."""
    work = keep or work_dir('whole_')
    try:
        stale = stale_reference_plan(read, env, manifest, os.path.join(work, 'plan')) if OPT_REF else []
        res = check_whole(env, work, manifest, whole_constants(read, manifest), game_judge(read), game_references(read),
                          escapes=whole_escapes(read, env, manifest, work),
                          fn_escapes=whole_function_escapes(read, env, manifest, os.path.join(work, 'fnesc')))
    except RuntimeError as e:
        print(str(e))
        return 1
    finally:
        if not keep:
            shutil.rmtree(work, ignore_errors=True)
    rows = res['rows']
    tracked = [r for r in rows if r['tracked']]
    flips = [r for r in tracked if not r['whole']]
    newly = [r for r in rows if not r['tracked'] and r['whole']]
    print('whole-program model: %d sources, %d constants registered, %s; compile %.0f s, link %.0f s'
          % (res['sources'], res['constants'], res['times']['inline'], res['times']['compile'], res['times']['link']))
    for r in flips:
        print('  FLIP   %s  %-12s %s  %s%s' % (r['address'], r['words'], r['source'], r['symbol'][:70],
                                              '  [ltcg]' if r['ltcg_only'] else ''))
    for r in newly:
        print('  NEW    %s  %s  %s   [work in progress, exact here]' % (r['address'], r['source'], r['symbol'][:70]))
    print('%d functions: %d of %d matched functions exact in the whole-program model (%d not: %d exact only under '
          'LTCG); %d work-in-progress function(s) exact here' % (
              len(rows), len(tracked) - len(flips), len(tracked), len(flips),
              sum(1 for r in flips if r['ltcg_only']), len(newly)))
    report = report or os.path.join(ROOT, 'build', 'cd2', 'whole_ltcg.json')
    os.makedirs(os.path.dirname(report), exist_ok=True)
    with open(report, 'w') as fh:
        json.dump(res, fh)
    print('report: %s' % report)
    if stale:
        print('whole-program link: the reference plan recorded in config/target_facts.json is not the game\'s (%d '
              'callee(s) differ): run `py -I tools/cd2.py facts record`' % len(stale))
        for line in stale[:20]:
            print('  ' + line)
    return 1 if flips or stale else 0


def stale_reference_plan(read, env, manifest, d):
    """How the reference plan in use differs from the one reference_plan() finds from the game now: a line per callee
    (empty when they agree). The plan changes when a function is matched, a call is paired or the program's own
    references change; `facts record` records the new one."""
    fresh, used = reference_plan(read, env, manifest, d), current_reference_plan()
    out = []
    for k in sorted(set(fresh) | set(used)):
        a, b = used.get(k), fresh.get(k)
        if a != b and (a is None or b is None or list(a) != list(b)):
            out.append('%s: recorded %s, game %s' % (k[:100], a[:2] if a else 'none', b[:2] if b else 'none'))
    return out


def whole_self_test(read, env, manifest):
    """The whole-program gate can fail: with c2's own inlining threshold the model is a program of a smaller size
    bracket than CD2's, and Vehicle::cVehicle::CreateDynamicObstacle (0x826CE520), where CD2 calls the cStringc
    constructor out of line (speed value 95), expands it; with the threshold inline_option() gives (88), it is exact.
    (AI::cObjectInstigatorEvent's deleting destructor, 0x823EC3A0, was the case until the reference plan gave its
    destructor CD2's one reference: the once-referenced bonus now expands it at both thresholds;
    cCharacterEntityIF::AddEquipment, 0x823EC070, before that, until varied_argument_prefixes escaped the by-name
    cCharacterInterface::AddEquipment it expands.)"""
    work = work_dir('whole_selftest_')
    consts = whole_constants(read, manifest)
    escapes = whole_escapes(read, env, manifest, work)
    fn_escapes = whole_function_escapes(read, env, manifest, os.path.join(work, 'fnesc'))
    ok = True
    for what, inline, want in (('the CD2 inlining threshold', None, True), ("c2's own inlining threshold", '', False)):
        res = check_whole(env, os.path.join(work, 'default' if inline == '' else 'pinned'), manifest, consts,
                          game_judge(read), game_references(read), inline, escapes, fn_escapes=fn_escapes)
        exact = any(r['whole'] for r in res['rows'] if r['address'] == '0x826CE520')
        good = exact == want
        ok &= good
        print('self-test %-30s %s' % (what, ('accepted' if want else 'caught') if good else
                                      ('WRONGLY REJECTED' if want else 'NOT CAUGHT')))
    shutil.rmtree(work, ignore_errors=True)
    return ok


def self_test(read, env):
    """Plant changes in a function that is exact only under LTCG; its bytes stay exact, each change must be caught."""
    src = 'src/VFX/cAmbientVFXSpawner.cpp'
    manifest = json.load(open(os.path.join(ROOT, 'config', 'matched_functions.json')))
    funcs = manifest['files'][src]
    text = open(os.path.join(ROOT, src), newline='').read()
    anchor = text.index('void cAmbientVFXSpawner::CalcRandInitSpawnTime()')
    # RetGameTime() is inline: g_bUseStoredTime ? g_nStoredTime : GetTickCount(). The plants spell it out with another
    # function or global of the same type, so the code stays the same and only a reference changes.
    other = ('namespace RWS { namespace Time { unsigned int VerifyLtcgOtherTime(); extern unsigned int g_nVerifyLtcgOther; } }\n')
    cases = [('a different float constant', '(unsigned int)(f * -1000.0f)', '(unsigned int)(f * -2000.0f)', ''),
             ('a call to the wrong function', 'RWS::Time::RetGameTime()',
              '(RWS::Time::g_bUseStoredTime ? RWS::Time::g_nStoredTime : RWS::Time::VerifyLtcgOtherTime())', other),
             ('a read of the wrong global', 'RWS::Time::RetGameTime()',
              '(RWS::Time::g_bUseStoredTime ? RWS::Time::g_nVerifyLtcgOther : GetTickCount())', other)]
    aliases = relocs.load_aliases(os.path.join(ROOT, 'config', 'symbol_aliases.txt'))
    ok = True
    # LIBRARY_CALLERS' sites are CD2's
    counts = cd2_branch_counts(read)
    wrong = ['%08X: %d sites, not %d' % (a, counts.get(a, 0), sites) for a, sites, _, _ in LIBRARY_CALLERS
             if counts.get(a, 0) != sites]
    ok &= not wrong
    print('self-test %-30s %s' % ("the libraries' call sites", 'ok' if not wrong else 'WRONG (%s)' % '; '.join(wrong)))
    work = work_dir('ltcg_selftest_')
    for what, old, new, decl in cases:
        i = text.index(old, anchor)
        mod = decl + text[:i] + new + text[i + len(old):]
        path = os.path.join(work, 'case.cpp')
        open(path, 'w', newline='').write(mod)
        res = check_file(src, funcs, read, env, os.path.join(work, 'build'), srcpath=path, out=lambda m: None)
        exact = res and any(lt for f, _, lt in res['results'] if 'CalcRandInitSpawnTime' in f['symbol'])
        problems = (res['problems'] + relocs.check_consistency(res['entries'], read, aliases, res['known'])) if res else []
        caught = bool(exact) and bool(problems)
        ok &= caught
        print('self-test %-30s %s' % (what, 'caught' if caught else ('NOT CAUGHT' if exact else 'NOT A VALID PLANT (bytes differ)')))
    res = check_file(src, funcs, read, env, os.path.join(work, 'clean'), out=lambda m: None)
    clean = res is not None and not res['problems'] and not relocs.check_consistency(res['entries'], read, aliases, res['known'])
    print('self-test %-30s %s' % ('the unmodified file', 'accepted' if clean else 'WRONGLY REJECTED'))
    # static data: the link map lists none, so StaticNames names it from the link's PDB. cAiPlayer's LTCG-only
    # fPhysicsSimulationTick and nPART_PERCENT_WEIGHT initializers both read the object's own g_GlobalConstants; a
    # shadowing copy of cRagdollProfile.h (found first, beside the copied source) makes nPART read another static of
    # the same type. The code stays the same, and CD2's one address then has two names in the file.
    src2 = 'src/AI/cAiPlayer.cpp'
    funcs2 = manifest['files'][src2]
    hdr = open(os.path.join(ROOT, 'include', 'CHARACTER', 'cRagdollProfile.h'), newline='').read()
    old2, decl2 = 'Fun_Runtime::g_GlobalConstants.CONST_FLOAT_1 / 12.0f', 'static const float nPART_PERCENT_WEIGHT'
    planted = os.path.join(work, 'static')
    os.makedirs(os.path.join(planted, 'CHARACTER'))
    open(os.path.join(planted, 'CHARACTER', 'cRagdollProfile.h'), 'w', newline='').write(
        hdr.replace(old2, 'g_VerifyLtcgOtherConstants.CONST_FLOAT_1 / 12.0f').replace(
            decl2, 'static Fun_Runtime::tGlobalConstants g_VerifyLtcgOtherConstants;\n' + decl2))
    copy2 = os.path.join(planted, os.path.basename(src2))
    shutil.copy(os.path.join(ROOT, src2), copy2)
    # data: the same initializer reads the file's own g_GlobalConstants copy, initialized data; a shadowing copy of
    # fun_runtime/class.h changes one of its values (the constructor keeps the members opaque, so the code stays)
    cls = open(os.path.join(ROOT, 'include', 'fun_runtime', 'class.h'), newline='').read()
    data_dir = os.path.join(work, 'data')
    os.makedirs(os.path.join(data_dir, 'fun_runtime'))
    open(os.path.join(data_dir, 'fun_runtime', 'class.h'), 'w', newline='').write(
        cls.replace('CONST_FLOAT_0d25(0.25f)', 'CONST_FLOAT_0d25(0.5f)'))
    copy3 = os.path.join(data_dir, os.path.basename(src2))
    shutil.copy(os.path.join(ROOT, src2), copy3)
    clean_problems = None
    for what, path, planted_case in (('the unmodified static readers', None, False), ('a read of the wrong static', copy2, True),
                                     ('a changed initial value', copy3, True)):
        res = check_file(src2, funcs2, read, env, os.path.join(work, 'static_%d' % len(what)), srcpath=path,
                         out=lambda m: None)
        exact = bool(res) and any(lt for f, _, lt in res['results'] if 'nPART_PERCENT_WEIGHT' in f['symbol'])
        problems = (res['problems'] + relocs.check_consistency(res['entries'], read, aliases, res['known'])) if res else []
        if clean_problems is None:
            clean_problems = set(problems)
            good = exact and not problems
        else:  # a plant must add a problem to the unmodified file's
            good = exact and bool(set(problems) - clean_problems)
        ok &= good
        print('self-test %-30s %s' % (what, ('caught' if planted_case else 'accepted') if good else
                                      'NOT A VALID PLANT (bytes differ)' if not exact else
                                      'NOT CAUGHT' if planted_case else 'WRONGLY REJECTED'))
    if 'CONST_FLOAT_0d25(0.25f)' not in cls:
        print('self-test %-30s cannot plant it in fun_runtime/class.h (update the self-test)' % 'a changed initial value')
        ok = False
    # dependencies(): ShowRopeSegments is exact only when LTCG sees GDb::ConsoleOutput's body, so it must match while
    # ConsoleOutput is a matched function and must not once ConsoleOutput is work in progress (then it is a stub)
    rope, callee = 'src/VFX/cRopes.cpp', 'src/GDb/ConsoleOutput.cpp'
    unproven = dict(manifest, files=dict(manifest['files'], **{callee: [dict(f, matching=False)
                                                                        for f in manifest['files'][callee]]}))
    for what, man, want in (('a matched callee is seen', manifest, True), ('an unmatched callee is a stub', unproven, False)):
        res = check_file(rope, manifest['files'][rope], read, env, os.path.join(work, 'dep_%d' % want), out=lambda m: None,
                         manifest=man)
        exact = bool(res) and any(lt for f, _, lt in res['results'] if 'ShowRopeSegments' in f['symbol'])
        ok &= exact == want
        print('self-test %-30s %s' % (what, 'ok' if exact == want else 'WRONG (ShowRopeSegments %s)'
                                      % ('exact' if exact else 'differs')))
    ok &= cache_self_test(read, env, manifest, os.path.join(work, 'cache'))
    shutil.rmtree(work, ignore_errors=True)
    return ok and clean


def verdicts(res):
    """What the gate concludes from a check_file result, without our image's own addresses (which move with the length
    of the build folder's name, so that two fresh builds differ there too)"""
    if res is None:
        return None
    return ([(f['address'], plain, lt) for f, plain, lt in res['results']], sorted(res['problems']),
            sorted(e[:6] for e in res['entries']), sorted((repr(k), v) for k, v in res['known'].items()),
            sorted((f, sym, addr, d['size']) for f, sym, addr, _, d in res['reached']))


def cache_self_test(read, env, manifest, work):
    """The LTCG cache (build_ltcg): a model built once is reused, a reused model gives the gate the same verdicts as a
    fresh build, a fresh build where a reused model's files were put (hard links to the cache's) leaves the cache's
    entries as they were, and a changed header the model's compile read is not reused. A check builds its model once
    per round of escapes (build_model), so each run is counted by its builds."""
    src = 'src/VFX/cAmbientVFXSpawner.cpp'
    saved = buildcache.CACHE, os.environ.pop('CD2_NO_CACHE', None)
    buildcache.CACHE = os.path.join(work, 'store')

    def run(n):
        return verdicts(check_file(src, manifest['files'][src], read, env, os.path.join(work, 'build_%d' % n),
                                   out=lambda m: None))

    def entries():
        """{path: SHA-256} of the files of the self-test's cache"""
        return {os.path.join(dp, f): buildcache.file_sha(os.path.join(dp, f))
                for dp, _, fs in os.walk(buildcache.CACHE) for f in fs if not f.endswith('.json')}

    def counts():
        return buildcache.stats['ltcg_misses'], buildcache.stats['ltcg_hits']
    try:
        m0, h0 = counts()
        first = run(1)
        m1, h1 = counts()
        second = run(2)
        m2, h2 = counts()
        built = m1 - m0  # the first run's builds, each a miss
        reused = built >= 1 and h1 == h0 and m2 == m1 and h2 - h1 == built
        before = entries()
        os.environ['CD2_NO_CACHE'] = '1'
        fresh = run(2)  # over the second run's files, which are the cache's: every tool must replace, not write into, them
        del os.environ['CD2_NO_CACHE']
        whole = bool(before) and entries() == before
        same = first is not None and first == second == fresh
        m3, _ = counts()
        real = buildcache.file_sha  # a header the model's compile read now hashes differently
        buildcache.file_sha = lambda p: 'changed' if p.lower().endswith('cambientvfxspawner.h') else real(p)
        try:
            run(4)
        finally:
            buildcache.file_sha = real
        missed = counts()[0] - m3 == built
    finally:
        buildcache.CACHE = saved[0]
        if saved[1] is not None:
            os.environ['CD2_NO_CACHE'] = saved[1]
    for what, good, word in (('LTCG cache reuses a model', reused, 'accepted'),
                             ('reused model, same verdicts', same, 'accepted'),
                             ('cache entries stay whole', whole, 'accepted'),
                             ('LTCG cache misses a header', missed, 'caught')):
        print('self-test %-30s %s' % (what, word if good else 'WRONGLY REJECTED' if word == 'accepted' else 'NOT CAUGHT'))
    return reused and same and whole and missed


def main():
    args = sys.argv[1:]
    keep = None
    if '--keep' in args:
        i = args.index('--keep')
        keep = args[i + 1]
        del args[i:i + 2]
    test = '--self-test' in args
    whole = '--whole' in args
    args = [x for x in args if x not in ('--self-test', '--whole')]
    if not args:
        print(__doc__)
        sys.exit(2)
    check_toolchain()
    only = args[1] if len(args) > 1 else ''
    read, entry = game_image(args[0])
    if entry != EXPECTED_ENTRY:
        sys.exit('This executable has entry %08X, not the title-update build (%08X). Use the patched XEX only.' % (entry, EXPECTED_ENTRY))
    env = dict(os.environ, PATH=BIN + ';' + os.environ['PATH'],
               INCLUDE=os.path.join(XDK, 'include', 'xbox') + ';' + os.path.join(ROOT, 'include'))
    manifest = json.load(open(os.path.join(ROOT, 'config', 'matched_functions.json')))
    if test:
        sys.exit(0 if (whole_self_test(read, env, manifest) if whole else self_test(read, env)) else 1)
    if whole:
        sys.exit(whole_main(read, env, manifest, keep))
    work = keep or work_dir('ltcg_')
    totals = dict(n=0, plain=0, ltcg=0, tracked=0, tracked_ok=0)
    ref_entries, ref_problems, known, nref, reached = [], [], {}, 0, []

    def one(job):
        """One file's build, in its own directory, with its output kept for printing in manifest order."""
        src, funcs = job
        lines = []
        res = check_file(src, funcs, read, env, os.path.join(work, re.sub(r'\W', '_', os.path.splitext(src)[0])),
                         out=lines.append, manifest=manifest)
        return lines, res
    jobs = [(src, funcs) for src, funcs in manifest['files'].items() if only in src and ltcg_built(src)]
    plain_objects = [src for src in manifest['files'] if only in src and not ltcg_built(src)]
    pool = concurrent.futures.ThreadPoolExecutor(max_workers=WORKERS)
    for lines, res in pool.map(one, jobs):
        for line in lines:
            print(line)
        if res is None:
            continue
        ref_entries += res['entries']
        ref_problems += res['problems']
        known.update(res['known'])
        nref += res['nref']
        reached += res['reached']
        for f, plain_exact, lt_exact in res['results']:
            tracked = f.get('matching', True)
            totals['n'] += 1
            totals['plain'] += plain_exact
            totals['ltcg'] += lt_exact
            totals['tracked'] += bool(tracked)
            totals['tracked_ok'] += bool(tracked) and lt_exact
    print('\n%(n)d functions: %(plain)d exact in a plain build, %(ltcg)d exact under LTCG; '
          '%(tracked_ok)d of %(tracked)d matched functions exact under LTCG' % totals
          + ('; %d plain object(s), which have no LTCG build (ltcg_built())' % len(plain_objects) if plain_objects else ''))
    ref_problems += relocs.check_extents(reached, ref_entries)
    ref_problems += relocs.check_tables(reached, *game_tables(read)[1])
    ref_problems += relocs.check_ownership(reached, data_splits())
    ref_problems += relocs.check_consistency(ref_entries, read, relocs.load_aliases(os.path.join(ROOT, 'config', 'symbol_aliases.txt')), known)
    print('LTCG relocation targets: %d references in %d LTCG-only functions checked, %d data symbols they reach; %s' % (
        len(ref_entries), nref, len(reached), 'all consistent' if not ref_problems else '%d PROBLEM(S):' % len(ref_problems)))
    for pr in ref_problems:
        print('  ' + pr)
    if not keep:
        shutil.rmtree(work, ignore_errors=True)
    sys.exit(0 if totals['tracked_ok'] == totals['tracked'] and not ref_problems else 1)


if __name__ == '__main__':
    main()
