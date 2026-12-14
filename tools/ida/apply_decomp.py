r"""Apply tools/idb_export.py's export to a Crackdown 2 IDB (IDAPython, IDA 9.x, PowerPC with Hex-Rays).

It runs in any IDA database of default_patched.xex (the title-update build), whatever its name, and refuses any other:
the export carries the image's entry point and hashes of matched functions' bytes, and the database's bytes must
agree. Back the database up first. Every layer can run again after a new export: what a layer changes at an address
is logged in the netnode '$ cd2 decomp' before its first change there, and revert() restores it.

usage, in IDA: File > Script file... runs every layer on build/cd2/idb beside this script's repository, then the
Hex-Rays pass over the first 1000 functions. From IDAPython (an IDA MCP session):
    exec(open(r'<repo>\tools\ida\apply_decomp.py').read())
    apply()                                  every layer; apply(['names', 'comments']) for some
    apply(['comments'], function_source=False)   function comments without the function's code (or set
                                             FUNCTION_SOURCE = False below for every run, File > Script file too)
    hexrays(limit=1000)                      the Hex-Rays pass, resumable: call until it reports left 0
    revert()                                 every logged address back to its state before the first sync
Layers, in order:
  types     types.pdb's types, through IDA's PDB plugin with its names left out (they would land outside the image
            anyway). The plugin skips names the database has, so the types an earlier sync imported are set aside
            first and their ordinals made aliases of the new definitions (layer_types)
  layouts   each struct whose imported layout differs from the compiler's (the import recomputes layouts and loses a
            16-byte alignment) rebuilt as a fixed-layout struct with the compiler's offsets and size
  vtables   <Class>_vtbl structs from the exported tables, named after the slots' methods, with the slots' prototypes
            (IDA's own from the PDB put a hidden return pointer after `this`; CD2's compiler passes it first)
  bounds    a matched function's end set to its matched size where no other function or chunk lies in between
  names     matched functions take their compiled name, whatever name they had (the old one goes in the comment);
            the names their references and data give other addresses replace only IDA's own names (dummies, string
            labels, j_ thunk names) or a name this sync set; a name taken elsewhere gets IDA's _N suffix (it still
            demangles)
  protos    prototypes, built through the type API from the export's type trees; a class or struct returned by value
            comes back through a hidden pointer in r3 (CD2's compiler always does so); a float return is declared
            double unless FLOAT_RETURN_DOUBLE is False (Hex-Rays for PowerPC reads a float in f1 as half the register)
  data      the types of globals and vtables at their addresses, where IDA has no code there, and a comment naming
            the file that defines each
  frames    stack frame members named and typed after the stack locals (the disassembly's var_20 reads it)
  comments  each matched function's source in its function comment (Hex-Rays prints it above the pseudocode; with
            function_source False the comment holds only its file, line and match), and for the functions whose
            plain code is CD2's, each source line above its first instruction
The Hex-Rays pass (hexrays()) sets, per function, the user settings Hex-Rays keeps: stack locals' names, types and
comments; each source line as a comment on its statement; number formats (hex, enumerators) where the statement's
source line writes them; goto labels. Union member selections are not set (hexrays() says why). Optimized code has no
records of the locals it keeps in registers; collapsed items (iflags) and user-defined call types have nothing in the
source to come from, and the pass leaves them alone. Casts the source writes (or an inline accessor's body does) are
set where they pin one expression. With hrtng installed, turn its autorename off (DISABLE_AUTORENAME = YES): it names a
variable after the comment on its assignment.
"""
import bisect, collections, hashlib, json, os, re

import ida_auto, ida_bytes, ida_entry, ida_funcs, ida_hexrays, ida_ida, ida_lines, ida_loader, ida_name, ida_nalt
import ida_frame, ida_idaapi, ida_netnode, ida_pro, ida_segment, ida_typeinf

NODE = '$ cd2 decomp'
MARK, END_MARK = '[cd2-decomp]', '[/cd2-decomp]'
LINE_MARK = '//·'  # starts each anterior source line this sync writes
PSEUDO_MARK = '·'  # starts each source line the Hex-Rays pass writes (Hex-Rays prints the // itself)
DUMMY = re.compile(r'^(sub|nullsub|j_sub|off|dword|word|byte|qword|unk|loc|locret|flt|dbl|stru|asc|xmmword|'
                   r'funcs|jpt|def|algn)_[0-9A-Fa-f]+(_\d+)?$')
PDB_BASE = 0x10000000  # no CD2 segment lies there: the PDB's names cannot land on anything
MAX_COMMENT = 64 * 1024
STALE = '__cd2_stale'  # the suffix of a type set aside during an import (layer_types)
LAYERS = ('types', 'layouts', 'vtables', 'bounds', 'names', 'protos', 'data', 'frames', 'comments')
# False: a function comment says where the function's source is and how it matches, without the code itself (the
# source lines on statements and instructions still go in)
FUNCTION_SOURCE = True
# True: a function returning float is declared returning double. The value comes back in f1, which holds it as a double,
# and Hex-Rays for PowerPC reads a 4-byte float return as half of that register (double v3; return *(&v3 + 1);); as
# double it reads `return this->m_fMaxSpeed;`. The source's float stays in the function's (demangled) name
FLOAT_RETURN_DOUBLE = True
_here = globals().get('__file__')
EXPORT = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(_here)))), 'build', 'cd2',
                      'idb') if _here else None


def guard(ex):
    """Refuse a database of another image: its entry point and the bytes of the export's sample functions must be
    CD2's (tools/idb_export.py image_identity)"""
    img = ex.get('image') or {}
    entries = {ida_entry.get_entry(ida_entry.get_entry_ordinal(i)) for i in range(ida_entry.get_entry_qty())}
    if img.get('entry') not in entries | {ida_ida.inf_get_start_ea(), ida_ida.inf_get_main()}:
        raise RuntimeError('%X is not an entry point of this database: it is not of default_patched.xex'
                           % (img.get('entry') or 0))
    bad = [ea for ea, size, digest in img.get('functions', ())
           if hashlib.sha256(ida_bytes.get_bytes(ea, size) or b'').hexdigest() != digest]
    if bad or not img.get('functions'):
        raise RuntimeError('%d of %d sample functions differ from default_patched.xex (first at %X): this database is '
                           'of another image, or its bytes were patched' % (len(bad), len(img.get('functions', ())),
                                                                            bad[0] if bad else 0))


# ---- the log of what each address held before the first sync

class Log:
    def __init__(self):
        self.node = ida_netnode.netnode(NODE, 0, True)
        blob = self.node.getblob(0, 'L')
        self.data = json.loads(blob.decode('utf-8')) if blob else {}
        for k in ('before', 'named', 'lines', 'state', 'types'):
            self.data.setdefault(k, {})

    def save(self):
        self.node.delblob(0, 'L')
        self.node.setblob(json.dumps(self.data).encode('utf-8'), 0, 'L')

    def keep(self, ea, what, value):
        """Record value as ea's `what` before the first change (later calls keep the first)"""
        self.data['before'].setdefault('%X' % ea, {}).setdefault(what, value)


def type_blob(ea):
    t = ida_typeinf.tinfo_t()
    if not ida_nalt.get_tinfo(t, ea):
        return None
    r = t.serialize()
    return [r[0].hex(), (r[1] or b'').hex()] if r else None


def func_comment(ea):
    f = ida_funcs.get_func(ea)
    return (ida_funcs.get_func_cmt(f, False) or '') if f else ''


def extra_lines(ea):
    out, i = [], 0
    while True:
        s = ida_lines.get_extra_cmt(ea, ida_lines.E_PREV + i)
        if s is None:
            return out
        out.append(s)
        i += 1


# ---- types from the export's trees (tools/cvsyms.py)

