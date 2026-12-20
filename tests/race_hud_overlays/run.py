"""Differential contract for Race_LoadHudOverlays (race_hud_load.c)."""
import hashlib
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

ENTRY = 0x41af70
EXTENT = 997
BODY_HASH = 'c98323c2e598a8e7752b552f15f39d5148e2ccf8af9ea993801f318d311e75d6'

ALLOC_BASE = 0x710000
END = 0x720000

TEXT_VA = 0x498c9c
POOL_VA = 0x55307c
LIVE_VA = 0x494980
SLOTS = [
    ('src_a', 0x563c08),
    ('src_b', 0x563c00),
    ('wide_a', 0x601660),
    ('wide_b', 0x601670),
    ('sec', 0x54f990),
    ('sec_std', 0x54f910),
    ('sec_wide', 0x54f950),
    ('alt', 0x60166c),
]

DATA = {
    '_g_hudOverlayText': TEXT_VA,
    '_g_raceMemoryPool': POOL_VA,
    '_g_raceMemoryBytesAllocated': LIVE_VA,
    '_g_raceHudAssetSourceA': 0x563c08,
    '_g_raceHudAssetSourceB': 0x563c00,
    '_g_raceHudAssetSourceWideA': 0x601660,
    '_g_raceHudAssetSourceWideB': 0x601670,
    '_g_raceHudAssetSecondarySource': 0x54f990,
    '_g_raceHudAssetSecondarySourceStandard': 0x54f910,
    '_g_raceHudAssetSecondarySourceWide': 0x54f950,
    '_g_raceHudAlternateSource': 0x60166c,
}
CALLS = {
    '__open': 0x470e90,
    '_Log_Printf': 0x45b5c0,
    '_exit': 0x4697e0,
    '__filelength': 0x4787c0,
    '_Mem_Alloc': 0x45ae10,
    '_Mem_FatalOutOfMemory': 0x446560,
    '__read': 0x46abd0,
    '__close': 0x46a9d0,
}

CASES = [
    ('all-ok', dict(fail_open=-1, fail_alloc=-1)),
    ('fail-open-0', dict(fail_open=0, fail_alloc=-1)),
    ('fail-open-3', dict(fail_open=3, fail_alloc=-1)),
    ('fail-open-7', dict(fail_open=7, fail_alloc=-1)),
    ('fail-alloc-0', dict(fail_open=-1, fail_alloc=0)),
    ('fail-alloc-5', dict(fail_open=-1, fail_alloc=5)),
    ('fail-alloc-7', dict(fail_open=-1, fail_alloc=7)),
]


def _read_cstr(uc, addr):
    if not addr:
        return ''
    out = bytearray()
    for i in range(96):
        b = uc.mem_read(addr + i, 1)[0]
        if b == 0:
            break
        out.append(b)
    return out.decode('ascii', errors='replace')


class HudOverlaysOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.text_bytes = pe.get_data(TEXT_VA - BASE, 429)
        self.data = dict(DATA)
        self.calls = dict(CALLS)
        self.runtime = {}

    def _hook(self, name):
        def fn(uc, addr, size, _):
            esp = uc.reg_read(UC_X86_REG_ESP)
            ret_addr = struct.unpack('<I', uc.mem_read(esp, 4))[0]
            if name == '__open':
                p, flags = struct.unpack('<II', uc.mem_read(esp + 4, 8))
                idx = self.state['open_idx']
                self.state['open_idx'] += 1
                self.events.append(f'open:{_read_cstr(uc, p)}:{hex(flags)}')
                uc.reg_write(UC_X86_REG_EAX, 0xffffffff if idx == self.fail_open else (10 + idx))
            elif name == '_Log_Printf':
                p = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
                self.events.append(f'log:{_read_cstr(uc, p)}')
                uc.reg_write(UC_X86_REG_EAX, 0)
            elif name == '_exit':
                code = struct.unpack('<i', uc.mem_read(esp + 4, 4))[0]
                self.events.append(f'exit:{code}')
                self.exit_flag = code
                uc.emu_stop()
                return
            elif name == '__filelength':
                fd = struct.unpack('<i', uc.mem_read(esp + 4, 4))[0]
                sz = 100 + (fd - 10) * 16
                self.events.append(f'len:{fd}:{sz}')
                uc.reg_write(UC_X86_REG_EAX, sz)
            elif name == '_Mem_Alloc':
                pool, sz = struct.unpack('<II', uc.mem_read(esp + 4, 8))
                idx = self.state['alloc_idx']
                self.state['alloc_idx'] += 1
                if idx == self.fail_alloc:
                    self.events.append(f'alloc:{hex(pool)}:{sz}:NULL')
                    uc.reg_write(UC_X86_REG_EAX, 0)
                else:
                    ptr = self.state['next_ptr']
                    self.state['next_ptr'] += 0x1000
                    self.events.append(f'alloc:{hex(pool)}:{sz}:{hex(ptr)}')
                    uc.reg_write(UC_X86_REG_EAX, ptr)
            elif name == '_Mem_FatalOutOfMemory':
                self.events.append('oom')
                self.exit_flag = 99
                uc.emu_stop()
                return
            elif name == '__read':
                fd, buf, sz = struct.unpack('<III', uc.mem_read(esp + 4, 12))
                self.events.append(f'read:{fd}:{hex(buf)}:{sz}')
                uc.reg_write(UC_X86_REG_EAX, sz)
            elif name == '__close':
                fd = struct.unpack('<i', uc.mem_read(esp + 4, 4))[0]
                self.events.append(f'close:{fd}')
                uc.reg_write(UC_X86_REG_EAX, 0)
            uc.reg_write(UC_X86_REG_ESP, esp + 4)
            uc.reg_write(UC_X86_REG_EIP, ret_addr)
        return fn

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(ALLOC_BASE, bytes(END - ALLOC_BASE), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        hooks = {va: self._hook(name) for name, va in self.calls.items()}
        add_scoped_code_hooks(vm.uc, hooks)
        return vm

    def observe(self, vm, original, fail_open, fail_alloc):
        vm.reset()
        uc = vm.uc
        vm.write(TEXT_VA, self.text_bytes)
        vm.write(POOL_VA, words(0x1234))
        vm.write(LIVE_VA, words(10))
        for _, va in SLOTS:
            vm.write(va, words(0))
        self.events = []
        self.state = dict(open_idx=0, alloc_idx=0, next_ptr=ALLOC_BASE)
        self.fail_open = fail_open
        self.fail_alloc = fail_alloc
        self.exit_flag = None
        vm.write(STACK, words(STOP))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        if self.exit_flag is None:
            assert not faults, f'original={original} faults={faults} eip={hex(uc.reg_read(UC_X86_REG_EIP))}'
            assert uc.reg_read(UC_X86_REG_EIP) == STOP
            assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        live = struct.unpack('<i', bytes(uc.mem_read(LIVE_VA, 4)))[0]
        slots = {name: struct.unpack('<I', bytes(uc.mem_read(va, 4)))[0] for name, va in SLOTS}
        return dict(final=dict(live=live, slots=slots, exit_code=self.exit_flag), accesses=self.events)

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for label, args in CASES:
            orig = self.observe(retail, True, **args)
            outcomes = {k: self.observe(vm, False, **args) for k, vm in engines.items()}
            cases.append(row(label, orig, outcomes))
        return cases


if __name__ == '__main__':
    oracle = HudOverlaysOracle()
    owner = 'decomp/src/race_hud_load.c'
    run_contract_v2(
        'race-hud-overlays-v1', owner, owner, '_Race_LoadHudOverlays',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': ('    LOAD_BYTES(g_raceHudAlternateSource);',
                      'LOAD_BYTES(g_raceHudAlternateSource);',
                      'LOAD_BYTES(g_raceHudAlternateSource); g_raceHudAssetSourceA = g_raceHudAlternateSource;')},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
