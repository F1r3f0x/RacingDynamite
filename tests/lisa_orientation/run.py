"""Run the original scene call with guarded camera records and the locked _ftol."""
from itertools import product
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unittest.mock import patch

import pefile
import port_harness_v2 as harness
from lisa_command_tables import bind_packet_loop
from vendor_runtime import rename_imports
from port_leaf_contract import check_linked_call
from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP,
                               UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG)
from font_scan.contract import FTOL, locked_conversion
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import (BASE, CANDIDATE, STACK, PRESERVED, VALUES,
                                 OriginalImage, digest, read_word, row, words)

SITE, CAMERA, SLOT, UNIT = 0x446716, 0x710104, 0x63c5f0, 0x710400
DATA = dict(_g_lisaCamera=SLOT, _g_lisaOrientationUnit=UNIT,
            _g_lisaOrientationToTenths=0x47ae20, _g_lisaOrientationAngle2700=0x47ae28,
            _g_lisaOrientationAngle900=0x47ae30, _g_lisaOrientationAngle1800=0x47ae38)


def inputs():
    for xyz in product((-5, -1, 0, 1, 5), repeat=3):
        yield str(xyz), (0, 0, 0), xyz, -721
    for i, xyz in enumerate(product((-1.001, -0.9, 0.25, 1.01), repeat=3)):
        yield f'fraction-{i}', xyz, (0, 0, 0), i
    for n in (-2**31, 2**31-1):
        for i, xyz in enumerate(((n, 1, 1), (1, n, -1), (3, -4, n), (n, n, n))):
            yield f'limit-{n}-{i}', (0, 0, 0), xyz, n
    for delta in (-0.000001, 0, 0.000001, 0.00001, -0.00001):
        yield f'pitch-{delta}', (delta, 100, 0), (100, 0, 0), 0


class Orientation(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, 0x448990, 657,
                         '39663d233dd00f447bd01d86be11b44c36e14ff8e54a2e7367c9a25e9dd5bd17',
                         0x4466d0, SITE, 502,
                         'c7285c31d959dd649a4898d05b15a6c777d9b11bfb02f76e48c78ad53e5e53c8')
        self.runtime = locked_conversion(ROOT, self.image)

    def linked(self, image, *args):
        bound = check_linked_call(image, *args)
        pe = pefile.PE(str(image), fast_load=True)
        for name, rva in bound['data_targets'].items():
            va = DATA[name]
            if va != SLOT:
                expected = struct.pack('<d', 1.0) if va == UNIT else self.image[va-BASE:va-BASE+8]
                assert pe.get_data(rva, 8) == expected
        return bound

    def engine(self, code):
        image = bytearray(self.image)
        if code:
            struct.pack_into('<i', image, SITE+1-BASE, CANDIDATE-SITE-5)
        vm = ReusableEmulator(BASE, image, [(0x710000, b'\xa5'*4096, UC_PROT_ALL)])
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        return vm, code

    def store(self, uc, kind, address, width, value, data):
        if STACK-256 <= address < STACK:
            return
        assert CAMERA+24 <= address and address+width <= CAMERA+48
        # Some axis constants are written as two words, others as one double.
        self.writes.extend(range(address-CAMERA, address-CAMERA+width))

    def observe(self, engine, position, target, roll, cw):
        vm, code = engine
        vm.reset()
        if code:
            vm.write(CANDIDATE, code)
        vm.write(UNIT, struct.pack('<d', 1.0))
        vm.write(SLOT, words(CAMERA))
        vm.write(CAMERA, struct.pack('<6d', *position, 17.5, -32.25, 123))
        vm.write(CAMERA+0x38, words(1))
        vm.write(CAMERA+0x70, words(*target, roll))
        vm.write(STACK, words(0xfeedface))
        uc = vm.uc
        uc.reg_write(UC_X86_REG_FPCW, cw)
        self.writes = []
        assert not execute_reusable(uc, SITE, SITE+5, 2000)
        assert uc.reg_read(UC_X86_REG_EIP) == SITE+5 and uc.reg_read(UC_X86_REG_ESP) == STACK
        assert read_word(uc, STACK) == 0xfeedface and tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPCW) == cw and uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        assert uc.reg_read(UC_X86_REG_EAX) == 0
        angles = struct.unpack('<3d', uc.mem_read(CAMERA+24, 24))
        if not code:
            assert angles[2] == roll
            assert (angles[1] == -32.25) == all(int(target[i]-position[i]) == 0 for i in (0, 2))
        return dict(accesses=self.writes, final=dict(angles=angles, camera=digest(uc.mem_read(CAMERA, 168))))

    def compare(self, variants):
        original = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for cw in (0x27f, 0x37f):
            for label, position, target, roll in inputs():
                args = position, target, roll, cw
                ref = self.observe(original, *args)
                cases.append(row(f'{cw:x}-{label}', ref,
                                 {k: self.observe(v, *args) for k, v in engines.items()}))
        return cases


if __name__ == '__main__':
    owner = 'decomp/src/lisa3d.c'
    oracle = Orientation()
    # Publish the same interior dispatcher label as the production linker.
    with patch.object(harness, 'rename_imports', lambda raw: rename_imports(bind_packet_loop(raw))):
        run_contract_v2('lisa-orientation-v1', owner, owner, '_Lisa_RenderScene',
                        Path(__file__).with_name('caller.c'), oracle,
                        {'negative': ('camera->rotation[2].value = camera->target_roll;',
                                      'camera->target_roll', 'camera->target_position[2]')},
                        emulated_entry=CANDIDATE, targets={'__ftol': FTOL},
                        data_targets=DATA, runtime=oracle.runtime, check_linked_hook=oracle.linked)
