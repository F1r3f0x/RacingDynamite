"""Check perspective edge coefficients at the triangle wrapper call site."""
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
from unicorn import UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EFLAGS, UC_X86_REG_EIP,
                               UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG)
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import (BASE, CANDIDATE, STACK, PRESERVED, VALUES,
                                 OriginalImage, digest, read_word, row, words)

SITE, SORT, UNIT = 0x451726, 0x63b580, 0x47aec0
DATA = {'_g_lisaPerspective' + k: v for k, v in dict(
    SortWork=SORT, UnitScale=UNIT, LongEdgeScale=0x4b6364, UpperEdgeScale=0x4b6370,
    GradientWork=0x4b6390, EdgeSetup=0x63b558, LowerGradients=0x63b5d4).items()}
REGIONS = ((0x4b6360, 0x70), (0x63b550, 0x98))


def inputs():
    # At 53-bit precision regrouping the last product crosses a float midpoint.
    yield words(0, 0, 32, 0, 0, 0, 256, 49, 1, 1, 0, 305, 16777219, 2, 2, 0, 0, 0, 0, 1, 1)
    low, high = -2**31, 2**31-1
    xs = [(512, 256, 768), (-1, 0, 1), (1, 1, 1), (low, 0, high), (0, low, 0)]
    ys = [(272, 272, 352), (0, 256, 512), (-257, 0, 0), (-1, -1, -1),
          (0, 1, 0), (high, low, 0), (0, low, low), (-12345, 67, 198765)]
    zs = [(32, 64, 128), (3, 7, -11), (0, 1, 0), (1, 0, 3), (0, 0, 0),
          (high, low, 0), (low, 0x30000001, high), (123457, 99991, 16777217)]
    for x, y, z in product(xs, ys, zs):
        fields = []
        for i in range(3):
            fields.extend((x[i], y[i], z[i], (high, -7, low)[i], (low, 123, high)[i]))
        # Independent row words distinguish stored values from recomputed shifts.
        yield words(*fields, 3, 4, 5, high, -17, 99)


class Gradients(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, 0x450f90, 847,
                         '6ac0f7dcc83bb64e445d026730e6c2321cd3d1a85d33e944395effba7fc21b0c',
                         0x4516f0, SITE, 64,
                         '055c0925a29006fab41283b09bd9d16828a428410124c1ad1a1e38787b37e3f1')
        assert self.image[UNIT-BASE:UNIT-BASE+4] == struct.pack('<f', 1)

    def linked(self, image, *args):
        bound = check_linked_call(image, *args)
        pe = pefile.PE(str(image), fast_load=True)
        assert pe.get_data(bound['data_targets']['_g_lisaPerspectiveUnitScale'], 4) == struct.pack('<f', 1)
        return bound

    def engine(self, code):
        image = bytearray(self.image)
        if code:
            struct.pack_into('<i', image, SITE+1-BASE, CANDIDATE-SITE-5)
        vm = ReusableEmulator(BASE, image, [])
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        return vm, code

    def store(self, uc, kind, address, width, value, data):
        if STACK-512 <= address < STACK:
            return
        assert width == 4 and any(a <= address <= a+n-4 for a, n in REGIONS)
        self.writes.append((address, value & 0xffffffff))

    def observe(self, engine, packet, cw):
        vm, code = engine
        vm.reset()
        if code:
            vm.write(CANDIDATE, code)
        for a, n in REGIONS:
            vm.write(a, b'\xa5'*n)
        vm.write(SORT, packet)
        vm.write(STACK, words(0xfeedface))
        uc = vm.uc
        uc.reg_write(UC_X86_REG_FPCW, cw)
        self.writes = []
        assert not execute_reusable(uc, SITE, SITE+5, 2000)
        assert uc.reg_read(UC_X86_REG_EIP) == SITE+5 and uc.reg_read(UC_X86_REG_ESP) == STACK
        assert read_word(uc, STACK) == 0xfeedface and tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPCW) == cw and uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        return dict(accesses=self.writes, final=[digest(uc.mem_read(a, n)) for a, n in REGIONS])

    def compare(self, variants):
        original = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for cw in (0x27f, 0x37f):
            for i, packet in enumerate(inputs()):
                ref = self.observe(original, packet, cw)
                cases.append(row(f'{cw:x}-{i}', ref,
                                 {k: self.observe(v, packet, cw) for k, v in engines.items()}))
        return cases


if __name__ == '__main__':
    owner = 'decomp/src/lisa3d.c'
    oracle = Gradients()
    with patch.object(harness, 'rename_imports', lambda raw: rename_imports(bind_packet_loop(raw))):
        run_contract_v2('lisa-perspective-gradient-v1', owner, owner, '_Lisa_DrawRasterPerspectiveTriangle',
                        Path(__file__).with_name('caller.c'), oracle,
                        {'negative': ('lower->depth_delta.real = (float)((int32_t)(0u - lower_dz) * inv_mid);',
                                      'inv_mid', 'inv_top')},
                        emulated_entry=CANDIDATE, data_targets=DATA, check_linked_hook=oracle.linked)
