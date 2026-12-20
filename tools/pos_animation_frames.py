"""Check native POS animation frames and the writable diagnostic string."""

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

from matching_core import compare_function
from race_localized_text import stored
from windows_debug import FPO, bind_compiler_frame, debug_overlay

SOURCE = 'decomp/src/pos_animation.c'
PREPARE = '_PosAnim_PrepareKeyframes'
UPDATE = '_PosAnim_UpdatePlayback'
REGIONS = {PREPARE: (0x356d0, 193, 16), UPDATE: (0x357a0, 317, 0)}
FOLLOWING = '_Race_LookupEasingSample'
MESSAGE = '_g_posAnimateMoveError'
MESSAGE_VA = 0x4994ac
MESSAGE_BYTES = 32


def bind_frames(data, frames):
    if set(frames) != set(REGIONS):
        raise ValueError('POS frame binding requires both routines')
    for symbol, (_, size, _) in REGIONS.items():
        data = bind_compiler_frame(data, symbol, (0, size, 0, 0, 0), frames[symbol])
    return data


def verify_object(coff, original, addresses):
    image = pefile.PE(data=original)
    base = image.OPTIONAL_HEADER.ImageBase
    fixups = {entry.rva for block in image.DIRECTORY_ENTRY_BASERELOC
              for entry in block.entries if entry.type == 3}
    if (addresses.get(MESSAGE) != MESSAGE_VA or 0x358b5 not in fixups or
            image.get_dword_at_rva(0x358b5) != MESSAGE_VA or
            any(MESSAGE_VA - base <= rva < MESSAGE_VA - base + MESSAGE_BYTES for rva in fixups)):
        raise ValueError('Original POS diagnostic relocation differs')
    labels = [s for s in coff.symbols.values() if s['name'] == MESSAGE and s['section'] > 0]
    if len(labels) != 1:
        raise ValueError('Expected one compiled POS diagnostic string')
    label, = labels
    section = coff.sections[label['section'] - 1]
    start = label['value']
    end = start + MESSAGE_BYTES
    if (section['flags'] & 0xe0000060 != 0xc0000040 or
            section['data'][start:end] != stored(image, MESSAGE_VA, MESSAGE_BYTES, b'.data') or
            any(start - 3 <= at < end for at, _, _ in section['relocations'])):
        raise ValueError('Compiled POS diagnostic storage differs')

    plc = addresses['_g_pActivePLC']
    prologues = {
        PREPARE: [
            ('sub', 'esp, 0x10'), ('xor', 'ecx, ecx'), ('mov', f'eax, dword ptr [{plc:#x}]'),
            ('nop', ''), ('push', 'ebx'), ('push', 'esi'), ('push', 'edi'),
            ('mov', 'edx, dword ptr [eax]'), ('push', 'ebp'), ('cmp', 'edx, ecx'),
        ],
        UPDATE: [
            ('push', 'ebx'), ('mov', f'eax, dword ptr [{plc:#x}]'),
            ('push', 'esi'), ('push', 'edi'), ('push', 'ebp'), ('xor', 'esi, esi'),
        ],
    }
    records = list(FPO.iter_unpack(debug_overlay(original)[2]))
    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
    frames = {}
    for symbol, (rva, size, local_bytes) in REGIONS.items():
        code = image.get_data(rva, size)
        body, refs = coff.function(symbol)
        if compare_function(code, body, base + rva, refs, addresses)['state'] != 'relocation_match':
            raise ValueError('POS frame requires a complete matching function: ' + symbol)
        instructions = list(decoder.disasm(code, base + rva))
        operations = [(i.mnemonic, i.op_str) for i in instructions]
        head = prologues[symbol]
        tail = [('pop', reg) for reg in ('ebp', 'edi', 'esi', 'ebx')]
        if local_bytes:
            tail.append(('add', f'esp, {local_bytes:#x}'))
        tail.append(('ret', ''))
        if (operations[:len(head)] != head or operations[-len(tail):] != tail or
                operations.count(('ret', '')) != 1 or sum(i.size for i in instructions) != size):
            raise ValueError('Original POS frame boundaries differ: ' + symbol)
        last = instructions[len(head) - 1]
        prologue_bytes = last.address + last.size - base - rva
        frame = (0, size, local_bytes // 4, 0, prologue_bytes | (4 << 8) | (1 << 12))
        if [row for row in records if rva <= row[0] < rva + size] != [(rva, *frame[1:])]:
            raise ValueError('Original POS FPO row differs: ' + symbol)
        frames[symbol] = frame
    bind_frames(coff.data, frames)
    return frames


def verify_linked(original, linked, symbols):
    source = pefile.PE(data=original, fast_load=True)
    candidate = pefile.PE(data=linked, fast_load=True)
    base = candidate.OPTIONAL_HEADER.ImageBase
    msg = symbols[MESSAGE]
    if (msg['function'] or msg['owner'] != 'pos_animation.obj' or
            stored(candidate, msg['address'], MESSAGE_BYTES, b'.data') !=
            stored(source, MESSAGE_VA, MESSAGE_BYTES, b'.data')):
        raise ValueError('Linked POS diagnostic storage differs')
    linked_rvas = {}
    for symbol, following, following_rva in (
            (PREPARE, UPDATE, REGIONS[UPDATE][0]), (UPDATE, FOLLOWING, 0x358e0)):
        original_rva, size, _ = REGIONS[symbol]
        entry, next_entry = symbols[symbol], symbols[following]
        linked_rva = entry['address'] - base
        gap = following_rva - original_rva - size
        fill = b'\xcc' * gap
        if (not entry['function'] or not next_entry['function'] or
                next_entry['address'] - entry['address'] != size + gap or
                source.get_data(original_rva + size, gap) != fill or
                candidate.get_data(linked_rva + size, gap) != fill):
            raise ValueError('Linked POS relative placement differs: ' + symbol)
        linked_rvas[symbol] = linked_rva
    return {'linked_rvas': linked_rvas, 'diagnostic_rva': msg['address'] - base, 'padding_bytes': 18}
