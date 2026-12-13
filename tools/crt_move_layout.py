"""Verify the source and linked directional memory-copy paths and remainder tables."""
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32, CS_GRP_JUMP
from capstone.x86_const import X86_OP_IMM, X86_OP_MEM
import pefile

from import_thunks import relocated_operands
from matching_core import Coff, compare_function, sha

BODY = 'docs/library/crt_memory_move.json'
START = 0x471df0
SIZE = 334
TABLES = {'TrailingVecs': 0x471e28, 'TrailingVecs_copydown': 0x471ec0}


def pointer_offsets(data, base):
    return tuple(pointer - base for pointer in struct.unpack('<4I', data))


def image_parts(image, start, size, tables):
    base = image.OPTIONAL_HEADER.ImageBase
    relocs = relocated_operands(image)
    table_offsets = {}
    branches = {}
    for name, va in tables.items():
        pos = va - base
        if not all(pos + i in relocs for i in range(0, 16, 4)):
            raise ValueError('Missing memory move tail pointer relocation')
        table_offsets[name] = pointer_offsets(image.get_data(pos, 16), start)
    for pos in relocs:
        if start - base <= pos < start - base + size:
            target = image.get_dword_at_rva(pos)
            for name, va in tables.items():
                if target == va:
                    branches[pos + base - start] = name
    return image.get_data(start - base, size), branches, table_offsets


def verify_paths(original, candidate):
    dis = Cs(CS_ARCH_X86, CS_MODE_32)
    dis.detail = True
    states = [(0, 0)]
    visited, reverse = {}, {}
    used_sites = [set(), set()]
    returns = 0
    while states:
        old, new = states.pop()
        if old in visited:
            if visited[old] != new:
                raise ValueError('Memory move branch targets disagree')
            continue
        if new in reverse:
            raise ValueError('Memory move paths collapse two original instructions')
        visited[old], reverse[new] = new, old
        instructions = []
        for pos, parts in ((old, original), (new, candidate)):
            if pos < 0 or pos >= len(parts[0]):
                raise ValueError('Memory move target outside the compiled function')
            ins = next(dis.disasm(parts[0][pos:pos+15], pos, count=1), None)
            if ins is None:
                raise ValueError('Undecodable memory move instruction')
            instructions.append(ins)
        a, b = instructions
        if a.mnemonic != b.mnemonic:
            raise ValueError('Memory move instruction differs at ' + hex(START + old))
        if a.group(CS_GRP_JUMP):
            if a.operands[0].type != b.operands[0].type:
                raise ValueError('Memory move transfer operand differs')
            if a.operands[0].type == X86_OP_MEM:
                names = []
                for lane, (ins, parts) in enumerate(zip(instructions, (original, candidate))):
                    site = ins.address + ins.disp_offset
                    if ins.disp_size != 4 or site not in parts[1]:
                        raise ValueError('Unbound memory move table operand')
                    used_sites[lane].add(site)
                    names.append(parts[1][site])
                if names[0] != names[1] or a.bytes[:a.disp_offset] != b.bytes[:b.disp_offset]:
                    raise ValueError('Memory move table or index differs')
                states.extend(zip(original[2][names[0]], candidate[2][names[1]]))
            elif a.operands[0].type == X86_OP_IMM:
                states.append((a.operands[0].imm, b.operands[0].imm))
            else:
                raise ValueError('Unexpected memory move transfer')
            if a.mnemonic == 'jmp':
                continue
        elif a.op_str != b.op_str:
            raise ValueError('Memory move operands differ at ' + hex(START + old))
        if a.mnemonic == 'ret':
            returns += 1
        else:
            states.append((old + a.size, new + b.size))
    if any(len(sites) != 4 or sites != set(parts[1]) for sites, parts in
           zip(used_sites, (original, candidate))) or returns != 8:
        raise ValueError('Incomplete memory move branches or returns')
    return dict(reachable_instructions=len(visited), return_instructions=returns,
                indexed_branches=4, tail_pointers=8)


