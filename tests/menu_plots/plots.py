"""Observe the retail RET point sink without replacing it or the conversion helper."""
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

import pefile
from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPTAG)
from font_scan.contract import FTOL, locked_conversion
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, execute_reusable, run_contract_v2
from port_leaf_contract import check_linked_call
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, read_word, row, words
from windows_tracking import load_target

POINT, NUMERIC = 0x4160a0, 0x479760
COUNT, STATS = 0x6192f0, 0x63a018
ROWS, TABLE, CAR = 0x5287f8, 0x63a024, 0x5daffc
A, B, NODES, CARS = 0x510000, 0x510800, 0x511000, 0x520000
CONSTANTS = struct.pack('<4d', 1/16, 100, 160, 0.5)


class Plots:
    def __init__(self, radar):
        self.radar = radar
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert pe.get_data(POINT-BASE, 1) == b'\xc3'
        self.calls = dict(_Menu_DrawDebugPointStub=POINT)
        self.runtime = {}
        if radar:
            self.entry = 0x414c70
            assert digest(pe.get_data(0x14c70, 303)) == 'ed93297b461c84a66f2228d769beea0ffeeaa280d3665361ddee59ab234dc3bb'
            assert pe.get_data(NUMERIC-BASE, 32) == CONSTANTS
            self.runtime = locked_conversion(ROOT, self.image)
            self.calls['__ftol'] = FTOL
            self.data = dict(_g_pTrackSplinePointers=TABLE, _g_TrackSplineCount=ROWS,
                             _g_pGameRacerStates=CAR, _g_menuDebugNumeric=NUMERIC)
        else:
            self.entry = 0x414da0
            assert digest(pe.get_data(0x14da0, 91)) == '0581bd3b2a0cceb1a70cc40b9c62ce8a945c1daae8f896312de1cb5e7ba11bdf'
            self.data = dict(_g_NumRacers=COUNT, _g_pRacerStats=STATS)

    def linked(self, image, path, body, owner, *args):
        driver = (image.parent / 'driver.obj').read_bytes()
        result = check_linked_call(image, path, body, driver, *args)
        pe = pefile.PE(str(image), fast_load=True)
        assert pe.get_data(result['call_targets']['_Menu_DrawDebugPointStub'], 1) == b'\xc3'
        if self.radar:
            assert pe.get_data(result['data_targets']['_g_menuDebugNumeric'], 32) == CONSTANTS
        return result

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image)
        add_scoped_code_hooks(vm.uc, {POINT: self.point})
        vm.uc.hook_add(UC_HOOK_MEM_READ, self.read, begin=BASE, end=CANDIDATE-1)
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        return vm, code

    def read(self, uc, kind, address, width, value, data):
        self.trace.append(['read', address, width])

    def store(self, uc, kind, address, width, value, data):
        assert STACK-256 <= address <= STACK-width

    def point(self, uc, address, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        args = list(struct.unpack('<iib', uc.mem_read(sp+4, 9)))
        self.points.append(args)
        self.trace.append(['point', *args])
        if len(self.points) != 1:
            return
        # External perturbations test which values survive a point boundary.
        if self.mode == 'swap':
            self.vm.write(TABLE if self.radar else STATS, words(B))
            if self.radar:
                self.vm.write(CAR, words(CARS+128))
        elif self.mode == 'shrink':
            self.vm.write(ROWS if self.radar else COUNT, words(0))
        elif self.mode == 'metric':
            self.vm.write(A+84, words(0))
        elif self.mode == 'index':
            self.vm.write(STACK+4, words(1))

    def observe(self, engine, count, mode, cw, index):
        vm, code = engine
        vm.reset()
        self.vm, self.mode, self.trace, self.points = vm, mode, [], []
        if code:
            vm.write(CANDIDATE, code)
        vm.write(STACK, words(STOP, index, 0xfeedface))
        if self.radar:
            vm.write(ROWS, words(count))
            vm.write(TABLE, words(A))
            vm.write(CAR, words(CARS))
            for base in (A, B):
                for i in range(5):
                    start = base + 64 + 16*i
                    vm.write(base+4*i, words(start))
                    nodes = [NODES, NODES+(75 if base == A else 150)] if i != 1 else []
                    vm.write(start, words(*nodes, 0))
            for i in range(3):
                vm.write(NODES+75*i+26, words(-2577+i, -1599-i, 0x7fffffff-i, -0x80000000+i))
            for delta in (0, 128):
                for i in range(2):
                    vm.write(CARS+delta+i*0x484c, struct.pack('<3d', 7.25+delta+i*16, 0, -39.75-delta-i*32))
        else:
            vm.write(COUNT, words(count))
            vm.write(STATS, words(A))
            metrics = [0x7fffffff if mode == 'metric' else 5, -3, 0, 1, 2, -0x80000000, 107, 6]
            for i, metric in enumerate(metrics):
                vm.write(A+124*i+84, words(metric))
                vm.write(B+124*i+84, words(6))
        uc = vm.uc
        uc.reg_write(UC_X86_REG_FPCW, cw)
        assert not execute_reusable(uc, CANDIDATE if code else self.entry, STOP, 20000)
        assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPCW) == cw and uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        assert read_word(uc, STACK+8) == 0xfeedface
        return dict(accesses=self.trace, final=dict(points=self.points))

    def compare(self, variants):
        original = self.engine(None)
        engines = {k: self.engine(v) for k, v in variants.items()}
        if self.radar:
            inputs = [(n, m, cw, idx) for cw in (0x7f, 0x27f, 0x37f, 0xf7f)
                      for n, m, idx in [(-1, '', 0), (0, '', 0), (1, '', 1), (3, '', 0x40000001),
                                        (3, 'swap', 0), (3, 'index', 0), (3, 'shrink', 0)]]
        else:
            inputs = [(n, m, 0x37f, 0) for n, m in [(-1, ''), (0, ''), (1, ''), (7, ''),
                                                     (3, 'swap'), (3, 'shrink'), (1, 'metric')]]
        return [row(str(args), self.observe(original, *args),
                    {k: self.observe(v, *args) for k, v in engines.items()}) for args in inputs]


def run(name):
    oracle = Plots(name == 'radar')
    owner = 'decomp/src/menu.c'
    var = 'section' if oracle.radar else 'racer'
    mutation = (f'for ({var} = 0; {var} < *count;', '<', '<=')
    run_contract_v2(f'menu-{name}-v1', owner, owner, '_main', Path(__file__).with_name(name+'.c'),
                    oracle, {'negative': mutation}, emulated_entry=CANDIDATE, targets=oracle.calls,
                    data_targets=oracle.data, runtime=oracle.runtime, check_linked_hook=oracle.linked)
