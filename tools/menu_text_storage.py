"""Authenticate writable menu caption/editor storage without certifying its consumers."""
import argparse
from collections import Counter
import json
from pathlib import Path
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_MEM
import pefile

from matching_build import ROOT, input_hashes
from matching_core import Coff, sha
from windows_tracking import inside, inventory, load_target

SOURCE = 'decomp/src/menu.c'
SPAN, BASE = '_g_menuCaptionEditorText', 0x4920ec
LEGACY = ('_g_menuSelectLanguageText', '_g_menuEditorWidthText')
FRAME, BACKGROUND = '_Menu_DrawPageFrame', '_Menu_DrawPageBackground'
ROOTS = {FRAME: (0x9fb0, 6127, '0d09bece523009cde67c9e57367a23a615430b0853e7f2cba72b64715402934f'),
         BACKGROUND: (0xb820, 2481, '62c71f202c6c2c83b2848e02c6ffb4eb8d280484d8b3de2ad439217392fd4233')}
NATIVE = {0x40a8ca: 0, 0x40a8e5: 0, 0x40ba44: 24}
FIELDS = Counter({(FRAME, 0): 2, (BACKGROUND, 24): 1})
WRITABLE, FLAGS = 0xc0000040, 0xe00000e0


def render():
    return b'SELECT YOUR LANGUAGE\0' + bytes(3) + b'WWW|' + bytes(4)


def backing(coff, name):
    return [s for s in coff.symbols.values() if s['name'] == name and (s['section'] or s['value'])]


def no_legacy(coff):
    if (any(backing(coff, name) for name in LEGACY)
            or any(name in LEGACY for sec in coff.sections for _, name, _ in sec['relocations'])):
        raise ValueError('Legacy menu text backing/reference remains beside adopted span')


def compiled_record(coff):
    no_legacy(coff)
    rows = backing(coff, SPAN)
    if len(rows) != 1 or rows[0]['section'] <= 0 or rows[0]['storage'] != 2 or rows[0]['type']:
        raise ValueError('Menu text requires one ordinary public initialized definition')
    symbol = rows[0]
    section = coff.sections[symbol['section'] - 1]
    start, end = symbol['value'], symbol['value'] + 32
    if (section['flags'] & FLAGS != WRITABLE or section['flags'] & 0x1000
            or len(section['data']) != section['size'] or not 0 <= start < end <= section['size']
            or section['data'][start:end] != render()
            or any(start - 3 <= o < end for o, _, _ in section['relocations'])):
        raise ValueError('Menu text bytes/opaque zeros/writable placement differs')
    for other in coff.symbols.values():
        if other['section'] != symbol['section'] or not start <= other['value'] < end or other['name'] == SPAN:
            continue
        aux = other.get('aux', b'')
        metadata = (other['name'] == '.data' and other['storage'] == 3 and not other['type']
                    and other['value'] == 0 and len(aux) == 18
                    and struct.unpack_from('<IH', aux) == (section['size'], len(section['relocations'])))
        if not metadata:
            raise ValueError('Foreign storage inside menu text span')
    return symbol, section


def compiled_consumers(coff):
    result = []
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True
    for name in ROOTS:
        code, refs = coff.function(name)
        decoded = list(md.disasm(code, 0))
        if sum(i.size for i in decoded) != len(code):
            raise ValueError('Incomplete menu text consumer decode')
        slots = {}
        for ins in decoded:
            if ins.imm_size == 4 and ins.mnemonic in ('push', 'mov'):
                slots[ins.address + ins.imm_offset] = ins
            if ins.mnemonic == 'lea' and ins.disp_size == 4 and any(
                    op.type == X86_OP_MEM and not op.mem.base and not op.mem.index for op in ins.operands):
                slots[ins.address + ins.disp_offset] = ins
        for offset, target, kind in refs:
            if target != SPAN:
                continue
            if kind != 6 or offset not in slots:
                raise ValueError('Menu text reference must form an exact field pointer')
            addend = struct.unpack_from('<I', code, offset)[0]
            result.append(dict(owner=name, offset=offset, addend=addend))
    if Counter((r['owner'], r['addend']) for r in result) != FIELDS:
        raise ValueError('Menu text field pointers/consumer counts differ')
    # Runtime references outside the two complete consumers are not inferred.
    expected = {(r['owner'], r['offset']) for r in result}
    observed = set()
    for sec in coff.sections:
        if not sec['flags'] & 0x20:
            continue
        refs = [(o, n, k) for o, n, k in sec['relocations'] if n == SPAN]
        if not refs:
            continue
        owners = [s['name'] for s in coff.symbols.values() if s['section'] > 0
                  and coff.sections[s['section'] - 1] is sec and s['storage'] == 2 and s['type'] & 0x20]
        if len(owners) != 1:
            raise ValueError('Ambiguous menu text code owner')
        observed.update((owners[0], o) for o, _, _ in refs)
    if observed != expected:
        raise ValueError('Foreign menu text code consumer')
    return result