class Types:
    def __init__(self):
        self.til, self.cache, self.missing = ida_typeinf.get_idati(), {}, set()

    def parse(self, decl):
        """A primitive type by its C name"""
        if decl not in self.cache:
            t = ida_typeinf.tinfo_t()
            if decl == 'void':
                t = ida_typeinf.tinfo_t(ida_typeinf.BT_VOID)
            elif ida_typeinf.parse_decl(t, self.til, decl + ' __cd2_x;', ida_typeinf.PT_SIL) is None:
                t = None
            self.cache[decl] = t
        t = self.cache[decl]
        return ida_typeinf.tinfo_t(t) if t is not None else None

    def blob(self, size):
        if size == 4 or not size:
            return self.parse('unsigned int')
        x = ida_typeinf.tinfo_t()
        x.create_array(self.parse('unsigned char'), size)
        return x

    def get(self, t):
        if 'p' in t:
            return self.parse(t['p']) or self.blob(4)
        if 'n' in t:
            x = ida_typeinf.tinfo_t()
            if x.get_named_type(self.til, t['n']):
                return x
            # a type our headers only declare: a forward declaration, as in the source (a later import defines it)
            self.missing.add(t['n'])
            kind = dict(union=ida_typeinf.BTF_UNION, enum=ida_typeinf.BTF_ENUM).get(t.get('k'), ida_typeinf.BTF_STRUCT)
            if x.create_forward_decl(self.til, kind, t['n']) == ida_typeinf.TERR_OK:
                return x
            return self.blob(t.get('s') or 4)
        if 'ptr' in t or 'ref' in t:
            inner = self.get(t.get('ptr') or t.get('ref'))
            x = ida_typeinf.tinfo_t()
            x.create_ptr(inner)
            return x
        if 'c' in t or 'v' in t:
            x = self.get(t.get('c') or t.get('v'))
            if 'c' in t:
                x.set_const()
            else:
                x.set_volatile()
            return x
        if 'a' in t:
            elem = self.get(t['a'])
            n = t['s'] // elem.get_size() if elem.get_size() and elem.get_size() != ida_typeinf.BADSIZE else 0
            x = ida_typeinf.tinfo_t()
            x.create_array(elem, n)
            return x
        if 'f' in t:
            return self.func(t['f']) if t['f'] else self.blob(4)
        return self.blob(t.get('blob', 4))

    def func(self, proto, params=()):
        """A function type: `this` first (named), then the arguments, named after the parameter records that hold
        them (a record is missing for an argument the code never reads); a class or struct returned by value comes
        back through a hidden pointer in r3"""
        ftd = ida_typeinf.func_type_data_t()
        ftd.set_cc(ida_typeinf.CM_CC_ELLIPSIS if proto['varargs'] else ida_typeinf.CM_CC_FASTCALL)
        ret = proto['ret']
        hidden = 'n' in ret and ret.get('k') in ('class', 'struct', 'union')
        args = []
        if hidden:
            p = ida_typeinf.tinfo_t()
            p.create_ptr(self.get(ret))
            ftd.rettype = p
            args.append(('result', p, ida_typeinf.FAI_RETPTR))
        elif FLOAT_RETURN_DOUBLE and ret.get('c', ret) == {'p': 'float'}:
            ftd.rettype = self.parse('double')
        else:
            ftd.rettype = self.get(ret)
        names = [p['name'] for p in params]
        if proto['this'] is not None:
            this = proto['this'].get('c', proto['this'])  # `X *const this` reads better as `X *this`
            args.append(('this', self.get(this), 0))
            names = names[1:] if names and names[0] == 'this' else names
        for i, a in enumerate(proto['args']):
            n = names[i] if i < len(names) and names[i] not in ('this', '__formal') else ''
            args.append((n, self.get(a), 0))
        for n, t, flags in args:
            fa = ida_typeinf.funcarg_t()
            fa.name, fa.type, fa.flags = n, t, flags
            ftd.push_back(fa)
        x = ida_typeinf.tinfo_t()
        x.create_func(ftd)
        return x


# ---- the layers

def load(export_dir):
    with open(os.path.join(export_dir, 'export.json'), encoding='utf-8') as fh:
        return json.load(fh)


_split = [None, {}]  # (the export's sources, {file: its lines})


def source_lines(sources, rel):
    """sources[rel] split into lines, once per file of the export in use (the passes ask for single lines tens of
    thousands of times; splitting the whole file for each made as many copies of it)"""
    if _split[0] is not sources:
        _split[0], _split[1] = sources, {}
    lines = _split[1].get(rel)
    if lines is None:
        lines = _split[1][rel] = sources.get(rel, '').split('\n')
    return lines


def type_names(til):
    """{name: ordinal} of the database's local types"""
    out = {}
    for i in range(1, ida_typeinf.get_ordinal_limit(til)):
        n = ida_typeinf.get_numbered_type_name(til, i)
        if n:
            out[n] = i
    return out


def layer_types(ex, log, out):
    """Import types.pdb's types. The PDB plugin skips a name the database already has, and the database refers to a
    type by its ordinal, so a type an earlier sync imported (or declared forward) is set aside under another name
    first, keeping its ordinal, and after the import that ordinal becomes an alias of the new definition: whatever
    referred to the old one (a prototype, a member, a variable) now refers to the new one."""
    pdb = ex.get('pdb')
    if not pdb or not os.path.exists(pdb):
        out['types'] = 'no types.pdb in the export'
        return
    til = ida_typeinf.get_idati()
    state = log.data['state']
    stale = {}
    for name in state.get('imported', []):
        t = ida_typeinf.tinfo_t()
        o = ida_typeinf.get_type_ordinal(til, name)
        if o and name not in log.data['types'] and t.get_named_type(til, name) and \
                t.rename_type(name + STALE) == ida_typeinf.TERR_OK:
            stale[name] = o
    before = type_names(til)
    names_before = ida_name.get_nlist_size()
    n = ida_netnode.netnode('$ pdb', 0, True)
    n.altset(0, PDB_BASE)  # PDB_DLLBASE_NODE_IDX
    n.supset(0, pdb)  # PDB_DLLNAME_NODE_IDX
    n.altset(2, 1)  # types only: the plugin then clears its load-names flag
    # the plugin checks a PDB against the CodeView record the loader keeps of the image (GUID and age) and refuses
    # ours, which is not the game's: set the record aside for the call, and put it back exactly
    pe = ida_netnode.netnode('$ PE header', 0, False)
    record = pe.getblob(0, 's') if pe != ida_netnode.BADNODE else None
    try:
        if record:
            pe.delblob(0, 's')
        ida_loader.load_and_run_plugin('pdb', 3)  # PDB_CC_USER_WITH_DATA
    finally:
        if record:
            pe.setblob(record, 0, 's')
        n.altdel(2)
    if record and pe.getblob(0, 's') != record:
        raise RuntimeError("the image's CodeView record was not restored")
    ida_auto.auto_wait()
    after = type_names(til)
    added = [k for k in after if k not in before]
    updated = kept = 0
    for name, o in stale.items():
        fresh = after.get(name)
        if fresh:
            ida_typeinf.del_numbered_type(til, o)
            ida_typeinf.set_type_alias(til, o, fresh)
            updated += 1
        else:  # the export no longer has it: it stays as it was
            t = ida_typeinf.tinfo_t()
            if t.get_named_type(til, name + STALE):
                t.rename_type(name)
            kept += 1
    state['imported'] = sorted((set(state.get('imported', [])) | set(added)) - set(log.data['types']))
    state['types_pdb'] = pdb
    out['types'] = dict(new=len(added) - updated, updated=updated, kept=kept,
                        names_added=ida_name.get_nlist_size() - names_before)


def vtable_class(name):
    """(class, base or None) of a vtable's mangled name, from IDA's demangler"""
    d = ida_name.demangle_name(name, ida_name.MNG_SHORT_FORM) or ''
    m = re.match(r"^(?:const )?(.*)::`vftable'(?:\{for `(.*)'\})?$", d)
    return (m.group(1), m.group(2)) if m else (None, None)


def vtable_struct(vt):
    """The name of the struct of an exported vtable: <Class>_vtbl for a class's primary table, <Class>_<Base>_vtbl
    for the one it has for a base"""
    cls, base = vtable_class(vt['name'])
    if cls is None:
        return None
    return cls + '_vtbl' if base is None else '%s_%s_vtbl' % (cls, base)


def method_name(name):
    if name.startswith(('??_G', '??_E')):
        return '__vecDelDtor'
    if name.startswith('??1'):
        return 'dtor'
    if name.startswith('?') and not name.startswith('??'):
        m = name[1:].split('@', 1)[0]
        if re.match(r'^[A-Za-z_]\w*$', m):
            return m
    if not name.startswith('?'):
        return name if re.match(r'^[A-Za-z_]\w*$', name) else None
    return None


def fixed_layout(name, lay, til, fixed=()):
    """The struct `name` with the compiler's layout lay (the export's layouts), as a fixed-layout udt; None when it
    already has it (or is not in the database). Members matched by name (a base by its type) take the compiler's
    offset; the others (an anonymous union, which the compiler's records flatten into its members) move as the
    matched member before them did. A member whose type is in `fixed` (a layout fixed before) takes its new size; an
    empty base keeps its 0 bytes."""
    t = ida_typeinf.tinfo_t()
    u = ida_typeinf.udt_type_data_t()
    if not t.get_named_type(til, name) or not t.is_udt() or not t.get_udt_details(u):
        return None
    want = {('member', '__vftable') if what == 'vfptr' else (what, nm): off for what, nm, off in lay['members']}
    members, delta, changed = [], 0, t.get_size() != lay['size']
    for i in range(u.size()):
        m = ida_typeinf.udm_t(u[i])
        off = want.get(('base', str(m.type)) if m.is_baseclass() else ('member', str(m.name)))
        if off is None:
            off = m.offset + delta
        else:
            delta = off - m.offset
        if off != m.offset:
            m.offset, changed = off, True
        size = m.type.get_size()
        if str(m.type) in fixed and m.size and size not in (0, ida_typeinf.BADSIZE) and size * 8 != m.size:
            m.size, changed = size * 8, True
        members.append(m)
    if not changed:
        return None
    nu = ida_typeinf.udt_type_data_t()
    for m in sorted(members, key=lambda m: m.offset):
        nu.push_back(m)
    nu.is_union, nu.pack = u.is_union, u.pack
    nu.taudt_bits = u.taudt_bits | ida_typeinf.TAUDT_FIXED
    nu.total_size = nu.unpadded_size = lay['size']
    x = ida_typeinf.tinfo_t()
    return x if x.create_udt(nu, ida_typeinf.BTF_UNION if u.is_union else ida_typeinf.BTF_STRUCT) else False


