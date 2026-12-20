"""Replay the stage-one settings call with retail random draws and CRT truncation."""
from pathlib import Path
import struct
import sys

import pefile
from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ESP, UC_X86_REG_EIP,
                               UC_X86_REG_EFLAGS, UC_X86_REG_FPCW, UC_X86_REG_FPTAG)

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from font_scan.contract import FTOL, locked_conversion
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, run_contract_v2
from port_leaf_contract import check_linked_call
from table_init.contract import BASE, CANDIDATE, STACK, PRESERVED, VALUES, digest, read_word, row, words
from vendor_runtime import game_map
from windows_tracking import load_target

SITE, SETTINGS, PLAYERS, SEED = 0x418bd2, 0x6393a0, 0x710000, 0x4bb08c
SERVICES = {
    '__open': (0x470e90, 2), '_Log_Printf': (0x45b5c0, 1), '_exit': (0x4697e0, 1),
    '_File_GetSize': (0x457630, 1), '__close': (0x46a9d0, 1), '_File_ReadAt': (0x457420, 4),
    '_Race_ResolveTrackNames': (0x4198d0, 0), '_sprintf': (0x4695c0, 3)
}
CALLS = dict({k: v[0] for k, v in SERVICES.items()}, _Random_GetUnitFloat=0x446180, __ftol=FTOL)
STATE = dict(_g_gameMode=0x527f6c, _g_CurrentTrackIndex=0x552fc4, _g_NumRacers=0x6192f0,
             _g_gameResolutionMode=0x552fc0, _g_ScreenSizeSetting=0x527f28,
             _g_raceScreenSizeShadow=0x563c6c, _g_IsSplitScreen=0x55306c,
             _g_raceNetworkState=0x552f10, _g_raceOrderingModeFlag=0x553068,
             _g_raceTrackStyle=0x563ce8, _g_CurrentCdTrackNumber=0x552e54,
             _g_raceAudioMixEnabled=0x5daff8, _g_pGamePlayers=0x552ffc, _g_cdTrackCount=0x50f070,
             _g_raceSkyMode=0x527f78, _g_raceDetailLevel=0x525e68,
             _g_raceSkidMarksEnabled=0x552e58, _g_raceTireSmokeEnabled=0x563be0,
             _g_raceSceneryDetailEnabled=0x553084, _g_raceAudioVoices=0x54f958,
             _g_raceAudioChannels=0x527f20, _g_raceMasterVolumeSetting=0x601668,
             _g_raceCdAudioVolume=0x527f30, _g_raceViewportCount=0x54f98c)
DATA = dict(STATE, _g_gameSavedSettings=SETTINGS, _g_raceSettingsFilename=0x494ad8,
            _g_raceTrackSequence=0x4984a0, _g_raceCdTrackTable=0x497eb8,
            _g_raceFallbackOrder=0x4972b0, _g_logStringFormat=0x4920e8)
ONE = '?kRandomTrackOne@?1??Race_LoadSavedSettings@@9@9'
DATA[ONE] = 0x479828
DATA['??_C@_0BP@GFKK@Error?5while?5trying?5to?5read?5?$CFs?6?$AA@'] = 0x498a74
DATA['??_C@_0M@DJEF@LOAD?5ERROR?6?$AA@'] = 0x498aa4


