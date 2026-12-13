"""Review emitted VC4.2 private numeric bindings against the authenticated PE."""
from collections import defaultdict

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_MEM

from linked_code import function_symbols
from shared_code_suffix import function_parts
from windows_tracking import load_target, pe_inventory


def original_reader(root):
    target, image = load_target(root)
    _, sections = pe_inventory(image)
    base = int(target['image_base'], 16)

    def read(rva, size):
        for section in sections:
            delta = rva - section['rva']
            if 0 <= delta and delta + size <= min(section['raw_size'], section['virtual_size']):
                start = section['raw_offset'] + delta
                return image[start:start + size]
        return None

    return base, read


def same_layout(code, native, relocations):
    """Require complete equal extents and equality outside relocated operands."""
    if native is None or len(code) != len(native):
        return False
    normalized = bytearray(code)
    for offset, _, _ in relocations:
        normalized[offset:offset + 4] = native[offset:offset + 4]
    return normalized == native


def absolute_operands(decoder, code):
    operands = {}
    for ins in decoder.disasm(code, 0):
        for op in ins.operands:
            if (op.type == X86_OP_MEM and ins.disp_size == 4 and not op.mem.base
                    and not op.mem.index and not op.mem.segment and ins.mnemonic != 'lea'):
                operands[ins.address + ins.disp_offset] = (ins.address, ins.id, op.size)
    return operands


def review_bindings(coff, source, config, functions, original):
    bindings = config.get('global_symbols', {})
    definitions = defaultdict(list)
    for symbol in coff.symbols.values():
        name = symbol['name']
        if name.startswith('$T') and name in bindings and symbol['section'] > 0:
            definitions[name].append(symbol)
    if not definitions:
        return []

    base, read = original()
    regions = {}
    for fn in functions:
        if fn.get('source_path') == source and fn.get('code_ranges'):
            try:
                parts = function_parts(fn, functions, config)
            except ValueError:
                continue  # Unresolved region identities cannot establish original operands.
            for name, region, _ in parts:
                if name not in regions:
                    regions[name] = region
                elif regions[name] != region:
                    regions[name] = None  # Conflicting original placements remain unresolved.

    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
    decoder.detail = True
    uses = defaultdict(list)
    symbols = defaultdict(list)
    for symbol in function_symbols(coff):
        symbols[symbol['section']].append(symbol)
    for index, section in enumerate(coff.sections, 1):
        references = [(pos, name, kind) for pos, name, kind in section['relocations'] if name in definitions]
        if not references:
            continue
        owners = symbols[index]
        isolated = (len(owners) == 1 and owners[0]['value'] == 0 and section['flags'] & 0x1000)
        name = owners[0]['name'] if isolated else None
        region = regions.get(name)
        code = section['data']
        operands = absolute_operands(decoder, code) if name and section['flags'] & 0x20 else {}
        native = read(region['rva'], region['byte_size']) if region else None
        native_operands = (absolute_operands(decoder, native)
                           if operands and same_layout(code, native, section['relocations']) else {})
        for pos, target, kind in references:
            addend = int.from_bytes(code[pos:pos + 4], 'little')
            operand = operands.get(pos) if kind == 6 else None
            use = dict(consumer=name, section=index, offset=pos, rva=region['rva'] if region else None,
                       relocation=kind, addend=addend, width=operand[2] if operand else None,
                       original_operand=None)
            if operand and native_operands.get(pos) == operand:
                use['original_operand_rva'] = region['rva'] + pos
                use['original_operand'] = int.from_bytes(native[pos:pos + 4], 'little')
            uses[target].append(use)

    rows = []
    for name, found in sorted(definitions.items()):
        va = bindings[name]['va']
        row = dict(symbol=name, mapped_va=va, consumers=uses[name], status='unverified')
        rows.append(row)
        symbol = found[0]
        section = coff.sections[symbol['section'] - 1]
        if (len(found) != 1 or symbol['storage'] != 3 or symbol['type'] != 0 or
                section['flags'] & 0x40000040 != 0x40000040 or section['flags'] & 0xa00000a0):
            row['reason'] = 'Ambiguous or unsupported literal storage'
            continue
        start = symbol['value']
        end = min((s['value'] for s in coff.symbols.values()
                   if s['section'] == symbol['section'] and s['storage'] in (2, 3)
                   and s['value'] > start), default=len(section['data']))
        if any(s['section'] == symbol['section'] and s['value'] == start and s['storage'] in (2, 3)
               and s['name'] != name and not s['name'].startswith('.') for s in coff.symbols.values()):
            row['reason'] = 'Multiple symbols share literal storage'
            continue
        covered = set()
        for use in uses[name]:
            width = use['width']
            offset = start + use['addend']
            expected = (va + use['addend']) & 0xffffffff
            if use['original_operand'] not in (None, expected):
                use['operand_conflict'] = True
                row['status'] = 'contradicted'
            if not width or offset + width > min(end, len(section['data'])):
                continue
            if any(p < offset + width and p + 4 > offset for p, _, _ in section['relocations']):
                continue
            actual = section['data'][offset:offset + width]
            native = read(expected - base, width)
            if native is None:
                continue
            use.update(candidate_bytes=actual.hex(), original_bytes=native.hex())
            covered.update(range(offset, offset + width))
            if actual != native:
                use['payload_conflict'] = True
                row['status'] = 'contradicted'
        # COFF can leave the exact scalar type unspecified. Verify only if the
        # decoded accesses cover even the upper bound set by adjacent storage.
        row['observed_bytes'] = len(covered)
        if row['status'] != 'contradicted' and uses[name] and len(covered) == end - start and all(
                'candidate_bytes' in u and u['original_operand'] is not None for u in uses[name]):
            row['status'] = 'verified'
    return rows