def writable(image, rva):
    section = image.get_section_by_rva(rva)
    data = image.get_data(rva, 32)
    if (section is None or section.Characteristics & FLAGS != WRITABLE or len(data) != 32
            or rva + 32 > section.VirtualAddress + min(section.SizeOfRawData, section.Misc_VirtualSize)):
        raise ValueError('Menu text requires file-backed writable non-code storage')
    image.parse_data_directories(directories=[5])
    if any(e.type and rva - 3 <= e.rva < rva + 32 for b in getattr(image, 'DIRECTORY_ENTRY_BASERELOC', []) for e in b.entries):
        raise ValueError('Menu text contains an unexpected pointer fixup')
    return data


def authenticate(original):
    image = pefile.PE(data=original)
    if writable(image, BASE - image.OPTIONAL_HEADER.ImageBase) != render():
        raise ValueError('Original menu text/opaque zeros differ')
    for rva, size, expected in ROOTS.values():
        if sha(image.get_data(rva, size)) != expected:
            raise ValueError('Original complete menu text consumer evidence differs')
    found = {}
    for block in image.DIRECTORY_ENTRY_BASERELOC:
        for entry in block.entries:
            if entry.type != 3:
                continue
            value = struct.unpack('<I', image.get_data(entry.rva, 4))[0]
            if BASE <= value < BASE + 32:
                address = entry.rva + image.OPTIONAL_HEADER.ImageBase
                if image.get_data(entry.rva - 1, 1) != b'\x68':
                    raise ValueError('Original menu text pointer is not the evidenced PUSH')
                found[address] = value - BASE
    if found != NATIVE:
        raise ValueError('Original menu text pointer identities/addends differ')
    return image


def validate(root=ROOT, manifest_path=None):
    _, original = load_target(root)
    authenticate(original)
    binding = json.loads((root / 'decomp/matching.json').read_text())['global_symbols'].get(SPAN)
    if not binding or binding['va'] != BASE or not inside(root, binding['evidence']).is_file():
        raise ValueError('Menu text correspondence/evidence differs')
    result = dict(initialized_bytes=32, opaque_zero_bytes=3, native_references=3, compiled=False,
                  function_match_certified=False, exact_executable_equality=False)
    if manifest_path is None:
        return result
    path = Path(manifest_path).resolve()
    if not path.is_relative_to((root / 'build/matching').resolve()):
        raise ValueError('Menu text check requires a production manifest')
    raw = path.read_bytes()
    manifest = json.loads(raw)
    functions = inventory(root)
    required = {f['source_path'] for f in functions if f['analysis_stage'] == 'reconstructed'}
    for name, (rva, size, _) in ROOTS.items():
        owners = [f for f in functions if f['rva'] == rva]
        if (len(owners) != 1 or owners[0]['source_path'] != SOURCE
                or owners[0]['code_ranges'] != [dict(rva=rva, byte_size=size)]):
            raise ValueError('Menu text requires complete authenticated consumer owners/regions')
    if (set(manifest['objects']) != required or manifest['inputs'] != input_hashes(root)
            or manifest['toolchain_lock'] != sha((root / 'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Menu text check requires all fresh complete owners and pinned inputs')
    for source, item in manifest['objects'].items():
        if item['exit_code'] or not item['sha256']:
            raise ValueError('Menu text check requires compiling complete owners')
        data = inside(root, item['object']).read_bytes()
        if sha(data) != item['sha256']:
            raise ValueError('Menu text object differs from manifest')
        coff = Coff(data)
        no_legacy(coff)
        if source == SOURCE:
            compiled_record(coff)
            refs = compiled_consumers(coff)
            result.update(compiled=True, source_references=len(refs), manifest_sha256=sha(raw), source_object_sha256=sha(data))
        elif (backing(coff, SPAN) or any(n == SPAN for s in coff.sections for _, n, _ in s['relocations'])):
            raise ValueError('Foreign menu text storage/reference owner')
    if not result['compiled']:
        raise ValueError('Missing complete menu text owner')
    return result


def verify_linked(original, linked, coff, symbols):
    authenticate(original)
    compiled_record(coff)
    refs = compiled_consumers(coff)
    for name, function in [(SPAN, False), (FRAME, True), (BACKGROUND, True)]:
        if symbols[name]['owner'] != 'menu.obj' or symbols[name]['function'] != function:
            raise ValueError('Menu text linked data/code ownership differs')
    if set(LEGACY) & symbols.keys():
        raise ValueError('Legacy menu text linked backing remains')
    image = pefile.PE(data=linked, fast_load=True)
    base = image.OPTIONAL_HEADER.ImageBase
    address = symbols[SPAN]['address']
    if writable(image, address - base) != render():
        raise ValueError('Linked writable menu text span differs')
    for ref in refs:
        pointer = symbols[ref['owner']]['address'] - base + ref['offset']
        actual = image.get_data(pointer, 4)
        if len(actual) != 4 or struct.unpack('<I', actual)[0] != address + ref['addend']:
            raise ValueError('Linked menu text field pointer differs')
    return dict(initialized_bytes=32, opaque_zero_bytes=3, actual_field_operands=3,
                linked_rva=address - base, original_va=hex(BASE),
                function_match_certified=False, exact_executable_equality=False)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest', type=Path)
    args = parser.parse_args()
    print(json.dumps(validate(manifest_path=args.manifest), indent=2))
