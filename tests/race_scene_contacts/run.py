"""Differential contract for Race_FindSegmentQuadContacts (race.c scene segment contacts)."""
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

ENTRY = 0x40f960
EXTENT = 1401
BODY_HASH = '2558882588d2ef4f9333f8b5dc4c78969937571a48fc87511f5b4fa143ff2961'

HEAP = 0x760000
STATE = 0x760000
SEGS = 0x761000
END = 0x762000

DATA = {
    '_g_raceCollisionSceneContactZero': 0x479388,
    '_g_raceCollisionSceneEdges': 0x492ad0,
    '_g_raceCollisionSceneX': 0x4c4c10,
    '_g_raceCollisionSceneZ': 0x4c4bd0,
    '_g_raceCollisionSegmentScale': 0x479380,
}
CALLS = {
    '_Menu_SignDouble': 0x40ffa0,
    '__ftol': FTOL,
    '_Race_ApplySceneCollisionResponse': 0x40f6f0,
    '_Race_TransformFourPoints': 0x40fee0,
}

S = 0.04596
CASES = [
    ('zero-segments', dict(segs=[])),
    ('miss-outside', dict(segs=[(-100.0, 10.0 / S, 200.0, 10.0 / S)])),
    ('cross-2-edges', dict(segs=[(-100.0, 2.0 / S, 200.0, 2.0 / S)])),
    ('cross-4-edges', dict(segs=[(-100.0, 2.0 / S, 200.0, 2.0 / S), (2.0 / S, -100.0, 2.0 / S, 200.0)])),
    ('single-edge-only', dict(segs=[(2.0 / S, 2.0 / S, 2.0 / S, 200.0)])),
    ('overflow-gt-8', dict(segs=[
        (-100.0, 1.0 / S, 200.0, 1.0 / S),
        (-100.0, 1.5 / S, 200.0, 1.5 / S),
        (-100.0, 2.0 / S, 200.0, 2.0 / S),
        (-100.0, 2.5 / S, 200.0, 2.5 / S),
        (-100.0, 3.0 / S, 200.0, 3.0 / S),
    ])),
]


class SceneContactsOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)
        self.data = dict(DATA)
        self.calls = dict(CALLS)

    def _hook_resp(self, uc, addr, size, _):
        esp = uc.reg_read(UC_X86_REG_ESP)
        ret, st = struct.unpack('<II', uc.mem_read(esp, 8))
        cx, cz, ang = struct.unpack('<3d', bytes(uc.mem_read(esp + 8, 24)))
        self.events.append(('resp', round(cx, 6), round(cz, 6), round(ang, 6)))
        uc.reg_write(UC_X86_REG_EAX, 0)
        uc.reg_write(UC_X86_REG_EIP, ret)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)

    def _hook_proj(self, uc, addr, size, _):
        esp = uc.reg_read(UC_X86_REG_ESP)
        ret, st = struct.unpack('<II', uc.mem_read(esp, 8))
        sc = struct.unpack('<d', bytes(uc.mem_read(esp + 8, 8)))[0]
        self.events.append(('proj', sc))
        uc.reg_write(UC_X86_REG_EAX, 0)
        uc.reg_write(UC_X86_REG_EIP, ret)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)],
                              candidate_size=0x2000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {0x40f6f0: self._hook_resp, 0x40fee0: self._hook_proj})
        return vm

    def observe(self, vm, original, segs):
        vm.reset()
        uc = vm.uc
        self.events = []
        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(0x4c4bd0, b'\x00' * 64)
        vm.write(0x4c4c10, b'\x00' * 64)
        vm.write(STATE + 0x178, struct.pack('<8d', 0.0, 0.0, 4.0, 0.0, 4.0, 4.0, 0.0, 4.0))
        if segs:
            vm.write(SEGS, b''.join(struct.pack('<4d', *s) for s in segs))

        sp = STACK
        vm.write(sp, words(STOP, STATE, SEGS, len(segs)))
        uc.reg_write(UC_X86_REG_ESP, sp)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            uc.reg_write(reg, value)
        execute_reusable(uc, ENTRY if original else CANDIDATE, STOP)
        assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
        assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff

        rc = uc.reg_read(UC_X86_REG_EAX)
        xs = [round(x, 6) for x in struct.unpack('<8d', bytes(uc.mem_read(0x4c4c10, 64)))]
        zs = [round(x, 6) for x in struct.unpack('<8d', bytes(uc.mem_read(0x4c4bd0, 64)))]
        return dict(final=dict(rc=rc, xs=xs, zs=zs), accesses=list(self.events))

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
    oracle = SceneContactsOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-scene-contacts-v1', owner, owner, '_Race_FindSegmentQuadContacts',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '    return 1;',
            'return 1;',
            'return 0;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
