"""Authenticate original polygon slots and the linked iterating caller."""
import json
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_IMM, X86_OP_MEM, X86_OP_REG

import port_leaf_contract as leaf
from matching_core import Coff
from table_init.contract import BASE, digest

CALLER = '_Lisa_RenderVisibleSubmeshes'
TABLE = '_g_lisaScenePolygonDispatch'
ORIGINAL_CALLER = 0x4c1f0
ORIGINAL_SHA = '0b26267f0070d184b76b16662b70832e01263e7dbb759af2ef580b83e948b8b4'


def signed_site(body, relocation, table):
    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
    decoder.detail = True
    instructions = list(decoder.disasm(body, 0))
    assert sum(ins.size for ins in instructions) == len(body)
    transfers = [i for i, ins in enumerate(instructions)
                 if ins.mnemonic == 'call' and ins.operands[0].type == X86_OP_MEM]
    assert len(transfers) == 1
    i, = transfers
    transfer = instructions[i]
    index, address = instructions[i - 1], transfer.operands[0].mem
    assert (index.mnemonic == 'movsx' and index.operands[0].reg == address.index
            and index.operands[1].type == X86_OP_MEM and index.operands[1].size == 1
            and address.scale == 4)
    if not address.base:
        assert transfer.address + transfer.disp_offset == relocation
        assert address.disp & 0xffffffff == table
    else:
        # VC4.2 hoists the table address into a saved register before the loop.
        load, = (ins for ins in instructions if ins.address <= relocation < ins.address + ins.size)
        assert load.mnemonic == 'mov' and load.address + load.imm_offset == relocation
        assert load.operands[0].type == X86_OP_REG and load.operands[0].reg == address.base
        assert load.operands[1].type == X86_OP_IMM and load.operands[1].imm & 0xffffffff == table
        assert load.address < index.address and address.disp == 0
        for ins in instructions:
            if load.address < ins.address < transfer.address:
                assert address.base not in ins.regs_access()[1]
    return transfer.address


def check(root, reference, image, names, caller_obj):
    retail = reference.get_data(ORIGINAL_CALLER, 239)
    assert digest(retail) == ORIGINAL_SHA
    assert reference.get_data(0x4c27b, 10) == bytes.fromhex('0fbe28ff14ade0c84900')
    base = image.OPTIONAL_HEADER.ImageBase
    address, table = (names[name]['address'] for name in (CALLER, TABLE))
    assert all(names[name]['owner'].lower() == 'lisa3d.obj' for name in (CALLER, TABLE))
    caller = Coff(caller_obj).function(CALLER)
    calls = {n: names[n]['address'] for _, n, kind in caller[1] if kind == 20}
    data = {n: names[n]['address'] for _, n, kind in caller[1] if kind == 6}
    assert set(calls) == {'_Lisa_SelectScenePolygonHandlers'}
    linked = leaf.bind_body(caller, address, calls, data)
    assert image.get_data(address - base, len(linked)) == linked
    relocation, = (off for off, n, kind in caller[1] if n == TABLE and kind == 6)
    site = signed_site(linked, relocation, table)

    tracked = {BASE + r['rva']: '_' + r['symbol_name']
               for p in sorted((root / 'tracking/records/functions').glob('*.jsonl'))
               for r in map(json.loads, p.read_text().splitlines()) if r}
    retail_slots = struct.unpack('<24I', reference.get_data(0x9c8e0, 96))
    linked_slots = struct.unpack('<24I', image.get_data(table - base, 96))
    assert linked_slots == tuple(names[tracked[value]]['address'] for value in retail_slots)
    return dict(caller_rva=address - base, call_rva=address + site - base,
                dispatch_rva=table - base, caller_body_sha256=digest(linked),
                original_caller_sha256=ORIGINAL_SHA, initialized_dispatch_entries=24,
                retail_slots=retail_slots, linked_slots=linked_slots)
