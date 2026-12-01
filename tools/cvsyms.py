"""The functions and globals a /Z7 object describes, from its CodeView records, as plain data for the IDA sync
(tools/idb_export.py).

Per function (S_GPROC32/S_LPROC32 of .debug$S, tied to its mangled name by the record's SECREL relocation, as
tools/cvtypes.py ties data):
  proto   its type (LF_PROCEDURE/LF_MFUNCTION): return type, `this` type, argument types, varargs
  params  the first records of its scope, one per argument (`this` first): S_REGISTER (a register at entry) or
          S_REGREL32/S_BPREL32 (a stack slot)
  locals  the stack-resident locals that follow (S_REGREL32 on r1); the compiler describes no register-resident ones in
          optimized code
  frame   its frame size (S_FRAMEPROC)
  lines   its line table (the F2 subsection): [(code offset, file, line)], files as the compiler opened them
Per global or static: its type (S_GDATA32/S_LDATA32).
Types are trees of plain values (typeref): {'p': C name} for a primitive, {'n': name, 'k': kind, 's': size} for a
class, struct, union or enum, {'ptr': t}, {'ref': t} (a C++ reference), {'c': t} (const), {'v': t} (volatile),
{'a': t, 's': bytes} (an array), {'f': proto} (a function), {'blob': size} (nothing better: a pointer to member, an
unnamed type).
CodeView registers (PowerPC): 1-32 are r0-r31, 42-73 are f0-f31.

usage: CodeView(path of a /Z7 object) -> .procs {mangled name: dict}, .data {mangled name: typeref},
       .enumerators() {name: [(enum, value)]}, .layouts() {class: its layout}
"""
import struct

import cvtypes
import relocs
from cvtypes import (LF_MODIFIER, LF_POINTER, LF_ARRAY, LF_CLASS, LF_STRUCTURE, LF_UNION, LF_ENUM, FWDREF,
                     numeric, cstr)

LF_PROCEDURE, LF_MFUNCTION, LF_ARGLIST, LF_FIELDLIST, LF_METHODLIST = 0x1008, 0x1009, 0x1201, 0x1203, 0x1206
LF_ONEMETHOD, LF_METHOD, LF_INDEX, LF_ENUMERATE, LF_BITFIELD = 0x1511, 0x150F, 0x1404, 0x1502, 0x1205
S_END, S_BLOCK32, S_REGISTER, S_BPREL32, S_REGREL32, S_FRAMEPROC = 0x0006, 0x1103, 0x1106, 0x110B, 0x1111, 0x1012
S_LPROC32, S_GPROC32, S_LDATA32, S_GDATA32 = 0x110F, 0x1110, 0x110C, 0x110D
SECREL = 0x0B
GPR0, FPR0 = 1, 42
PRIMITIVES = {0x03: 'void', 0x08: 'long', 0x10: 'signed char', 0x11: 'short', 0x12: 'long', 0x13: '__int64',
              0x20: 'unsigned char', 0x21: 'unsigned short', 0x22: 'unsigned long', 0x23: 'unsigned __int64',
              0x30: 'bool', 0x31: 'short', 0x32: 'int', 0x33: '__int64', 0x40: 'float', 0x41: 'double',
              0x42: 'long double', 0x68: 'signed char', 0x69: 'unsigned char', 0x70: 'char', 0x71: 'wchar_t',
              0x72: 'short', 0x73: 'unsigned short', 0x74: 'int', 0x75: 'unsigned int', 0x76: '__int64',
              0x77: 'unsigned __int64', 0x7A: 'unsigned short', 0x7B: 'unsigned int'}
KINDS = {LF_CLASS: 'class', LF_STRUCTURE: 'struct', LF_UNION: 'union', LF_ENUM: 'enum'}
# method properties (attr bits 2-4) that introduce a virtual: their record holds the slot's vtable offset
INTRO, PURE_INTRO = 4, 6


