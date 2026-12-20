"""Differential contract for Race_BuildRoadSequence (race_road_sequence.c)."""
import hashlib
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from font_scan.contract import locked_conversion
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

ENTRY = 0x416250
EXTENT = 4113
BODY_HASH = '2ec0da0fcaef2df80e3cb7d1663a9696800401b0f9c5921525bf63a8116339ac'

HEAP = 0x760000
PLC = 0x760000
MSH = 0x761000
LOOKUP = 0x763000
SEQ = 0x768000
END = 0x772000

DATA = {
    '_g_TrackSplineCount': 0x5287f8,
    '_g_pActiveMSH': 0x525e60,
    '_g_pActivePLC': 0x54f9cc,
    '_g_pTrackRoadSequence': 0x552f60,
    '_g_roadAngleTurn': 0x4797a8,
    '_g_roadAngleZero': 0x4797a0,
    '_g_roadCandidateCount553074': 0x553074,
    '_g_roadPlacementLookup553784': 0x553784,
    '_g_variable55307C': 0x55307c,
}

CALLS = {
    '_Mem_Calloc': 0x45afb0,
}


def build_nodes(specs):
    plc = [len(specs)]
    msh = []
    for t, x, y, z, tex in specs:
        base = len(msh)
        plc += [base, t, x, y, z]
        msh += [3, 1]
        msh += [0, 0, 0, 6, 0, 0, 0, 0, 6]
        msh += [tex << 16, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0]
    return plc, msh


CASES = [
    ('simple-loop-tier1', dict(specs=[
        (0, 0, 0, 0, 1), (1, 100, 0, 0, 1), (2, 100, 0, 100, 6), (2, 0, 0, 100, 2),
    ])),
    ('type300-and-type8-and-high', dict(specs=[
        (300, 10, 20, 30, 1), (8, 50, 0, 0, 1), (55, 60, 0, 0, 1),
        (0, 0, 0, 0, 1), (1, -50, 0, 100, 1), (2, -100, 0, 50, 1), (2, -50, 0, -50, 1),
    ])),
    ('centroid-tier2-and-tier3', dict(specs=[
        (0, 0, 0, 0, 5), (1, 100, 0, 0, 45), (2, 100, 0, 100, 15), (2, 0, 0, 100, 50),
    ])),
    ('split-rail-3-4-5-6', dict(specs=[
        (0, 0, 0, 0, 1), (1, 100, 0, 0, 1), (3, 200, 0, 0, 1),
        (4, 250, 0, 40, 1), (5, 250, 0, -40, 1), (6, 300, 0, 0, 1), (2, 400, 0, 50, 1),
    ])),
    ('jump-pair-7-and-9', dict(specs=[
        (0, 0, 0, 0, 1), (1, 100, 0, 0, 1), (7, 200, 0, 0, 1),
        (7, 300, 10, 0, 1), (9, 400, 0, 0, 1), (2, 400, 0, 100, 1),
    ])),
    ('doubled-y-distance-choice', dict(specs=[
        (0, 0, 0, 0, 1), (1, 100, 0, 0, 1),
        (2, 140, 0, 0, 1),    # dx=40, dy=0 -> dist=40
        (2, 100, 30, 0, 1),   # dx=0, dy=30 (2*30=60) -> dist=60 (closer if undoubled!)
        (2, 200, 0, 100, 1),
    ])),
]


class RoadSequenceOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.data = dict(DATA)
        self.calls = dict(CALLS)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)],
                              candidate_size=0x4000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, specs):
        vm.reset()
        uc = vm.uc
        events = []
        hooks = []
        alloc_idx = [0]

        def hook_ret(addr, fn):
            def cb(uc_, a, s, _):
                sp_ = uc_.reg_read(UC_X86_REG_ESP)
                ret = struct.unpack('<I', bytes(uc_.mem_read(sp_, 4)))[0]
                rc = fn(uc_, sp_)
                if rc is not None:
                    uc_.reg_write(UC_X86_REG_EAX, rc & 0xffffffff)
                uc_.reg_write(UC_X86_REG_ESP, sp_ + 4)
                uc_.reg_write(UC_X86_REG_EIP, ret)
            hooks.append(uc.hook_add(4, cb, begin=addr, end=addr))

        def do_calloc(uc_, sp_):
            pool, size = struct.unpack('<2I', bytes(uc_.mem_read(sp_ + 4, 8)))
            events.append(('calloc', pool, size))
            ptr = LOOKUP if alloc_idx[0] == 0 else SEQ
            alloc_idx[0] += 1
            return ptr

        vm.write(HEAP, b'\x00' * (END - HEAP))
        plc, msh = build_nodes(specs)
        vm.write(PLC, struct.pack(f'<{len(plc)}i', *plc))
        vm.write(MSH, struct.pack(f'<{len(msh)}i', *msh))
        vm.write(0x54f9cc, struct.pack('<I', PLC))
        vm.write(0x525e60, struct.pack('<I', MSH))
        vm.write(0x55307c, struct.pack('<I', 0x55))
        vm.write(0x553074, struct.pack('<i', 0))
        vm.write(0x5287f8, struct.pack('<i', 0))

        hook_ret(0x45afb0, do_calloc)

        sp = STACK
        vm.write(sp, words(STOP))
        uc.reg_write(UC_X86_REG_ESP, sp)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            uc.reg_write(reg, value)
        execute_reusable(uc, ENTRY if original else CANDIDATE, STOP)
        for h in hooks:
            uc.hook_del(h)
        assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
        assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff

        n = len(specs)
        out_cnt = struct.unpack('<i', bytes(uc.mem_read(0x5287f8, 4)))[0]
        seq_rows = []
        for i in range(out_cnt):
            fn, fa, rn, ra = struct.unpack('<idi d'.replace(' ', ''), bytes(uc.mem_read(SEQ + i * 24, 24)))
            seq_rows.append((fn, round(fa, 6), rn, round(ra, 6)))
        lk_rows = []
        for i in range(n):
            idx, ang = struct.unpack('<id', bytes(uc.mem_read(LOOKUP + i * 12, 12)))
            lk_rows.append((idx, round(ang, 6)))
        plc_after = list(struct.unpack(f'<{len(plc)}i', bytes(uc.mem_read(PLC, len(plc) * 4))))
        msh_after = list(struct.unpack(f'<{len(msh)}i', bytes(uc.mem_read(MSH, len(msh) * 4))))
        return dict(
            final=dict(
                ret=uc.reg_read(UC_X86_REG_EAX),
                cand_cnt=struct.unpack('<i', bytes(uc.mem_read(0x553074, 4)))[0],
                spline_cnt=out_cnt,
                seq=seq_rows,
                lookup=lk_rows,
                plc=plc_after,
                msh=msh_after,
            ),
            accesses=events,
        )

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
    oracle = RoadSequenceOracle()
    owner = 'decomp/src/race_road_sequence.c'
    run_contract_v2(
        'race-road-sequence-v1', owner, owner, '_Race_BuildRoadSequence',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '    g_TrackSplineCount = out_idx + 1;',
            'out_idx + 1;',
            'out_idx + 2;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
