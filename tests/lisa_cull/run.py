"""Compare the three race call sites through the orthographic grid walk."""
from pathlib import Path
from struct import pack, unpack
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

import pefile
from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP,
                               UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG)
from font_scan.contract import FTOL, locked_conversion
from lisa_command_tables import bind_packet_loop
import port_harness_v2 as harness
from port_leaf_contract import check_linked_call
from table_init.contract import BASE, CANDIDATE, STACK, PRESERVED, VALUES, digest, row, words
from vendor_runtime import rename_imports
from windows_tracking import load_target

ENTRY, SITES = 0x448c30, (0x422f0d, 0x428847, 0x435cda)
CAMERA, LIST, HEAD, GRID = 0x800000, 0x801000, 0x803000, 0x808000
ROWS, OFFSETS, REGION = 0x499fa0, 0x49a058, 0x63c5d8
DATA = dict(_g_lisaCamera=0x63c5f0, _g_lisaVisibleObjects=0x63c5cc,
            _g_lisaGridColumns=0x63c5b8, _g_lisaGridCells=0x63b5ec,
            _g_lisaCullNumeric=0x47ae40, _g_lisaVisibilityRowTemplate=ROWS,
            _g_lisaVisibilityOffsets=OFFSETS, _g_lisaVisibilityRegion=REGION)


def inputs():
    for region in (0, 7, -1, 65535, -32768, 32768, 3):
        for tag in (0, -1, -32768, 7):
            yield f'filter-{region}-{tag}', dict(region=region, tag=tag)
    for value in (-512.1, -256, -255.99, -1, 0, 255.99, 256, 511.9, 512):
        yield f'position-{value}', dict(x=value, z=-value)
    for angle in (0, 99.99999, 100, 199.99, 200, 1800, 3599):
        yield f'tables-{angle}', dict(angle=angle, yaw=3500-angle, tables=True)
    yield 'wrapped-x', dict(x=2**32+256)
    yield 'wrapped-z', dict(z=-2**32-256)
    yield 'sentinel', dict(rows=(-5000,))
    yield 'skips', dict(rows=(0, -32, -1, -32, 3, 0, -5000))
    yield 'bad-link', dict(bad=True)
    yield 'change-region', dict(region=7, redirect=True)
    yield 'stay-unfiltered', dict(redirect=True)


class Cull:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert digest(pe.get_data(ENTRY-BASE, 572)) == (
            '2e49681b56d22457ad0a32a97703926fe808835248f19c5fb3963c9927575d1d')
        for site in SITES:
            op, rel = unpack('<Bi', pe.get_data(site-BASE, 5))
            assert op == 0xe8 and site + 5 + rel == ENTRY
        self.image = pe.get_memory_mapped_image().ljust(pe.OPTIONAL_HEADER.SizeOfImage, b'\0')
        self.runtime = locked_conversion(ROOT, self.image)

    def linked(self, image, path, body, owner, *args):
        bound = check_linked_call(image, path, body, (image.parent/'driver.obj').read_bytes(), *args)
        pe = pefile.PE(str(image), fast_load=True)
        for name, size in (('_g_lisaCullNumeric', 8), ('_g_lisaVisibilityOffsets', 10368),
                           ('_g_lisaVisibilityRowTemplate', 184)):
            start = DATA[name]-BASE
            assert pe.get_data(bound['data_targets'][name], size) == self.image[start:start+size]
        return bound

    def store(self, uc, kind, address, size, value, data):
        if STACK-256 <= address < STACK:
            return
        self.trace.append((address, size, value & 0xffffffff))
        if self.redirect and address == LIST:
            uc.mem_write(REGION, words(-1))
            uc.mem_write(DATA['_g_lisaVisibleObjects'], words(LIST+2048))

    def engine(self, code):
        heap = bytes(65536)
        vm = harness.ReusableEmulator(BASE, self.image, [(CAMERA, heap, UC_PROT_ALL)])
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        return vm, code, vm.track_digest(CAMERA, heap)

    def observe(self, engine, site, cw, region=0, tag=-1, x=0, z=0, angle=0, yaw=0, tables=False,
                rows=(3, -3, 2, -2, -5000), bad=False, redirect=False):
        vm, code, heap = engine
        vm.reset()
        uc = vm.uc
        self.trace, self.redirect = [], redirect
        if code:
            vm.write(CANDIDATE, code)
            vm.write(site+1, pack('<i', CANDIDATE-site-5))
        uc.reg_write(UC_X86_REG_FPCW, cw)
        for name, value in dict(_g_lisaCamera=CAMERA, _g_lisaVisibleObjects=LIST,
                                _g_lisaGridCells=GRID, _g_lisaGridColumns=32,
                                _g_lisaVisibilityRegion=region).items():
            vm.write(DATA[name], words(value))
        vm.write(CAMERA, pack('<5d', x, 0, z, angle, yaw))
        vm.write(CAMERA+96, words(-8, 17))
        if not tables:
            vm.write(ROWS, words(0, 0, 0, *rows))
            vm.write(OFFSETS, words(0, 0))
        for i, t in enumerate((7, 0, tag, 0)):
            obj = HEAD + i*64
            vm.write(obj, words(0 if i == 1 else obj))
            link = obj+64 if i < 3 else 0
            vm.write(obj+36, pack('<hI', t, 0xdead0000 if bad and not i else link))
        for i in range(-1024, 1024):
            if i in (1, 33) or (tables and i % 23 == 0):
                vm.write(GRID+4*i, words(HEAD))
            elif i in (2, 34):
                vm.write(GRID+4*i, words(HEAD+64))
        vm.write(GRID+12, words(HEAD+192))
        faults = harness.execute_reusable(uc, site, site+5, 50000)
        assert bool(faults) == bad
        if not faults:
            assert uc.reg_read(UC_X86_REG_EIP) == site+5 and uc.reg_read(UC_X86_REG_ESP) == STACK
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert uc.reg_read(UC_X86_REG_FPCW) == cw and uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
            assert uc.reg_read(UC_X86_REG_EAX) == 0
        return dict(accesses=self.trace, final=dict(faults=faults, heap=heap.hexdigest(uc),
                    counts=unpack('<ii', uc.mem_read(CAMERA+96, 8))))

    def compare(self, bodies):
        original = self.engine(None)
        variants = {k: self.engine(v) for k, v in bodies.items()}
        results = []
        for cw in (0x27f, 0x37f):
            for i, (label, args) in enumerate(inputs()):
                site = SITES[i % 3]
                expected = self.observe(original, site, cw, **args)
                outcomes = {k: self.observe(v, site, cw, **args) for k, v in variants.items()}
                results.append(row(f'{cw:x}-{label}', expected, outcomes))
        return results


if __name__ == '__main__':
    owner = 'decomp/src/lisa3d.c'
    oracle = Cull()
    mutation = ('tag = filtered ? (int16_t)object->option_c : 0;', 'filtered', '1')
    with patch.object(harness, 'rename_imports', lambda raw: rename_imports(bind_packet_loop(raw))):
        harness.run_contract_v2('lisa-cull-v1', owner, owner, '_main', Path(__file__).with_name('caller.c'),
                                oracle, {'negative': mutation}, emulated_entry=CANDIDATE,
                                targets={'__ftol': FTOL}, data_targets=DATA,
                                runtime=oracle.runtime, check_linked_hook=oracle.linked)