def layer_layouts(ex, log, out, types, dry_run=False):
    """Hold every struct IDA's PDB import made to the compiler's layout: the import recomputes layouts from the
    members and loses an alignment the compiler kept (Equip::cCWFirearm ends 8 bytes early, so each class derived
    from it starts its members 8 bytes early). A wrong one becomes a fixed-layout struct with the compiler's offsets and
    size. A class holds its bases and members, so the passes repeat until none changes."""
    fixed, failed = set(), set()
    for _ in range(8):
        changed = 0
        for name, lay in ex.get('layouts', {}).items():
            if lay.get('virtual') or name in failed:
                continue
            x = fixed_layout(name, lay, types.til, fixed)
            if x is None:
                continue
            if x is False or (not dry_run and x.set_named_type(types.til, name, ida_typeinf.NTF_REPLACE)
                              != ida_typeinf.TERR_OK):
                failed.add(name)
                continue
            fixed.add(name)
            changed += 1
        if not changed or dry_run:
            break
    out['layouts'] = dict(fixed=len(fixed), failed=sorted(failed)[:20], failed_count=len(failed))


def layer_vtables(ex, log, out, types):
    made = typed = 0
    for vt in ex['vtables']:
        cls, base = vtable_class(vt['name'])
        sname = vtable_struct(vt)
        if sname is None:
            continue
        udt = ida_typeinf.udt_type_data_t()
        seen = {}
        for s in sorted(vt['slots'], key=lambda s: s['off']):
            m = method_name(s['name']) or 'slot%X' % s['off']
            seen[m] = seen.get(m, 0) + 1
            if seen[m] > 1:
                m = '%s_%d' % (m, seen[m] - 1)
            pt = ida_typeinf.tinfo_t()
            pt.create_ptr(types.func(s['proto']) if s['proto'] else types.parse('void'))
            udm = ida_typeinf.udm_t()
            udm.name, udm.type, udm.offset, udm.size = m, pt, s['off'] * 8, 32
            udt.push_back(udm)
        t = ida_typeinf.tinfo_t()
        if not t.create_udt(udt, ida_typeinf.BTF_STRUCT):
            continue
        if t.set_named_type(types.til, sname, ida_typeinf.NTF_REPLACE) != ida_typeinf.TERR_OK:
            continue
        made += 1
        log.data['types'][sname] = True
        if base is None:
            typed += set_vftable(cls, sname, types)
    out['vtables'] = dict(structs=made, classes_typed=typed)


def set_vftable(cls, sname, types):
    """Type class cls's vtable pointer at offset 0 (IDA's PDB import names it __vftable) as sname *"""
    c = ida_typeinf.tinfo_t()
    if not c.get_named_type(types.til, cls) or not c.is_udt():
        return 0
    udt = ida_typeinf.udt_type_data_t()
    if not c.get_udt_details(udt):
        return 0
    for i in range(udt.size()):
        m = udt[i]
        if m.offset == 0 and m.name == '__vftable':
            v = ida_typeinf.tinfo_t()
            v.get_named_type(types.til, sname)
            p = ida_typeinf.tinfo_t()
            p.create_ptr(v)
            return int(c.set_udm_type(i, p) == ida_typeinf.TERR_OK)
    return 0


def layer_bounds(ex, log, out):
    done = skipped = 0
    for e in ex['functions']:
        f = ida_funcs.get_func(e['ea'])
        end = e['ea'] + e['size']
        if f is None or f.start_ea != e['ea'] or f.end_ea >= end:
            continue
        clash = False
        ea = f.end_ea
        while ea < end:
            g = ida_funcs.get_fchunk(ea)
            if g is not None and g.start_ea != f.start_ea and ida_funcs.get_func(ea).start_ea != f.start_ea:
                clash = True
                break
            ea += 4
        if clash:
            skipped += 1
            continue
        log.keep(e['ea'], 'end', f.end_ea)
        if ida_funcs.set_func_end(e['ea'], end):
            done += 1
        else:
            skipped += 1
    ida_auto.auto_wait()
    out['bounds'] = dict(extended=done, skipped=skipped)


def set_name(ea, name, log):
    if ida_name.get_name(ea) == name:
        return True
    ok = ida_name.set_name(ea, name, ida_name.SN_NOWARN | ida_name.SN_NOCHECK | ida_name.SN_FORCE)
    if ok:
        log.data['named']['%X' % ea] = ida_name.get_name(ea)
    return ok


def ours(ea, log):
    """Whether ea's current name is IDA's own (a dummy, a string's label, a jump thunk's j_ name) or the one this sync
    set: a name a person or a script gave it stays"""
    n = ida_name.get_name(ea)
    return (not n or DUMMY.match(n) or not ida_bytes.has_user_name(ida_bytes.get_flags(ea))
            or log.data['named'].get('%X' % ea) == n)


def layer_names(ex, log, out):
    matched = replaced = refs = kept = failed = 0
    for e in ex['functions']:
        if e['kind'] == 'folded':
            continue  # the owner's entry names the address
        ea, old = e['ea'], ida_name.get_name(e['ea'])
        log.keep(ea, 'name', old)
        if old and not DUMMY.match(old) and log.data['named'].get('%X' % ea) != old and old != e['name']:
            replaced += 1
        if set_name(ea, e['name'], log):
            matched += 1
        else:
            failed += 1
    for r in ex['names']:
        ea = r['ea']
        if not ida_bytes.is_mapped(ea):
            continue
        if ida_name.get_name(ea) == r['name']:
            refs += 1
            continue
        if not ours(ea, log):
            kept += 1
            continue
        log.keep(ea, 'name', ida_name.get_name(ea))
        if set_name(ea, r['name'], log):
            refs += 1
        else:
            failed += 1
    out['names'] = dict(matched=matched, replaced=replaced, references=refs, kept_existing=kept, failed=failed)


def apply_func_type(ea, tif, log):
    log.keep(ea, 'type', type_blob(ea))
    return ida_typeinf.apply_tinfo(ea, tif, ida_typeinf.TINFO_DEFINITE)


def layer_protos(ex, log, out, types):
    done = failed = refs = 0
    for e in ex['functions']:
        if 'proto' not in e or e['kind'] == 'folded':
            continue
        try:
            ok = apply_func_type(e['ea'], types.func(e['proto'], e.get('params', ())), log)
        except Exception:
            ok = False
        done += ok
        failed += not ok
    for r in ex['names']:
        if 'proto' in r and ida_bytes.is_code(ida_bytes.get_flags(r['ea'])):
            if log.data['named'].get('%X' % r['ea']) != ida_name.get_name(r['ea']):
                continue  # not named by this sync: its type is someone else's
            try:
                refs += bool(apply_func_type(r['ea'], types.func(r['proto']), log))
            except Exception:
                failed += 1
    out['protos'] = dict(matched=done, references=refs, failed=failed)


def data_place(ea):
    seg = ida_segment.getseg(ea)
    return seg is not None and seg.type != ida_segment.SEG_CODE and not ida_bytes.is_code(ida_bytes.get_flags(ea))


def layer_data(ex, log, out, types):
    """The types of the globals and vtables this sync named, and a comment saying which file defines each"""
    done = skipped = cmts = 0
    todo = [(r['ea'], types.get(r['type']), r.get('file')) for r in ex['names'] if 'type' in r]
    for vt in ex['vtables']:
        t = ida_typeinf.tinfo_t()
        if vtable_struct(vt) in log.data['types'] and t.get_named_type(types.til, vtable_struct(vt)):
            todo.append((vt['ea'], t, vt.get('file')))
    for ea, t, src in todo:
        if not data_place(ea) or log.data['named'].get('%X' % ea) != ida_name.get_name(ea):
            skipped += 1
            continue
        log.keep(ea, 'type', type_blob(ea))
        if ida_typeinf.apply_tinfo(ea, t, ida_typeinf.TINFO_DEFINITE):
            done += 1
        else:
            skipped += 1
        if src:
            old = ida_bytes.get_cmt(ea, False) or ''
            log.keep(ea, 'dcmt', old)
            rest = [s for s in old.split('\n') if s and not s.startswith(MARK)]
            ida_bytes.set_cmt(ea, '\n'.join(['%s defined in %s' % (MARK, src)] + rest), False)
            cmts += 1
    out['data'] = dict(typed=done, skipped=skipped, comments=cmts)


