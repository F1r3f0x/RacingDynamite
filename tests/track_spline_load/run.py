"""Differential contract for Race_LoadTrackSplines (track_spline_load.c)."""
import hashlib
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from font_scan.contract import FTOL, locked_conversion
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

ENTRY = 0x414e40
EXTENT = 4164
BODY_HASH = 'd2c902619b869e37c28ee4b77977ff14f4d1fee6a13d4261d1651f169576747f'

HEAP = 0x760000
PLAYERS = 0x790000
RACERS = 0x791000
PLC = 0x796000
MSH = 0x797000
ROADS = 0x798000
END = 0x79a000

DATA = {
    '_g_AverageTrackPositionX': 0x639c10,
    '_g_AverageTrackPositionZ': 0x639c18,
    '_g_NumRacers': 0x6192f0,
    '_g_SplineResultRail': 0x63a152,
    '_g_SplineResultSection': 0x63a150,
    '_g_TrackSplineCount': 0x5287f8,
    '_g_gameSavedSettings': 0x6393a0,
    '_g_pActiveMSH': 0x525e60,
    '_g_pActivePLC': 0x54f9cc,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pRacerStats': 0x63a018,
    '_g_pTrackModelHeader': 0x639b24,
    '_g_pTrackRoadSequence': 0x552f60,
    '_g_pTrackSplineBufferA': 0x63a144,
    '_g_pTrackSplineBufferB': 0x63a148,
    '_g_pTrackSplineNodes': 0x63a01c,
    '_g_pTrackSplinePointers': 0x63a024,
    '_g_pTrackSplinePointersB': 0x63a158,
    '_g_pTrackTriangles': 0x63a164,
    '_g_pTrackVertexCoords': 0x639b20,
    '_g_pTrackWorldCoords': 0x639b2c,
    '_g_trackSplineDifficultyScaleA': 0x479780,
    '_g_trackSplineDifficultyScaleB': 0x479788,
    '_g_trackSplineFileName': 0x63a040,
    '_g_trackSplineInsetRadius': 0x479798,
    '_g_trackSplineMarkerCursor': 0x63a140,
    '_g_trackSplineModelTuning': 0x493960,
    '_g_trackSplineNodeCursor': 0x63a160,
    '_g_trackSplineOrder': 0x4c5488,
    '_g_trackSplinePreviousX': 0x63a030,
    '_g_trackSplinePreviousZ': 0x639b30,
    '_g_trackSplineTriByteSize': 0x63a028,
    '_g_trackSplineTriData': 0x639c0c,
    '_g_trackSplineTriLookup': 0x639c08,
    '_g_trackSplineTriPathFormat': 0x493c80,
    '_g_currentTrackBaseName': 0x552f40,
    '_g_currentTrackDir': 0x553790,
}
CALLS = {
    '_srand': 0x4694d0,
    '_File_ReadAt': 0x457420,
    '_Menu_ComputeTrackCentroid': 0x415ee0,
    '_Menu_FindTrackSplineNode': 0x4160b0,
    '__ftol': FTOL,
    '_calloc': 0x4692c0,
    '_free': 0x4693b0,
    '_malloc': 0x469400,
    '_sprintf': 0x4695c0,
}

CASES = [
    ('diff0-single-racer', dict(diff=0, racers=1, model=0, seed_x=42.7)),
    ('diff0-two-racers', dict(diff=0, racers=2, model=1, seed_x=-15.3)),
    ('diff1-three-racers', dict(diff=1, racers=3, model=2, seed_x=100.0)),
    ('diff2-two-racers', dict(diff=2, racers=2, model=0, seed_x=0.0)),
    ('diff3-two-racers', dict(diff=3, racers=2, model=3, seed_x=999.9)),
    ('diff9-unsupported', dict(diff=9, racers=2, model=0, seed_x=7.0)),
]


class TrackSplineOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)
        self.data = dict(DATA)
        self.calls = dict(CALLS)

    def _alloc(self, size):
        size = max(1, (size + 15) & ~15)
        ptr = self.heap_ptr
        self.heap_ptr += size
        return ptr

    def _hook(self, name):
        def fn(uc, addr, size, _):
            esp = uc.reg_read(UC_X86_REG_ESP)
            ret = struct.unpack('<I', uc.mem_read(esp, 4))[0]
            if name == '_calloc':
                n, sz = struct.unpack('<II', uc.mem_read(esp + 4, 8))
                ptr = self._alloc(n * sz)
                self.events.append(f'calloc:{n}:{sz}')
                uc.reg_write(UC_X86_REG_EAX, ptr)
            elif name == '_malloc':
                sz = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
                ptr = self._alloc(sz)
                self.events.append(f'malloc:{sz}')
                uc.reg_write(UC_X86_REG_EAX, ptr)
            elif name == '_free':
                self.events.append('free')
                uc.reg_write(UC_X86_REG_EAX, 0)
            elif name == '_srand':
                s = struct.unpack('<i', uc.mem_read(esp + 4, 4))[0]
                self.events.append(f'seed:{s}')
                uc.reg_write(UC_X86_REG_EAX, 0)
            elif name == '_Menu_ComputeTrackCentroid':
                self.events.append('centroid')
                uc.mem_write(0x639c10, words(123))
                uc.mem_write(0x639c18, words(456))
                uc.reg_write(UC_X86_REG_EAX, 0)
            elif name == '_Menu_FindTrackSplineNode':
                self.events.append('find')
                uc.reg_write(UC_X86_REG_EAX, 0)
            elif name == '_sprintf':
                self.events.append('sprintf')
                uc.reg_write(UC_X86_REG_EAX, 0)
            elif name == '_File_ReadAt':
                _, buf, sz, _ = struct.unpack('<IIII', uc.mem_read(esp + 4, 16))
                rec = bytearray(sz)
                if sz >= 110:
                    rec[0] = 7
                    struct.pack_into('<h', rec, 1, 0)
                    struct.pack_into('<h', rec, 23, 1)
                    rec[109] = 0
                uc.mem_write(buf, bytes(rec))
                self.events.append('read')
                uc.reg_write(UC_X86_REG_EAX, 0)
            uc.reg_write(UC_X86_REG_EIP, ret)
            uc.reg_write(UC_X86_REG_ESP, esp + 4)
        return fn

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        hooks = {va: self._hook(name) for name, va in self.calls.items() if name != '__ftol'}
        add_scoped_code_hooks(vm.uc, hooks)
        return vm

    def observe(self, vm, original, diff, racers, model, seed_x):
        vm.reset()
        uc = vm.uc
        self.events = []
        self.heap_ptr = HEAP
        vm.write(HEAP, b'\x00' * (PLAYERS - HEAP))
        vm.write(PLAYERS, b'\x00' * 0x1000)
        vm.write(RACERS, b'\x00' * 0x1000)
        vm.write(PLC, b'\x00' * 0x1000)
        vm.write(MSH, b'\x00' * 0x1000)
        vm.write(ROADS, b'\x00' * 0x1000)
        vm.write(0x4c5488, b'\x00' * 16)

        vm.write(0x6192f0, words(racers))
        vm.write(0x5287f8, words(1))
        vm.write(0x6393a0 + 12, words(diff))
        vm.write(0x552ffc, words(PLAYERS))
        vm.write(0x5daffc, words(RACERS))
        vm.write(0x54f9cc, words(PLC))
        vm.write(0x525e60, words(MSH))
        vm.write(0x552f60, words(ROADS))
        vm.write(0x553790, b'TRK\x00')
        vm.write(0x552f40, b'01\x00')

        for r in range(racers):
            vm.write(PLAYERS + r * 76, words(model))
        vm.write(RACERS, struct.pack('<d', seed_x))

        # PLC count = 1, model 0 at offset 0
        vm.write(PLC, struct.pack('<6i', 1, 0, 0, 10, 20, 30))
        # Road sequence entry 0 points to PLC model 0, reverse -1
        vm.write(ROADS, struct.pack('<ii', 0, -1))
        # Minimal MSH header at offset 0: 2 verts, 1 poly
        vm.write(MSH, struct.pack('<iiiiiiii', 2, 1, 0, 0, 0, 100, 20, 50))

        vm.write(STACK, words(STOP))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert not faults, f'original={original} faults={faults} eip={hex(uc.reg_read(UC_X86_REG_EIP))}'
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff

        order = list(struct.unpack('<7H', bytes(uc.mem_read(0x4c5488, 14))))
        stats_ptr = struct.unpack('<I', bytes(uc.mem_read(0x63a018, 4)))[0]
        r1_speed = struct.unpack('<d', bytes(uc.mem_read(stats_ptr + 124, 8)))[0] if racers > 1 else 0.0
        r1_i72 = struct.unpack('<i', bytes(uc.mem_read(stats_ptr + 124 + 72, 4)))[0] if racers > 1 else 0
        prev_x = struct.unpack('<i', bytes(uc.mem_read(0x63a030, 4)))[0]
        prev_z = struct.unpack('<i', bytes(uc.mem_read(0x639b30, 4)))[0]
        return dict(final=dict(order=order, r1_speed=r1_speed, r1_i72=r1_i72,
                               prev_x=prev_x, prev_z=prev_z), accesses=self.events)

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for label, args in CASES:
            orig = self.observe(retail, True, **args)
            outcomes = {k: self.observe(vm, False, **args) for k, vm in engines.items()}
            cases.append(row(label, orig, outcomes))
        return cases


if __name__ == '__main__':
    oracle = TrackSplineOracle()
    owner = 'decomp/src/track_spline_load.c'
    run_contract_v2(
        'track-spline-load-v1', owner, owner, '_Race_LoadTrackSplines',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('    g_trackSplineOrder[3]=6;', '=6;', '=7;')},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