class Settings:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        self.image = pefile.PE(data=raw).get_memory_mapped_image()
        self.runtime = locked_conversion(ROOT, self.image)
        assert self.image[SITE-BASE:SITE-BASE+5] == b'\xe8' + words(0x419260-SITE-5)
        assert self.image[0x79828:0x79830] == struct.pack('<d', 1)

    def linked(self, exe, mapping, function, obj, caller, symbol, calls, data, runtime):
        # The linker omits function-local statics from its public map.
        # Resolve the one private operand and check its bytes before checking
        # the full instruction stream, public relocations and direct call.
        pe = pefile.PE(str(exe), fast_load=True)
        base = pe.OPTIONAL_HEADER.ImageBase
        start = game_map(mapping.read_text())[symbol]['address'] - base
        code, refs = function
        offset, = [o for o, n, kind in refs if n == ONE and kind == 6]
        assert code[offset:offset+4] == words(0)
        operand = pe.get_data(start+offset, 4)
        address, = struct.unpack('<I', operand)
        assert pe.get_data(address-base, 8) == struct.pack('<d', 1)
        resolved = code[:offset] + operand + code[offset+4:]
        public = [(o, n, k) for o, n, k in refs if n != ONE]
        info = check_linked_call(exe, mapping, (resolved, public), obj, caller, symbol, calls,
                                 {k: v for k, v in data.items() if k != ONE}, runtime)
        info['data_targets'][ONE] = address-base
        for name, length in [('_g_raceCdTrackTable', 28),
                             ('_g_raceTrackSequence', 112), ('_g_logStringFormat', 3),
                             *[(n, None) for n in DATA if n.startswith('??')]]:
            source = self.image[DATA[name]-BASE:]
            expected = source[:length] if length else source.split(b'\0', 1)[0] + b'\0'
            assert pe.get_data(info['data_targets'][name], len(expected)) == expected, name
        return info

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(PLAYERS, bytes(4096), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
            vm.uc.mem_write(SITE+1, words(CANDIDATE-SITE-5))
        add_scoped_code_hooks(vm.uc, {pc: self.service for pc, _ in SERVICES.values()})
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        return vm

    def store(self, uc, kind, addr, size, value, data):
        if not STACK-256 <= addr < STACK:
            self.trace.append(('write', addr, size, value & ((1 << (size*8))-1)))

    def service(self, uc, pc, size, data):
        name = next(n for n, (address, _) in SERVICES.items() if address == pc)
        sp = uc.reg_read(UC_X86_REG_ESP)
        args = [read_word(uc, sp+4*i) for i in range(1, SERVICES[name][1]+1)]
        result = 0
        if name == '__open':
            result = -1 if self.fail == 'open' else 9
        elif name == '_File_GetSize':
            result = len(self.payload)
        elif name == '__close':
            result = -1 if self.fail == 'close' else 0
        elif name == '_File_ReadAt' and self.fail != 'read':
            self.vm.write(args[1], self.payload[:args[2]])
            result = 1
        elif name == '_Log_Printf' and args[0] == 0x498a74:
            args.append(read_word(uc, sp+8))
        elif name == '_sprintf':
            dest, fmt, src = args
            assert fmt == 0x4920e8
            text = bytes(uc.mem_read(src, 15)).split(b'\0', 1)[0]
            self.vm.write(dest, text + b'\0')
            result = len(text)
            if self.fail == 'shorten':
                self.vm.write(0x6192f0, words(1))
        self.trace.append((name, args, result))
        if name == '_exit':
            self.end = 'exit'
            uc.emu_stop()
            return
        uc.reg_write(UC_X86_REG_EAX, result & 0xffffffff)
        uc.reg_write(UC_X86_REG_ESP, sp+4)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

    def observe(self, vm, mode=2, style=3, racers=3, split=1, cd=-1, count=7,
                seed=1, cw=0x37f, fail='', humans=1, track=2, order=1):
        vm.reset()
        uc = vm.uc
        self.vm, self.trace, self.end, self.fail = vm, [], 'return', fail
        payload = bytearray((i*13+7) & 255 for i in range(1431))
        for off, value in [(4, split), (8, mode), (12, style), (16, order), (0xf3, track),
                           (0xf7, cd), (0xfb, 0x7fffffff), (0xff, 0 if split else -3), (0x153, racers)]:
            payload[off:off+4] = words(value)
        for i in range(8):
            payload[0x15f+4*i:0x163+4*i] = words(int(i >= humans))
            payload[0x6c+15*i:0x7b+15*i] = f'Player {i}'.encode().ljust(15, b'\0')
        self.payload = bytes(payload[:12] if fail == 'partial' else payload)
        vm.write(SETTINGS, bytes(1431))
        vm.write(STACK, words(0xaabbccdd))
        vm.write(0x527f6c, words(2))
        vm.write(0x552ffc, words(PLAYERS))
        vm.write(PLAYERS, b'\xa5'*0x344)
        vm.write(0x50f070, words(count))
        vm.write(SEED, words(seed))
        uc.reg_write(UC_X86_REG_FPCW, cw)
        uc.emu_start(SITE, SITE+5, count=5000)
        if self.end == 'return':
            assert uc.reg_read(UC_X86_REG_EIP) == SITE+5 and uc.reg_read(UC_X86_REG_ESP) == STACK
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert uc.reg_read(UC_X86_REG_FPCW) == cw and uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        assert read_word(uc, STACK) == 0xaabbccdd
        return dict(accesses=self.trace, final=dict(end=self.end, seed=read_word(uc, SEED),
                    state={k: read_word(uc, v) for k, v in STATE.items()},
                    players=digest(uc.mem_read(PLAYERS, 4096)), saved=digest(uc.mem_read(SETTINGS, 1431)),
                    fallback=digest(uc.mem_read(0x4972b0, 32))))

    def compare(self, variants):
        ref = self.engine(None)
        engines = {n: self.engine(code) for n, code in variants.items()}
        return [row(str(args), self.observe(ref, **args),
                    {n: self.observe(vm, **args) for n, vm in engines.items()}) for args in samples()]


def samples():
    for fail in ('open', 'read', 'close', 'partial', 'shorten'):
        yield dict(fail=fail)
    for mode in (-1, 0, 1, 2, 3, 4):
        for style in range(4):
            for racers, split, humans, cd in [(-1, 2, 0, -2), (0, 0, 0, 5), (1, 0, 1, 0),
                                             (2, 1, 1, -1), (8, 1, 2, 0)]:
                yield dict(mode=mode, style=style, racers=racers, split=split, humans=humans,
                           cd=cd, count=3, track=(mode+style) % 7, order=2 if racers == 8 else 1)
    for precision in (0, 2, 3):
        for rounding in range(4):
            for count, draw in [(0, 0), (7, 16383), (-7, 8192), (16777217, 8192),
                                (2147483647, 16383), (-2147483648, 1)]:
                seed = ((draw << 16) - 2531011) * pow(214013, -1, 2**32) % 2**32
                yield dict(count=count, seed=seed, cw=0x7f | precision << 8 | rounding << 10)


if __name__ == '__main__':
    loader = Settings()
    owner = 'decomp/src/race.c'
    run_contract_v2('stage-settings-v1', owner, owner, '_Race_LoadStage1',
                    Path(__file__).with_name('caller.c'), loader,
                    {'negative': ('converted = (int32_t)((double)Random_GetUnitFloat() * '
                                  'g_cdTrackCount + kRandomTrackOne);', '+', '-')},
                    emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA,
                    runtime=loader.runtime, check_linked_hook=loader.linked)
