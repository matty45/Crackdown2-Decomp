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
import array, bisect, collections, concurrent.futures, contextlib, ctypes, json, math, os, re, shutil, struct, sys, threading, time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import buildcache
import coff
import relocs
from verify_src import (game_image, game_file, FLAGS, XDK, BIN, ROOT, EXPECTED_ENTRY, WORKERS, MIDDLEWARE_ROOT, check_toolchain,
                        file_flags, plain_command, ltcg_built, symbol_matches, manifest_index, compile_sizes,
                        game_tables, game_data_check, data_splits, work_dir)

POOL_START, POOL_SIZE = 0x820F8C80, 0x8000  # CD2's LTCG constant pool (__pool@_0)
RDATA = (0x82000400, 0x8216F658)
LOADS = {32, 33, 34, 35, 40, 41, 42, 43, 46, 48, 49, 50, 51, 58}
STORES = {36, 37, 38, 39, 44, 45, 47, 52, 53, 54, 55, 62}
NO_GPR_WRITE = STORES | {16, 18, 19, 10, 11}  # stores, branches, compares
FLOAT_LOADS = {48: 4, 50: 8}  # lfs, lfd
LOGICAL_RA_DEST = {20, 21, 23, 24, 25, 26, 27, 28, 29, 30}  # rotates and logical immediates write rA, not rS
# Extended opcodes of primary opcode 31 that write no GPR: compares and traps, mtcrf, mtspr (whose rA field is half of
# the SPR number: mtctr's reads as r9), cache and sync operations, and the indexed stores without update.
X31_NO_GPR_WRITE = {0, 4, 32, 68, 144, 467, 54, 86, 246, 278, 982, 1014, 598, 854,
                    149, 151, 215, 231, 407, 487, 662, 663, 727, 918, 983}


STACK_STORE_SIZES = {36: 4, 37: 4, 38: 1, 39: 1, 44: 2, 45: 2, 52: 4, 53: 4, 54: 8, 55: 8, 62: 8}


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


