"""Replay the stage-one tail jump through all six track file boundaries."""
from pathlib import Path
import struct
import sys

import pefile
from unicorn import UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EFLAGS

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from matching_core import Coff
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, run_contract_v2
from port_leaf_contract import bind_body
from table_init.contract import BASE, CANDIDATE, STACK, STOP, PRESERVED, VALUES, read_word, row, words
from vendor_runtime import game_map
from windows_tracking import load_target

ENTRY, JUMP = 0x418dd0, 0x418bd7
CALLS = dict(_sprintf=0x4695c0, __open=0x470e90, _Log_Printf=0x45b5c0, _exit=0x4697e0,
             __filelength=0x4787c0, _Mem_Alloc=0x45ae10, _Mem_FatalOutOfMemory=0x446560,
             __read=0x46abd0, __close=0x46a9d0, _File_LoadToMemory=0x4574a0,
             _Game_SetDisplayLowRes=0x418610, _Gfx_Rebuild=0x456be0, _Race_DrawLoadingScreen=0x418650,
             _Race_DrawLoadingProgress=0x418a60, _Race_LoadTrackPlacements=0x419a90,
             _Race_LoadMeshFiles=0x419bd0, _Race_LoadTexturePages=0x419d10,
             _Race_LoadHudFonts=0x41ac40, _Race_LoadHudOverlays=0x41af70)
ARITY = dict(__open=2, _Log_Printf=2, _exit=1, __filelength=1, _Mem_Alloc=2,
             __read=3, __close=1, _File_LoadToMemory=1, _Race_DrawLoadingProgress=1)
GLOBALS = dict(_g_pTrackCOL=0x54f900, _g_pShadeTable=0x5dfe64,
               _g_pLoadingScreenPicture=0x525e94, _g_raceTrackShading=0x527f74,
               _g_lisaActiveShadeTable=0x63b5f0, _g_pActiveTAB=0x563be4,
               _g_raceTrackPositions=0x553064, _g_raceMemoryBytesAllocated=0x494980,
               _g_nativeSurfaceWidth=0x4ba6e0, _g_nativeSurfaceHeight=0x4ba6e4,
               _g_nativeSurfaceBitDepth=0x4ba6e8, _g_nativeBackbufferCount=0x4ba6ec,
               _g_gameGraphicsInitErrorFlag=0x54f970, _g_raceMemoryPool=0x55307c)
DATA = dict(GLOBALS, _g_currentTrackBaseName=0x552f40, _g_currentTrackDir=0x553790,
            _g_graphicsModeErrorText=0x4989dc, _g_gameErrorMessage=0x6035f0)
DATA.update({
    '??_C@_0BA@PFOL@LEVELS?2?$CFs?$CFs?4COL?$AA@': 0x498a94,
    '??_C@_0BP@GFKK@Error?5while?5trying?5to?5read?5?$CFs?6?$AA@': 0x498a74,
    '??_C@_0BA@LFDP@LEVELS?2?$CFs?$CFs?4PAN?$AA@': 0x498a64,
    '??_C@_0BA@FEBI@LEVELS?2?$CFs?$CFs?4PIC?$AA@': 0x498a54,
    '??_C@_0BI@KCPK@Error?5while?5loading?5?$CFs?6?$AA@': 0x498a3c,
    '??_C@_0BA@OBGM@LEVELS?2?$CFs?$CFs?4SHD?$AA@': 0x498a2c,
    '??_C@_0BA@DIB@LEVELS?2?$CFs?$CFs?4TAB?$AA@': 0x498a1c,
    '??_C@_0BA@IKJH@LEVELS?2?$CFs?$CFs?4POS?$AA@': 0x498a0c,
})


def string(uc, address):
    return bytes(uc.mem_read(address, 96)).split(b'\0')[0].decode('ascii')