def frame_member(pfn, soff):
    """(index, name, size, type) of the member of pfn's frame at byte offset soff, or None"""
    frame = ida_typeinf.tinfo_t()
    if not ida_frame.get_func_frame(frame, pfn):
        return None
    i = frame.find_udm(soff * 8)
    if i < 0:
        return None
    u = ida_typeinf.udt_type_data_t()
    frame.get_udt_details(u)
    m = u[i]
    # copies: m belongs to u, which goes when this returns
    return (i, str(m.name), m.size // 8, ida_typeinf.tinfo_t(m.type)) if m.offset == soff * 8 else None


def layer_frames(ex, log, out, types):
    """The stack frame members of the matched functions' stack locals, named after them (the disassembly's
    0x70+var_20(r1) reads 0x70+it(r1)) and typed where the member is the type's size or there is none"""
    named = typed = skipped = 0
    for e in ex['functions']:
        pfn = ida_funcs.get_func(e['ea'])
        if e['kind'] == 'folded' or not e.get('locals') or pfn is None or pfn.start_ea != e['ea']:
            continue
        before = log.data['before'].setdefault('%X' % e['ea'], {}).setdefault('frame', {})
        taken = set()
        for loc in e['locals']:
            if loc.get('base') != 'r1':
                skipped += 1
                continue
            soff, name, k = loc['off'], loc['name'], 1
            while name in taken:
                k += 1
                name = '%s_%d' % (loc['name'], k)
            taken.add(name)
            m = frame_member(pfn, soff)
            if str(soff) not in before:
                r = m[3].serialize() if m else None
                before[str(soff)] = [m[1], [r[0].hex(), (r[1] or b'').hex()] if r else None] if m else None
            t = types.get(loc['type'])
            fits = t is not None and (m is None or t.get_size() == m[2])
            if ida_frame.define_stkvar(pfn, name, ida_frame.soff_to_fpoff(pfn, soff), t if fits else m[3]
                                       if m else types.blob(4)):
                named += 1
                typed += fits
            else:
                skipped += 1
    out['frames'] = dict(named=named, typed=typed, skipped=skipped)


def restore_frame(ea, before):
    """Put back the frame members layer_frames renamed, and remove those it added"""
    pfn = ida_funcs.get_func(ea)
    if pfn is None:
        return
    for soff, old in before.items():
        soff = int(soff)
        m = frame_member(pfn, soff)
        if old is None:
            if m:
                ida_frame.delete_frame_members(pfn, soff, soff + m[2])
        else:
            t = ida_typeinf.tinfo_t()
            if old[1]:
                t.deserialize(ida_typeinf.get_idati(), bytes.fromhex(old[1][0]), bytes.fromhex(old[1][1]))
            ida_frame.define_stkvar(pfn, old[0], ida_frame.soff_to_fpoff(pfn, soff), t if old[1] else m[3])


def strip_block(text):
    return re.sub(r'\n?%s.*?%s\n?' % (re.escape(MARK), re.escape(END_MARK)), '', text or '', flags=re.S).strip('\n')


def source_block(e, sources, old_name, code=True):
    """The sync's part of a function comment: where the source is and how it matches, then (code) the source itself"""
    head = '%s %s' % (MARK, e['file'])
    lines = []
    if 'source' in e:
        rel, a, b = e['source']
        text = source_lines(sources, rel)[a - 1:b] if code else []
        indent = min((len(s) - len(s.lstrip()) for s in text if s.strip()), default=0)
        lines = [s[indent:] for s in text]
        head = '%s %s:%d' % (MARK, rel, a)
    kind = dict(plain='exact', ltcg='exact under LTCG', folded='exact (folded)')[e['kind']]
    head += '  (%s)' % kind
    if old_name and not DUMMY.match(old_name) and old_name != e['name']:
        head += '\nwas: ' + old_name
    if e.get('alts'):
        head += '\nalso: ' + ', '.join(e['alts'])
    body = '\n'.join(lines)
    if len(body) > MAX_COMMENT:
        body = body[:MAX_COMMENT] + '\n... (%s)' % head.split('\n')[0][len(MARK) + 1:]
    return head + ('\n' + body if body else '') + '\n' + END_MARK


def layer_comments(ex, log, out, function_source=True):
    sources = ex['sources']
    cmts = lines = 0
    for key in list(log.data['lines']):  # the source lines a previous sync wrote
        clear_lines(int(key, 16))
    log.data['lines'] = {}
    folded = {}
    for e in ex['functions']:
        if e['kind'] == 'folded':
            folded.setdefault(e['ea'], []).append('%s (%s)' % (e['name'], e['file']))
    for e in ex['functions']:
        f = ida_funcs.get_func(e['ea'])
        if f is None or f.start_ea != e['ea'] or e['kind'] == 'folded':
            continue
        old = func_comment(e['ea'])
        log.keep(e['ea'], 'cmt', old)
        before = log.data['before'].get('%X' % e['ea'], {}).get('name')
        rest = strip_block(old)
        text = source_block(dict(e, alts=e.get('alts', []) + folded.get(e['ea'], [])), sources, before, function_source)
        ida_funcs.set_func_cmt(f, text + ('\n' + rest if rest else ''), False)
        cmts += 1
        if e.get('lines') and e['exact']:
            lines += write_lines(e, sources, log)
    out['comments'] = dict(functions=cmts, source_lines=lines)


def clear_lines(ea):
    keep = [s for s in extra_lines(ea) if not s.startswith(LINE_MARK)]
    ida_lines.delete_extra_cmts(ea, ida_lines.E_PREV)
    for i, s in enumerate(keep):
        ida_lines.update_extra_cmt(ea, ida_lines.E_PREV + i, s)


def write_lines(e, sources, log):
    """Each line-table entry's source statement (Lines.statement) above its first instruction"""
    by_ea, lines = {}, Lines(e, sources)
    for off, rel, ln in e['lines']:
        if not lines.text(rel, ln):
            continue
        lo, hi, s = lines.statement(rel, ln)
        by_ea.setdefault(e['ea'] + off, []).append('%s %s: %s' % (LINE_MARK, lines.label(rel, lo, hi), s))
    n = 0
    for ea, ls in sorted(by_ea.items()):
        start = len(extra_lines(ea))
        for i, s in enumerate(ls):
            ida_lines.update_extra_cmt(ea, ida_lines.E_PREV + start + i, s)
        log.data['lines']['%X' % ea] = len(ls)
        n += len(ls)
    return n


def apply(layers=LAYERS, export_dir=None, function_source=None):
    """Run the layers; function_source (default FUNCTION_SOURCE) False keeps the function's code out of its comment"""
    ex = load(export_dir or EXPORT)
    guard(ex)
    log = Log()
    types, out = Types(), {}
    for layer in layers:
        if layer == 'types':
            layer_types(ex, log, out)
            types = Types()  # the new types
        elif layer in ('layouts', 'vtables', 'protos', 'data', 'frames'):
            globals()['layer_' + layer](ex, log, out, types)
        elif layer == 'comments':
            layer_comments(ex, log, out, FUNCTION_SOURCE if function_source is None else function_source)
        elif layer in ('bounds', 'names'):
            globals()['layer_' + layer](ex, log, out)
        log.save()
    if types.missing:
        out['missing_types'] = sorted(types.missing)[:50] + (['...'] if len(types.missing) > 50 else [])
        out['missing_type_count'] = len(types.missing)
        # declared forward here: a later import defines them (layer_types)
        log.data['state']['imported'] = sorted(set(log.data['state'].get('imported', [])) | types.missing)
        log.save()
    return out


# ---- Hex-Rays user settings, resumable

HX_VERSION = 17  # a change to what the pass writes redoes every function


def lvar_settings_data(lv):
    """A function's Hex-Rays local-variable settings (lvar_uservec_t) as plain data; None when they hold what this
    cannot write back exactly (merged variables, locations other than one register or one stack slot)"""
    if lv.lmaps.size():
        return None
    out = []
    for i in range(lv.lvvec.size()):
        v = lv.lvvec[i]
        loc = v.ll.location
        if loc.is_stkoff():
            where = ['s', loc.stkoff()]
        elif loc.is_reg1():
            where = ['r', loc.reg1()]
        else:
            return None
        r = v.type.serialize() if not v.type.empty() else None
        out.append([where, v.ll.defea, v.name, [r[0].hex(), (r[1] or b'').hex()] if r else None, v.cmt, v.size,
                    v.flags])
    return dict(lvvec=out, stkoff_delta=lv.stkoff_delta, ulv_flags=lv.ulv_flags)


def lvar_settings(data):
    lv = ida_hexrays.lvar_uservec_t()
    for where, defea, name, typ, cmt, size, flags in data['lvvec']:
        v = ida_hexrays.lvar_saved_info_t()
        if where[0] == 's':
            v.ll.location.set_stkoff(where[1])
        else:
            v.ll.location.set_reg1(where[1])
        v.ll.defea, v.name, v.cmt, v.size, v.flags = defea, name, cmt, size, flags
        if typ:
            t = ida_typeinf.tinfo_t()
            t.deserialize(ida_typeinf.get_idati(), bytes.fromhex(typ[0]), bytes.fromhex(typ[1]))
            v.type = t
        lv.lvvec.push_back(v)
    lv.stkoff_delta, lv.ulv_flags = data['stkoff_delta'], data['ulv_flags']
    return lv


def map_items(m, prefix):
    """The (key, value) pairs of a Hex-Rays user map, through its iterator functions"""
    out, it = [], getattr(ida_hexrays, prefix + '_begin')(m)
    while it != getattr(ida_hexrays, prefix + '_end')(m):
        out.append((getattr(ida_hexrays, prefix + '_first')(it), getattr(ida_hexrays, prefix + '_second')(it)))
        it = getattr(ida_hexrays, prefix + '_next')(it)
    return out


def numform_data(nf):
    return [nf.flags, ord(nf.opnum), ord(nf.props), nf.serial, ord(nf.org_nbytes), nf.type_name]


def numform(data):
    nf = ida_hexrays.number_format_t()
    nf.flags, nf.opnum, nf.props, nf.serial, nf.org_nbytes, nf.type_name = data
    return nf


def hx_snapshot(ea):
    """Every Hex-Rays user setting of the function at ea that the pass changes, as plain data (hx_restore)"""
    snap = {}
    lv = ida_hexrays.lvar_uservec_t()
    if ida_hexrays.restore_user_lvar_settings(lv, ea) and (lv.lvvec.size() or lv.lmaps.size()):
        snap['lvars'] = lvar_settings_data(lv) or 'complex'
    m = ida_hexrays.restore_user_cmts(ea)
    if m:
        snap['cmts'] = [[k.ea, k.itp, str(v)] for k, v in map_items(m, 'user_cmts')]
        ida_hexrays.user_cmts_free(m)
    m = ida_hexrays.restore_user_numforms(ea)
    if m:
        snap['numforms'] = [[k.ea, k.opnum, numform_data(v)] for k, v in map_items(m, 'user_numforms')]
        ida_hexrays.user_numforms_free(m)
    m = ida_hexrays.restore_user_labels(ea)
    if m:
        snap['labels'] = [[k, str(v)] for k, v in map_items(m, 'user_labels')]
        ida_hexrays.user_labels_free(m)
    m = ida_hexrays.restore_user_unions(ea)
    if m:
        snap['unions'] = [[k, list(v)] for k, v in map_items(m, 'user_unions')]
        ida_hexrays.user_unions_free(m)
    m = ida_hexrays.restore_user_casts(ea)
    if m:
        snap['casts'] = [[k.ea, k.op, [r.hex() if r else '' for r in v.serialize()[:2]]]
                         for k, v in map_items(m, 'user_casts')]
        ida_hexrays.user_casts_free(m)
    return snap


def hx_restore(ea, snap):
    """Write back the Hex-Rays user settings hx_snapshot recorded (a category it did not record had none)"""
    if snap.get('lvars') != 'complex':
        ida_hexrays.save_user_lvar_settings(ea, lvar_settings(snap['lvars']) if snap.get('lvars')
                                            else ida_hexrays.lvar_uservec_t())
    m = ida_hexrays.user_cmts_new()
    for a, itp, text in snap.get('cmts', ()):
        tl = ida_hexrays.treeloc_t()
        tl.ea, tl.itp = a, itp
        ida_hexrays.user_cmts_insert(m, tl, ida_hexrays.citem_cmt_t(text))
    ida_hexrays.save_user_cmts(ea, m)
    ida_hexrays.user_cmts_free(m)
    m = ida_hexrays.user_numforms_new()
    for a, opnum, nf in snap.get('numforms', ()):
        ida_hexrays.user_numforms_insert(m, ida_hexrays.operand_locator_t(a, opnum), numform(nf))
    ida_hexrays.save_user_numforms(ea, m)
    ida_hexrays.user_numforms_free(m)
    m = ida_hexrays.user_labels_new()
    for num, name in snap.get('labels', ()):
        ida_hexrays.user_labels_insert(m, num, name)
    ida_hexrays.save_user_labels(ea, m)
    ida_hexrays.user_labels_free(m)
    m = ida_hexrays.user_unions_new()
    for a, path in snap.get('unions', ()):
        iv = ida_pro.intvec_t()
        for x in path:
            iv.push_back(x)
        ida_hexrays.user_unions_insert(m, a, iv)
    ida_hexrays.save_user_unions(ea, m)
    ida_hexrays.user_unions_free(m)
    m = ida_hexrays.user_casts_new()
    for a, op, typ in snap.get('casts', ()):
        t = ida_typeinf.tinfo_t()
        t.deserialize(ida_typeinf.get_idati(), bytes.fromhex(typ[0]), bytes.fromhex(typ[1]))
        ida_hexrays.user_casts_insert(m, ida_hexrays.citem_locator_t(a, op), t)
    ida_hexrays.save_user_casts(ea, m)
    ida_hexrays.user_casts_free(m)


SEMI_STATEMENTS = {ida_hexrays.cit_expr, ida_hexrays.cit_return, ida_hexrays.cit_goto, ida_hexrays.cit_break,
                   ida_hexrays.cit_continue, ida_hexrays.cit_asm}  # those printed with a semicolon
# those printed with a condition in parentheses, whose closing one takes a comment (ITP_BRACE2); a do loop's comment
# goes after its while (...); (ITP_SEMI: Hex-Rays leaves ITP_BRACE2 there an orphan)
BRACE_STATEMENTS = {ida_hexrays.cit_if, ida_hexrays.cit_for, ida_hexrays.cit_while, ida_hexrays.cit_switch}


def callee_name(e):
    """The bare name of the function a call expression calls (a vtable slot by its member's name), or None"""
    x = e.x
    while x.op == ida_hexrays.cot_cast:
        x = x.x
    if x.op == ida_hexrays.cot_obj:
        name = ida_name.get_short_name(x.obj_ea) or ida_name.get_name(x.obj_ea)
    elif x.op == ida_hexrays.cot_helper:
        name = x.helper
    elif x.op in (ida_hexrays.cot_memptr, ida_hexrays.cot_memref):
        name = member_name(x)
    else:
        name = None
    return re.sub(r'<.*>', '', name.split('(')[0]).rsplit('::', 1)[-1].strip() if name else None


def member_name(e):
    """The name of the member a cot_memptr/cot_memref expression reaches, or None"""
    t = e.x.type.get_pointed_object() if e.op == ida_hexrays.cot_memptr else e.x.type
    u = ida_typeinf.udt_type_data_t()
    i = t.find_udm(e.m * 8)
    return str(u[i].name) if i >= 0 and t.get_udt_details(u) else None


def base_hop(e):
    """Whether a member access only steps into a base class: Hex-Rays reaches an inherited member through one per
    base (this->cCWFirearm.cCWWeapon. ... .m_pPrototype), all at the member's own address"""
    if e.op not in (ida_hexrays.cot_memptr, ida_hexrays.cot_memref):
        return False
    t = e.x.type.get_pointed_object() if e.op == ida_hexrays.cot_memptr else e.x.type
    u = ida_typeinf.udt_type_data_t()
    i = t.find_udm(e.m * 8)
    return i >= 0 and t.get_udt_details(u) and u[i].is_baseclass()


class Calls(ida_hexrays.ctree_visitor_t):
    """The names of the functions an expression calls, and the members and variables it reads: operands
    [(ea, op, 'member' or 'var', name, type)]"""
    def __init__(self, lvars=None):
        ida_hexrays.ctree_visitor_t.__init__(self, ida_hexrays.CV_FAST)
        self.names, self.operands, self.lvars = set(), [], lvars

    def visit_expr(self, e):
        if e.op == ida_hexrays.cot_call:
            name = callee_name(e)
            if name:
                self.names.add(name)
        elif e.op in (ida_hexrays.cot_memptr, ida_hexrays.cot_memref):
            name = member_name(e)
            if name:
                self.operands.append((e.ea, e.op, 'member', name, str(e.type)))
        elif e.op == ida_hexrays.cot_var and self.lvars is not None and e.v.idx < self.lvars.size():
            self.operands.append((e.ea, e.op, 'var', str(self.lvars[e.v.idx].name), str(e.type)))
        return 0


def statement_exprs(i):
    """The expressions a statement itself holds (not those of the statements inside it)"""
    if i.op == ida_hexrays.cit_expr:
        return [i.cexpr]
    if i.op == ida_hexrays.cit_return:
        return [i.creturn.expr]
    if i.op == ida_hexrays.cit_if:
        return [i.cif.expr]
    if i.op == ida_hexrays.cit_while:
        return [i.cwhile.expr]
    if i.op == ida_hexrays.cit_do:
        return [i.cdo.expr]
    if i.op == ida_hexrays.cit_switch:
        return [i.cswitch.expr]
    if i.op == ida_hexrays.cit_for:
        return [i.cfor.init, i.cfor.expr, i.cfor.step]
    return []


class Ctree(ida_hexrays.ctree_visitor_t):
    """The statements (in ctree order, with the names of the functions each calls itself and the members and variables
    it reads: operands), numbers and gotos of a decompilation"""
    def __init__(self, c=None):
        ida_hexrays.ctree_visitor_t.__init__(self, ida_hexrays.CV_FAST)
        self.insns, self.nums, self.gotos = [], [], []
        self.operands = collections.defaultdict(list)  # statement address -> its operands (Calls)
        self.assigns = []  # (statement address, variable index, operands of the value) of each `variable = value;`
        self.call_eas = set()  # the addresses calls have
        self.locators = collections.Counter()  # (address, op) of every expression: a user cast needs a unique one
        self.lvars = c.get_lvars() if c is not None else None

    def visit_insn(self, i):
        if i.ea != ida_idaapi.BADADDR and i.op not in (ida_hexrays.cit_block, ida_hexrays.cit_empty):
            calls = Calls(self.lvars)
            for x in statement_exprs(i):
                if x is not None and x.op != ida_hexrays.cot_empty:
                    calls.apply_to(x, None)
            self.insns.append((i.ea, i.op, calls.names))
            self.operands[i.ea] += calls.operands
            x = i.cexpr if i.op == ida_hexrays.cit_expr else None
            if x is not None and x.op == ida_hexrays.cot_asg and x.x.op == ida_hexrays.cot_var:
                rhs = Calls(self.lvars)
                rhs.apply_to(x.y, None)
                self.assigns.append((i.ea, x.x.v.idx, rhs.operands))
        if i.op == ida_hexrays.cit_goto and i.ea != ida_idaapi.BADADDR:
            self.gotos.append((i.ea, i.cgoto.label_num))
        return 0

    def visit_expr(self, e):
        if not base_hop(e):  # the hops a member is reached through share its locator; a user cast takes the member
            self.locators[(e.ea, e.op)] += 1
        if e.op == ida_hexrays.cot_call:
            self.call_eas.add(e.ea)
        if e.op == ida_hexrays.cot_num and e.ea != ida_idaapi.BADADDR:
            self.nums.append((e.ea, ord(e.n.nf.opnum), e.n._value, ord(e.n.nf.org_nbytes)))
        return 0


class Lines:
    """A function's source lines by code address, from its line table (plain-exact functions: CD2's addresses)"""
    def __init__(self, e, sources):
        self.start, self.sources = e['ea'], sources
        self.own = e['source'][0] if 'source' in e else e['file']
        self.table = sorted(e.get('lines', ()))
        self.offs = [off for off, _, _ in self.table]

    def at(self, ea):
        """(file, line) of the code at ea"""
        k = bisect.bisect_right(self.offs, ea - self.start) - 1
        return tuple(self.table[k][1:]) if k >= 0 else None

    def text(self, rel, ln):
        lines = source_lines(self.sources, rel)
        return lines[ln - 1] if 0 < ln <= len(lines) else ''

    def statement(self, rel, ln):
        """(first line, last line, text) of the source statement line ln is part of: the compiler gives a statement
        written over several lines one line-table entry (a return on its last line, a call's arguments on its first),
        so the lines around it that have no entry of their own and do not end a statement go with it"""
        if not hasattr(self, '_entries'):
            self._entries = {(r, n) for _, r, n in self.table}
        first = last = ln
        while first > 1 and ln - first < STATEMENT_LINES and (rel, first - 1) not in self._entries:
            prev = self.text(rel, first - 1).strip()
            if not prev or prev.startswith(('#', '//')) or prev.endswith(STATEMENT_ENDS):
                break
            first -= 1
        while last - ln < STATEMENT_LINES and (rel, last + 1) not in self._entries:
            if self.text(rel, last).strip().endswith(STATEMENT_ENDS) or not self.text(rel, last + 1).strip():
                break
            last += 1
        return first, last, ' '.join(self.text(rel, n).strip() for n in range(first, last + 1))

    def label(self, rel, ln, last=None):
        ln = '%d-%d' % (ln, last) if last and last != ln else str(ln)
        return ln if rel == self.own else '%s:%s' % (rel.rsplit('/', 1)[-1], ln)


STATEMENT_ENDS = (';', '{', '}', ':')
STATEMENT_LINES = 6  # how far a statement is followed over lines without code of their own


HEX = re.compile(r'\b0[xX]([0-9A-Fa-f]+)[uUlL]*\b')
DECIMAL = re.compile(r'(?<![\w.])(\d+)[uUlL]*\b')
VALUE_NAME = re.compile(r'(?<![\w.>])([A-Za-z_]\w*)\b(?!\s*\()')  # a name used as a value: no member, no call
GOTO = re.compile(r'\bgoto\s+([A-Za-z_]\w*)')


def number_form(value, nbytes, text, enums, til):
    """('hex', None) or ('enum', its name) when the source line writes this number only one way: a hex literal of its
    value, or an enumerator of it (a name used as a value, of an enum the database has: `m_Cache.Read(p)` names a
    method, not vc_attributes::Read); None otherwise, and always where the line also has the value as a decimal"""
    bits = 8 * nbytes if nbytes else 64
    mask = (1 << bits) - 1
    v = value & mask
    signed = v - (1 << bits) if v >> (bits - 1) else v
    forms = set()
    if any(int(h, 16) & mask == v for h in HEX.findall(text)):
        forms.add(('hex', None))
    for ident in set(VALUE_NAME.findall(text)):
        for enum, val in enums.get(ident, ()):
            if val in (v, signed) and ida_typeinf.tinfo_t().get_named_type(til, enum):
                forms.add(('enum', enum))
    if len(forms) != 1 or any(int(d) == v for d in DECIMAL.findall(HEX.sub(' ', text))):
        return None
    return forms.pop()


def hexrays(limit=1000, export_dir=None):
    """The Hex-Rays pass over up to `limit` matched functions whose export changed since their last pass (all of them
    the first time); call again until `left` is 0. Per function, its Hex-Rays user settings are recorded before the
    first change (revert() restores them) and this pass's own earlier settings are replaced:
      lvars     stack locals named and typed by frame offset (a comment gives the source's type where its size does
                not fit the variable)
      cmts      each source line as a comment on a statement made of it: the one making the line's call, else
                the first in its addresses; a return on the closing brace's code takes its own line
      numforms  a number shown as hex, or as its enumerator, where its statement's source line writes it only so
      labels    each label a goto jumps to, named after the label its source line's goto names
      casts     each cast the source writes (or an inline accessor's body does) on the variable or member it casts
                (a variable the source declares from a cast takes its type and the source's name)
    Comments, number formats and labels that are not this pass's are left alone. Union member selections are not
    set: the source rarely names the union access Hex-Rays sees (Lua's clvalue() hides it in a macro), and a member
    name that matches is as likely another struct's; earlier versions' selections are removed."""
    ex = load(export_dir or EXPORT)
    guard(ex)
    log, types = Log(), Types()
    til, sources, enums = types.til, ex['sources'], ex.get('enumerators', {})
    names, accessors = TypeNames(til), ex.get('accessors', {})
    done = log.data['state'].setdefault('hexrays', {})
    ours = log.data.setdefault('hexrays_ours', {})
    log.data['state'].pop('lvars_done', None)  # the first version's pass logged only whether a function had lvars
    for b in log.data['before'].values():
        if 'lvars' in b and b.pop('lvars') is False:
            b.setdefault('hexrays', {})
    todo = []
    for e in ex['functions']:
        if e['kind'] == 'folded' or not (e.get('locals') or (e.get('lines') and e['exact'])):
            continue
        lines = Lines(e, sources)
        digest = hashlib.sha256(json.dumps([HX_VERSION, e.get('locals'), e.get('lines') if e['exact'] else None,
                                            [lines.text(rel, ln) for _, rel, ln in lines.table]],
                                           sort_keys=True).encode()).hexdigest()[:16]
        if done.get('%X' % e['ea']) != digest:
            todo.append((e, digest))
    count = collections.Counter()
    for e, digest in todo[:limit]:
        ea, key = e['ea'], '%X' % e['ea']
        log.keep(ea, 'hexrays', hx_snapshot(ea))
        before = ours.pop(key, {})
        drop_ours(ea, before)
        ida_hexrays.mark_cfunc_dirty(ea)  # a cached decompilation still holds the settings just dropped
        try:
            c = ida_hexrays.decompile(ea)
        except ida_hexrays.DecompilationFailure:
            c = None
        if c is None:
            count['failed'] += 1
            done[key] = digest
            continue
        tree = Ctree(c)
        tree.apply_to(c.body, None)
        mine = dict(numforms=[], labels=[], casts=[])
        # first what retypes (variables, casts): Hex-Rays can rebuild statements around a new type, so the comments,
        # number formats and labels go on the decompilation made with them
        typed = collections.Counter()
        if e.get('locals') and log.data['before'][key]['hexrays'].get('lvars') != 'complex':
            typed.update(hx_lvars(e, c, types))
        lines = Lines(e, sources) if e.get('lines') and e['exact'] else None
        if lines is not None:
            scope = (ida_name.get_short_name(ea) or '').split('(')[0].rpartition('::')[0]
            typed.update(hx_casts(c, tree, lines, names, accessors, scope, mine))
        count.update(typed)
        if lines is not None:
            if typed['lvars'] or typed['casts'] or typed['cast_vars']:
                ida_hexrays.mark_cfunc_dirty(ea)
                c = ida_hexrays.decompile(ea)
                tree = Ctree(c)
                tree.apply_to(c.body, None)
            count['cmts'] += hx_cmts(c, tree, lines)
            count['numforms'] += hx_numforms(c, tree, lines, enums, til, mine)
            count['labels'] += hx_labels(ea, tree, lines, mine)
        ours[key] = mine
        done[key] = digest
        count['functions'] += 1
    log.save()
    return dict(count, left=max(0, len(todo) - limit))


def drop_ours(ea, before):
    """Remove the number formats, labels, union selections and casts this pass set at ea last time (its comments
    are recognized by their mark)"""
    if before.get('numforms'):
        m = ida_hexrays.restore_user_numforms(ea)
        if m:
            for a, opnum in before['numforms']:
                it = ida_hexrays.user_numforms_find(m, ida_hexrays.operand_locator_t(a, opnum))
                if it != ida_hexrays.user_numforms_end(m):
                    ida_hexrays.user_numforms_erase(m, it)
            ida_hexrays.save_user_numforms(ea, m)
            ida_hexrays.user_numforms_free(m)
    if before.get('labels'):
        m = ida_hexrays.restore_user_labels(ea)
        if m:
            for num in before['labels']:
                it = ida_hexrays.user_labels_find(m, num)
                if it != ida_hexrays.user_labels_end(m):
                    ida_hexrays.user_labels_erase(m, it)
            ida_hexrays.save_user_labels(ea, m)
            ida_hexrays.user_labels_free(m)
    if before.get('unions'):
        m = ida_hexrays.restore_user_unions(ea)
        if m:
            for a in before['unions']:
                it = ida_hexrays.user_unions_find(m, a)
                if it != ida_hexrays.user_unions_end(m):
                    ida_hexrays.user_unions_erase(m, it)
            ida_hexrays.save_user_unions(ea, m)
            ida_hexrays.user_unions_free(m)
    if before.get('casts'):
        m = ida_hexrays.restore_user_casts(ea)
        if m:
            for a, op in before['casts']:
                it = ida_hexrays.user_casts_find(m, ida_hexrays.citem_locator_t(a, op))
                if it != ida_hexrays.user_casts_end(m):
                    ida_hexrays.user_casts_erase(m, it)
            ida_hexrays.save_user_casts(ea, m)
            ida_hexrays.user_casts_free(m)


def hx_lvars(e, c, types):
    n = collections.Counter()
    by_off = collections.defaultdict(list)
    for v in c.get_lvars():
        if v.location.is_stkoff() and not v.is_arg_var:
            by_off[v.location.stkoff()].append(v)
    taken = set()
    for loc in e['locals']:
        hits = by_off.get(loc['off'], []) if loc.get('base') == 'r1' else []
        if len(hits) != 1:
            n['lvars_ambiguous'] += 1
            continue
        v, name, k = hits[0], loc['name'], 1
        while name in taken:
            k += 1
            name = '%s_%d' % (loc['name'], k)
        taken.add(name)
        info = ida_hexrays.lvar_saved_info_t()
        info.ll, info.name = v, name
        flags = ida_hexrays.MLI_NAME | ida_hexrays.MLI_CMT
        t = types.get(loc['type'])
        if t is not None and t.get_size() == v.width:
            info.type = t
            flags |= ida_hexrays.MLI_TYPE
        elif t is not None:
            info.cmt = 'source type: %s' % t
        if ida_hexrays.modify_user_lvar_info(e['ea'], flags, info):
            n['lvars'] += 1
    return n


def treeloc(a, itp):
    tl = ida_hexrays.treeloc_t()
    tl.ea, tl.itp = a, itp
    return tl


def is_ours(line):
    return line.startswith((PSEUDO_MARK, LINE_MARK))


CALL = re.compile(r'([A-Za-z_]\w*)\s*\(')
NOT_CALLS = {'if', 'while', 'for', 'switch', 'return', 'sizeof', 'static_cast', 'reinterpret_cast', 'const_cast',
             'dynamic_cast'}


def comment_place(a, op, tree):
    """Where a statement takes a comment: after a simple statement's semicolon (ITP_SEMI), after an if's, loop's or
    switch's closing parenthesis (ITP_BRACE2) unless a call there has a closing one of its own; None otherwise"""
    if op in SEMI_STATEMENTS or op == ida_hexrays.cit_do:
        return ida_hexrays.ITP_SEMI
    if op in BRACE_STATEMENTS and a not in tree.call_eas:
        return ida_hexrays.ITP_BRACE2
    return None


def hx_cmts(c, tree, lines):
    """Each source line as a comment on a statement made of it. The compiler schedules code across lines, so a line's
    addresses can start with another line's instruction (nLevel = 0 inside the next line's range): of the statements
    in its range, the line goes to the one that makes the line's call, else to the first. A line no statement of its
    own takes (a return Hex-Rays puts on the epilogue's address) goes to the next statement after its code. A comment
    there that is not this pass's stays, after ours."""
    first = {}  # (file, line) -> the offset of its first code
    for off, rel, ln in lines.table:
        first.setdefault((rel, ln), off)
    by_line = collections.defaultdict(list)
    for a, op, calls in tree.insns:
        where = lines.at(a)
        if where is not None:
            by_line[where].append((a, op, calls))
    targets = sorted({(a, comment_place(a, op, tree)) for a, op, _ in tree.insns if comment_place(a, op, tree)})
    want = collections.defaultdict(list)
    for where, off in sorted(first.items(), key=lambda x: x[1]):
        lo, hi, text = lines.statement(*where)
        if text in ('', '{', '}') or (off == 0 and text.endswith('{')):
            continue  # nothing to say, or the function's own declarator and brace (the prologue's line)
        named = set(CALL.findall(text)) - NOT_CALLS
        own = [((a, comment_place(a, op, tree)), calls) for a, op, calls in by_line.get(where, ())
               if comment_place(a, op, tree)]
        pick = next((t for t, calls in own if calls & named), own[0][0] if own else None)
        if pick is None:  # only onto a statement on the closing brace's code: elsewhere (a break Hex-Rays turned
            # into structure) the next statement belongs to other code
            nxt = next((t for t in targets if t[0] >= lines.start + off), None)
            if nxt is not None and lines.text(*lines.at(nxt[0])).strip() in ('', '}'):
                pick = nxt
        if pick is not None:
            want[pick].append('%s %s: %s' % (PSEUDO_MARK, lines.label(where[0], lo, hi), text))
    # plain copies first: setting a comment changes the map the entries live in
    existing = [(k.ea, k.itp, str(v)) for k, v in map_items(c.user_cmts, 'user_cmts')] if c.user_cmts else []
    for a, itp, text in existing:
        if (a, itp) not in want and any(is_ours(s) for s in text.split('\n')):
            c.set_user_cmt(treeloc(a, itp), '\n'.join(s for s in text.split('\n') if not is_ours(s)))
    n = 0
    for (a, itp), ls in want.items():
        old = c.get_user_cmt(treeloc(a, itp), ida_hexrays.RETRIEVE_ALWAYS) or ''
        rest = [s for s in old.split('\n') if s and not is_ours(s)]
        c.set_user_cmt(treeloc(a, itp), '\n'.join(ls + rest))
        n += len(ls)
    c.save_user_cmts()
    return n


# a cast the source writes: static_cast<T *>(operand), reinterpret_cast<...>(...), (T *)operand
NAMED_CAST = re.compile(r'\b(?:static_cast|reinterpret_cast|const_cast)\s*<\s*([^<>]+?)\s*>'
                        r'\s*\(\s*([A-Za-z_][\w.>\-]*)\s*\)')
C_CAST = re.compile(r'\(\s*((?:const\s+)?[A-Za-z_][\w:]*\s*\*+\s*(?:const\s*)?)\)\s*\(?\s*([A-Za-z_][\w.>\-]*)')
CAST_TYPE = re.compile(r'^(const\s+)?([A-Za-z_][\w:]*)\s*((?:\*\s*(?:const\s*)?)+)$')


class TypeNames:
    """The local types' names, to resolve a name the source writes in its scope (cChainGunPrototype inside
    Equip::cChainGun means Equip::cChainGun::cChainGunPrototype)"""
    def __init__(self, til):
        self.til, self.names = til, set(type_names(til))

    def pointer(self, text, scope):
        """The tinfo of a cast's pointer type text (const T *), or None (a reference, a template parameter, a name
        that resolves to no type or to several)"""
        m = CAST_TYPE.match(text.strip())
        if not m:
            return None
        const, base, stars = m.groups()
        parts = scope.split('::') if scope else []
        full = next(('::'.join(parts[:k] + [base]) for k in range(len(parts), -1, -1)
                     if '::'.join(parts[:k] + [base]) in self.names), None)
        if full is None:
            others = [n for n in self.names if n.endswith('::' + base)]
            full = others[0] if len(others) == 1 else None
        t = ida_typeinf.tinfo_t()
        if full is None or not t.get_named_type(self.til, full):
            return None
        if const:
            t.set_const()
        for _ in range(stars.count('*')):
            p = ida_typeinf.tinfo_t()
            p.create_ptr(t)
            t = p
        return t


def source_casts(text, accessors):
    """[(type text, operand)] of the casts a statement writes: named and C-style casts of a name or member, and calls
    of an inline accessor whose body is such a cast (RetChainGunPrototype() casts m_pPrototype)"""
    out = NAMED_CAST.findall(text) + C_CAST.findall(text)
    for name in set(CALL.findall(text)):
        if len(accessors.get(name, ())) == 1:
            out.append(tuple(accessors[name][0]))
    return out


def cast_operands(operand, candidates):
    """The expressions among candidates (Calls.operands) the source operand names: a variable or a member of this by
    its name, a member reached through another (p->m_x, s.m_x) by the member's"""
    operand = operand.strip()
    if operand.startswith('this->'):
        operand = operand[len('this->'):]
    if re.match(r'^\w+$', operand):
        return [x for x in candidates if x[3] == operand and (x[2] == 'var' or operand.startswith('m_'))]
    last = re.split(r'->|\.', operand)[-1]
    return [x for x in candidates if x[2] == 'member' and x[3] == last]


def hx_casts(c, tree, lines, names, accessors, scope, mine):
    """Each cast the source writes, on the one expression it casts: a source statement casts a variable or member
    (or calls an accessor that does), the code of that line reads it exactly once, its locator is the only one at its
    address, and it has another type now. A cast someone set stays."""
    # an expression by the line its own code is in (a return Hex-Rays puts on the epilogue reads its operands in the
    # return's line), else by its statement's
    by_line = collections.defaultdict(list)
    for a, op, _ in tree.insns:
        for x in tree.operands.get(a, []):
            where = lines.at(x[0]) if x[0] != ida_idaapi.BADADDR else lines.at(a)
            if where is not None:
                by_line[where].append(x)
    n = 0
    for where, candidates in by_line.items():
        for type_text, operand in source_casts(lines.statement(*where)[2], accessors):
            target = names.pointer(type_text, scope)
            hits = cast_operands(operand, candidates)
            if target is None or len(hits) != 1:
                continue
            a, op, _, _, now = hits[0]
            loc = ida_hexrays.citem_locator_t(a, op)
            if tree.locators[(a, op)] != 1 or now == str(target) or not c.get_user_cast(loc).empty():
                continue  # get_user_cast gives an empty type where there is none
            c.set_user_cast(loc, target)
            mine['casts'].append([a, op])
            n += 1
    if n:
        c.save_user_casts()
    return collections.Counter(casts=n, cast_vars=hx_cast_vars(c, tree, lines, names, scope))


# a declaration initialized with a cast: T *name = static_cast<T *>(operand); or = (T *)operand;
DECL_CAST = re.compile(r'^(?:const\s+)?[A-Za-z_][\w:]*\s*\*+\s*(?:const\s+)?([A-Za-z_]\w*)\s*=\s*'
                       r'(?:(?:static_cast|reinterpret_cast)\s*<\s*([^<>]+?)\s*>\s*\(|\(\s*([^()]+?\*)\s*\)\s*\(?)'
                       r'\s*([A-Za-z_][\w.>\-]*)\s*\)?\s*;$')


def hx_cast_vars(c, tree, lines, names, scope):
    """A variable the source declares from a cast (cTrafficLightPrototype *pPrototype = static_cast<...>(m_pPrototype);)
    takes the cast's type and the source's name: optimized code describes no variable it keeps in a register, so the
    declaration is the evidence. Only where one assignment of the line's statements reads the operand, into a variable
    no one named"""
    by_line = collections.defaultdict(list)
    for a, idx, rhs in tree.assigns:
        where = lines.at(a)
        if where is not None:
            by_line[where].append((idx, rhs))
    taken = {str(v.name) for v in tree.lvars} if tree.lvars is not None else set()
    n = 0
    for where, assigns in by_line.items():
        m = DECL_CAST.match(lines.statement(*where)[2])
        if not m:
            continue
        name, named, c_style, operand = m.groups()
        target = names.pointer(named or c_style, scope)
        hits = [idx for idx, rhs in assigns if len(cast_operands(operand, rhs)) == 1]
        if target is None or len(hits) != 1 or name in taken:
            continue
        v = tree.lvars[hits[0]]
        if v.is_arg_var or v.has_user_name:
            continue
        info = ida_hexrays.lvar_saved_info_t()
        info.ll, info.name, info.type = v, name, target
        if ida_hexrays.modify_user_lvar_info(c.entry_ea, ida_hexrays.MLI_NAME | ida_hexrays.MLI_TYPE, info):
            taken.add(name)
            n += 1
    return n


def hx_numforms(c, tree, lines, enums, til, mine):
    n = 0
    for a, opnum, value, nbytes in tree.nums:
        where = lines.at(a)
        form = number_form(value, nbytes, lines.statement(*where)[2], enums, til) if where else None
        loc = ida_hexrays.operand_locator_t(a, opnum)
        if form is None or ida_hexrays.user_numforms_find(c.numforms, loc) != ida_hexrays.user_numforms_end(c.numforms):
            continue  # nothing to say, or a format someone set
        nf = ida_hexrays.number_format_t()
        nf.flags = ida_bytes.hex_flag() if form[0] == 'hex' else ida_bytes.enum_flag()
        nf.opnum, nf.props, nf.org_nbytes = opnum, ida_hexrays.NF_FIXED, nbytes
        if form[0] == 'enum':
            nf.type_name = form[1]
        ida_hexrays.user_numforms_insert(c.numforms, loc, nf)
        mine['numforms'].append([a, opnum])
        n += 1
    if n:
        c.save_user_numforms()
    return n


def hx_labels(ea, tree, lines, mine):
    """Each label a goto jumps to, named after the source's: the goto's source line names it (goto endloop;)"""
    if not tree.gotos:
        return 0
    m = ida_hexrays.restore_user_labels(ea) or ida_hexrays.user_labels_new()
    taken = {num: str(name) for num, name in map_items(m, 'user_labels')}
    n = 0
    for a, num in tree.gotos:
        where = lines.at(a)
        names = set(GOTO.findall(lines.statement(*where)[2])) if where else set()
        if len(names) != 1 or num in taken:
            continue
        name = names.pop()
        if name in taken.values():
            continue
        ida_hexrays.user_labels_insert(m, num, name)
        taken[num] = name
        mine['labels'].append(num)
        n += 1
    if n:
        ida_hexrays.save_user_labels(ea, m)
    ida_hexrays.user_labels_free(m)
    return n


# ---- revert

def revert(addresses=None, export_dir=None):
    """Restore what each logged address held before the first sync (all of them, or the given ones): name, type,
    function end, comments, source lines, frame members and every Hex-Rays user setting the pass changed. The types
    the sync imported or made stay (delete them in Local Types if wanted)."""
    guard(load(export_dir or EXPORT))
    log = Log()
    keys = list(log.data['before']) if addresses is None else ['%X' % a for a in addresses]
    n = 0
    for key in keys:
        b = log.data['before'].pop(key, None)
        if b is None:
            continue
        ea = int(key, 16)
        if 'end' in b:
            ida_funcs.set_func_end(ea, b['end'])
        if 'name' in b:
            ida_name.set_name(ea, b['name'] or '', ida_name.SN_NOWARN | ida_name.SN_NOCHECK)
            log.data['named'].pop(key, None)
        if 'type' in b:
            if b['type']:
                t = ida_typeinf.tinfo_t()
                t.deserialize(ida_typeinf.get_idati(), bytes.fromhex(b['type'][0]), bytes.fromhex(b['type'][1]))
                ida_typeinf.apply_tinfo(ea, t, ida_typeinf.TINFO_DEFINITE)
            else:
                ida_nalt.del_tinfo(ea)
        if 'cmt' in b:
            f = ida_funcs.get_func(ea)
            if f:
                ida_funcs.set_func_cmt(f, b['cmt'], False)
        if 'dcmt' in b:
            ida_bytes.set_cmt(ea, b['dcmt'] or '', False)
        if 'frame' in b:
            restore_frame(ea, b['frame'])
        if 'hexrays' in b:
            hx_restore(ea, b['hexrays'])
            log.data['state'].get('hexrays', {}).pop(key, None)
            log.data.get('hexrays_ours', {}).pop(key, None)
        n += 1
    for key in list(log.data['lines']):
        if addresses is None or int(key, 16) in set(addresses):
            clear_lines(int(key, 16))
            log.data['lines'].pop(key)
    log.save()
    return dict(reverted=n)


if __name__ == '__main__' and _here and EXPORT:
    print(apply())
    print(hexrays())