def register_name(reg):
    """'r3', 'f1', or None for a CodeView register number"""
    if GPR0 <= reg < GPR0 + 32:
        return 'r%d' % (reg - GPR0)
    if FPR0 <= reg < FPR0 + 32:
        return 'f%d' % (reg - FPR0)
    return None


class CodeView:
    def __init__(self, path):
        obj = relocs.Obj(path)
        t = [s for s in obj.sections if s['name'] == '.debug$T']
        self.types = cvtypes.Types(t[0]['data'] if len(t) == 1 else b'\0\0\0\0')
        self.procs, self.data, self._refs = {}, {}, {}
        strings, checksums, lines = b'', b'', []
        for sec in obj.sections:
            if sec['name'] != '.debug$S' or len(sec['data']) < 4:
                continue
            secrel = {off: si for off, si, t in sec['relocs'] if t == SECREL}
            b, o = sec['data'], 4
            while o + 8 <= len(b):
                kind, n = struct.unpack_from('<II', b, o)
                body = o + 8
                if kind == 0xF1:
                    self._symbols(obj, b, body, body + n, secrel)
                elif kind == 0xF2:
                    lines.append((secrel.get(body), b[body:body + n]))
                elif kind == 0xF3:
                    strings = b[body:body + n]
                elif kind == 0xF4:
                    checksums = b[body:body + n]
                o = body + (n + 3) // 4 * 4
        # the line tables name files by their entry in the checksum table, which names them in the string table (both
        # in the object's main .debug$S, which COMDAT functions' own sections refer to)
        for si, blk in lines:
            sym = obj.symbols.get(si) if si is not None else None
            if sym is None or sym['name'] not in self.procs:
                continue
            out = self.procs[sym['name']]['lines']
            p = 12  # offset, segment, flags, code size
            while p + 12 <= len(blk):
                fid, count, size = struct.unpack_from('<III', blk, p)
                name = ''
                if fid + 4 <= len(checksums):
                    name = cstr(strings, struct.unpack_from('<I', checksums, fid)[0])[0]
                for k in range(count):
                    off, ln = struct.unpack_from('<II', blk, p + 12 + 8 * k)
                    out.append((off, name, ln & 0xFFFFFF))
                p += size

    def _symbols(self, obj, b, start, end, secrel):
        r, proc, depth = start, None, 0
        while r + 4 <= end:
            reclen, rt = struct.unpack_from('<HH', b, r)
            rec = b[r + 4:r + 2 + reclen]
            if rt in (S_GPROC32, S_LPROC32):
                si = secrel.get(r + 4 + 28)
                sym = obj.symbols.get(si) if si is not None else None
                typ = struct.unpack_from('<I', rec, 24)[0]
                proc = None
                if sym is not None:
                    proc = dict(qualified=cstr(rec, 35)[0], type=typ, proto=self.prototype(typ), params=[], locals=[],
                                frame=None, lines=[])
                    p = proc['proto']
                    proc['_want'] = len(p['args']) + (p['this'] is not None) if p else 0  # records due as parameters
                    self.procs[sym['name']] = proc
                depth = 0
            elif rt in (S_GDATA32, S_LDATA32):
                si = secrel.get(r + 8)
                sym = obj.symbols.get(si) if si is not None else None
                if sym is not None and not sym['name'].startswith('.'):
                    self.data[sym['name']] = self.typeref(struct.unpack_from('<I', rec, 0)[0])
            elif proc is not None:
                if rt == S_BLOCK32:
                    depth += 1
                elif rt == S_END:
                    if depth == 0:
                        proc.pop('_want', None)
                        proc = None
                    else:
                        depth -= 1
                elif rt == S_FRAMEPROC:
                    proc['frame'] = struct.unpack_from('<I', rec, 0)[0]
                elif rt in (S_REGISTER, S_REGREL32, S_BPREL32):
                    if rt == S_REGISTER:
                        typ, reg = struct.unpack_from('<IH', rec, 0)
                        v = dict(name=cstr(rec, 6)[0], type=self.typeref(typ), reg=register_name(reg))
                    elif rt == S_REGREL32:
                        off, typ, reg = struct.unpack_from('<iIH', rec, 0)
                        v = dict(name=cstr(rec, 10)[0], type=self.typeref(typ), base=register_name(reg), off=off)
                    else:
                        off, typ = struct.unpack_from('<iI', rec, 0)
                        v = dict(name=cstr(rec, 8)[0], type=self.typeref(typ), base='frame', off=off)
                    if depth == 0 and len(proc['params']) < proc.get('_want', 0):
                        proc['params'].append(v)
                    elif 'off' in v:
                        proc['locals'].append(v)
            r += 2 + reclen
        if proc is not None:
            proc.pop('_want', None)

    # ---- types

    def typeref(self, t, depth=0):
        if t < 0x1000:
            name = PRIMITIVES.get(t & 0xFF)
            if name is None:
                return {'blob': cvtypes.primitive_size(t) or 4}
            return {'ptr': {'p': name}} if t & 0x700 else {'p': name}
        if depth > 40 or t not in self.types.records:
            return {'blob': 4}
        key = t
        if key in self._refs:
            return self._refs[key]
        leaf, b = self.types.records[t]
        out = {'blob': self.types.size(t) or 4}
        if leaf == LF_MODIFIER:
            inner, attr = struct.unpack_from('<IH', b, 0)
            out = self.typeref(inner, depth + 1)
            if attr & 2:
                out = {'v': out}
            if attr & 1:
                out = {'c': out}
        elif leaf == LF_POINTER:
            inner, attr = struct.unpack_from('<II', b, 0)
            mode = (attr >> 5) & 7
            if mode in (0, 1, 4):  # pointer, reference, rvalue reference
                out = {'ref' if mode else 'ptr': self.typeref(inner, depth + 1)}
                if attr & (1 << 10):
                    out = {'c': out}
            else:  # a pointer to member
                out = {'blob': (attr >> 13) & 0x3F or 4}
        elif leaf == LF_ARRAY:
            elem = struct.unpack_from('<I', b, 0)[0]
            out = {'a': self.typeref(elem, depth + 1), 's': numeric(b, 8)[0]}
        elif leaf in (LF_CLASS, LF_STRUCTURE, LF_UNION, LF_ENUM):
            # an enum's record has no size field before its name: count, properties, underlying type, field list
            name = cstr(b, 12)[0] if leaf == LF_ENUM else self.types.name(leaf, b)
            size = self.types.size(t)
            if not name or name.startswith('__unnamed') or '<unnamed' in name or '<lambda' in name:
                out = {'blob': size or 4}
            else:
                out = {'n': name, 'k': KINDS[leaf], 's': size}
        elif leaf in (LF_PROCEDURE, LF_MFUNCTION):
            out = {'f': self.prototype(t, depth + 1)}
        self._refs[key] = out
        return out

    def prototype(self, t, depth=0):
        """dict(ret, this, args, varargs) of a function type index; None if it is not one"""
        rec = self.types.records.get(t)
        if rec is None or rec[0] not in (LF_PROCEDURE, LF_MFUNCTION):
            return None
        leaf, b = rec
        if leaf == LF_PROCEDURE:
            ret, cc, attr, count, arglist = struct.unpack_from('<IBBHI', b, 0)
            this = 0
        else:
            ret, _, this, cc, attr, count, arglist = struct.unpack_from('<IIIBBHI', b, 0)
        args, varargs = [], False
        if arglist in self.types.records and self.types.records[arglist][0] == LF_ARGLIST:
            ab = self.types.records[arglist][1]
            n = struct.unpack_from('<I', ab, 0)[0]
            for i in range(n):
                a = struct.unpack_from('<I', ab, 4 + 4 * i)[0]
                if a == 0:  # T_NOTYPE closes a varargs list
                    varargs = True
                else:
                    args.append(self.typeref(a, depth + 1))
        return dict(ret=self.typeref(ret, depth + 1), this=self.typeref(this, depth + 1) if this else None, args=args,
                    varargs=varargs)

    def enumerators(self):
        """{enumerator name: [(its enum's qualified name, value)]} of the enums the object's types define"""
        out = {}
        for leaf, b in self.types.records.values():
            if leaf != LF_ENUM or struct.unpack_from('<H', b, 2)[0] & FWDREF:
                continue
            enum, todo, seen = cstr(b, 12)[0], [struct.unpack_from('<I', b, 8)[0]], set()
            while todo:
                fields = todo.pop()
                if fields in seen or fields not in self.types.records or self.types.records[fields][0] != LF_FIELDLIST:
                    continue
                seen.add(fields)
                fb, p = self.types.records[fields][1], 0
                while p + 2 <= len(fb):
                    kind = struct.unpack_from('<H', fb, p)[0]
                    end = field_end(fb, p, kind)
                    if end is None:
                        break
                    if kind == LF_ENUMERATE:
                        value, q = numeric(fb, p + 4)
                        out.setdefault(cstr(fb, q)[0], []).append((enum, value))
                    elif kind == LF_INDEX:
                        todo.append(struct.unpack_from('<I', fb, p + 4)[0])
                    p = end
        return out

    def fields(self, index):
        """(kind, field list bytes, offset) of each entry of a field list, following its continuations (LF_INDEX)"""
        todo, seen = [index], set()
        while todo:
            index = todo.pop()
            if index in seen or index not in self.types.records or self.types.records[index][0] != LF_FIELDLIST:
                continue
            seen.add(index)
            fb, p = self.types.records[index][1], 0
            while p + 2 <= len(fb):
                kind = struct.unpack_from('<H', fb, p)[0]
                end = field_end(fb, p, kind)
                if end is None:
                    break
                if kind == LF_INDEX:
                    todo.append(struct.unpack_from('<I', fb, p + 4)[0])
                else:
                    yield kind, fb, p
                p = end

    def layouts(self):
        """{name: dict(kind, size, members)} of the classes, structs and unions the object's types define, as the
        compiler laid them out: members [[what, name, offset in bits]], what being 'base' (named by its type),
        'member' or 'vfptr' (a class's own vtable pointer); virtual=True for a class with virtual bases"""
        out = {}
        for leaf, b in self.types.records.values():
            if leaf not in (LF_CLASS, LF_STRUCTURE, LF_UNION) or struct.unpack_from('<H', b, 2)[0] & FWDREF:
                continue
            name = self.types.name(leaf, b)
            if not name or '<unnamed' in name or name.startswith('__unnamed') or name in out:
                continue
            size = numeric(b, 16 if leaf != LF_UNION else 8)[0]
            members, virtual = [], False
            for kind, fb, p in self.fields(struct.unpack_from('<I', b, 4)[0]):
                if kind == 0x1400:  # LF_BCLASS: attr, type, offset
                    typ = struct.unpack_from('<I', fb, p + 4)[0]
                    rec = self.types.records.get(typ)
                    if rec:
                        members.append(['base', self.types.name(*rec), numeric(fb, p + 8)[0] * 8])
                elif kind in (0x1401, 0x1402):  # LF_VBCLASS, LF_IVBCLASS
                    virtual = True
                elif kind == 0x1409:  # LF_VFUNCTAB: the class's own vtable pointer, first
                    members.append(['vfptr', '__vftable', 0])
                elif kind == 0x150D:  # LF_MEMBER: attr, type, offset, name
                    typ = struct.unpack_from('<I', fb, p + 4)[0]
                    off, q = numeric(fb, p + 8)
                    bit = 0
                    rec = self.types.records.get(typ)
                    if rec and rec[0] == LF_BITFIELD:  # its type, length, position
                        bit = rec[1][5]
                    members.append(['member', cstr(fb, q)[0], off * 8 + bit])
            out[name] = dict(kind=KINDS[leaf], size=size, members=members, virtual=virtual)
        return out

    def methods(self, cls, name):
        """[(prototype, vtable offset or None)] of the methods called name that class cls (a qualified name) declares"""
        full = self.types.by_name.get(cls)
        if full is None:
            return []
        leaf, b = self.types.records[full]
        out, todo, seen = [], [struct.unpack_from('<I', b, 4)[0]], set()
        while todo:
            fields = todo.pop()
            if fields in seen or fields not in self.types.records or self.types.records[fields][0] != LF_FIELDLIST:
                continue
            seen.add(fields)
            self._methods(self.types.records[fields][1], name, out, todo)
        return out

    def _methods(self, fb, name, out, todo):
        p = 0
        while p + 2 <= len(fb):
            kind = struct.unpack_from('<H', fb, p)[0]
            end = field_end(fb, p, kind)
            if end is None:
                break
            if kind == LF_INDEX:  # the list continues in another record
                todo.append(struct.unpack_from('<I', fb, p + 4)[0])
            elif kind == LF_ONEMETHOD:
                attr, typ = struct.unpack_from('<HI', fb, p + 2)
                q = p + 8
                vbase = None
                if (attr >> 2) & 7 in (INTRO, PURE_INTRO):
                    vbase = struct.unpack_from('<I', fb, q)[0]
                    q += 4
                if cstr(fb, q)[0] == name:
                    out.append((self.prototype(typ), vbase))
            elif kind == LF_METHOD:
                count, mlist = struct.unpack_from('<HI', fb, p + 2)
                if cstr(fb, p + 8)[0] == name and mlist in self.types.records:
                    mb, q = self.types.records[mlist][1], 0
                    for _ in range(count):
                        if q + 8 > len(mb):
                            break
                        attr, _, typ = struct.unpack_from('<HHI', mb, q)
                        q += 8
                        vbase = None
                        if (attr >> 2) & 7 in (INTRO, PURE_INTRO):
                            vbase = struct.unpack_from('<I', mb, q)[0]
                            q += 4
                        out.append((self.prototype(typ), vbase))
            p = end


