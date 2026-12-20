"""Replay particle types 1, 4 and 8 at their renderer and logging boundaries."""
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG,
                               UC_X86_REG_EIP, UC_X86_REG_ESP)
from font_scan.contract import FTOL, locked_conversion
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, run_contract_v2
from table_init.contract import (BASE, CANDIDATE, STACK, STOP, OriginalImage,
                                 digest, execute, read_word, row, words)

# Entry, length, call from the particle dispatcher, age offset, original code digest.
HANDLERS = {
    1: (0x42e2e0, 703, 0x4341b3, 84, '4f9df09d49652dcf6e2ee6ea3602888a4dacff54c283d2f31504e820a621cd9e'),
    4: (0x42e5a0, 695, 0x4341ce, 60, '825f93566190445d14ab3a7605e715824f7b6c1c5e8ab329ca8f72310a2bd977'),
    8: (0x42ea60, 767, 0x4341f2, 72, '7c002f6bb241ac00928857628b759de35ae308be828435bdd5ecabb0b38081d6'),
}
DISPATCH_SHA = '8aeab0935d55d348fbc49352f34a6b9586a6438478cb57de95eae8f35dc29f0e'
SET, MOVE, UPDATE, LOG, HIDE = 0x447070, 0x446eb0, 0x446f30, 0x45b5c0, 0x447150
GEOMETRY, ROOT_PTR, ERRORS = 0x528800, 0x54f994, 0x4993b4
WIDTH, HEIGHT = 0x552d80, 0x552f5c
PACKET, DESC, OTHER, FRAMES, END = 0x710000, 0x710100, 0x710200, 0x710800, 0x711000
MAX, MIN = 2**31 - 1, -2**31


