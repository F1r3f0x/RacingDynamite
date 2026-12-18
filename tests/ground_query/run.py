"""Compare ground selection, packet publication and wheel contact side effects."""
from pathlib import Path
from struct import pack, unpack
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

import pefile
from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP
import port_harness_v2 as harness
from port_leaf_contract import check_linked_call
from table_init.contract import BASE, STACK, STOP, CANDIDATE, digest, execute, read_word, row, words
from windows_tracking import load_target

ENTRY, STATE, LOG, MESSAGE = 0x427dc0, 0x4c5498, 0x45b5c0, 0x499328
CAMERA, LIST, OBJECT, MESH, RACERS = 0x800000, 0x801000, 0x802000, 0x803000, 0x810000
DATA = dict(_g_lisaCamera=0x63c5f0, _g_lisaVisibleObjects=0x63c5cc, _g_ActiveVehicleIndex=0x5285c0,
            _g_pGameRacerStates=0x5daffc, _g_raceGroundQueryState=STATE,
            _g_raceGroundQueryOverflowMessage=MESSAGE)
OWNER = 'decomp/src/race_ground_query.c'


def cases():
    yield 'empty', dict(kinds=())
    yield 'bad-object', dict(bad=True)
    for material in (0, 39, 40, 79, 80, 65535):
        yield f'material-{material}', dict(material=material)
    for kind in (-1, 99, 100, 299, 300, 301, 349, 350):
        for prior in (-1, 0, 349, 350):
            yield f'kind-{kind}-prior-{prior}', dict(kinds=(kind,), prior=prior)
    for count in (8, 9, 10, 11, 12):
        yield f'faces-{count}', dict(count=count)
    yield 'change-racer-at-warning', dict(count=10, redirect=True)
    for mask in (-1, 0, 1, 3):
        for kinds in ((0, 1), (301, 2), (2, 301), (300, 349)):
            yield f'order-{kinds}-mask-{mask}', dict(kinds=kinds, mask=mask)
    for y in (-190, -189, -1, 0, 189, 190, 999999, 1000000):
        yield f'height-{y}', dict(y=y)
        yield f'special-height-{y}', dict(y=y, kinds=(301,))
    for x in (-60, -30, 0, 29, 30, 59, 199, 200, 599, 600, 899, 900, -2147483648):
        for wide in (0, 1):
            yield f'radius-{x}-{wide}', dict(x=x, wide=wide, center=x if x > 200 else 0)
    for z in (-61, -60, -59, 59, 60, 61):
        yield f'edge-{z}', dict(z=z)
    yield 'margin', dict(y=-50, margin=50, mask=-1)
    yield 'wrapped-height', dict(y=2147483647, margin=1)
    yield 'flat-projection', dict(span=0)
    yield 'wrapped-products', dict(span=65536)
    yield 'tilted', dict(tilt=15)
    yield 'translated', dict(offset=(11, -10, 17))


class Query:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert digest(pe.get_data(ENTRY-BASE, 2406)) == (
            '2a3da63a93820c83e390867de09c44a2f7565acbc02a5748d53963cdffafc3c3')
        for site in (0x42479e, 0x426d31, 0x435cee, 0x435d13):
            op, rel = unpack('<Bi', pe.get_data(site-BASE, 5))
            assert op == 0xe8 and site + 5 + rel == ENTRY
        self.image = pe.get_memory_mapped_image().ljust(pe.OPTIONAL_HEADER.SizeOfImage, b'\0')

    def log(self, uc, pc, size, data):
        assert read_word(uc, uc.reg_read(UC_X86_REG_ESP)+4) == MESSAGE
        self.trace.append(('log', uc.mem_read(MESSAGE, 25).hex()))
        if self.redirect:
            uc.mem_write(DATA['_g_ActiveVehicleIndex'], words(1))
        uc.reg_write(UC_X86_REG_EAX, 0xdeadbeef)

    def store(self, uc, kind, addr, size, value, data):
        self.trace.append(('write', addr, size, value & 0xffffffff))

    def engine(self, code):
        heap = b'\xa5' * 0x20000
        vm = harness.ReusableEmulator(BASE, self.image, [(CAMERA, heap, UC_PROT_ALL)])
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store, begin=BASE, end=CAMERA+len(heap)-1)
        harness.add_scoped_code_hooks(vm.uc, {LOG: self.log})
        return vm, code, vm.track_digest(BASE, self.image), vm.track_digest(CAMERA, heap)

    def observe(self, engine, kinds=(0,), prior=0, count=1, material=7, mask=1, margin=0,
                x=0, y=0, z=0, wide=0, span=60, center=0, tilt=0, offset=(0, 0, 0),
                redirect=False, bad=False):
        vm, code, image, heap = engine
        vm.reset()
        self.trace, self.redirect = [], redirect
        args = (x, y, z, mask, margin)
        vm.write(STACK, words(STOP, *args))
        vm.write(LOG, b'\xc3')
        if code is not None:
            vm.write(CANDIDATE, code)
        for name, value in dict(_g_lisaCamera=CAMERA, _g_lisaVisibleObjects=LIST,
                                _g_ActiveVehicleIndex=0, _g_pGameRacerStates=RACERS).items():
            vm.write(DATA[name], words(value))
        vm.write(RACERS+0x274, words(wide))
        vm.write(STATE, words(prior) + b'\x5a' * 900)
        vm.write(CAMERA+0x60, words(len(kinds)))
        for i, kind in enumerate(kinds):
            obj, mesh = OBJECT+64*i, MESH+1024*i
            vm.write(LIST+4*i, words(0 if bad else obj))
            vm.write(obj, words(obj, mesh, 0, *offset))
            vm.write(obj+30, pack('<hh', kind, -2))
            vm.write(mesh, words(3, count, center-span, 2*i, -span, center+span, tilt, -span,
                                 center, -tilt, span))
            for j in range(count):
                vm.write(mesh+44*(j+1), words(((material+i+j) << 16) | 5, 0, 1, 2))
        faults = execute(vm.uc, ENTRY if code is None else CANDIDATE, args)
        assert bool(faults) == bad
        if not faults:
            assert vm.uc.reg_read(UC_X86_REG_EAX) == STATE
        return dict(final=dict(faults=faults, packet=unpack('<16i', vm.uc.mem_read(STATE, 64)),
                               image=image.hexdigest(vm.uc), heap=heap.hexdigest(vm.uc)), accesses=self.trace)

    def compare(self, bodies):
        original = self.engine(None)
        variants = {role: self.engine(code) for role, code in bodies.items()}
        results = []
        for label, inputs in cases():
            expected = self.observe(original, **inputs)
            if label.startswith('faces-'):
                assert sum(e[0] == 'log' for e in expected['accesses']) == inputs['count']-8
            results.append(row(label, expected, {k: self.observe(v, **inputs) for k, v in variants.items()}))
        return results


def linked(image, path, body, owner, *args):
    return check_linked_call(image, path, body, (image.parent/'driver.obj').read_bytes(), *args)


if __name__ == '__main__':
    mutation = ('RG_STATE.result.words[0] = -1;', '-1', '0')
    harness.run_contract_v2('ground-query-v1', OWNER, OWNER, '_main', Path(__file__).with_name('caller.c'),
                            Query(), {'negative': mutation}, emulated_entry=CANDIDATE,
                            targets={'_Log_Printf': LOG}, data_targets=DATA, check_linked_hook=linked)
