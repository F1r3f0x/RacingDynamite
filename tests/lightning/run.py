"""Type-6 lightning, including the shared packet at every publication."""
from pathlib import Path
import struct
import sys

import pefile
from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW,
                               UC_X86_REG_FPSW, UC_X86_REG_FPTAG)

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from font_scan.contract import FTOL, locked_conversion
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, run_contract_v2
from port_leaf_contract import check_linked_call
from table_init.contract import (BASE, CANDIDATE, STACK, STOP, OriginalImage,
                                 digest, execute, read_word, row, words)

SET, MOVE, UPDATE, LOG, HIDE = 0x447070, 0x446eb0, 0x446f30, 0x45b5c0, 0x447150
PUBLISH, FADE, APPLY = 0x434380, 0x445f20, 0x456c40
ARGC = {SET: 7, MOVE: 1, UPDATE: 1, LOG: 1, HIDE: 1, PUBLISH: 1, FADE: 7, APPLY: 1}
CALLS = dict(_Lisa_SetDynamicObjectMesh=SET, _Lisa_MoveDynamicObject=MOVE,
             _Lisa_UpdateObjectSpatialGrid=UPDATE, _Log_Printf=LOG, _Lisa_RemoveObjectFromCell=HIDE,
             _Race_PublishSceneryParticle=PUBLISH, _Race_FadePalette=FADE, _Gfx_SetPaletteNative=APPLY,
             _Random_GetUnitFloat=0x446180, __ftol=FTOL)
PACKET, DESC, OTHER, FACTORS = 0x710000, 0x710100, 0x710200, 0x710300
SCRATCH, SEED, RESET, VIEWS, ROOT_PTR, TRACK = 0x639330, 0x4bb08c, 0x5285d0, 0x54f98c, 0x54f994, 0x54f900
FLASH = struct.pack('<6d', .4, .8, .4, 0, .5, .5)
DATA = dict(_g_raceParticleScratch=SCRATCH, _g_resetWord5285D0=RESET, _g_pTrackCOL=TRACK,
            _g_WeatherViewportCount=VIEWS, _g_pSceneryObjectDescriptors=ROOT_PTR,
            _g_raceLightningFade=FACTORS, _g_raceLightningMesh=0x493cf0,
            _g_raceEffectFrames498118=0x498118, _g_raceParticleErrors=0x4993b4)
SCALES = 'Spread FixedScale VerticalRange SizeRange SizeBias SmokeBias PitchRange YawRange'.split()
for i, name in enumerate(SCALES):
    DATA['_g_raceLightning' + name] = 0x47a210 + i * 8


