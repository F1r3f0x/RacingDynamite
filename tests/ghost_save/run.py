"""Compare ordered ghost output, service calls and championship updates."""
import hashlib
from pathlib import Path
import struct
import sys

from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_READ, UC_PROT_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_EFLAGS, UC_X86_REG_FPCW, UC_X86_REG_FPTAG)

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, run_contract_v2
from font_scan.contract import locked_conversion
from table_init.contract import (BASE, CANDIDATE, STACK, STOP, OriginalImage, digest,
                                 read_word, row, words, PRESERVED, VALUES)

ENTRY, PLAYER, RACERS = 0x4222b0, 0x700100, 0x701000
TRACK, IMAGE, SIZE = 0x780020, 0x800020, 302412
CALLS = dict(_Mem_CreatePool=0x45ad80, _Mem_Calloc=0x45afb0, __ftol=0x46950c,
             _sprintf=0x4695c0, _File_Write=0x457590, _Log_Printf=0x45b5c0,
             _exit=0x4697e0, _Mem_DestroyPool=0x45b080, _Race_SaveSettings=0x4225d0)
DATA = dict(_g_gameMode527F6C=0x527f6c, _g_variable5530B8=0x5530b8,
            _g_ghostBestTime525E44=0x525e44, _g_pGameRacerStates=0x5daffc,
            _g_ghostSaveSecondsPerCentisecond=0x479a40, _g_ghostSaveCentisecondsPerSecond=0x479a48,
            _g_raceOrderingTrackIndex552F54=0x552f54, _g_pRaceOrderingTrackRecords563D7C=0x563d7c,
            _g_pGamePlayers=0x552ffc, _g_CurrentTrackIndex=0x552fc4, _g_logStringFormat=0x4920e8,
            _g_raceTrackDisplayName5532A0=0x5532a0, _g_ghostSaveFilenameFormat=0x499164,
            _g_ghostSaveError=0x4991b0, _g_resetTrack619310=0x619310,
            _g_gameSavedSettings=0x6393a0, _g_NumRacers=0x6192f0,
            _g_resetSavedPositions563D00=0x563d00, _g_raceGhostStyleScores=0x492a08)