def field_end(b, p, kind):
    """The offset after the field list entry at p (padded to 4 by LF_PAD bytes), or None for a kind not read here"""
    if kind == 0x1400:  # LF_BCLASS: attr, type, offset
        q = numeric(b, p + 8)[1]
    elif kind in (0x1401, 0x1402):  # LF_VBCLASS, LF_IVBCLASS: attr, type, vbptr type, vbptr offset, vbtable index
        q = numeric(b, numeric(b, p + 12)[1])[1]
    elif kind == LF_ENUMERATE:  # attr, value, name
        q = cstr(b, numeric(b, p + 4)[1])[1]
    elif kind == 0x150D:  # LF_MEMBER: attr, type, offset, name
        q = cstr(b, numeric(b, p + 8)[1])[1]
    elif kind == 0x150E:  # LF_STMEMBER: attr, type, name
        q = cstr(b, p + 8)[1]
    elif kind == LF_METHOD:  # count, method list, name
        q = cstr(b, p + 8)[1]
    elif kind == 0x1510:  # LF_NESTTYPE: pad, type, name
        q = cstr(b, p + 8)[1]
    elif kind in (0x1409, LF_INDEX, 0x140B):  # LF_VFUNCTAB, LF_INDEX, LF_FRIENDCLS: pad, type
        q = p + 8
    elif kind == 0x150C:  # LF_FRIENDFCN: pad, type, name
        q = cstr(b, p + 8)[1]
    elif kind == LF_ONEMETHOD:
        attr = struct.unpack_from('<H', b, p + 2)[0]
        q = p + 8 + (4 if (attr >> 2) & 7 in (INTRO, PURE_INTRO) else 0)
        q = cstr(b, q)[1]
    else:
        return None
    while q < len(b) and b[q] >= 0xF0:  # LF_PAD
        q += 1
    return q