class Loader:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        self.image = pefile.PE(data=raw).get_memory_mapped_image()
        assert self.image[JUMP-BASE:JUMP-BASE+5] == b'\xe9' + words(ENTRY-JUMP-5)

    def linked(self, exe, mapping, function, obj, caller, symbol, calls, data, runtime):
        pe = pefile.PE(str(exe), fast_load=True)
        base = pe.OPTIONAL_HEADER.ImageBase
        addresses = {k: v['address'] for k, v in game_map(mapping.read_text()).items()}
        start = addresses[symbol]
        body = bind_body(function, start, {k: addresses[k] for k in calls},
                         {k: addresses[k] for k in data})
        assert pe.get_data(start-base, len(body)) == body
        for name, addr in data.items():
            if name.startswith('??') or name == '_g_graphicsModeErrorText':
                literal = self.image[addr-BASE:].split(b'\0', 1)[0] + b'\0'
                assert pe.get_data(addresses[name]-base, len(literal)) == literal
        code, refs = Coff(obj).function(caller)
        offset, = [o for o, n, kind in refs if n == symbol and kind == 20]
        assert offset + 4 == len(code) and code[offset-1] == 0xe9
        site = addresses[caller]+offset-1
        assert pe.get_data(site-base, 5) == b'\xe9' + words(start-site-5)
        return dict(leaf_rva=start-base, caller_rva=addresses[caller]-base, jump_rva=site-base)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
            vm.uc.mem_write(JUMP+1, words(CANDIDATE-JUMP-5))
        add_scoped_code_hooks(vm.uc, {pc: self.service for pc in CALLS.values()})
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        return vm

    def store(self, uc, kind, addr, size, value, data):
        if not STACK-256 <= addr < STACK:
            self.trace.append(('write', addr, size, value & 0xffffffff))

    def service(self, uc, pc, size, data):
        name = next(n for n, address in CALLS.items() if address == pc)
        sp = uc.reg_read(UC_X86_REG_ESP)
        args = [read_word(uc, sp+4*i) for i in range(1, ARITY.get(name, 0)+1)]
        result = 0
        if name == '_sprintf':
            dest, fmt = read_word(uc, sp+4), read_word(uc, sp+8)
            text = string(uc, fmt)
            if dest != 0x6035f0:
                assert STACK-128 <= dest < STACK
                text %= (string(uc, read_word(uc, sp+12)), string(uc, read_word(uc, sp+16)))
                dest_label = 'path'
            else:
                dest_label = 'error'
            args = [dest_label, fmt, text]
            self.vm.write(dest, text.encode()+b'\0')
            result = len(text)
        elif name == '__open':
            self.index += 1
            args[0] = string(uc, args[0])
            result = -1 if self.failure == f'open{self.index}' else self.index+7
        elif name == '_Log_Printf':
            args = [string(uc, a) for a in args]
        elif name == '__filelength':
            result = self.length
        elif name == '_Mem_Alloc':
            if self.failure != f'alloc{self.index}':
                result = 0x1000000 + self.index*0x20000 + self.offset
        elif name == '_File_LoadToMemory':
            args[0] = string(uc, args[0])
            result = 0 if self.failure == 'pic' else 0x2000000
        elif name == '_Gfx_Rebuild':
            result = int(self.failure != 'display')
        elif name == '__read':
            result = -1 if self.failure == 'io' else self.length // 2 if self.failure == 'short' else self.length
        elif name == '__close' and self.failure == 'io':
            result = -1
        elif name == '_Race_DrawLoadingScreen':
            self.vm.write(0x55307c, words(23))
            self.vm.write(0x552f40, b'NEXT\0')
        self.trace.append((name, args, result))
        if name in ('_exit', '_Mem_FatalOutOfMemory'):
            self.end = name
            uc.emu_stop()
            return
        uc.reg_write(UC_X86_REG_EAX, result & 0xffffffff)
        uc.reg_write(UC_X86_REG_ESP, sp+4)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

    def observe(self, vm, failure, length, offset):
        vm.reset()
        self.vm, self.failure, self.length, self.offset = vm, failure, length, offset
        self.trace, self.end, self.index = [], 'return', 0
        vm.write(STACK, words(STOP, 0x12345678))
        vm.write(0x553790, b'USA\\\0')
        vm.write(0x552f40, b'USA\0')
        vm.write(0x55307c, words(17))
        vm.write(0x494980, words(0xfffffffe))
        uc = vm.uc
        uc.emu_start(JUMP, STOP, count=2000)
        if self.end == 'return':
            assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.mem_read(STACK, 8) == words(STOP, 0x12345678)
        return dict(accesses=self.trace, final=dict(end=self.end, error=string(uc, 0x6035f0),
                    state={n: read_word(uc, a) for n, a in GLOBALS.items()}))

    def compare(self, variants):
        ref = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for failure in ['ok', 'display', 'pic', 'short', 'io'] + [
                f'{kind}{i}' for kind in ('open', 'alloc') for i in range(1, 6)]:
            for length, offset in [(0, 0), (1, 1), (255, 255), (256, 256),
                                   (65535, 65535), (65536, 0), (0xffffffff, 17)]:
                args = failure, length, offset
                cases.append(row(str(args), self.observe(ref, *args),
                                 {n: self.observe(vm, *args) for n, vm in engines.items()}))
        return cases


if __name__ == '__main__':
    loader = Loader()
    run_contract_v2('track-assets-v1', 'decomp/src/race.c', 'decomp/src/race.c',
                    '_Race_LoadStage1', Path(__file__).with_name('caller.c'), loader,
                    {'negative': ('LOAD_TRACK_FILE(, g_pShadeTable, 0x10000u);', '0x10000u', '0x200u')},
                    emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA,
                    check_linked_hook=loader.linked)