class Save(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 796, 'ac498414479ce9260a8cec5efcabf0687039f53cdac83b50606f405d31029963',
                         0x436990, 0x437fb7, 5784, '0d38d70605aef2b37d3ba6193ad2b757f68cf56027a13d4fbca01519de91496f')

    def engine(self, code):
        regions = [(0x700000, bytes(0x26000)), (TRACK-32, bytes(range(251))*1206),
                   (IMAGE-32, b'\xa5'*(SIZE+64))]
        vm = ReusableEmulator(BASE, self.image, [(a, b, UC_PROT_READ | UC_PROT_WRITE) for a, b in regions])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {a: self.service for n, a in CALLS.items() if n != '__ftol'})
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        return vm

    def store(self, uc, kind, address, width, value, data):
        if not STACK-256 <= address <= STACK-width:
            self.writes.update(struct.pack('<IIQ', address, width, value & ((1 << (8*width))-1)))

    def service(self, uc, pc, size, data):
        name = next(n for n, a in CALLS.items() if a == pc)
        sp = uc.reg_read(UC_X86_REG_ESP)
        a, b, c = struct.unpack('<III', uc.mem_read(sp+4, 12))
        self.calls.append((name, self.writes.hexdigest()))
        result = 0
        if name == '_Mem_CreatePool':
            assert a == 0
            result = 17
        elif name == '_Mem_Calloc':
            assert (a, b) == (17, SIZE)
            self.vm.write(IMAGE, bytes(SIZE))
            result = IMAGE
        elif name == '_sprintf':
            if b == 0x4920e8:
                assert (a, c) == (IMAGE+6, PLAYER+60)
            else:
                assert (b, c) == (0x499164, 0x5532a0) and STACK-128 <= a < STACK
                self.filename = a
            fmt, arg = (bytes(uc.mem_read(p, 24)).split(b'\0')[0] for p in (b, c))
            text = fmt % arg
            self.vm.write(a, text+b'\0')
            result = len(text)
        elif name == '_File_Write':
            assert (a, b, c) == (self.filename, IMAGE, SIZE)
            assert bytes(uc.mem_read(a, 16)) == b'GHOSTS\\TEST.GST\0'
            self.calls.append(('image', digest(uc.mem_read(b, c)), self.status))
            result = self.status
        elif name == '_Log_Printf':
            assert a == 0x4991b0
        elif name == '_exit':
            assert a == 1
            uc.emu_stop()
            return
        elif name == '_Mem_DestroyPool':
            assert a == 17
        uc.reg_write(UC_X86_REG_EAX, result)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
        uc.reg_write(UC_X86_REG_ESP, sp+4)

    def observe(self, vm, entry, mode=2, wrapped=0, best=200, time=1.25, index=21599,
                count=8, track=3, progress=6, status=1, name=b'ABC', cw=0x37f):
        self.vm, self.status, self.filename = vm, status, None
        self.writes, self.calls = hashlib.sha256(), []
        vm.reset()
        for address, value in [(STACK, STOP), (0x527f6c, mode), (0x5530b8, wrapped),
                               (0x525e44, best), (0x5daffc, RACERS), (0x552f54, index),
                               (0x563d7c, TRACK), (0x552ffc, PLAYER), (PLAYER, 0x12340009),
                               (0x552fc4, track), (0x619310, 4), (0x639493, progress), (0x6192f0, count)]:
            vm.write(address, words(value))
        vm.write(0x563d00, words(*([0xfffffffe]*8)))
        vm.write(PLAYER+60, name+b'\0')
        vm.write(0x5532a0, b'TEST\0')
        vm.write(RACERS+0x3a4, struct.pack('<d', time))
        for i, rank in enumerate([1, 8, 0, 7, 6, 5, 3, 2]):
            vm.write(RACERS+i*0x484c+0x3a0, words(rank))
        e = vm.uc
        e.reg_write(UC_X86_REG_FPCW, cw)
        e.emu_start(entry, STOP, count=8000000)
        assert e.reg_read(UC_X86_REG_FPTAG) == 0xffff and e.reg_read(UC_X86_REG_FPCW) == cw
        if status:
            assert self.calls[-1][0] == '_Race_SaveSettings'
            assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK+4
            assert read_word(e, STACK) == STOP and not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
        else:
            assert [c[0] for c in self.calls[-2:]] == ['_Log_Printf', '_exit']
        return dict(accesses=self.calls, final=dict(writes=self.writes.hexdigest(),
                    records=digest(e.mem_read(TRACK-32, SIZE+64)), file=digest(e.mem_read(IMAGE-32, SIZE+64)),
                    scores=e.mem_read(0x563d00, 32).hex(), settings=digest(e.mem_read(0x6393a0, 1431))))

    def compare(self, variants):
        original = self.engine(None)
        engines = {k: self.engine(code) for k, code in variants.items()}
        cases = dict(other=dict(mode=1), wrapped=dict(wrapped=-1), slower=dict(time=3),
                     unordered=dict(time=float('nan')), signed=dict(best=-10), equal=dict(best=0, time=0),
                     extended=dict(time=2), rounded=dict(time=2, cw=0x27f),
                     full=dict(index=21600, time=-1.239, status=2000),
                     beyond=dict(index=21601, best=100000, time=700.125, status=2020),
                     preceding=dict(index=0, name=b'LONGER'), fatal=dict(status=0),
                     scores=dict(mode=0), normal=dict(mode=0, count=2, progress=2),
                     wrap=dict(mode=0, progress=0x7fffffff, track=-1),
                     empty=dict(mode=0, count=0), negative=dict(mode=0, count=-1),
                     same=dict(mode=0, track=4), later=dict(mode=0, track=5))
        return [row(label, self.observe(original, ENTRY, **args),
                    {k: self.observe(vm, CANDIDATE, **args) for k, vm in engines.items()})
                for label, args in cases.items()]


if __name__ == '__main__':
    oracle = Save()
    run_contract_v2('ghost-save-v1', 'decomp/src/race_ghost_save.c', 'decomp/src/race_viewport.c',
                    '_Race_RenderViewportFrame', Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('g_gameSavedSettings.unknown_4bf6b3[i] = (int32_t)(6u - (uint32_t)rank);',
                                  '6u', '5u')}, emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA,
                    runtime=locked_conversion(ROOT, oracle.image))
