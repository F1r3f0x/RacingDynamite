"""Compare the collector call through all nine visibility matrix stores."""
from pathlib import Path
from struct import pack, unpack
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

import pefile
from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EFLAGS, UC_X86_REG_EIP,
                               UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG)
from font_scan.contract import FTOL, locked_conversion
from lisa_command_tables import bind_packet_loop
import port_harness_v2 as harness
from port_leaf_contract import check_linked_call
from table_init.contract import BASE, CANDIDATE, STACK, PRESERVED, VALUES, digest, row, words
from vendor_runtime import rename_imports
from windows_tracking import load_target

ENTRY, SITE, CAMERA = 0x44b340, 0x4492db, 0x800000
DATA = dict(_g_lisaCamera=0x63c5f0, _g_lisaSceneAngleScale=0x47ae68,
            _g_lisaVisibilityScale=0x47ae90)


def inputs():
    yield (0, 0, 0)
    for angle in (-3600, -1800, -900, -450, -300, -1, 0.125, 299.999999,
                  300, 300.000001, 450, 600, 899.99999, 900, 1800, 3599, 7200):
        yield (angle, 0, 0)
        yield (0, angle, 0)
        yield (0, 0, angle)
        yield (angle, -angle, angle)
    for i in range(128):
        yield (i * 23 - 1300.75, (i * 97) % 3600, 3000.5 - i * 51)


class Matrix:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert digest(pe.get_data(ENTRY-BASE, 294)) == (
            '9098b334c05e536635536ec9bc0af61e06a1a5bd2b766b04c9b0641da6a7cb3b')
        op, rel = unpack('<Bi', pe.get_data(SITE-BASE, 5))
        assert op == 0xe8 and SITE + 5 + rel == ENTRY
        self.image = pe.get_memory_mapped_image().ljust(pe.OPTIONAL_HEADER.SizeOfImage, b'\0')
        self.runtime = locked_conversion(ROOT, self.image)

    def linked(self, image, path, body, owner, *args):
        bound = check_linked_call(image, path, body, (image.parent/'driver.obj').read_bytes(), *args)
        pe = pefile.PE(str(image), fast_load=True)
        for name in ('_g_lisaSceneAngleScale', '_g_lisaVisibilityScale'):
            start = DATA[name]-BASE
            assert pe.get_data(bound['data_targets'][name], 8) == self.image[start:start+8]
        return bound

    def store(self, uc, kind, address, size, value, data):
        if not STACK-256 <= address < STACK:
            self.trace.append((address, size, value & 0xffffffff))

    def engine(self, code):
        vm = harness.ReusableEmulator(BASE, self.image, [(CAMERA, bytes(4096), UC_PROT_ALL)])
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        return vm, code

    def observe(self, engine, cw, angles, out):
        vm, code = engine
        vm.reset()
        uc = vm.uc
        self.trace = []
        if code:
            vm.write(CANDIDATE, code)
            vm.write(SITE+1, pack('<i', CANDIDATE-SITE-5))
        uc.reg_write(UC_X86_REG_FPCW, cw)
        vm.write(DATA['_g_lisaCamera'], words(CAMERA))
        vm.write(CAMERA+24, pack('<3d', *angles))
        vm.write(STACK, words(out))
        faults = harness.execute_reusable(uc, SITE, SITE+5, 2000)
        assert not faults and uc.reg_read(UC_X86_REG_EIP) == SITE+5
        assert uc.reg_read(UC_X86_REG_ESP) == STACK and uc.mem_read(STACK, 4) == words(out)
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPCW) == cw and uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        assert [(a, n) for a, n, v in self.trace] == [(out+i*4, 4) for i in range(9)]
        return dict(accesses=self.trace, final=dict(matrix=unpack('<9i', uc.mem_read(out, 36)),
                    camera=digest(bytes(uc.mem_read(CAMERA, 168)))))

    def compare(self, bodies):
        original = self.engine(None)
        variants = {k: self.engine(v) for k, v in bodies.items()}
        results = []
        for cw in (0x27f, 0x37f, 0x67f, 0x77f, 0xa7f, 0xb7f, 0xe7f, 0xf7f):
            for i, angles in enumerate(inputs()):
                out = CAMERA+24 if i % 11 == 7 else STACK+0x54
                expected = self.observe(original, cw, angles, out)
                outcomes = {k: self.observe(v, cw, angles, out) for k, v in variants.items()}
                results.append(row(f'{cw:x}-{angles}', expected, outcomes))
        return results


if __name__ == '__main__':
    owner = 'decomp/src/lisa3d.c'
    oracle = Matrix()
    mutation = ('matrix[7] = (int32_t)(sx * g_lisaVisibilityScale);', 'sx', '-sx')
    with patch.object(harness, 'rename_imports', lambda raw: rename_imports(bind_packet_loop(raw))):
        harness.run_contract_v2('lisa-matrix-v1', owner, owner, '_main', Path(__file__).with_name('caller.c'),
                                oracle, {'negative': mutation}, emulated_entry=CANDIDATE,
                                targets={'__ftol': FTOL}, data_targets=DATA,
                                runtime=oracle.runtime, check_linked_hook=oracle.linked)
