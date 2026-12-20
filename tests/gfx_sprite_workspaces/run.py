"""Differential contract for Gfx_InitSpriteWorkspaces (0x65b94)."""
from pathlib import Path
import struct
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

import pefile
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import (
    UC_X86_REG_EFLAGS, UC_X86_REG_ESP, UC_X86_REG_FPTAG,
)
from integer_edges.run import linked_body
import port_harness_v2 as harness
import port_leaf_contract as leaf
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

ENTRY = 0x465b94
STUB_A = 0x45d840
STUB_B = 0x45c9f0
STUB_CODE = b'\xc3'  # ret


def bind_with_tail_call(function, entry, calls, data=()):
    code, refs = function
    allowed = {(name, 20) for name in calls} | {(name, 6) for name in data}
    for _, name, kind in refs:
        if (name, kind) not in allowed:
            raise ValueError('Unexpected call or data relocation: ' + name)
    linked = bytearray(code)
    for offset, name, kind in refs:
        addend, = struct.unpack_from('<i', code, offset)
        if kind == 20:
            if offset == 0 or code[offset - 1] not in (0xE8, 0xE9):
                raise ValueError('Expected a direct REL32 call or tail jump to ' + name)
            value = calls[name] - (entry + offset + 4) + addend
        else:
            value = data[name] + addend
        struct.pack_into('<I', linked, offset, value & 0xffffffff)
    return bytes(linked)


class SpriteWorkspacesOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()

    def engine(self, code):
        vm = harness.ReusableEmulator(BASE, self.image, [], candidate_size=0x1000)
        vm.uc.mem_write(STUB_A, STUB_CODE)
        vm.uc.mem_write(STUB_B, STUB_CODE)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, tag):
        vm.reset()
        uc = vm.uc
        events = []

        def hook(uc_ref, addr, size, data):
            if addr == STUB_A:
                events.append('A')
            elif addr == STUB_B:
                events.append('B')

        h = uc.hook_add(UC_HOOK_CODE, hook, begin=STUB_B, end=STUB_A + 1)
        try:
            sp = STACK
            vm.write(sp, words(STOP))
            uc.reg_write(UC_X86_REG_ESP, sp)
            uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
            uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
            for reg, value in zip(PRESERVED, VALUES):
                uc.reg_write(reg, value)
            harness.execute_reusable(uc, ENTRY if original else CANDIDATE, STOP)
            assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
            assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        finally:
            uc.hook_del(h)
        return dict(final=dict(tag=tag, events=events), accesses=[])

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for tag in ('default-order', 'repeat-order'):
            orig = self.observe(retail, True, tag)
            outcomes = {k: self.observe(vm, False, tag) for k, vm in engines.items()}
            cases.append(row(tag, orig, outcomes))
        return cases


if __name__ == '__main__':
    owner = 'decomp/src/renderer.c'
    oracle = SpriteWorkspacesOracle()
    with patch.object(harness, 'bind_body', bind_with_tail_call), \
         patch.object(leaf, 'bind_body', bind_with_tail_call):
        harness.run_contract_v2(
            'gfx-sprite-workspaces-v1', owner, owner, '_Gfx_InitSpriteWorkspaces',
            Path(__file__).with_name('caller.c'), oracle,
            {'negative': (
                '    Gfx_InitSpriteWorkspaceSecondary();',
                'Gfx_InitSpriteWorkspaceSecondary();',
                '',
            )},
            emulated_entry=CANDIDATE,
            targets={'_Gfx_InitSpriteWorkspacePrimary': STUB_A, '_Gfx_InitSpriteWorkspaceSecondary': STUB_B},
            check_linked_hook=linked_body,
        )