def local_addresses(coff, base):
    """Local definitions are offsets in the one complete, anchored code section."""
    expected = {'TrailingVecs': 56, 'TrailingVecs_copydown': 208,
        'Trail0': 112, 'Trail1': 108, 'Trail2': 92, 'Trail3': 72,
        'Trail0_copydown': 270, 'Trail1_copydown': 264,
        'Trail2_copydown': 248, 'Trail3_copydown': 224}
    actual = {s['name']: s['value'] for s in coff.symbols.values()
              if s['storage'] == 3 and s['section'] == 1 and s['name'] != '.text'}
    if actual != expected or not 0 <= base <= base + SIZE <= 0x100000000:
        raise ValueError('Complete memmove local definitions or section anchor differ')
    return {name: base + offset for name, offset in actual.items()}


def order_object(raw):
    """Preserve the entire MASM member, changing only explicit linker metadata."""
    coff = Coff(raw)
    if (len(coff.sections) != 2 or set(coff.symbols) != {0, 2, 4, *range(6, 17)} or
            coff.symbols[0] != dict(name='.file', value=0, section=-2, type=0,
                storage=103, aux=b'intel\\memmove.asm'.ljust(18, b'\0'))):
        raise ValueError('Expected the complete standalone memmove assembly member')
    for index, name, section, kind, storage, auxiliary in (
            (2, '.text', 1, 0, 3, struct.pack('<IHHIHB3x', SIZE, 12, 0, 0, 0, 0)),
            (4, '.data', 2, 0, 3, bytes(18)), (8, '_memmove', 1, 32, 2, b'')):
        if coff.symbols[index] != dict(name=name, value=0, section=section, type=kind,
                                      storage=storage, aux=auxiliary):
            raise ValueError('Unexpected memmove section or public symbol metadata')
    locals_ = local_addresses(coff, 0)
    for index in (6, 7, *range(9, 17)):
        s = coff.symbols[index]
        if (s['section'], s['type'], s['storage'], s['aux']) != (1, 0, 3, b'') or s['name'] not in locals_:
            raise ValueError('Unexpected memmove local symbol metadata')
    code, data = coff.sections
    if (code['flags'] != 0x60500020 or code['size'] != SIZE or data['flags'] != 0xc0500040 or
            data['size'] or data['relocations'] or raw[20:28] != b'.text\0\0\0' or
            raw[60:68] != b'.data\0\0\0' or len(code['relocations']) != 12 or
            any(kind != 6 or name not in locals_ for _, name, kind in code['relocations']) or
            any(struct.unpack_from('<H', raw, p)[0] for p in (54, 94))):
        raise ValueError('Unexpected memmove whole sections or relocation dependencies')
    symoff, count = struct.unpack_from('<II', raw, 8)
    if count != 17:
        raise ValueError('Unexpected memmove symbol record count')
    permutation = [0, 1, 2, 3, 8, 4, 5, 6, 7, *range(9, 17)]
    inverse = {old: new for new, old in enumerate(permutation)}
    result = bytearray(raw)
    struct.pack_into('<I', result, 56, code['flags'] | 0x1000)
    result[symoff + 3*18 + 14] = 1  # Entire section: NODUPLICATES.
    table = bytes(result[symoff:symoff + count*18])
    result[symoff:symoff + count*18] = b''.join(table[i*18:(i+1)*18] for i in permutation)
    relptr = struct.unpack_from('<I', raw, 44)[0]
    changes = []
    for i in range(12):
        site = relptr + i*10 + 4
        old = struct.unpack_from('<I', raw, site)[0]
        new = inverse[old]
        struct.pack_into('<I', result, site, new)
        if old != new:
            changes.append(dict(record=i, old_symbol_index=old, new_symbol_index=new))
    derived = bytes(result)
    after = Coff(derived)
    if (after.function('_memmove') != (code['data'], code['relocations']) or
            after.sections[1] != data or
            local_addresses(after, 0) != locals_):
        raise ValueError('Memmove metadata conversion changed payloads or symbolic references')
    return derived, dict(kind='whole_memmove_section_comdat', derived_object_sha256=sha(derived),
        section_payloads_unchanged=True, symbol_record_order=permutation,
        relocation_index_rewrites=changes, selection='NODUPLICATES')


