"""Synthetic regressions for tools/verify_ltcg.py's reading of CD2: no game executable or XDK is needed."""
import os
import pathlib
import struct
import sys
import tempfile
import types
import unittest
from unittest import mock

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / 'tools'))
import verify_ltcg

CODE, DATA, PDATA = 0x82000000, 0x82010000, 0x82020000
GLOBAL = 0x83001000


def d_form(op, rt, ra, imm):
    return op << 26 | rt << 21 | ra << 16 | imm & 0xFFFF


def x_form(rt, ra, rb, xo):
    return 31 << 26 | rt << 21 | ra << 16 | rb << 11 | xo << 1


def lis(rt, addr):
    return d_form(15, rt, 0, (addr + 0x8000) >> 16)


def addi(rt, ra, imm):
    return d_form(14, rt, ra, imm)


def bl(site, target):
    return 18 << 26 | (target - site) & 0x03FFFFFC | 1


def lwz(rt, ra, imm):
    return d_form(32, rt, ra, imm)


BLR, MTCTR_R11, NOP = 0x4E800020, x_form(11, 9, 0, 467), 0x60000000


class Image:
    """CD2 as the scan reads it: functions at given addresses (each with a .pdata entry), empty data"""

    def __init__(self, functions, native=()):
        self.words = {}
        for start, ws in functions.items():
            self.words.update({start + 4 * i: w for i, w in enumerate(ws)})
        pdata = [w for start, ws in sorted(functions.items()) for w in (start, len(ws) << 8)]
        self.words.update({PDATA + 4 * i: w for i, w in enumerate(pdata)})
        self.end, self.pdata_end, self.native = max(a for a in self.words if a < DATA) + 4, PDATA + 4 * len(pdata), native

    def read(self, addr, n):
        return struct.pack('>%dI' % (n // 4), *(self.words.get(addr + i, 0) for i in range(0, n, 4)))

    def taken(self, helpers=()):
        with mock.patch.multiple(verify_ltcg, CD2_CODE=((CODE, self.end),), CD2_DATA=((DATA, DATA + 16),),
                                 CD2_PDATA=(PDATA, self.pdata_end), REGISTER_HELPERS=helpers,
                                 native_code=lambda frames: list(self.native)):
            return verify_ltcg._scan_taken(self.read)


class TakenAddressTests(unittest.TestCase):
    """An address is taken where CD2 passes it on, not where a register that held it is merely still live."""
    HELPER, CALLEE = CODE + 0x100, CODE + 0x200

    def caller(self, reg):
        """Loads a global through its address in reg, then calls CALLEE with reg still live"""
        return [lis(9, GLOBAL), addi(reg, 9, GLOBAL), lwz(12, reg, 4), bl(CODE + 12, self.CALLEE), BLR]

    def image(self, reg, callee):
        return Image({CODE: self.caller(reg), self.HELPER: [d_form(62, 30, 1, -24), BLR], self.CALLEE: callee})

    def test_an_argument_is_taken(self):
        self.assertIn(GLOBAL, self.image(7, [lwz(3, 7, 0), BLR]).taken())

    def test_a_register_the_callee_does_not_read_is_not(self):
        self.assertNotIn(GLOBAL, self.image(7, [lwz(3, 4, 0), BLR]).taken())

    def test_the_save_helper_reads_no_argument(self):
        callee = [bl(self.CALLEE, self.HELPER), lwz(3, 4, 0), BLR]
        helpers = ((self.HELPER, self.HELPER + 8),)
        self.assertNotIn(GLOBAL, self.image(7, callee).taken(helpers))
        self.assertIn(GLOBAL, self.image(7, callee).taken())  # any other callee may read every argument

    def test_mtctr_does_not_read_the_register_its_spr_number_looks_like(self):
        self.assertNotIn(GLOBAL, self.image(9, [MTCTR_R11, BLR]).taken())

    def test_library_code_takes_nothing(self):
        callee = [lwz(3, 7, 0), BLR]
        self.assertIn(GLOBAL, self.image(7, callee).taken())
        image = self.image(7, callee)
        image.native = [(CODE, CODE + 20)]
        self.assertNotIn(GLOBAL, image.taken())


class NativeCodeTests(unittest.TestCase):
    def test_only_the_native_libraries_are_listed(self):
        text = ('# comment\nhkbase.lib(hkMonitorStream.obj)\n  text 0x82BA4000 0x82BA4100   # 3/0/0\n  hot 0x822A15C8\n'
                'd3d9i.lib(resource.obj)\n  text 0x82917BD8 0x82917C00\n')
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, 'library_splits.txt')
            pathlib.Path(path).write_text(text)
            self.assertEqual(verify_ltcg.native_code({0x822A15C8: 0xEF4}, path),
                             [(0x822A15C8, 0x822A24BC), (0x82BA4000, 0x82BA4100)])


class AddressMaskTests(unittest.TestCase):
    """lis r11 ; or rA, r11, r10 ; lwz r3, lo(r11): the or reads r11, so the load still completes the address."""

    def code(self, dest, lo):
        return [lis(11, GLOBAL), x_form(11, dest, 10, 444), lwz(3, 11, lo), BLR]

    def test_a_logical_operation_keeps_its_source(self):
        a, b = (verify_ltcg.masked(self.code(8, lo), CODE) for lo in (0x1000, 0x2000))
        self.assertEqual(a, b)
        self.assertEqual(verify_ltcg.references(self.code(8, 0x1000), CODE), [(2, 'load', 0x83001000, 32)])

    def test_a_logical_operation_overwrites_its_destination(self):
        a, b = (verify_ltcg.masked(self.code(11, lo), CODE) for lo in (0x1000, 0x2000))
        self.assertNotEqual(a, b)
        self.assertEqual(verify_ltcg.references(self.code(11, 0x1000), CODE), [])


class DerivedAddressTests(unittest.TestCase):
    """Two tables of one file, the second reached through the first's address. CD2 may keep them further apart."""
    FIRST, SECOND, CD2_FIRST, CD2_SECOND = 0x82001000, 0x82001010, 0x820E6000, 0x820E6020

    class Names:
        internal, stubs, plain_spelling = frozenset(), (), {}

        def data_symbol(self, name):
            return {'first': dict(size=16, data=b'\1' * 16), 'second': dict(size=8, data=b'\2' * 8)}.get(name)

    def names(self, derived, cd2):
        ours = [(0, 'address', self.FIRST, 14), (1, 'address', derived, 14)]
        theirs = [(0, 'address', self.CD2_FIRST, 14), (1, 'address', cd2, 14)]
        entries, problems = verify_ltcg.check_references(
            ours, theirs, [(self.FIRST, 'first'), (self.SECOND, 'second')], None, None, 'a.cpp', '?f@@', obj=self.Names(),
            origins={1: self.FIRST})
        self.assertEqual(problems, [])
        return [(e[2], e[3]) for e in entries]

    def test_the_start_of_another_table_names_it(self):
        self.assertEqual(self.names(self.SECOND, self.CD2_SECOND)[1], ('second', self.CD2_SECOND))

    def test_an_address_inside_the_table_stays_with_it(self):
        self.assertEqual(self.names(self.FIRST + 8, self.CD2_FIRST + 8)[1], ('first', self.CD2_FIRST))

    def test_a_step_before_the_table_stays_with_it(self):
        self.assertEqual(self.names(self.FIRST - 4, self.CD2_FIRST - 4)[1], ('first', self.CD2_FIRST))


class PoolOrderTests(unittest.TestCase):
    def test_the_pool_seed_uses_the_constants_in_cd2s_order(self):
        text = verify_ltcg.env_source('x', [(48, 2.0, 'extern', 0x82000400), (48, 0.5, 'pool', 0x820F8C80),
                                            (50, 0.1, 'pool', 0x820F8C88)])
        first, second = text.index('((float *)p)[0] *= 0.5f;'), text.index('((double *)p)[1] *= 0.1;')
        self.assertLess(first, second)
        self.assertLess(second, text.index('return x * 12345.678f;'))
        self.assertIn('g_vl_c0 = 2.0f;', text)

    def test_a_functions_pool_loads_are_listed(self):
        pool = verify_ltcg.POOL_START
        code = [lis(11, pool + 8), d_form(48, 1, 11, pool + 8), lis(10, pool), d_form(48, 2, 10, pool), BLR]
        memory = {CODE + 4 * i: w for i, w in enumerate(code)}
        memory.update({pool: 0x3F000000, pool + 8: 0x40000000})
        found = verify_ltcg.direct_constants(
            lambda a, n: struct.pack('>%dI' % (n // 4), *(memory.get(a + i, 0) for i in range(0, n, 4))),
            [dict(address=CODE, size=4 * len(code))])
        self.assertEqual(found, [(48, 0.5, 'pool', pool), (48, 2.0, 'pool', pool + 8)])


class InternalConstantTests(unittest.TestCase):
    """A constant CD2 bases somewhere is internal in every file's model; another one only where the file bases it."""
    INTERNAL, OTHER = 0x820EA99C, 0x820EA9A0  # 5.0f and a neighbour that is not in the list

    def kinds(self, code):
        memory = {CODE + 4 * i: w for i, w in enumerate(code)}
        memory.update({self.INTERNAL: 0x40A00000, self.OTHER: 0x40E00000})
        found = verify_ltcg.direct_constants(
            lambda a, n: struct.pack('>%dI' % (n // 4), *(memory.get(a + i, 0) for i in range(0, n, 4))),
            [dict(address=CODE, size=4 * len(code))])
        return {a: kind for _, _, kind, a in found}

    def test_direct_loads_keep_only_the_listed_constant_internal(self):
        self.assertNotIn(self.OTHER, verify_ltcg.INTERNAL_FLOATS)
        self.assertEqual(self.kinds([lis(11, self.INTERNAL), d_form(48, 1, 11, self.INTERNAL),
                                     lis(10, self.OTHER), d_form(48, 2, 10, self.OTHER), BLR]),
                         {self.INTERNAL: 'laid', self.OTHER: 'extern'})

    def test_a_constant_reached_from_a_base_is_internal(self):
        self.assertEqual(self.kinds([lis(11, self.INTERNAL), addi(11, 11, self.INTERNAL),
                                     d_form(48, 2, 11, self.OTHER - self.INTERNAL), BLR])[self.OTHER], 'laid')

    def test_a_constant_whose_address_is_only_taken_is_not(self):
        taken = [lis(11, self.OTHER), addi(11, 11, self.OTHER)]
        read = [lis(10, self.OTHER), d_form(48, 2, 10, self.OTHER), BLR]
        self.assertEqual(self.kinds(taken + read), {self.OTHER: 'extern'})
        self.assertEqual(self.kinds(taken + [d_form(48, 1, 11, 0)] + read), {self.OTHER: 'laid'})

    def test_an_element_of_an_indexed_table_is_not_a_constant(self):
        code = [lis(11, self.INTERNAL), addi(11, 11, self.INTERNAL), d_form(48, 2, 11, 0)]
        self.assertIn(self.INTERNAL, self.kinds(code + [BLR]))
        for index in (x_form(1, 11, 10, 535), x_form(1, 10, 11, 535), x_form(1, 11, 10, 599)):  # lfsx (both ways), lfdx
            self.assertEqual(self.kinds(code + [index, BLR]), {})

    def test_the_select_table_is_a_pool_constant_that_an_addi_takes(self):
        table = verify_ltcg.SELECT_TABLE
        self.assertEqual(self.kinds([lis(11, table), addi(11, 11, table), BLR]), {table: 'pool'})
        self.assertEqual(self.kinds([lis(11, table + 8), addi(11, 11, table + 8), BLR]), {})


class CalleeConstantTests(unittest.TestCase):
    """A linked callee's constants lie where CD2 has them, unless a function of the file itself loads their value."""
    CALLEE, SHARED, OWN, THEIRS = CODE + 0x100, 0x820EA9A0, 0x820EA9A4, 0x820EA9A8

    def constants(self, taken=('?Callee@@YAXXZ',), matching=True):
        memory = {}
        for start, code in ((CODE, [lis(11, self.SHARED), d_form(48, 1, 11, self.SHARED),
                                    lis(10, self.OWN), d_form(48, 2, 10, self.OWN), BLR]),
                            (self.CALLEE, [lis(11, self.THEIRS), addi(11, 11, self.THEIRS),
                                           d_form(48, 1, 11, self.SHARED - self.THEIRS), d_form(48, 2, 11, 0), BLR])):
            memory.update((start + 4 * i, w) for i, w in enumerate(code))
        memory.update({self.SHARED: 0x40E00000, self.OWN: 0x41100000, self.THEIRS: 0x41300000})
        manifest = {'files': {'src/a.cpp': [], 'src/b.cpp': [dict(address='0x%08X' % self.CALLEE, size=20,
                                                                  symbol='?Callee@@', matching=matching)]}}
        return verify_ltcg.model_constants(
            lambda a, n: struct.pack('>%dI' % (n // 4), *(memory.get(a + i, 0) for i in range(0, n, 4))),
            [dict(address=CODE, size=20)], [('x/%s.obj' % verify_ltcg.dependency_tag('src/b.cpp'), list(taken))], manifest)

    def test_the_callees_constant_is_added_and_the_files_own_keep_their_kind(self):
        self.assertEqual({a: kind for _, _, kind, a in self.constants()},
                         {self.SHARED: 'extern', self.OWN: 'extern', self.THEIRS: 'laid'})

    def test_a_function_the_file_does_not_take_adds_nothing(self):
        self.assertNotIn(self.THEIRS, [a for _, _, _, a in self.constants(taken=('?Other@@YAXXZ',))])

    def test_an_unmatched_callee_adds_nothing(self):
        self.assertNotIn(self.THEIRS, [a for _, _, _, a in self.constants(matching=False)])

    def test_a_table_the_files_functions_reach_comes_last(self):
        table = verify_ltcg.RDATA[0] + 0x5000
        with mock.patch.object(verify_ltcg, 'table_address', lambda read, funcs, consts: table):
            self.assertEqual(self.constants()[-1], (0, 0.0, 'tables', table))
        self.assertNotIn('tables', [kind for _, _, kind, _ in self.constants()])


class TableLayoutTests(unittest.TestCase):
    """The whole-program model's constants: before and after our sources' own tables, as in CD2."""
    CONSTANT, TABLE = verify_ltcg.RDATA[0] + 0x9000, verify_ltcg.RDATA[0] + 0x5000

    def address(self, code):
        memory = {CODE + 4 * i: w for i, w in enumerate(code)}
        return verify_ltcg.table_address(
            lambda a, n: struct.pack('>%dI' % (n // 4), *(memory.get(a + i, 0) for i in range(0, n, 4))),
            [dict(address=CODE, size=4 * len(code))], [(48, 0.5, 'laid', self.CONSTANT)])

    def test_a_table_reached_from_a_constant_is_found(self):
        self.assertEqual(self.address([lis(11, self.CONSTANT), addi(28, 11, self.CONSTANT),
                                       addi(3, 28, self.TABLE - self.CONSTANT), BLR]), self.TABLE)

    def test_a_table_with_an_address_of_its_own_is_not(self):
        self.assertIsNone(self.address([lis(11, self.CONSTANT), d_form(48, 1, 11, self.CONSTANT), lis(10, self.TABLE),
                                        addi(3, 10, self.TABLE), BLR]))

    def test_the_constants_keep_their_distances_around_the_tables(self):
        base = self.TABLE
        consts = [(48, 1.0, 'laid', base - 0x10), (48, 2.0, 'laid', base + 0x40), (48, 3.0, 'laid', base + 0x50)]
        env = verify_ltcg.env_source('x', consts, tables=(base, 0x20))
        high = verify_ltcg.high_source(consts, (base, 0x20))
        self.assertEqual(env.count('static const int g_vl_p'), 3)  # 0x10 - 4 bytes up to the tables
        self.assertIn('g_vl_s0 = 1.0f;', env)
        self.assertNotIn('= 2.0f;', env)
        self.assertIn('return (double)g_vl_s0 + VerifyLtcgConstRegsHigh();', env)
        lines = high.splitlines()
        first, second = (next(i for i, x in enumerate(lines) if v in x) for v in ('= 2.0f;', '= 3.0f;'))
        self.assertEqual(sum('static const int' in x for x in lines[:first]), 7)  # 0x40 - 0x20 behind their end
        self.assertEqual(sum('static const int' in x for x in lines[first:second]), 3)

    def test_without_tables_one_object_has_every_constant(self):
        consts = [(48, 1.0, 'laid', self.TABLE), (48, 2.0, 'laid', self.TABLE + 0x10)]
        text = verify_ltcg.env_source('x', consts)
        self.assertIn('return (double)g_vl_s0 + (double)g_vl_s1;', text)
        self.assertEqual(text.count('static const int g_vl_p'), 3)


class DataObject:
    """A plain object with data and the code that reads it: sections [(name, characteristics, data)], symbols
    [(name, value, section, storage class)], functions {name: [(opcode, symbol)]}"""

    def __init__(self, sections, symbols, functions=None):
        self.bodies = functions or {}
        code = b''.join(struct.pack('>I', op << 26) for b in self.bodies.values() for op, _ in b)
        self.sections = [dict(name=n, ch=ch, data=data, size=len(data), relocs=[]) for n, ch, data in sections]
        self.sections.append(dict(name='.text', ch=0x60000020, data=code, size=len(code), relocs=[]))
        self.symbols = {i: types.SimpleNamespace(name=n, value=v, sec=s, cls=c) for i, (n, v, s, c) in enumerate(symbols)}

    def functions(self):
        out, at = {}, 0
        for name, body in self.bodies.items():
            out[name] = (len(self.sections), at, 4 * len(body))
            at += 4 * len(body)
        return out

    def relocations(self, name):
        return [(4 * i, verify_ltcg.relocs.REFLO, sym, 0) for i, (_, sym) in enumerate(self.bodies[name])]


class OwnConstantTests(unittest.TestCase):
    """A source that defines a constant of the value of one CD2 has behind the tables is linked before it."""

    def test_the_scalars_of_an_object_are_its_own(self):
        thirty, one, two = struct.pack('>f', 30.0), struct.pack('>f', 1.0), struct.pack('>f', 2.0)
        obj = DataObject([('.rdata', 0x40000040, thirty + bytes(4) + one + one), ('.rdata', 0x40001040, two)],
                         [('.rdata', 0, 1, 3), ('fRate', 0, 1, 3), ('fZero', 4, 1, 3), ('Table', 8, 1, 3),
                          ('__real@40000000', 0, 2, 2)])
        with mock.patch.multiple(verify_ltcg, _obj=lambda p: obj, _file_key=lambda p: p, _object_memo=lambda k, f: f()):
            self.assertEqual(verify_ltcg.own_floats('a.obj'), {thirty})

    def test_it_comes_before_them_on_the_link_line(self):
        built = {s: (s + '_plain.obj', s + '.obj') for s in 'abc'}
        env = dict(env='env.obj', high='high.obj')
        self.assertEqual(verify_ltcg.link_line(built, ['b'], env, 'stubs.obj'),
                         ['b.obj', 'high.obj', 'a.obj', 'c.obj', 'env.obj', 'stubs.obj'])
        self.assertEqual(verify_ltcg.link_line(built, [], dict(env='env.obj'), None),
                         ['a.obj', 'b.obj', 'c.obj', 'env.obj'])


class UnwrittenGlobalTests(unittest.TestCase):
    """A global that CD2 loads and nothing in the program writes gets a writer, so that c2 does not fold it."""
    GLOBAL, LOAD, STORE, ADDRESS = '?m_fHeight@cProfile@Game@@0MA', 48, 52, 14

    def found(self, body, entry, cd2=(), section=0xC0000040):
        obj = DataObject([('.data', section, struct.pack('>f', 0.25))], [(self.GLOBAL, 0, 1, 2)], {'?f@@YAXXZ': body})
        manifest = dict(files={'a.cpp': [dict(address='0x82200000', size=8, symbol='?f@@', **entry)]})
        with mock.patch.object(verify_ltcg.relocs, 'Obj', lambda p: obj):
            return verify_ltcg.unwritten_globals({'a.cpp': 'a.obj'}, manifest, lambda f: list(cd2))

    def test_a_global_an_exact_function_loads_is_found(self):
        self.assertEqual(self.found([(self.LOAD, self.GLOBAL)], {}), {'a.cpp': [self.GLOBAL]})

    def test_one_the_program_writes_or_takes_the_address_of_is_not(self):
        for op in (self.STORE, self.ADDRESS):
            self.assertEqual(self.found([(self.LOAD, self.GLOBAL), (op, self.GLOBAL)], {}), {})

    def test_a_constant_is_not(self):
        self.assertEqual(self.found([(self.LOAD, self.GLOBAL)], {}, section=0x40000040), {})

    def test_work_in_progress_is_no_evidence(self):
        self.assertEqual(self.found([(self.LOAD, self.GLOBAL)], dict(matching=False)), {})

    def test_a_function_exact_only_under_ltcg_needs_cd2s_load(self):
        data, constant = verify_ltcg.CD2_DATA[1][0] + 8, verify_ltcg.RDATA[0] + 8
        for a, op, want in ((data, 48, {'a.cpp': [self.GLOBAL]}), (constant, 48, {}), (data, 32, {})):
            self.assertEqual(self.found([(self.LOAD, self.GLOBAL)], dict(ltcg=True), [(0, 'load', a, op)]), want)

    def test_the_writer_assigns_each(self):
        text = verify_ltcg.writer_text([self.GLOBAL, '?s_bOn@cProfile@Game@@2_NA'], 'VerifyLtcgWriter_a')
        self.assertIn('extern "C" void VerifyLtcgWriter_a(int n)', text)
        self.assertIn('    ::Game::cProfile::m_fHeight = n;', text)
        self.assertIn('    ::Game::cProfile::s_bOn = n != 0;', text)


class UndecoratedTests(unittest.TestCase):
    """DbgHelp is not thread-safe, so one function calls it, behind one lock."""

    def test_the_model_asks_the_one_function_that_holds_the_lock(self):
        for tool in pathlib.Path(verify_ltcg.__file__).parent.glob('*.py'):
            calls = tool.read_text(encoding='utf-8').count('dbghelp.UnDecorateSymbolName')
            self.assertEqual(calls, 1 if tool.name == 'verify_src.py' else 0, tool.name)

    def test_a_name_it_cannot_say_is_empty(self):
        with mock.patch.object(verify_ltcg, 'undecorate', side_effect=RuntimeError), \
                mock.patch.object(verify_ltcg, '_UNDECORATED', {}):
            self.assertEqual(verify_ltcg.undecorated('?x'), '')


class ThresholdProbeTests(unittest.TestCase):
    """A link's inlining threshold, read off the probe calls that it kept."""

    def threshold(self, passed, actual):
        memory, names = {}, []
        for k in verify_ltcg.PROBE_OPS:
            callee, caller = CODE + 0x200 * k, CODE + 0x200 * k + 0x100
            body = [NOP] * (k + 2) + [BLR]
            value = 4 * len(body) - verify_ltcg.PROBE_BENEFIT
            kept = value >= max(actual, verify_ltcg.PROBE_ALWAYS)
            for start, ws in ((callee, body), (caller, [bl(caller, callee) if kept else NOP, BLR])):
                memory.update({start + 4 * i: w for i, w in enumerate(ws)})
            names += [(callee, '?VerifyLtcgProbe%d@@YAHXZ' % k, 'env.obj'), (caller, '?VerifyLtcgProbeCall%d@@YAXXZ' % k, 'env.obj')]
        with mock.patch.object(verify_ltcg, 'map_functions', lambda path: sorted(names)):
            return verify_ltcg.probe_threshold(
                lambda a, n: struct.pack('>%dI' % (n // 4), *(memory.get(a + i, 0) for i in range(0, n // 4 * 4, 4))),
                't.map', passed)

    def test_the_bracket_that_fits_is_the_threshold(self):
        self.assertEqual(self.threshold(88, 80), 80)
        self.assertEqual(self.threshold(64, 96), 96)

    def test_a_threshold_too_low_to_measure_is_never_the_wanted_one(self):
        for actual in (56, 48, 40):
            got = self.threshold(64, actual)
            self.assertEqual(got, 56)
            self.assertLess(got, verify_ltcg.CD2_INLT_REF)

    def test_a_threshold_no_bracket_gives_is_an_error(self):
        with self.assertRaises(RuntimeError):
            self.threshold(88, 88)


class StubTests(unittest.TestCase):
    def test_a_thread_local_lies_at_its_offset(self):
        name = '?m_ptr@hkMonitorStream@@0PAPADA'
        with tempfile.TemporaryDirectory() as d:
            path = verify_ltcg.write_stubs(['?f@@YAXXZ', name], os.path.join(d, 'stubs.obj'), refs=['?g@@YAXXZ'])
            obj = verify_ltcg.relocs.Obj(path)
            by_name = {s.name: s for s in obj.symbols.values()}
            sections = [bytes(s['name'], 'latin-1') if isinstance(s['name'], str) else s['name'] for s in obj.sections]
            self.assertEqual((by_name[name].value, sections[by_name[name].sec - 1].rstrip(b'\0')), (8, b'.tls'))
            self.assertEqual(sections[by_name['?f@@YAXXZ'].sec - 1].rstrip(b'\0'), b'.text')
            self.assertEqual(by_name['?g@@YAXXZ'].sec, 0)


class ReferenceCountTests(unittest.TestCase):
    """Which references of CD2's code the repository's own functions do not explain."""

    def test_only_calls_from_unknown_functions_are_outside(self):
        callee = CODE + 0x100
        image = Image({CODE: [bl(CODE, callee), BLR], CODE + 0x40: [bl(CODE + 0x40, callee), BLR],
                       CODE + 0x80: [bl(CODE + 0x80, callee), BLR], callee: [BLR]})
        manifest = dict(files={'a.cpp': [dict(address='0x%08X' % CODE, size=8, symbol='?a@@')]})
        with mock.patch.multiple(verify_ltcg, CD2_CODE=((CODE, image.end),), CD2_PDATA=(PDATA, image.pdata_end)):
            self.assertEqual(verify_ltcg.framed_functions(image.read)[CODE + 0x40], CODE + 0x48)
            self.assertEqual(verify_ltcg.outside_branch_counts(image.read, manifest)[callee], 2)
            self.assertEqual(verify_ltcg.outside_branch_counts(image.read, manifest, {CODE + 0x40})[callee], 1)

    def test_a_folded_address_counts_the_references_to_all_its_functions(self):
        one, two = '?One@@YAXXZ', '?Two@@YAXXZ'
        here = verify_ltcg.collections.Counter({verify_ltcg.ref_norm(one): 1, verify_ltcg.ref_norm(two): 3})
        self.assertEqual(verify_ltcg.fold_references(here, (), verify_ltcg.ref_norm(one)), 1)
        self.assertEqual(verify_ltcg.fold_references(here, (one, two), verify_ltcg.ref_norm(one)), 4)


class FakeObject:
    """A plain object as the dependency rules read it: {function: [what it refers to]}, functions called by REL24"""
    internal = frozenset()

    def __init__(self, bodies, data=()):
        self.bodies = bodies
        self.sections = [dict(ch=0xC0000040)]
        self.symbols = {i: types.SimpleNamespace(name=n, sec=1) for i, n in enumerate(data)}

    def functions(self):
        return list(self.bodies)

    def relocations(self, name):
        return [(4 * i, verify_ltcg.relocs.REL24 if s in self.bodies or s.startswith('?x') else verify_ltcg.relocs.REFLO, s, 0)
                for i, s in enumerate(self.bodies[name])]


class WorkInProgressTests(unittest.TestCase):
    """What only a file's own work in progress calls is no part of its model."""

    def test_its_references_are_left_out(self):
        manifest = dict(files={'a.cpp': [dict(symbol='?done@@'), dict(symbol='?draft@@', matching=False)]})
        without = verify_ltcg.unproven_functions('a.cpp', manifest)
        self.assertEqual(without, ('?draft@@',))
        self.assertEqual(verify_ltcg.unproven_functions('b.cpp', manifest), ())
        obj = FakeObject({'?done@@YAXXZ': ['?x1@@YAXXZ'], '?draft@@YAXXZ': ['?x1@@YAXXZ', '?x2@@YAXXZ']})
        with mock.patch.multiple(verify_ltcg, _obj=lambda p: obj, _file_key=lambda p: p, _object_memo=lambda k, f: f()):
            self.assertEqual(verify_ltcg.code_symbols('a.obj'), {'?x1@@YAXXZ', '?x2@@YAXXZ'})
            self.assertEqual(verify_ltcg.code_symbols('a.obj', without), {'?x1@@YAXXZ'})

    def test_it_registers_no_constant_of_the_whole_program(self):
        manifest = dict(files={'a.cpp': [dict(address='0x82200000', size=8, symbol='?done@@'),
                                         dict(address='0x82200100', size=8, symbol='?draft@@', matching=False)]})
        seen = []
        with mock.patch.multiple(verify_ltcg, whole_sources=lambda: ['a.cpp'], table_address=lambda *a: None,
                                 direct_constants=lambda read, funcs: seen.extend(funcs) or []):
            verify_ltcg.whole_constants(None, manifest)
        self.assertEqual([f['symbol'] for f in seen], ['?done@@'])


class DependencyTests(unittest.TestCase):
    """The functions of another file that a file's model links with the one it calls."""
    TAKEN, HELPER, SETTER, OTHER = '?taken@@YAXXZ', '?helper@@YAXXZ', '?setter@@YAXXZ', '?other@@YAXXZ'

    def run_rule(self, rule, targets, mine=(), ltcg_only=(), varied=()):
        obj = FakeObject({self.TAKEN: [self.HELPER, 'count'], self.HELPER: [], self.SETTER: ['count'], self.OTHER: ['else']},
                         data=['count', 'else'])
        counts = verify_ltcg.collections.Counter(s for b in obj.bodies.values() for s in b)
        with mock.patch.multiple(verify_ltcg, _obj=lambda *a: obj, _file_key=lambda p: p, _object_memo=lambda k, f: f(),
                                 virtual_functions=lambda o: [], body_references=lambda o: (counts, {}),
                                 ref_norm=lambda n: n, publicized=lambda n: n,
                                 varied_argument_functions=lambda o: list(varied),
                                 ltcg_only_prefixes=lambda: verify_ltcg._Prefixes(ltcg_only)), \
                mock.patch.object(verify_ltcg.coff, 'functions', lambda o: [(n, b'', []) for n in obj.bodies]):
            return rule([('dep.obj', {self.TAKEN})], verify_ltcg.collections.Counter(mine), targets)

    def test_a_function_that_writes_shared_data_is_a_root(self):
        self.assertEqual(self.run_rule(verify_ltcg.dependency_roots, {}), [self.SETTER])

    def test_a_function_called_from_many_places_is_a_root(self):
        many = {self.HELPER: verify_ltcg.REF_CAP}
        self.assertEqual(self.run_rule(verify_ltcg.dependency_roots, many), [self.HELPER, self.SETTER])
        self.assertEqual(self.run_rule(verify_ltcg.dependency_roots, many, mine=[self.HELPER]), [self.SETTER])
        self.assertEqual(self.run_rule(verify_ltcg.dependency_roots, many, ltcg_only=[self.HELPER[:9]]), [self.SETTER])

    def test_a_reached_function_gets_cd2s_other_calls(self):
        self.assertEqual(self.run_rule(verify_ltcg.dependency_calls, {self.HELPER: 8}), {self.HELPER: 7})
        self.assertEqual(self.run_rule(verify_ltcg.dependency_calls, {self.HELPER: 1}), {})
        self.assertEqual(self.run_rule(verify_ltcg.dependency_calls, {self.OTHER: 8}), {})  # not reached
        self.assertEqual(self.run_rule(verify_ltcg.dependency_calls, {self.HELPER: 8}, mine=[self.HELPER]), {})
        self.assertEqual(self.run_rule(verify_ltcg.dependency_calls, {self.HELPER: verify_ltcg.REF_CAP}), {})  # a root

    def test_a_function_exact_only_under_ltcg_gets_them_when_its_arguments_vary(self):
        only = [self.HELPER[:9]]
        self.assertEqual(self.run_rule(verify_ltcg.dependency_calls, {self.HELPER: 8}, ltcg_only=only), {})
        self.assertEqual(self.run_rule(verify_ltcg.dependency_calls, {self.HELPER: 8}, ltcg_only=only,
                                       varied=[self.HELPER]), {self.HELPER: 7})


class PhantomCallTests(unittest.TestCase):
    """A phantom calls its callee as CD2's callers do."""

    def call(self, name, instances=None):
        return verify_ltcg.phantom_call(name, instances)[2]

    def test_an_argument_is_the_phantoms_own(self):
        self.assertEqual(self.call('?Add@cThing@@QAAXI_N@Z'), '((cThing *)p)->cThing::Add(a0, a1);')

    def test_an_argument_all_callers_pass_alike_is_that_constant(self):
        self.assertEqual(self.call('?BroadcastTermPacket@cReplicationManager@Network@@SAXII_N@Z'),
                         'Network::cReplicationManager::BroadcastTermPacket(a0, a1, true);')
        self.assertEqual(self.call('?BroadcastTermPacket@cReplicationManager@Network@@SAXPAX_N@Z'),
                         'Network::cReplicationManager::BroadcastTermPacket(a0, a1);')  # another overload

    def test_a_method_all_callers_call_on_one_object_is_called_on_it(self):
        self.assertEqual(self.call('?IsNodeInGame@NetP2P@Network@@QBA_NE@Z'),
                         'return (&::Network::g_NetP2P)->Network::NetP2P::IsNodeInGame(a0);')
        self.assertEqual(self.call('?RetLocalNodeID@NetP2P@Network@@QBAEXZ'),
                         'return ((const Network::NetP2P *)p)->Network::NetP2P::RetLocalNodeID();')

    def test_an_argument_all_callers_pass_a_local_for_is_a_local(self):
        self.assertEqual(self.call('?GetRecentValueUInt32@cReplicatedClass@@QAA_NEIAAI@Z'),
                         'unsigned int v2 = a2; bool r = ((cReplicatedClass *)p)->cReplicatedClass::GetRecentValueUInt32'
                         '(a0, a1, v2); a2 = v2; return r;')

    def test_the_functions_the_phantoms_call_are_listed(self):
        text = (verify_ltcg.PHANTOM_HEAD + 'extern "C" void VerifyLtcgPhantomX0(void *p) { f(); }  // ?f@@YAXXZ\n'
                'void g() { }  // ?g@@YAXXZ\n')
        self.assertEqual(verify_ltcg.called_by_phantoms(text), {verify_ltcg.publicized('?f@@YAXXZ')})


class VariedArgumentTests(unittest.TestCase):
    """The functions whose arguments LTCG could not fold in CD2, from every call of the game."""
    INSTANCE = '?IsNodeInGame@NetP2P@Network@@QBA_NE@Z'

    def prefixes(self, symbol, sites):
        import cd2
        manifest = {'files': {'a.cpp': [dict(address='0x%08X' % CODE, size=0x40, symbol='?caller@@'),
                                        dict(address='0x%08X' % (CODE + 0x100), size=8, symbol=symbol)]}}
        with tempfile.TemporaryDirectory() as d:
            for name in ('cd2.exe', 'manifest.json'):
                pathlib.Path(d, name).write_bytes(b'x')
            with mock.patch.multiple(cd2, WORK=d, EXE=os.path.join(d, 'cd2.exe'),
                                     MANIFEST=os.path.join(d, 'manifest.json'), manifest=lambda: manifest), \
                    mock.patch.object(verify_ltcg, 'calls_to', lambda a: sites if a == CODE + 0x100 else []):
                return set(verify_ltcg._varied_argument_prefixes()) - set(verify_ltcg.VARIED_INLINES)

    def test_another_value_from_outside_the_file_varies_the_argument(self):
        inside, outside = CODE + 4, CODE + 0x1000
        one, two = [0] * 8, [0] * 7 + [1]
        self.assertEqual(self.prefixes('?f@@', [(inside, one), (outside, two)]), {'?f@@'})
        self.assertEqual(self.prefixes('?f@@', [(inside, one), (outside, one)]), set())
        self.assertEqual(self.prefixes(self.INSTANCE, [(inside, one), (outside, two)]), set())


class NearEscapeTests(unittest.TestCase):
    """The escapes a nearly exact function names are kept only when they make it exact and lose nothing."""

    def model(self, exact_with, exact_without, proven):
        built = []

        def build(srcpath, plain, consts, where, env, flags, deps, escapes, *rest):
            built.append(set(escapes))
            return where, sorted(escapes), 0

        def escapes(funcs, plain, read, sizes=None, image=None, near=False):
            if image is None:
                return {'::a'}
            return {'::a', '::b'} if near or proven and '::b' in image[1] else {'::a'}
        with tempfile.TemporaryDirectory() as d, mock.patch.multiple(
                verify_ltcg, build_ltcg=build, model_escapes=escapes,
                exact_functions=lambda f, p, r, image: exact_with if '::b' in image[1] else exact_without):
            return verify_ltcg.build_model('a.cpp', 'a.obj', [], None, [], d, {}, optref=False)[1], built

    def test_a_proven_escape_is_kept(self):
        self.assertEqual(self.model({1, 2}, {1}, True)[0], {'::a', '::b'})

    def test_an_escape_that_makes_nothing_exact_is_not(self):
        self.assertEqual(self.model({1}, {1}, True)[0], {'::a'})

    def test_an_escape_that_loses_a_function_is_not(self):
        self.assertEqual(self.model({2, 3}, {1}, True)[0], {'::a'})

    def test_an_escape_the_exact_function_does_not_pair_is_not(self):
        self.assertEqual(self.model({1, 2}, {1}, False)[0], {'::a'})


class OtherFunctionTests(unittest.TestCase):
    def test_a_declared_fold_is_the_same_function(self):
        with mock.patch.object(verify_ltcg.relocs, 'load_aliases', lambda path: {0x82735B48: {'??$_Destroy_range@X@@YAXXZ'}}):
            other = verify_ltcg.other_function({0x82735B48: ['?DestroySafePointers@unknown@@']})
        self.assertFalse(other('??$_Destroy_range@X@@YAXXZ', 0x82735B48))
        self.assertFalse(other('?DestroySafePointers@unknown@@YAXXZ', 0x82735B48))
        self.assertTrue(other('?Another@@YAXXZ', 0x82735B48))
        self.assertFalse(other('?Another@@YAXXZ', 0x82735B4C))


if __name__ == '__main__':
    unittest.main()