class ParticleOracle(OriginalImage):
    def __init__(self, kind):
        self.kind = kind
        self.entry, extent, call, self.age_offset, sha = HANDLERS[kind]
        super().__init__(ROOT, self.entry, extent, sha, 0x434190, call, 496, DISPATCH_SHA)
        assert self.image[0x34354 + 4 * (kind - 1):0x34354 + 4 * kind] == words(call - 2)
        self.message = ERRORS + (72 if kind == 8 else 0)
        label = b'SUPER PLOT' if kind == 8 else b'TRAN SPRITE'
        assert self.image[self.message - BASE:].startswith(b'FEL VID LI_MOVEOBJECT ' + label + b'\n\0')
        self.targets = dict(_Lisa_SetDynamicObjectMesh=SET, _Lisa_MoveDynamicObject=MOVE,
                            _Lisa_UpdateObjectSpatialGrid=UPDATE, _Log_Printf=LOG, _Lisa_RemoveObjectFromCell=HIDE)
        self.bindings = dict(_g_sceneryGeometryRecords=GEOMETRY, _g_pSceneryObjectDescriptors=ROOT_PTR,
                             _g_raceParticleErrors=ERRORS)
        self.runtime = {}
        if kind != 8:
            self.bindings.update(_g_raceProjectionWidth552D80=WIDTH, _g_raceProjectionHeight552F5C=HEIGHT)
        if kind != 1:
            self.runtime = locked_conversion(ROOT, self.image)
            self.targets['__ftol'] = FTOL
            name, scale = ('SpriteParticle', 0x47a0e8) if kind == 4 else ('BillboardPoint', 0x47a0f8)
            self.bindings['_g_race' + name + 'Scale'] = scale
            assert self.image[scale - BASE:scale - BASE + 8] == struct.pack('<d', 1 / 1024)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(PACKET, b'\x5a' * 4096, UC_PROT_ALL)])
        if code is not None:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {pc: self.boundary for pc in (SET, MOVE, UPDATE, LOG, HIDE, FTOL + 38)})
        for lo, hi in ((BASE, BASE + len(self.image) - 1), (PACKET, END - 1)):
            vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.access, (vm, 'w'), begin=lo, end=hi)
            vm.uc.hook_add(UC_HOOK_MEM_READ, self.access, (vm, 'r'), begin=lo, end=hi)
        return vm

    def access(self, uc, access, address, size, value, data):
        vm, op = data
        if op == 'r':
            value = int.from_bytes(uc.mem_read(address, size), 'little')
        self.trace.append((op, address, size, value))
        if op == 'w' and self.mode == 'redirect' and address == DESC + 4:
            vm.write(ROOT_PTR, words(OTHER - self.slot * 32))
        if op == 'w' and self.mode == 'reload' and address == self.mesh + 28:
            vm.write(PACKET + 40, words(1024))
            vm.write(PACKET + 56, words(FRAMES + 16))

    def boundary(self, uc, pc, size, data):
        if pc == FTOL + 38:
            self.trace.append(('converted', uc.reg_read(UC_X86_REG_EAX), uc.reg_read(UC_X86_REG_FPCW)))
            return
        sp = uc.reg_read(UC_X86_REG_ESP)
        count = 7 if pc == SET else 1
        args = struct.unpack('<' + count * 'I', uc.mem_read(sp + 4, count * 4))
        self.trace.append(('call', pc, *args))
        self.calls.append(pc)
        if self.mode == 'live':
            if pc == SET:
                self.vm.write(PACKET + 4, words(4096, -1025, 999))
                self.vm.write(PACKET + 40, words(-1024, 512))
                self.vm.write(PACKET + 48, words(2048, 70))
            if pc in (MOVE, UPDATE):
                self.vm.write(ROOT_PTR, words(OTHER - self.slot * 32))
                self.vm.write(PACKET + 16, words(133, -79, 900, 199, 420))
                self.vm.write(PACKET + 36, words(87, 99, 101))
                if self.kind == 8:
                    self.vm.write(PACKET + 60, words(121, 123, 125))
        if pc == LOG:
            self.vm.write(PACKET + 32, words(-231))
        uc.reg_write(UC_X86_REG_EAX, self.error & 0xffffffff if pc == UPDATE else 0xaced)
        uc.reg_write(UC_X86_REG_ECX, 0x13371337)
        uc.reg_write(UC_X86_REG_EDX, 0xbadbeef)
        uc.reg_write(UC_X86_REG_ESP, sp + 4)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

    def observe(self, vm, original, mode, age=0, limit=1, state=0, error=0, frame=0,
                size=-3571, variant=1, control=0x37f):
        vm.reset()
        uc = vm.uc
        self.vm, self.mode, self.error = vm, mode, error
        self.trace, self.calls = [], []
        slot = self.slot = {'negative': -1, 'wrap': 0x40000001, 'last': 199}.get(mode, 2)
        mesh = self.mesh = (GEOMETRY + slot * 800) & 0xffffffff
        args = (PACKET, slot)
        vm.write(STACK, words(STOP, *args))
        uc.reg_write(UC_X86_REG_FPCW, control)
        vm.write(mesh, b'\xcc' * 800)
        vm.write(ROOT_PTR, words((END - 20 if mode == 'bad-desc' else DESC) - slot * 32))
        for pointer in (DESC, OTHER):
            vm.write(pointer + 28, words(state))
        motion = (-3101, 4025, -998, -1347, 511, 7663, 831, -90)
        if mode == 'extreme':
            motion = (MAX, MIN, 511, MAX, -51, MIN + 5, MAX - 2, MIN)
        vm.write(WIDTH, words(MAX if mode == 'extreme' else 351))
        vm.write(HEIGHT, words(MIN if mode == 'extreme' else -223))
        if self.kind == 8:
            fields = (size, 0x80000035, variant, -2050, 1023, MAX, 9, -11, 13)
        else:
            base = FRAMES
            for i in range(-3, 4):
                vm.write(base + 16 * i, words(i + 17, i - 55, MAX - i, MIN + 7 * i))
            if mode == 'alias':
                base = mesh + 24
            if mode == 'bad-uv':
                base = END - 8
            fields = (19, frame, MAX, size, -97, base, 20, 21, 22, -71, 83, 93)
        vm.write(PACKET, words(self.kind, *motion, *fields))
        vm.write(PACKET + self.age_offset, words(age, limit))
        faults = execute(uc, self.entry if original else CANDIDATE, args)
        fp = (uc.reg_read(UC_X86_REG_FPCW), uc.reg_read(UC_X86_REG_FPTAG),
              uc.reg_read(UC_X86_REG_FPSW) >> 11 & 7)
        if original:
            if mode.startswith('bad-'):
                assert len(faults) == 1 and faults[0][1] == END
            else:
                assert not faults and fp == (control, 0xffff, 0)
                expired = (MIN if age == MAX else age + 1) >= limit
                events = ([SET] if age == 0 else []) + ([UPDATE] if state else [MOVE])
                if error and state:
                    events.append(LOG)
                    assert ('call', LOG, self.message) in self.trace
                assert self.calls == events + ([HIDE] if expired else [])
                assert read_word(uc, PACKET) == (0 if expired else self.kind)
                if not age:
                    aux, radius = (0, 0) if self.kind == 8 else (19, 20)
                    assert ('call', SET, DESC, mesh, aux, 200, 0, radius, 0) in self.trace
                if mode == 'normal':
                    assert uc.mem_read(DESC + 4, 12) == words(-3, 3, 0)
                    assert uc.mem_read(PACKET + 4, 24) == words(-4448, 4536, 6665, -1093, 421, 6218)
                if self.kind == 8 and not age:
                    assert uc.mem_read(mesh + 56, 8) == words(1 + (variant == 1), 0)
        return dict(final=dict(memory=digest(uc.mem_read(PACKET, 4096)), geometry=digest(uc.mem_read(mesh, 800)),
                               root=read_word(uc, ROOT_PTR), fp=fp, faults=faults, calls=self.calls),
                    accesses=self.trace)

    def compare(self, variants):
        engines = {name: self.engine(code) for name, code in variants.items()}
        retail = self.engine(None)
        cases = [(mode,) for mode in ('normal', 'last', 'negative', 'wrap', 'redirect', 'live', 'bad-desc')]
        cases += [('error', 1, 2, state, error) for state in (1, -1) for error in (0, 1, MIN)]
        cases += [('age', age, limit, state) for age, limit in
                  ((0, 7), (0, 0), (2, 4), (2, 3), (3, 1), (-1, 0), (MAX, 0), (MAX, MIN))
                  for state in (0, 1, 2)]
        if self.kind == 8:
            cases += [('variant', 0, 2, 0, 0, 0, size, variant)
                      for size in (MIN, -1025, -1023, 0, 1023, 1024, MAX) for variant in (-1, 0, 1, 2)]
        else:
            cases += [('alias', 1), ('reload',), ('bad-uv',)]
            cases += [('frame', 0, 2, 0, 0, frame, size)
                      for frame in (-2049, -1025, -1024, -1023, -1, 0, 1023, 1024, 2047)
                      for size in (MIN, -33, -31, 0, 31, 32, MAX)]
        cases += [('extreme', 0, 1, 1, 0, 0, MAX, 1, 0x7f | precision << 8 | rounding << 10)
                  for precision in (0, 2, 3) for rounding in range(4)]
        return [row('-'.join(map(str, args)), self.observe(retail, True, *args),
                    {k: self.observe(vm, False, *args) for k, vm in engines.items()}) for args in cases]


def run(kind):
    oracle = ParticleOracle(kind)
    owner = 'decomp/src/race.c'
    run_contract_v2(f'race-particle-{kind}-v1', owner, owner, '_Race_UpdateSceneryParticles',
                    Path(__file__).with_name(f'caller{kind}.c'), oracle,
                    {'negative': ('if (age >= lifetime)', '>=', '>')},
                    emulated_entry=CANDIDATE, targets=oracle.targets,
                    data_targets=oracle.bindings, runtime=oracle.runtime)