def masked(ws, start, absolute_offsets=()):
    """Mask address immediates; retain ADDR32 table destinations as function-relative offsets."""
    out, hi, slots = [], set(), {}
    end = start + 4 * len(ws)
    for i, w in enumerate(ws):
        if i * 4 in absolute_offsets:
            out.append((w - start) & 0xFFFFFFFF)  # compare the destination, relative to the function
            continue
        op, rt, ra = w >> 26, (w >> 21) & 31, (w >> 16) & 31
        m = w
        spilled = stack_spill(slots, w, rt in hi or None)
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
                hi.discard(rt)
                hi.discard(ra)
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
    'laid' or 'extern' and address CD2's.
    CD2's registered constants are `const` globals outside the pool: in .rdata, or in the initialized part of .data
    (CD2_DATA), where some literals live (cAgencySquadChopper::ReplicateInitialFields reads -180.0f at 0x832B6D70, which
    eight objects share; a zero in .data is a variable, not a literal). c2 loads a literal from a registered global of
    its value, and addresses one internal-linkage const global from another when both lie within 32K (lab 2026-12-06:
    `static const` neighbours share one base, the last one referenced; `extern const` ones each get their own lis). So
    CD2 reaches some through a base built from a neighbour (lis rA; addi rB, rA, lo; lfs f, d(rB)): CellTurret's -1.0f,
    2.5f and 5.0f, cGasCanister::MakeNew's 5.0f, 50.0f, 40.0f and 15.0f. A float CD2 reaches through such a base in
    any of the given functions is 'laid': env_source defines it as an internal const at CD2's distance from the others.
    The rest are 'extern', as before. One global per value (c2 maps a literal to one): the copy CD2 bases most often,
    then the most used, then the lowest address.
    funcs: iterable of dicts with 'address' (hex string or int) and 'size'."""
    loads, based, hi = {}, collections.Counter(), collections.Counter()

    def rdata(a):
        return RDATA[0] <= a < RDATA[1] and not POOL_START <= a < POOL_START + POOL_SIZE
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
                b = (lis[ra] + sx) & 0xFFFFFFFF
                if rdata(b):
                    base_of[rt] = b
                    based[b] += 1
                lis.pop(rt, None)
            elif op in FLOAT_LOADS:
                if ra in base_of:
                    a = (base_of[ra] + sx) & 0xFFFFFFFF
                    if rdata(a):
                        loads[a] = op
                        based[a] += 1
                elif ra in lis:
                    a = (lis[ra] + sx) & 0xFFFFFFFF
                    if rdata(a) or CD2_DATA[1][0] <= a < CD2_DATA[1][1]:
                        loads[a] = op
                        hi[a] += 1
            elif op not in NO_GPR_WRITE:
                lis.pop(rt, None)
                base_of.pop(rt, None)
    out, seen = [], set()
    for a in sorted(loads, key=lambda a: (-based[a], -(based[a] + hi[a]), a)):
        op = loads[a]
        raw = read(a, FLOAT_LOADS[op])
        v = struct.unpack('>f' if op == 48 else '>d', raw)[0]
        data = CD2_DATA[1][0] <= a < CD2_DATA[1][1]
        if math.isinf(v) or math.isnan(v) or data and not any(raw) or (op, v) in seen:
            continue
        seen.add((op, v))
        out.append((op, v, 'laid' if op == 48 and not data and based[a] else 'extern', a))
    return out


def qualified(mangled):
    """'?name@s1@s2@@3...' -> '::s2::s1::name' for plain data symbols; None for templates, back-references, locals"""
    m = re.match(r'\?([A-Za-z_]\w*)@((?:[A-Za-z_]\w*@)*)@([0-3])', mangled)
    if not m:
        return None
    scopes = [s for s in m.group(2).split('@') if s]
    return '::' + '::'.join(list(reversed(scopes)) + [m.group(1)])


def function_symbols(obj):
    """Qualified names of the static member and free functions defined in the object, excluding overloaded names.
    LTCG rewrites the calling convention of a function whose callers are all known (e.g. drops an unused parameter);
    in CD2 such functions are often reached through pointers (factories, callbacks), so the model takes their address."""
    secs, syms = coff.parse(obj)
    seen = {}
    for s in syms:
        if s['cls'] != 2 or s['sec'] <= 0 or not secs[s['sec'] - 1]['ch'] & 0x20:
            continue
        m = re.match(r'\?([A-Za-z_]\w*)@((?:[A-Za-z_]\w*@)*)@([SKCY])', s['name'])
        if not m:
            continue
        scopes = [x for x in m.group(2).split('@') if x]
        q = '::' + '::'.join(list(reversed(scopes)) + [m.group(1)])
        seen.setdefault(q, set()).add(s['name'])
    return sorted(q for q, names in seen.items() if len(names) == 1)


UNDECORATE_LOCK = threading.Lock()  # DbgHelp's functions are single-threaded


def undecorated(name):
    """The C++ declaration a decorated name stands for (DbgHelp's UnDecorateSymbolName), or '' if it cannot say"""
    buf = ctypes.create_string_buffer(2048)
    with UNDECORATE_LOCK:
        n = ctypes.windll.dbghelp.UnDecorateSymbolName(name.encode('latin-1'), buf, len(buf), 0)
    return buf.value.decode('latin-1') if n else ''


def virtual_functions(obj):
    """Decorated names of the virtual member functions defined in the object (not their adjustor thunks).
    A virtual function's address is in its class's vtable, which CD2's whole program emits wherever the class is
    constructed or destroyed. The model emits it only if one of the files it links has the class's constructor or
    destructor, and LTCG rewrites the calling convention of a function nothing takes the address of (an IsA that ignores
    `this` gets its class argument in r3, where CD2's, reached through the vtable, reads r4). The stubs object, which is
    not /GL code, refers to each of them (write_stubs), as the vtables CD2 emits do."""
    secs, syms = coff.parse(obj)
    out = set()
    for s in syms:
        if s['cls'] != 2 or s['sec'] <= 0 or not secs[s['sec'] - 1]['ch'] & 0x20 or not s['name'].startswith('?'):
            continue
        if re.match(r'(public|protected|private): virtual ', undecorated(s['name'])):
            out.add(s['name'])
    return sorted(out)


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
    prefixes = script_method_prefixes()
    if not prefixes:
        return []
    return sorted({n for n, _, _ in coff.functions(obj) if any(symbol_matches(q, n) for q in prefixes)})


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
    key = '%d:%d:2' % (os.path.getsize(cd2.EXE), int(os.path.getmtime(cd2.EXE)))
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
                for b in range(1, 17):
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
    (script_methods). Callers outside the file alone are not enough: CD2's LTCG saw them too, and dropped an argument
    none of them needed (cCharacterAnimSetManager::RetrieveAnimProfile's unused `this`)."""
    global _VARIED_ARGUMENT_PREFIXES
    with _VARIED_LOCK:
        if _VARIED_ARGUMENT_PREFIXES is None:
            _VARIED_ARGUMENT_PREFIXES = _varied_argument_prefixes()
        return _VARIED_ARGUMENT_PREFIXES


_VARIED_LOCK = threading.Lock()


def _varied_argument_prefixes():
    """varied_argument_prefixes from the game's calls, kept in build/cd2/varied_prefixes.json for the executable and
    the manifest it comes from (so that most runs never read the calls)"""
    import cd2  # the manifest
    path = os.path.join(cd2.WORK, 'varied_prefixes.json')
    key = '%d:%d:%s' % (os.path.getsize(cd2.EXE), int(os.path.getmtime(cd2.EXE)), buildcache.file_sha(cd2.MANIFEST))
    try:
        with open(path) as fh:
            cached = json.load(fh)
        if cached.get('key') == key:
            return cached['prefixes']
    except (OSError, ValueError):
        pass
    out = set()
    for es in cd2.manifest()['files'].values():
        own = [(int(e['address'], 16), int(e['address'], 16) + e['size']) for e in es]
        for e in es:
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
    prefixes = varied_argument_prefixes()
    if not prefixes:
        return []
    return sorted({n for n, _, _ in coff.functions(obj) if any(symbol_matches(q, n) for q in prefixes)})


def data_symbols(obj):
    secs, syms = coff.parse(obj)
    names = set()
    for s in syms:
        if s['cls'] != 2 or s['type'] & 0x20:
            continue
        if s['sec'] > 0 and secs[s['sec'] - 1]['ch'] & 0x20:
            continue
        q = qualified(s['name'])
        if q:
            names.add(q)
    return sorted(names)


def map_functions(path):
    """The functions of a link map with the object each came from: sorted [(address, symbol, object)]."""
    fs = []
    for l in open(path):
        m = re.match(r'\s*[0-9a-f]{4}:[0-9a-f]+\s+(\S+)\s+([0-9a-f]{8})\s+f\s', l)
        if m:
            fs.append((int(m.group(2), 16), m.group(1), l.split()[-1]))
    return sorted(fs)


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
    o = relocs.Obj(plain_obj)
    return {x['name'] for x in o.symbols.values() if x['sec'] == 0 and x['cls'] == 2 and x['value'] == 0 and x['name']}


def defined_symbols(plain_obj):
    o = relocs.Obj(plain_obj)
    return {x['name'] for x in o.symbols.values() if x['sec'] > 0 and x['cls'] == 2 and x['name']}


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
    """The other repository files linked with /GL into src's model: [(/GL object, symbols src takes from it)].

    CD2 was linked as one program, so LTCG saw the body of every function a file calls, and a callee's body can change
    the caller's code (VFX::cRopes::ShowRopeSegments has a 16-byte larger frame because LTCG sees GDb::ConsoleOutput's
    body). A file is linked in when src calls a function that file has matched (a manifest entry not marked work in
    progress, identified as the gates identify it), and only if every symbol src's code takes from it is such a
    function. So the code LTCG compiles src's functions against is code the gates prove identical to CD2's; a file's
    data, unmatched functions and everything else src's code reaches stay stubs. Symbols src reaches only from its
    data do not count: every object emits the XDK's std exception deleting destructors, header COMDATs its vtables
    name, and taking them from the dependency (cNonGameBase.cpp, for every `new` factory) changes no code of src. Its
    virtual functions and script methods escape as src's own do (build_ltcg). The rule is the same for every file; the
    one list kept by hand is config/expanded_functions.txt (expanded_functions): functions CD2 expanded at every call
    site, which have no out-of-line copy for a manifest entry to name, count as matched, their proof being the exact
    callers that expand them. It goes one level deep: the
    dependency's calls into other files are stubs, but its calls within its own file reach that file's /GL bodies,
    matched or not, since the whole file is linked in. Those bodies can shape only the dependency's code, and through
    it ours; the caller is still compared word for word with CD2. override: {repository path: path of a modified
    copy} (a branch under review)."""
    if manifest is None:
        manifest = json.load(open(os.path.join(ROOT, 'config', 'matched_functions.json')))
    override = override or {}
    needed = undefined_symbols(plain_obj)
    code = code_symbols(plain_obj)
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
        tag = 'dep_' + re.sub(r'\W', '_', os.path.splitext(other)[0])

        def cl(extra, out):
            if other not in override:  # the repository's file: one object for every model this process links it into
                return shared_object(other, extra, os.path.basename(out), env)
            r = buildcache.compile(plain_command(other, out, override.get(other), extra), env)
            if r.returncode:
                raise RuntimeError('%s (a dependency): compile error\n%s' % (other, r.stdout + r.stderr))
            return out
        plain = cl([], os.path.join(d, tag + '_plain.obj'))
        compiled = [n for n, _, _ in coff.functions(plain)]
        proven = {hit[0] for hit in ([n for n in compiled if symbol_matches(p, n)] for p in prefixes) if hit}
        taken = needed & defined_symbols(plain)
        if taken & code and taken & code <= proven:
            # spelled as the model copy that links it spells them (/Dprivate=public): a protected member it defines
            # (cGUIDEventHandlerBase::AddEntityToMap) is otherwise another symbol, and the copy gets a stub instead
            deps.append((cl(['/GL', '/Dprivate=public', '/Dprotected=public'], os.path.join(d, tag + '.obj')), taken))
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


def code_symbols(plain_obj):
    """The symbols the object's functions relocate against (its code's calls and references, not its data's)"""
    o = relocs.Obj(plain_obj)
    return {sym for fname in o.functions() for _, _, sym, _ in o.relocations(fname)}


def write_stubs(names, path, refs=()):
    """A plain object that defines the given symbols, each at its own address. Unresolved references would all land on
    0; with the stubs every external call and global in the LTCG image has a distinct, nameable target. The stubs are
    not /GL code, so link-time code generation cannot look into them. refs: symbols the LTCG objects define whose
    address the object's data takes (one word each, as a vtable holds a virtual function: virtual_functions)."""
    names = sorted(set(names) - set(refs))
    refs = sorted(refs)
    if not names and not refs:
        return None
    text = b'\x4e\x80\x00\x20' * len(names)  # blr
    data = b'\0\0\0\0' * len(refs)
    strtab, syms, at = [], [], 4
    for k, n in enumerate(names + refs):
        nb = n.encode('latin-1')
        if len(nb) <= 8:
            raw = nb.ljust(8, b'\0')
        else:
            raw = b'\0\0\0\0' + struct.pack('<I', at)
            strtab.append(nb + b'\0')
            at += len(nb) + 1
        if k < len(names):
            syms.append(struct.pack('<8sIhHBB', raw, 4 * k, 1, 0x20, 2, 0))  # defined in .text
        else:
            syms.append(struct.pack('<8sIhHBB', raw, 0, 0, 0x20, 2, 0))  # external, defined by an LTCG object
    strtab, syms = b''.join(strtab), b''.join(syms)
    rel_at = 20 + 2 * 40 + len(text) + len(data)
    rels = b''.join(struct.pack('<IIH', 4 * i, len(names) + i, 0x0002) for i in range(len(refs)))  # IMAGE_REL_PPC_ADDR32
    head = struct.pack('<HHIIIHH', 0x1F2, 2, 0, rel_at + len(rels), len(names) + len(refs), 0, 0)
    head += struct.pack('<8sIIIIIIHHI', b'.text', 0, 0, len(text), 100, 0, 0, 0, 0, 0x60500020)
    head += struct.pack('<8sIIIIIIHHI', b'.data', 0, 0, len(data), 100 + len(text), rel_at if refs else 0, 0,
                        len(refs), 0, 0xC0300040)
    open(path, 'wb').write(head + text + data + rels + syms + struct.pack('<I', 4 + len(strtab)) + strtab)
    return path


def unresolved_symbols(stdout):
    """The symbols a link's errors call unresolved. A C++ symbol is printed as `"<undecorated>" (<decorated>)`, a C one
    (the compiler's __savegprlr_N, say) bare: LTCG code generation can call one the plain object never named."""
    return {cpp or c for cpp, c in re.findall(r'error LNK20(?:01|19): unresolved external symbol '
                                              r'(?:"[^"]*" \((\S+)\)|(\S+))', stdout)}


def map_symbols(path):
    """Every symbol of the LTCG link map (publics and statics): sorted [(address, name)]."""
    out = []
    for l in open(path):
        m = re.match(r'\s*[0-9a-f]{4}:[0-9a-f]+\s+(\S+)\s+([0-9a-f]{8})\s', l)
        if m:
            out.append((int(m.group(2), 16), m.group(1)))
    return sorted(out)


def map_stub_names(path):
    """The symbols the link map credits to the stubs object (write_stubs): they hold a `blr`, not the symbol's data"""
    return {m.group(1) for m in (re.match(r'\s*[0-9a-f]{4}:[0-9a-f]+\s+(\S+)\s+[0-9a-f]{8}\s.*\sstubs\.obj\s*$', l)
                                 for l in open(path)) if m}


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
            if s['cls'] == 3 and s['sec'] > 0 and not o.sections[s['sec'] - 1]['ch'] & 0x20:
                q = qualified(s['name'])
                if q:
                    decorated.setdefault(q, set()).add(s['name'])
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
        self.plain_spelling = {public(s['name']): s['name'] for s in o.symbols.values()
                               if s['name'] and public(s['name']) != s['name']}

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
        spilled = stack_spill(slots, w, base.get(rt))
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
                drop(rt)
                drop(ra)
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
# takes nothing. A global is matched to its CD2 address through the functions that are exact (model_escapes).

CD2_CODE = ((0x821D0000, 0x8304906C), (0x83049200, 0x8304E2F4))  # .text and PSFD00 (the image is pinned: IMAGE_SHA1)
CD2_DATA = (RDATA, (0x83050000, 0x832B7400))  # .rdata and the initialized part of .data
CD2_PDATA = (0x8216F800, 0x821C2B90)  # .pdata: each function with a frame, (start, length in words << 8 | ...)
GPR_LOADS = {32, 33, 34, 35, 40, 41, 42, 43, 46, 58}
UPDATE_FORMS = {33, 35, 37, 39, 41, 43, 45, 49, 51, 53, 55}
X_LOGICAL = {24, 26, 27, 28, 58, 60, 124, 284, 316, 412, 444, 476, 536, 539, 792, 794, 824, 826, 827, 922, 954, 986}
X_UNARY = {26, 58, 824, 826, 827, 922, 954, 986}  # rA = f(rS) only (shift immediates, counts, sign extensions)
X_LOADS = {6, 7, 20, 21, 23, 38, 39, 53, 55, 71, 84, 87, 103, 119, 279, 311, 341, 343, 359, 373, 375, 534, 535, 567,
           599, 631, 790}
X_STORES = {135, 149, 150, 151, 167, 181, 183, 199, 214, 215, 231, 247, 407, 439, 455, 487, 662, 663, 695, 727, 759,
            918, 983}
_TAKEN, _TAKEN_LOCK = None, threading.Lock()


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
        if tgt not in entry:
            lo, ws = section(tgt)
            out, written = (set(range(3, 11)), set()) if ws is None else (set(), set())
            for w in ([] if ws is None else ws[(tgt - lo) // 4:(tgt - lo) // 4 + 64]):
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
                elif op == 18:
                    rd = set(range(3, 11)) if w & 1 else set()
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

    def follow(ws, lo, k, reg, value, end, depth=0):
        """The uses of reg, which holds the address value after instruction k: taken unless each is a base"""
        for j in range(k + 1, min(len(ws), (end - lo) // 4)):
            w = ws[j]
            op, rt, ra, rb, xo = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31, (w >> 1) & 0x3FF
            sx = (w & 0xFFFF) - 0x10000 if w & 0x8000 else w & 0xFFFF
            if op in LOADS or op in STORES:
                if op in STORES and rt == reg:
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
            if op in (59, 63) or reg not in (rt, ra, rb):
                continue
            break  # anything else that names it
        else:
            return
        taken.add(value)

    for lo, ws in code:
        hi, slots = {}, {}
        for k, w in enumerate(ws):
            op, rt, ra = w >> 26, (w >> 21) & 31, (w >> 16) & 31
            sx = (w & 0xFFFF) - 0x10000 if w & 0x8000 else w & 0xFFFF
            spilled = stack_spill(slots, w, hi.get(rt))  # a high half spilled to the stack and reloaded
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


def model_escapes(funcs, plain_obj, read, sizes=None, image=None):
    """The data globals (qualified, as data_symbols names them) the file's escape array keeps: those that an exact
    function of the file (funcs: its manifest entries, work in progress included) pairs with an address CD2 takes.
    A function exact in the plain build pairs each relocation with CD2's address (relocs.resolve). With image = (read
    function, [(address, symbol)] of the file's functions, link map path) of the file's LTCG model, a function exact
    only there pairs each address of our image with CD2's at the same instruction; an address that could be more than
    one global's (external data are 4-byte stubs, side by side) escapes each of them. A global that no exact function
    reaches stays unescaped: only functions that are not exact use it."""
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
    compiled = list(coff.functions(plain_obj))
    positions = None
    for f in funcs:
        va, target = int(f['address'], 16), read(int(f['address'], 16), f['size'])
        found = [(n, c, rel) for n, c, rel in compiled if symbol_matches(f['symbol'], n)]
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
        if not cmp or not cmp[0]:
            continue
        if positions is None:
            positions = [(a, n) for a, n in map_symbols(mappath) if qualified(n) in candidates]
        offsets = collections.defaultdict(set)  # where the function's plain build reaches each global
        for _, _, sym, add in robj.relocations(name):
            offsets[sym].add(add)
        a = [x for x, nm in fs if symbol_matches(f['symbol'], nm)][0]
        theirs = {(i, k): addr for i, k, addr, _ in references(words(target), va)}
        ours = words(ltcg_read(a, len(target)))
        derived = reference_origins(ours, a)  # pointer arithmetic on an address another reference pairs
        for i, kind, x, _ in references(ours, a):
            if kind not in ('load', 'store', 'address') or (i, kind) not in theirs or i in derived:
                continue
            # the globals the function reaches at this offset, else any global whose extent covers the address
            cands = ([(s, n) for s, n in positions if x - s in offsets[n]] or
                     [(s, n) for s, n in positions if s <= x < s + size_of(n)])
            if len(cands) == 1:
                judge(cands[0][1], (theirs[(i, kind)] - (x - cands[0][0])) & 0xFFFFFFFF)
            else:
                out.update(qualified(n) for _, n in cands)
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
    that address lies in. bases: stub_bases() of our words; a load or store through a register holding a stub's address
    is named by that stub: the stubs are plain code a word apart, which c2 cannot base another global off, so the load
    reaches a member of the stub's object (cPulse's constructor reads ZAxis's y and z at +4 and +8, which would
    otherwise fall on the next stubs). A name is reported as the plain object spells it (obj.plain_spelling): the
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
LINK_ORDER = 'sources, dependencies, env, stubs'


LAID_GAP_CAP = 0x8004  # a gap of 32K or more between laid constants gives c2 the same decision as any larger one


def env_source(what, consts, probe=False):
    """The model's env.cpp: the entry stub, the pool seed, and a `const` global for each of consts (direct_constants'
    (op, value, kind, address); a recorded (op, value) is 'extern'), read by a function compiled first so that the
    compiler loads those literals from a global instead of pooling them. 'laid' floats are internal consts in CD2's
    address order, with int pads that reproduce CD2's distances between them (c2 keeps scalar consts in definition
    order; arrays are placed after them), so that c2 bases them off one another where CD2's did. probe: end with the
    threshold probe (probe_source; an /OPT:REF model's, rooted by PROBE_ROOTS)."""
    lines = ['// generated by tools/verify_ltcg.py for %s' % what,
             'extern "C" void VerifyLtcgStub(void) {}',
             'float VerifyLtcgPoolSeed(float x) { return x * 12345.678f; }']
    consts = [c if len(c) == 4 else (c[0], c[1], 'extern', None) for c in consts]
    terms, keep = [], []
    for k, (op, v, kind, a) in enumerate(c for c in consts if c[2] == 'extern'):
        if op == 48:
            lines.append('extern const float g_vl_c%d = %sf;' % (k, repr(float(struct.unpack('>f', struct.pack('>f', v))[0]))))
        else:
            lines.append('extern const double g_vl_c%d = %s;' % (k, repr(v)))
        terms.append('(double)g_vl_c%d' % k)
    prev = None
    for k, (op, v, kind, a) in enumerate(sorted((c for c in consts if c[2] == 'laid'), key=lambda c: c[3])):
        if prev is not None:
            for i in range(min(a - prev, LAID_GAP_CAP) // 4 - 1):
                lines.append('static const int g_vl_p%d = %d;' % (len(keep), len(keep)))
                keep.append('&g_vl_p%d' % len(keep))
        lines.append('static const float g_vl_s%d = %sf;   // CD2 0x%08X' % (
            k, repr(float(struct.unpack('>f', struct.pack('>f', v))[0])), a))
        terms.append('(double)g_vl_s%d' % k)
        prev = a
    if keep:
        lines.append('extern const int *const g_vl_keep[] = {%s};' % ', '.join(keep))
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
PROBE_OPS = range(1, 49)
PROBE_BENEFIT = 49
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
    one it kept. Raises RuntimeError when the probe is not in the image as built or no single value fits."""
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
    fits = [t for t in sorted({passed + a for _, a in INLT_BRACKETS} | {passed - 24}) if lo < t <= hi]
    if len(fits) != 1:
        raise RuntimeError('threshold probe: expanded values up to %d, kept from %d: %s fits -inlT%d' % (
            lo, hi, fits or 'no bracket', passed))
    return fits[0]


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
ENV_ROOTS = ('?VerifyLtcgConstRegs@@YANXZ', '?VerifyLtcgPoolSeed@@YAMM@Z', '?g_vl_keep@@3QBQBHB')  # env.cpp's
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


def publicized(name):
    """name as the model copy (/Dprivate=public /Dprotected=public) mangles it, for a plain qualified member"""
    m = re.match(r'(\?[^@?][^@]*(?:@[^@]+)*@@)([A-Z])(.*)$', name)
    return m.group(1) + PUBLIC_ACCESS.get(m.group(2), m.group(2)) + m.group(3) if m else name


def ob0_command(src, obj, path=None):
    """src's plain build command with inline expansion off: every call stays in its own caller's body"""
    return [('/Ob0' if a == '/Ob1' else a) for a in plain_command(src, obj, path)]


def body_references(obj):
    """(Counter {ref_norm key: REL24 references}, {key: a decorated name}) over the object's function bodies"""
    o = relocs.Obj(obj, {})
    counts, names = collections.Counter(), {}
    for n, _, _ in coff.functions(obj):
        for off, t, sym, add in o.relocations(n):
            if t == relocs.REL24:
                k = ref_norm(sym)
                counts[k] += 1
                names.setdefault(k, sym)
    return counts, names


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
        o = relocs.Obj(obj, {})
        for n, _, _ in coff.functions(obj):
            if n in seen:
                continue
            seen.add(n)
            for off, t, sym, add in o.relocations(n):
                if t == relocs.REL24:
                    counts[ref_norm(sym)] += 1
    shutil.rmtree(d, ignore_errors=True)
    return counts


def cd2_branch_counts(read):
    """{address: number of b/bl instructions (calls and tail calls) in CD2's code that target it}"""
    with _REF_LOCK:
        if read not in _BRANCH_COUNTS:
            out = collections.Counter()
            for lo, hi in CD2_CODE:
                for i, w in enumerate(code_words(read(lo, hi - lo))):
                    if w >> 26 == 18 and not w & 2:
                        disp = w & 0x03FFFFFC
                        disp = disp - 0x04000000 if disp & 0x02000000 else disp
                        out[(lo + 4 * i + disp) & 0xFFFFFFFF] += 1
            _BRANCH_COUNTS[read] = dict(out)
        return _BRANCH_COUNTS[read]


_ADDRESSES = []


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


def plain_pairs(funcs, plain_obj, read, by_address):
    """[(callee symbol, CD2 address)] from the calls of the file's manifest functions: by relocation in a function exact
    in the plain build; otherwise by order, when both have as many calls and CD2's target is not a manifest function of
    another name"""
    robj = relocs.Obj(plain_obj, {})
    compiled = list(coff.functions(plain_obj))
    out = []
    for f in funcs:
        found = [(n, c, rel) for n, c, rel in compiled if symbol_matches(f['symbol'], n)]
        if not found:
            continue
        name, code, rel = found[0]
        va = int(f['address'], 16)
        target = read(va, f['size'])
        if coff.compare(code, target, rel)[0]:
            out += [(sym, addr) for sym, addr, kind, _ in relocs.resolve(robj, name, target, va)[0]
                    if kind in ('call', 'branch')]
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
            out += [(sym, addr) for sym, addr in zip(ours, theirs) if sym not in defined and (
                addr not in by_address or any(symbol_matches(p, sym) for p in by_address[addr]))]
    return out


def image_pairs(image_read, fs, manifest, read):
    """[(callee symbol, CD2 address, source)] from an LTCG image: every manifest function exact there pairs each call and
    tail branch with CD2's at the same offset (functions exact only under LTCG, and folded bodies, included)"""
    byaddr = {a: n for a, n, *_ in fs}
    starts = sorted(byaddr)
    out = []
    for src, fl in manifest['files'].items():
        for e in fl:
            hits = [a for a, n, *_ in fs if symbol_matches(e['symbol'], n)]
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
                if not a <= mt < a + len(target) and byaddr.get(mt):
                    out.append((byaddr[mt], ct, src))
    return out


def reference_plan(read, env, manifest, d):
    """The reference plan from the game: {key: [phantom calls, hosting source, decorated name]}. A callee whose CD2
    address a pair names gets CD2's b/bl count minus the program's own count (at most REF_CAP), hosted by the source
    the pair came from; a kept (non-virtual) manifest function the program's own code never references gets at least
    one, so that /OPT:REF keeps it (one the program references keeps CD2's count: a phantom beyond it is a reference CD2
    does not have: ~cTimeOfDay is exact at CD2_INLT_REF only without the one its set's _Erase got)."""
    os.makedirs(d, exist_ok=True)
    here = program_references(env)
    refs = cd2_branch_counts(read)
    by_address = manifest_addresses(manifest)
    want = {}
    for src in whole_sources():
        funcs = manifest['files'].get(src, [])
        if not funcs:
            continue
        plain = os.path.join(d, whole_tag(src) + '_plain.obj')
        r = buildcache.compile(plain_command(src, plain), env)
        if r.returncode:
            raise RuntimeError('%s: compile error\n%s' % (src, r.stdout + r.stderr))
        names = [n for n, _, _ in coff.functions(plain)]
        virt = set(virtual_functions(plain))
        known = {}
        for f in funcs:
            for n in names:
                if symbol_matches(f['symbol'], n):
                    if n not in virt or n.startswith('??1'):
                        known[n] = (int(f['address'], 16), True)
                    break
        for sym, addr in plain_pairs(funcs, plain, read, by_address):
            known.setdefault(sym, (addr, False))
        for sym, (addr, kept) in known.items():
            k = ref_norm(sym)
            n = min(REF_CAP, refs.get(addr, 0) - here.get(k, 0))
            if kept and not here.get(k, 0):
                n = max(n, 1)
            if n > 0 and k not in want:
                want[k] = [n, src, sym]
    # the functions exact only under LTCG pair through the NOREF whole-program image (the model before /OPT:REF: its
    # verdicts need no plan)
    lt = build_whole(whole_sources(), whole_constants(read, manifest), os.path.join(d, 'noref'), env, optref=False,
                     escapes=whole_escapes(read, env, manifest, os.path.join(d, 'esc'), optref=False))
    for sym, addr, src in image_pairs(lt[0], lt[1], manifest, read):
        k = ref_norm(sym)
        n = min(REF_CAP, refs.get(addr, 0) - here.get(k, 0))
        if n > 0 and k not in want:
            want[k] = [n, src, sym]
    return want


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
    """{class: [qualified name]} of the global objects of class type the object defines (phantom_call's instances)"""
    secs, syms = coff.parse(plain_obj)
    out = {}
    for s in syms:
        if s['cls'] != 2 or s['type'] & 0x20 or s['sec'] <= 0 or secs[s['sec'] - 1]['ch'] & 0x20:
            continue
        m = re.match(r'^(?:class|struct) (.+) ([A-Za-z_][\w:]*)$', undecorated(s['name']) or '')
        if m and not m.group(1).endswith(('const', '*', '&')):
            out.setdefault(m.group(1), []).append(m.group(2))
    return out


def phantom_call(name, instances=None):
    """(return type, parameter list, call statement) calling decorated name directly with the phantom's own
    parameters, or None when no such call can be written. instances (instance_globals of the hosting file): a member
    of a class the hosting file defines exactly one global of is called on that global, not through the phantom's
    pointer: the program can call it on no other object, and LTCG removes the `this` of a function every caller passes
    the same object (the GUID map's Insert, 0x82886380, whose 22 callers in CD2 all pass Editor::g_GUIDToEntityMap)."""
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
    args, decls = [], ['void *p']
    plist = [x.strip() for x in _split_top(params, ',') if x.strip()]
    for i, t in enumerate([] if plist == ['void'] else plist):
        if '(' in t or t == '...':
            return None
        decls.append('%s a%d' % (t, i))
        args.append('a%d' % i)
    parts = _split_top(fname, '::')
    rtype = re.sub(r'^(?:virtual|static) ', '', (ret or 'void').strip())
    base = lambda s: s.split('<', 1)[0]
    structor = len(parts) > 1 and (base(parts[-1]) == base(parts[-2]) or parts[-1].startswith('~'))
    if access and kind != 'static':
        cls = '::'.join(parts[:-1])
        single = (instances or {}).get(cls, [])
        if len(single) == 1 and not structor:
            call = '%s.%s::%s(%s)' % (single[0], cls, parts[-1], ', '.join(args))
        else:
            call = '((%s%s *)p)->%s::%s(%s)' % ('const ' if const and const.strip() else '', cls, cls, parts[-1],
                                                ', '.join(args))
    else:
        call = '%s(%s)' % (fname, ', '.join(args))
    if rtype == 'void' or structor:
        return 'void', ', '.join(decls), call + ';'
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


def phantom_text(counts, tag, srcpath, cl_cmd, path, env, instances=None):
    """(text to append to the model copy of srcpath, phantom function names, names that need an /INCLUDE root instead)
    for counts {decorated name: calls}: one phantom function per call, each returning its call's result (c2 deletes a
    call whose result nothing uses when the callee has no side effects, and merges identical calls), under
    `#pragma inline_depth(0)`. Phantoms that do not compile (cl_cmd /Zs on a copy at path) are dropped, and their callee
    falls back to a root. The check of a repository source is cached (tools/buildcache.py). instances: phantom_call's
    (instance_globals of srcpath's plain object)."""
    lines, roots, fallback, k = [], [], [], 0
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
        return '', roots, fallback
    src_text = open(srcpath).read()
    cached = None
    if buildcache.cacheable(srcpath):
        cached = buildcache.entry('phantom', buildcache.digest(dict(
            buildcache.common(env, os.path.dirname(os.path.abspath(srcpath))), args=cl_cmd[1:],
            source=os.path.abspath(srcpath), source_sha=buildcache.sha(src_text.encode('utf-8', 'surrogateescape')),
            lines=lines, fallback=fallback)))
        rec = buildcache.lookup(cached)
        if rec is not None:
            return rec['result']
    with buildcache.building(cached) if cached else contextlib.nullcontext():
        rec = buildcache.lookup(cached) if cached else None
        if rec is not None:  # another process checked them meanwhile
            return rec['result']
        included = []
        for _ in range(4):
            text = PHANTOM_HEAD + '\n'.join(lines) + '\n#pragma inline_depth()\n'
            open(path, 'w').write(src_text + text)
            r = buildcache.run_tool(cl_cmd + ['/Zs', '/showIncludes', path], env=env)
            files, stdout = buildcache.split_includes(r.stdout)
            included += files
            if r.returncode == 0:
                result = text, roots, fallback
                break
            base = src_text.count('\n') + PHANTOM_HEAD.count('\n') + 1  # the file line of lines[0]
            bad = {int(n) - base for n in re.findall(r'\((\d+)\) : (?:fatal )?error', stdout) if int(n) >= base}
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
    return result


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
    virt = set(virtual_functions(plain_obj))
    keep, roots = [], []
    for n in (names if funcs is None else
              [next((n for n in names if symbol_matches(f['symbol'], n)), None) for f in funcs]):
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


def function_escapes(funcs, plain_obj, read, manifest=None):
    """The static and free functions an /OPT:REF model takes the address of (the escape array): those whose CD2
    address is known (a manifest entry of the file, or a call paired with CD2's: plain_pairs, guarded by manifest's
    addresses) and taken in CD2 (code builds it or data holds it, taken_addresses). Taking every one's address would
    mark them referenced from outside, which cancels c2's once-referenced bonus (UI::ApplyVoiceVolume expands
    Audio::SetVoiceVolume)."""
    if manifest is None:
        manifest = json.load(open(os.path.join(ROOT, 'config', 'matched_functions.json')))
    taken = taken_addresses(read)
    names = [n for n, _, _ in coff.functions(plain_obj)]
    addr_of = {}
    for f in funcs:
        for n in names:
            if symbol_matches(f['symbol'], n):
                addr_of[n] = int(f['address'], 16)
                break
    addr_of.update(plain_pairs(funcs, plain_obj, read, manifest_addresses(manifest)))
    keep = set()
    for n, a in addr_of.items():
        m = re.match(r'\?([A-Za-z_]\w*)@((?:[A-Za-z_]\w*@)*)@([SKCY])', n)
        if m and is_taken(taken, a, 4):
            scopes = [x for x in m.group(2).split('@') if x]
            keep.add('::' + '::'.join(list(reversed(scopes)) + [m.group(1)]))
    return [q for q in function_symbols(plain_obj) if q in keep]


def build_ltcg(srcpath, plain_obj, consts, d, env, extra_flags=(), deps=(), escapes=None, funcs=None, fn_escapes=None,
               optref=None, src=None):
    """Build an LTCG image of one source file with the generated program model (escapes, constant registrations,
    pool seed, and deps: the matched callees' files from dependencies()) in directory d. plain_obj is the file's
    plain-compiled object (for its data symbols). escapes: the data globals whose address the model takes
    (model_escapes); None takes every one's. optref (default OPT_REF): link /OPT:REF, with the reference plan's
    phantom callers (ref_keep) for the file's callees and for funcs, the manifest entries the model keeps (None: every
    function the file defines); fn_escapes: the functions whose address the model takes (function_escapes; None takes
    every one's, as the NOREF model does). A kept function the first link discards gets a phantom, and the model is
    linked again. src: the repository file srcpath is (a copy of), default srcpath's own name.
    Returns (read function for the image, sorted [(address, symbol)] of the file's functions, number of escaped
    globals).
    The link's outputs (t.pe, t.map, t.pdb) of a repository file are cached (tools/buildcache.py), keyed by everything
    the model is built from: the toolchain, flags and environment, the generated copy and env.cpp, the stub names, the
    roots, the dependencies' /GL objects, and every file the copy's compile opened (checked again on each hit)."""
    optref = OPT_REF if optref is None else optref
    lt = _build_ltcg(srcpath, plain_obj, consts, d, env, extra_flags, deps, escapes, funcs, fn_escapes, optref, src)
    if optref and funcs:
        names = [n for n, _, _ in coff.functions(plain_obj)]
        have = [n for _, n in lt[1]]
        missing = set()
        for f in funcs:
            hit = [n for n in names if symbol_matches(f['symbol'], n)]
            if hit and not any(symbol_matches(f['symbol'], h) for h in have):
                missing.add(hit[0])
        if missing:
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
        extra, roots = ref_keep(srcpath, src, plain_obj, funcs, reference_targets(env), flags, d, env, force)
        text += extra
        roots += list(PROBE_ROOTS)
    envsrc = os.path.join(d, 'env.cpp')
    env_text = env_source(srcpath, consts, probe=optref)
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
    refs = sorted(set().union(*[set(virtual_functions(o)) | set(script_methods(o)) | set(varied_argument_functions(o))
                                for o in [plain_obj] + [os.path.splitext(obj)[0] + '_plain.obj' for obj, _ in deps]]))
    if optref:  # a destructor is kept by its phantom (a stub's reference would cancel its bonus)
        refs = [x for x in refs if not x.startswith('??1')]
    outputs = {ext: os.path.join(d, 't' + ext) for ext in ('.pe', '.map', '.statics')}
    # a dependency's plain object sits beside its /GL object (dependencies())
    inline = inline_option([plain_obj] + [os.path.splitext(obj)[0] + '_plain.obj' for obj, _ in deps],
                           CD2_INLT_REF if optref else None)
    cached = None
    if buildcache.cacheable(srcpath):
        cached = buildcache.entry('ltcg', buildcache.digest(dict(
            buildcache.common(env, os.path.dirname(os.path.abspath(srcpath))), flags=flags, inline=inline,
            outputs=sorted(outputs), source=os.path.abspath(srcpath), model=buildcache.sha(text.encode('utf-8', 'surrogateescape')),
            env_model=buildcache.sha(env_text.encode('utf-8', 'surrogateescape')), link_order=LINK_ORDER,
            link=LINK_OUTPUT,
            stubs=sorted(names), refs=refs, deps=[[os.path.basename(obj), buildcache.file_sha(obj), sorted(taken)]
                                       for obj, taken in deps], **(dict(roots=roots) if optref else {}))))
    # one process builds a model the gates running at once all need; the others wait and reuse it
    with buildcache.building(cached) if cached else contextlib.nullcontext():
        if cached:
            if buildcache.lookup(cached) is not None and buildcache.restore(cached, outputs):
                buildcache.count('ltcg_hits')
                return (image_reader(outputs['.pe']), map_funcs(outputs['.map'], {os.path.basename(obj) for obj, _ in deps}),
                        len(globs))
            buildcache.count('ltcg_misses')
        return _link_ltcg(d, env, cl, (copy, text), (envsrc, env_text), names, refs, roots, deps, inline, optref,
                          outputs, cached, included, srcpath, len(globs))


def _link_ltcg(d, env, cl, model, env_model, names, refs, roots, deps, inline, optref, outputs, cached, included, srcpath,
               nglobs):
    """_build_ltcg's compile and link, when its result is not in the cache: model and env_model are the (path, text)
    of the copy and of env.cpp, written only now (a cache hit needs neither file)"""
    (copy, text), (envsrc, env_text) = model, env_model
    open(copy, 'w').write(text)
    open(envsrc, 'w').write(env_text)
    # /Z7: the file's debug records name its static data in the link's PDB (static_symbols); the code is the same
    cl(['/GL', '/Z7', '/Dprivate=public', '/Dprotected=public', '/showIncludes'], os.path.join(d, 'src.obj'), copy)
    cl(['/GL'], os.path.join(d, 'env.obj'), envsrc)
    passes = 0
    while True:
        for attempt in range(3):
            for stale in ('t.pe', 't.map', 't.pdb', 't.statics'):
                if os.path.exists(os.path.join(d, stale)):
                    os.remove(os.path.join(d, stale))
            stubs = write_stubs(names, os.path.join(d, 'stubs.obj'), refs)
            rsp = os.path.join(d, 'roots.rsp')
            open(rsp, 'w').write(''.join('/INCLUDE:%s\n' % n for n in roots))
            r = buildcache.run_tool([os.path.join(BIN, 'link.exe'), '/nologo', '/LTCG', '/NODEFAULTLIB', '/FORCE:UNRESOLVED',
                                '/ENTRY:VerifyLtcgStub', '/OPT:REF' if optref else '/OPT:NOREF', '/OPT:NOICF',
                                '/MAP:' + os.path.join(d, 't.map'), '/DEBUG', '/INCREMENTAL:NO', '/XEX:NO',
                                '/PDB:' + os.path.join(d, 't.pdb'), inline] + (['@' + rsp] if optref else []) +
                               ['/OUT:' + os.path.join(d, 't.pe'), os.path.join(d, 'src.obj')]
                               + [obj for obj, _ in deps] + [os.path.join(d, 'env.obj')] + ([stubs] if stubs else []),
                               env=env)
            dup = set(re.findall(r'stubs\.obj : error LNK2005: .*?\((\S+)\) already defined', r.stdout))
            unres = unresolved_symbols(r.stdout)
            if not dup and not unres:
                break
            # a root nothing defines (a phantom's fallback the copy lacks): dropped, never stubbed
            bad = unres & set(roots)
            roots = [x for x in roots if x not in bad]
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
    write_statics(outputs['.statics'], pdb_static_data(pdb, 'src.obj'))
    os.remove(pdb)
    if cached and all(os.path.exists(p) for p in outputs.values()):
        buildcache.store(cached, outputs, dict(deps=buildcache.deps_of(included), source=srcpath))
    return (image_reader(image), map_funcs(os.path.join(d, 't.map'), {os.path.basename(obj) for obj, _ in deps}),
            nglobs)


def compare_ltcg(ltcg_read, fs, symbol, target, va, absolute_offsets=()):
    """Compare the LTCG image's function matching `symbol` with target bytes at CD2 address va.
    Returns (exact, good_words, target_words), or None if the symbol is not in the image."""
    lt = [a for a, n in fs if symbol_matches(symbol, n)]
    if not lt:
        return None
    a = lt[0]
    nxt = [x for x, _ in fs if x > a]
    return compare_at(ltcg_read, a, nxt[0] if nxt else None, target, va, absolute_offsets)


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
    config/matched_functions.json). Returns (build_ltcg's result, escapes)."""
    optref = OPT_REF if optref is None else optref
    fn_escapes = function_escapes(funcs, plain_obj, read, manifest) if optref else None
    escapes = model_escapes(funcs, plain_obj, read, sizes)
    while True:
        lt = build_ltcg(srcpath, plain_obj, consts, d, env, extra_flags, deps, escapes, funcs, fn_escapes, optref, src)
        more = escapes | model_escapes(funcs, plain_obj, read, sizes, (lt[0], lt[1], os.path.join(d, 't.map')))
        if more == escapes:
            return lt, escapes
        escapes = more


def check_file(src, funcs, read, env, d, srcpath=None, out=print, manifest=None):
    """Build one source file under LTCG (srcpath: a modified copy, for the self-test) and compare its functions.
    manifest: the one dependencies() reads (default: config/matched_functions.json).
    Returns dict(results [(entry, plain_exact, ltcg_exact)], entries, problems, known, nref, escapes) or None on a build
    error; escapes: the data globals the model took the address of (build_model);
    entries/problems: the reference check of the functions exact only under LTCG."""
    os.makedirs(d, exist_ok=True)
    srcpath = srcpath or os.path.join(ROOT, src)
    plain = os.path.join(d, 'plain.obj')
    r = buildcache.compile(plain_command(src, plain, srcpath), env)
    if r.returncode:
        out('%s: COMPILE ERROR\n%s' % (src, r.stdout + r.stderr))
        return None
    consts = direct_constants(read, funcs)
    sizes = compile_sizes(src, d, env, srcpath)
    try:
        deps = dependencies(src, plain, d, env, manifest)
        (ltcg_read, fs, nglobs), escapes = build_model(
            srcpath, plain, funcs, read, consts, d, env, sizes,
            extra_flags=['/I' + os.path.dirname(os.path.join(ROOT, src))] + file_flags(src), deps=deps, src=src,
            manifest=manifest)
    except RuntimeError as e:
        out('%s: %s' % (src, e))
        return None
    compiled = list(coff.functions(plain))
    names = StaticNames(d, plain, sizes)
    syms = names.symbols
    robj = names.plain_object()
    res = dict(results=[], entries=[], problems=[], known={}, nref=0, reached=[], escapes=sorted(escapes))
    for f in funcs:
        hit = [n for n, _, _ in compiled if symbol_matches(f['symbol'], n)]
        if hit and f.get('matching', True):
            res['known'][relocs.known_key(src, hit[0], names)] = int(f['address'], 16)
    out('%s  (%d globals escaped, %d constants registered, %d matched callee(s) from %d file(s))'
        % (src, nglobs, len(consts), sum(len(taken) for _, taken in deps), len(deps)))
    for f in funcs:
        va, size = int(f['address'], 16), f['size']
        target = read(va, size)
        found = [(n, c, rel) for n, c, rel in compiled if symbol_matches(f['symbol'], n)]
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
            a = [x for x, nm in fs if symbol_matches(f['symbol'], nm)][0]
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

def whole_sources():
    """The repository's game sources CD2 built with /GL (ltcg_built), outside the middleware, in a stable order"""
    out = []
    for dirpath, _, files in os.walk(os.path.join(ROOT, 'src')):
        for n in files:
            src = os.path.relpath(os.path.join(dirpath, n), ROOT).replace(os.sep, '/')
            if src.endswith('.cpp') and not src.startswith(MIDDLEWARE_ROOT) and ltcg_built(src):
                out.append(src)
    return sorted(out)


def whole_tag(src):
    """The base name of src's objects in the whole-program model, unique in the link (its map and PDB name objects by
    their base name)"""
    return re.sub(r'\W', '_', os.path.splitext(src)[0])


def whole_object(src, d, env, escapes=None, ref=None):
    """src's objects for the whole-program model, in d: its plain object (the plain gate's command, so usually from the
    cache) and the /GL object of a copy with an escape array of its own name, as build_ltcg compiles it (escapes: the
    data globals whose address the model takes; None takes every one's). ref: None for the NOREF model, else the
    /OPT:REF model's dict(phantoms=plan_phantoms(), fn_escapes={source: function_escapes()}, manifest): src's copy takes
    the address of its fn_escapes only and gets the phantoms the plan hosts in it. The /GL object is cached, keyed by
    the copy's text, the flags and every file its compile opened. Returns (plain, /GL object, the /INCLUDE roots the
    copy needs: its phantoms, the fallback roots of the phantoms that cannot be written, its kept virtuals)."""
    tag = whole_tag(src)
    plain = os.path.join(d, tag + '_plain.obj')
    r = buildcache.compile(plain_command(src, plain), env)
    if r.returncode:
        raise RuntimeError('%s: compile error\n%s' % (src, r.stdout + r.stderr))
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
        virt = set(virtual_functions(plain))
        roots = proots + [publicized(n) for n in fallback]
        for f in ref['manifest']['files'].get(src, []):
            n = next((n for n in names if symbol_matches(f['symbol'], n)), None)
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
    roots = (sorted({n for _, _, rs in made.values() for n in rs}) + list(ENV_ROOTS) + list(PROBE_ROOTS)
             if optref else [])
    envsrc, envobj = os.path.join(d, 'env.cpp'), os.path.join(d, 'env.obj')
    open(envsrc, 'w').write(env_source('the whole program', consts, probe=optref))
    r = buildcache.run_tool([os.path.join(BIN, 'cl.exe')] + FLAGS + ['/GL', '/Fo' + envobj, envsrc], env=env)
    if r.returncode:
        raise RuntimeError('env.cpp: compile error\n%s' % (r.stdout + r.stderr))
    t1 = time.time()
    defined = set().union(*(defined_symbols(p) for p, _ in built.values()))
    names = set().union(*(undefined_symbols(p) for p, _ in built.values())) - defined
    refs = sorted(set().union(*(set(virtual_functions(p)) | set(script_methods(p)) | set(varied_argument_functions(p))
                                for p, _ in built.values())))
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
            env_model=buildcache.file_sha(envsrc), link_order=LINK_ORDER, link=WHOLE_LINK_OUTPUT,
            objects=[[os.path.basename(o), buildcache.file_sha(o)] for _, o in built.values()],
            **(dict(roots=roots) if optref else {}))))
    # the gate, its self-test and `facts.py verify` link the same program at once: one links, the others reuse it
    with buildcache.building(cached) if cached else contextlib.nullcontext():
        if cached:
            if buildcache.lookup(cached) is not None and buildcache.restore(cached, {'.pe': outputs['.pe'], '.map': outputs['.map']}):
                buildcache.count('whole_hits')
                return (image_reader(outputs['.pe']), map_functions(outputs['.map']), {s: p for s, (p, _) in built.items()},
                        dict(compile=round(t1 - t0, 1), link=0.0, inline=inline or 'c2 default'))
            buildcache.count('whole_misses')
        return _link_whole(d, env, built, envobj, names, refs, roots, inline, target, optref, outputs, cached, t0, t1)


def _link_whole(d, env, built, envobj, names, refs, roots, inline, target, optref, outputs, cached, t0, t1):
    """build_whole's link, when its result is not in the cache"""
    passes = 0
    while True:
        for attempt in range(3):
            for stale in outputs.values():
                if os.path.exists(stale):
                    os.remove(stale)
            stubs = write_stubs(names, os.path.join(d, 'stubs.obj'), refs)
            args = ['/nologo', '/LTCG', '/NODEFAULTLIB', '/FORCE:UNRESOLVED', '/ENTRY:VerifyLtcgStub',
                    '/OPT:REF' if optref else '/OPT:NOREF', '/OPT:NOICF', '/MAP:' + outputs['.map'],
                    '/INCREMENTAL:NO', '/XEX:NO'] + ([inline] if inline else []) + [
                    '/OUT:' + outputs['.pe']] + [o for _, o in built.values()] + [envobj] + (
                    [stubs] if stubs else [])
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


def whole_constants(read, manifest):
    """The constant registrations of the whole-program model: those of every source's functions"""
    return direct_constants(read, [f for s in whole_sources() for f in manifest['files'].get(s, [])])


def file_escapes(src, funcs, read, env, d, manifest=None, optref=None):
    """The escapes of src's per-file model, as check_file builds it (build_model; optref: the /OPT:REF model, default
    OPT_REF). A file whose functions are all exact in the plain build names them without an LTCG build."""
    os.makedirs(d, exist_ok=True)
    plain = os.path.join(d, 'plain.obj')
    r = buildcache.compile(plain_command(src, plain), env)
    if r.returncode:
        raise RuntimeError('%s: compile error\n%s' % (src, r.stdout + r.stderr))
    sizes = compile_sizes(src, d, env)
    compiled = list(coff.functions(plain))

    def plain_exact(f):
        found = [(c, rel) for n, c, rel in compiled if symbol_matches(f['symbol'], n)]
        return bool(found) and coff.compare(found[0][0], read(int(f['address'], 16), f['size']), found[0][1])[0]
    if all(plain_exact(f) for f in funcs):
        return model_escapes(funcs, plain, read, sizes)
    deps = dependencies(src, plain, d, env, manifest)
    return build_model(os.path.join(ROOT, src), plain, funcs, read, direct_constants(read, funcs), d, env, sizes,
                       extra_flags=['/I' + os.path.dirname(os.path.join(ROOT, src))] + file_flags(src), deps=deps,
                       optref=optref, src=src, manifest=manifest)[1]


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
    os.makedirs(d, exist_ok=True)

    def one(src):
        plain = os.path.join(d, whole_tag(src) + '_plain.obj')
        r = buildcache.compile(plain_command(src, plain), env)
        if r.returncode:
            raise RuntimeError('%s: compile error\n%s' % (src, r.stdout + r.stderr))
        return function_escapes(manifest['files'][src], plain, read, manifest)
    srcs = [s for s in whole_sources() if manifest['files'].get(s)]
    with concurrent.futures.ThreadPoolExecutor(max_workers=WORKERS) as pool:
        return dict(zip(srcs, pool.map(one, srcs)))


def whole_discarded(manifest, sources, fs, plains):
    """[(source, decorated name)]: the manifest functions the whole-program model keeps by phantoms (not the virtuals
    it roots) that its image fs lacks"""
    have = sorted({n for _, n, _ in fs})

    def in_image(symbol):  # a C++ symbol names a function by its prefix: the candidates sort right after it
        i = bisect.bisect_left(have, symbol)
        if not symbol.startswith('?'):
            return i < len(have) and have[i] == symbol
        while i < len(have) and have[i].startswith(symbol):
            if symbol_matches(symbol, have[i]):
                return True
            i += 1
        return False
    out = []
    for src in sources:
        names = [n for n, _, _ in coff.functions(plains[src])]
        virt = set(virtual_functions(plains[src]))
        for f in manifest['files'].get(src, []):
            n = next((n for n in names if symbol_matches(f['symbol'], n)), None)
            if n is None or (n in virt and not n.startswith('??1')):
                continue
            if not in_image(f['symbol']):
                out.append((src, n))
    return out


def check_whole(env, d, manifest, consts, judge, inline=None, escapes=None, optref=None, fn_escapes=None):
    """Build the whole-program model and judge every manifest function of its sources: judge(entry, read function for
    our image, our address, the next function's address or None, absolute offsets) -> (exact, words). escapes: the data
    globals whose address the model takes (whole_escapes; None takes every one's). optref (default OPT_REF): the
    /OPT:REF model, with the reference plan in use (current_reference_plan) and fn_escapes ({source: the functions its
    copy takes the address of}, whole_function_escapes). Returns dict(rows [dict(source, address, size, symbol, tracked,
    ltcg_only, whole, words, object)], times, sources, constants)."""
    sources = whole_sources()
    optref = OPT_REF if optref is None else optref
    ref = dict(phantoms=plan_phantoms(current_reference_plan()), fn_escapes=fn_escapes or {}, manifest=manifest)
    ltcg_read, fs, plains, times = build_whole(sources, consts, d, env, inline, escapes, optref, ref)
    lost = whole_discarded(manifest, sources, fs, plains) if optref else []
    if lost:
        # a kept function the first link discards gets a phantom, and the model is linked again, as build_ltcg does:
        # CD2 keeps it out of line, so CD2's program referenced it more than the model's (cLOD4Environment's
        # ~cVectorip: one call in CD2 and in the program, which the once-referenced bonus expands)
        phantoms = {s: dict(p) for s, p in ref['phantoms'].items()}
        for src, name in lost:
            phantoms.setdefault(src, {})[name] = 1
        ltcg_read, fs, plains, again = build_whole(sources, consts, d, env, inline, escapes, optref,
                                                   dict(ref, phantoms=phantoms))
        times = dict(again, compile=times['compile'] + again['compile'], link=times['link'] + again['link'])
    starts = sorted({a for a, _, _ in fs})
    rows = []
    for src in sources:
        own = (whole_tag(src) + '.obj').lower()
        compiled = list(coff.functions(plains[src]))
        for f in manifest['files'].get(src, []):
            found = [(n, c, rel) for n, c, rel in compiled if symbol_matches(f['symbol'], n)]
            absolute = getattr(found[0][2], 'absolute', ()) if found else ()
            # a COMDAT appears once, under the object whose copy the linker kept: the file's own copy first
            hits = ([(a, o) for a, n, o in fs if o.lower() == own and symbol_matches(f['symbol'], n)] or
                    [(a, o) for a, n, o in fs if symbol_matches(f['symbol'], n)])
            row = dict(source=src, address=f['address'], size=f['size'], symbol=f['symbol'],
                       tracked=f.get('matching', True), ltcg_only=bool(f.get('ltcg')))
            if hits:
                a, obj = hits[0]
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
        res = check_whole(env, work, manifest, whole_constants(read, manifest), game_judge(read),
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
                          game_judge(read), inline, escapes, fn_escapes=fn_escapes)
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