def object_parts(coff):
    body, refs = coff.function('_memmove')
    if len(body) != SIZE:
        raise ValueError('Memmove must retain the complete 334-byte section')
    locals_ = local_addresses(coff, 0)
    if len(refs) != 12 or len({site for site, _, _ in refs}) != 12 or any(
            kind != 6 or name not in locals_ or struct.unpack_from('<I', body, site)[0]
            for site, name, kind in refs):
        raise ValueError('Memmove requires twelve unaltered local DIR32 references')
    sites = {site: name for site, name, _ in refs if name in TABLES}
    tables = {}
    for name, va in TABLES.items():
        start = va - START
        entries = [(site, target) for site, target, _ in refs if start <= site < start+16]
        if [site for site, _ in entries] != list(range(start, start+16, 4)):
            raise ValueError('Incomplete inline memmove pointer table')
        tables[name] = tuple(locals_[target] for _, target in entries)
    return body, sites, tables


def verify_object(coff, original):
    image = pefile.PE(data=original)
    parts = object_parts(coff)
    body, refs = coff.function('_memmove')
    addresses = local_addresses(coff, START)
    compared = compare_function(image.get_data(START-0x400000, SIZE), body, START, refs, addresses)
    if compared['state'] != 'relocation_match':
        raise ValueError('Complete memmove code, tables or alignment differs from original')
    native = image_parts(image, START, SIZE, TABLES)
    sites = {rva-(START-0x400000) for rva in relocated_operands(image)
             if START-0x400000 <= rva < START-0x400000+SIZE}
    if sites != {site for site, _, _ in refs}:
        raise ValueError('Original and object memmove relocation sites differ')
    return dict(verify_paths(native, parts), complete_region_comparison=compared,
                inline_table_bytes=32, internal_alignment_bytes=17, dir32_relocations=12)


def verify_linked(original, linked, symbols, size, *, helper_owner='crt_memory_move.obj'):
    image, native = pefile.PE(data=linked), pefile.PE(data=original)
    record = symbols['_memmove']
    address = record['address']
    section = image.get_section_by_rva(address-image.OPTIONAL_HEADER.ImageBase)
    if (record['owner'] != helper_owner or not record['function'] or size != SIZE or section is None or
            section.Name.rstrip(b'\0') != b'.text' or section.Characteristics != 0x60000020):
        raise ValueError('Unexpected linked whole memmove owner, extent or section')
    tables = {name: address + va-START for name, va in TABLES.items()}
    original_parts = image_parts(native, START, SIZE, TABLES)
    actual_parts = image_parts(image, address, SIZE, tables)
    old_sites = {rva-(START-native.OPTIONAL_HEADER.ImageBase) for rva in relocated_operands(native)
                 if START-native.OPTIONAL_HEADER.ImageBase <= rva < START-native.OPTIONAL_HEADER.ImageBase+SIZE}
    new_sites = {rva-(address-image.OPTIONAL_HEADER.ImageBase) for rva in relocated_operands(image)
                 if address-image.OPTIONAL_HEADER.ImageBase <= rva < address-image.OPTIONAL_HEADER.ImageBase+SIZE}
    if len(old_sites) != 12 or old_sites != new_sites:
        raise ValueError('Linked memmove must retain all twelve internal HIGHLOW sites')
    expected = bytearray(original_parts[0])
    for site in old_sites:
        target = struct.unpack_from('<I', expected, site)[0]
        if not START <= target < START+SIZE:
            raise ValueError('Original memmove has an external or out-of-range pointer')
        struct.pack_into('<I', expected, site, address + target-START)
    if actual_parts[0] != expected:
        raise ValueError('Complete linked memmove code, inline tables or alignment differs')
    return dict(verify_paths(original_parts, actual_parts), complete_region_bytes=SIZE,
                inline_table_bytes=32, internal_alignment_bytes=17, highlow_relocations=12,
                absolute_original_placement_recovered=address == START)