class Lightning(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, 0x430300, 1192, '54121b9d0025937306f06dcc4fbf4b6951efbb0a80140dde6391f06e86ffa233',
                         0x434190, 0x4341e0, 496, '8aeab0935d55d348fbc49352f34a6b9586a6438478cb57de95eae8f35dc29f0e')
        assert self.image[0x34368:0x3436c] == words(0x4341de)
        self.runtime = locked_conversion(ROOT, self.image)

    def linked(self, exe, *args):
        info = check_linked_call(exe, *args)
        pe = pefile.PE(str(exe), fast_load=True)
        for name, rva in info['data_targets'].items():
            start = DATA[name] - BASE
            if DATA[name] == FACTORS:
                expected = FLASH
            elif 0x47a210 <= DATA[name] < 0x47a250:
                expected = self.image[start:start+8]
            elif DATA[name] == 0x493cf0:
                expected = self.image[start:start+652]
            elif DATA[name] == 0x4993b4:
                rva += 144
                expected = self.image[start+144:start+178]
            else:
                continue
            assert pe.get_data(rva, len(expected)) == expected, name
        return info

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(PACKET, b'\x5a' * 4096, UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {pc: self.service for pc in ARGC})
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        return vm

    def store(self, uc, kind, addr, size, value, data):
        if not STACK - 256 <= addr < STACK:
            self.trace.append(('write', addr, size, value & ((1 << (size * 8)) - 1)))
        if self.live and addr == DESC + 4:
            self.vm.write(ROOT_PTR, words(OTHER - self.slot * 32))

    def service(self, uc, pc, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        args = struct.unpack('<' + 'I' * ARGC[pc], uc.mem_read(sp + 4, 4 * ARGC[pc]))
        self.trace.append(('call', pc, *args))
        self.calls.append(pc)
        if pc == PUBLISH:
            self.trace.append(('packet', digest(uc.mem_read(args[0], 100))))
        if self.live:
            if pc == SET:
                self.vm.write(PACKET + 4, words(0, 1, 2, 3, 88, 99))
            if pc in (MOVE, UPDATE):
                self.vm.write(TRACK, words(0x710900))
                self.vm.write(VIEWS, words(1))
            if pc == APPLY:
                self.vm.write(ROOT_PTR, words(DESC - self.slot * 32))
        result = {UPDATE: self.error, FADE: 0x4cd8a8, PUBLISH: -int(self.live)}.get(pc, 0x1234)
        uc.reg_write(UC_X86_REG_EAX, result & 0xffffffff)
        uc.reg_write(UC_X86_REG_ECX, 0xbad)
        uc.reg_write(UC_X86_REG_EDX, 0xcafe)
        uc.reg_write(UC_X86_REG_ESP, sp + 4)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

    def observe(self, vm, original, age, lifetime, views, state, error, mode, seed, cw):
        vm.reset()
        uc = vm.uc
        self.vm, self.error, self.live = vm, error, mode == 'live'
        self.trace, self.calls = [], []
        self.slot = {'live': 199, 'alias': -1, 'edge': 0x40000001}.get(mode, 2)
        packet = SCRATCH if mode == 'alias' else PACKET
        position = (2147483647, -2147483648, 1023) if mode == 'edge' else (-3101, 4025, -998)
        args = (packet, self.slot)
        vm.write(STACK, words(STOP, *args))
        uc.reg_write(UC_X86_REG_FPCW, cw)
        vm.write(FACTORS, FLASH)
        vm.write(SCRATCH, b'\xcc' * 100)
        vm.write(packet, words(6, *position, 11, age, lifetime))
        vm.write(ROOT_PTR, words(DESC - 32 * self.slot))
        for d in (DESC, OTHER):
            vm.write(d + 28, words(state))
        for addr, value in ((RESET, 7), (VIEWS, views), (TRACK, 0x710500), (SEED, seed)):
            vm.write(addr, words(value))
        assert not execute(uc, 0x430300 if original else CANDIDATE, args)
        fp = (uc.reg_read(UC_X86_REG_FPCW), uc.reg_read(UC_X86_REG_FPTAG),
              uc.reg_read(UC_X86_REG_FPSW) >> 11 & 7)
        if original:
            assert fp == (cw, 0xffff, 0)
            expired = (-2147483648 if age == 2147483647 else age + 1) >= lifetime
            events = [SET] + [PUBLISH] * 12 if age == 0 else []
            events.append(UPDATE if state else MOVE)
            if state and error:
                events.append(LOG)
                assert ('call', LOG, 0x499444) in self.trace
            if (views == 1 or self.live) and 0 <= age < 6:
                events.extend([FADE, APPLY])
            assert self.calls == events + ([HIDE] if expired else [])
            assert read_word(uc, packet + 20) == (age + 1) & 0xffffffff
        return dict(accesses=self.trace, final=dict(memory=digest(uc.mem_read(PACKET, 4096)),
                    scratch=digest(uc.mem_read(SCRATCH, 100)), fp=fp, calls=self.calls,
                    seed=read_word(uc, SEED), reset=read_word(uc, RESET), root=read_word(uc, ROOT_PTR)))

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = [(age, limit, views, state, error, 'normal', 1, 0x37f)
                 for age in (-2147483648, -1, *range(7), 2147483647)
                 for limit in (1, 3, 7) for views in (0, 1, 2)
                 for state, error in ((0, 0), (1, 0), (-1, -1))]
        cases += [(age, age + 1, 2, 1, 1, mode, seed, 0x7f | precision << 8 | rounding << 10)
                  for age in (0, 4) for mode in ('live', 'alias', 'edge')
                  for seed in (0, 0xffffffff) for precision in (0, 2, 3) for rounding in range(4)]
        return [row(str(args), self.observe(retail, True, *args),
                    {k: self.observe(vm, False, *args) for k, vm in engines.items()}) for args in cases]


if __name__ == '__main__':
    oracle = Lightning()
    run_contract_v2('lightning-v1', 'decomp/src/race.c', 'decomp/src/race.c', '_Race_UpdateSceneryParticles',
                    Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('if (age >= lifetime)', '>=', '>')},
                    emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA,
                    runtime=oracle.runtime, check_linked_hook=oracle.linked)
