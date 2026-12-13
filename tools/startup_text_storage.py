"""Authenticate the shared writable startup/font text and every field operand."""
import argparse
from collections import Counter
import json
from pathlib import Path
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
import pefile

from matching_build import ROOT, input_hashes
from matching_core import Coff, sha
from windows_tracking import inside, inventory, load_target

BASE, SIZE = 0x498820, 444
SPAN = '_g_gameStartupText'
SOURCE = 'decomp/src/resources.c'
PLATFORM = 'decomp/src/platform.c'
LEGACY = ('_g_systemFontText',
          '??_C@_0CB@COGO@Ignition?5version?5?$CF?42f?5initiated?6@',
          '??_C@_0BL@JGON@Cannot?5set?5graphics?5mode?4?6?$AA@')
ROOTS = {
    '_Game_InitResources': (PLATFORM, 0x17ea0, 655, '6c13b716b211dc0cbbccf308ac2028daf82012e7edd6b47223654eab7cb04b52'),
    '_Game_InitFonts': (SOURCE, 0x18130, 405, '8b27c1333b4f0805ad58002f32ad42770199f1073fbf52b41e03df6e33661340')}
NATIVE = {0x417f2f: 36, 0x417f83: 36, 0x418018: 0, 0x418136: 428,
          0x41814c: 392, 0x418163: 376, 0x418179: 340, 0x418194: 332,
          0x4181b8: 300, 0x4181d1: 272, 0x4181e5: 244, 0x4181f9: 216,
          0x41820d: 188, 0x418221: 160, 0x418235: 132, 0x418249: 116,
          0x418264: 100, 0x418298: 64}
FIELDS = Counter({('_Game_InitResources', 0): 1, ('_Game_InitResources', 36): 2})
FIELDS.update({('_Game_InitFonts', value): 1 for value in NATIVE.values() if value >= 64})
WRITABLE, FLAGS = 0xc0000040, 0xe00000e0


def render():
    fields = [
        (36, 'Ignition version %.2f initiated\n'), (28, 'Cannot set graphics mode.\n'),
        (36, 'Could not get a font handle (%d).\n'), (16, 'fonts\\small.lft'),
        (16, 'fonts\\mini.lft'), (28, 'baltazar\\data\\bluegrey.lft'),
        (28, 'baltazar\\data\\red_grey.lft'), (28, 'baltazar\\data\\bluelite.lft'),
        (28, 'baltazar\\data\\bluedark.lft'), (28, 'baltazar\\data\\red_lite.lft'),
        (28, 'baltazar\\data\\red_dark.lft'), (32, 'Error while loading SYS.COL\n'),
        (8, 'SYS.COL'), (36, 'Error while loading N_SYSG_2.PIC\n'),
        (16, 'n_Sysg_2.pic'), (36, 'Error while loading N_SYSGFX.PIC\n'), (16, 'n_Sysgfx.pic')]
    result = b''
    for width, text in fields:
        value = text.encode('ascii') + b'\0'
        if len(value) > width:
            raise ValueError('Startup text exceeds its authenticated static field')
        result += value + bytes(width - len(value))
    if len(result) != SIZE:
        raise ValueError('Startup text field widths differ')
    return result


def backing(coff, name):
    return [s for s in coff.symbols.values() if s['name'] == name and (s['section'] or s['value'])]


def no_legacy(coff):
    if (any(backing(coff, name) for name in LEGACY)
            or any(name in LEGACY for s in coff.sections for _, name, _ in s['relocations'])):
        raise ValueError('Legacy startup/font text backing or reference remains')


def compiled_record(coff):
    no_legacy(coff)
    rows = backing(coff, SPAN)
    if len(rows) != 1 or rows[0]['section'] <= 0 or rows[0]['storage'] != 2 or rows[0]['type']:
        raise ValueError('Startup text requires one ordinary public definition')
    symbol = rows[0]
    section = coff.sections[symbol['section'] - 1]
    if (symbol['value'] != 0 or section['flags'] & FLAGS != WRITABLE
            or section['flags'] & 0x1000 or section['size'] != SIZE
            or section['data'] != render() or section['relocations']):
        raise ValueError('Startup text complete bytes/zero cells/writable contribution differs')
    for other in coff.symbols.values():
        if other['section'] != symbol['section'] or other['name'] == SPAN:
            continue
        aux = other.get('aux', b'')
        metadata = (other['name'] == '.data' and other['storage'] == 3 and not other['type']
                    and other['value'] == 0 and len(aux) == 18
                    and struct.unpack_from('<IH', aux) == (SIZE, 0))
        if not metadata:
            raise ValueError('Foreign storage/alias inside startup text contribution')
    return symbol, section


def debug_reference(coff, index, refs):
    """Qualify VC4.2's S_GDATA32_16t declaration, never a runtime consumer."""
    section = coff.sections[index]
    metadata = [s for s in coff.symbols.values() if s['section'] == index + 1]
    if (section['flags'] != 0x42100048 or len(metadata) != 1
            or any(metadata[0].get(k) != v for k, v in
                   dict(name='.debug$S', storage=3, type=0, value=0).items())):
        return False
    data = section['data']
    if len(data) != section['size'] or data[:4] != b'\x01\0\0\0':
        return False
    position, found = 4, []
    name = SPAN.removeprefix('_').encode('ascii')
    while position + 4 <= len(data):
        size, kind = struct.unpack_from('<HH', data, position)
        end = position + size + 2
        if size < 2 or end > len(data):
            return False
        if (kind == 0x202 and size == 11 + len(name)
                and data[position + 4:position + 10] == bytes(6)
                and data[position + 12:end] == bytes([len(name)]) + name):
            found.extend([(position + 4, SPAN, 11), (position + 8, SPAN, 10)])
        position = end
    return position == len(data) and len(found) == 2 and sorted(refs) == sorted(found)


def compiled_consumers(coffs):
    result = []
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    md.detail = True
    for name, (source, _, _, _) in ROOTS.items():
        if source not in coffs:
            raise ValueError('Missing complete startup text consumer')
        code, refs = coffs[source].function(name)
        decoded = list(md.disasm(code, 0))
        if sum(i.size for i in decoded) != len(code):
            raise ValueError('Incomplete startup text consumer decode')
        slots = {i.address + i.imm_offset for i in decoded if i.mnemonic == 'push' and i.imm_size == 4}
        for offset, target, kind in refs:
            if target != SPAN:
                continue
            if kind != 6 or offset not in slots:
                raise ValueError('Startup text reference must be an exact PUSH field pointer')
            result.append(dict(source=source, owner=name, offset=offset,
                               addend=struct.unpack_from('<I', code, offset)[0]))
    if Counter((r['owner'], r['addend']) for r in result) != FIELDS:
        raise ValueError('Startup text field identities/counts differ')
    expected = {(r['source'], r['owner'], r['offset']) for r in result}
    observed = set()
    for source, coff in coffs.items():
        no_legacy(coff)
        if source != SOURCE and backing(coff, SPAN):
            raise ValueError('Foreign startup text backing')
        for index, sec in enumerate(coff.sections):
            refs = [(o, n, k) for o, n, k in sec['relocations'] if n == SPAN]
            if not refs:
                continue
            if source in (SOURCE, PLATFORM) and debug_reference(coff, index, refs):
                continue
            owners = [s['name'] for s in coff.symbols.values()
                      if s['section'] == index + 1 and s['storage'] == 2 and s['type'] & 0x20]
            if not sec['flags'] & 0x20 or len(owners) != 1:
                raise ValueError('Ambiguous/foreign startup text reference')
            observed.update((source, owners[0], o) for o, _, _ in refs)
    if observed != expected:
        raise ValueError('Foreign startup text code consumer')
    return result


def writable(image, rva):
    section = image.get_section_by_rva(rva)
    data = image.get_data(rva, SIZE)
    if (section is None or section.Characteristics & FLAGS != WRITABLE or len(data) != SIZE
            or rva + SIZE > section.VirtualAddress + min(section.SizeOfRawData, section.Misc_VirtualSize)):
        raise ValueError('Startup text requires file-backed writable non-code storage')
    image.parse_data_directories(directories=[5])
    if any(e.type and rva - 3 <= e.rva < rva + SIZE for b in getattr(image, 'DIRECTORY_ENTRY_BASERELOC', []) for e in b.entries):
        raise ValueError('Startup text contains an unexpected pointer fixup')
    return data


def authenticate(original):
    if sha(original) != '7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782':
        raise ValueError('Startup text original identity differs')
    image = pefile.PE(data=original)
    if writable(image, BASE - image.OPTIONAL_HEADER.ImageBase) != render():
        raise ValueError('Original startup/font text bytes or zero cells differ')
    for _, rva, size, expected in ROOTS.values():
        if sha(image.get_data(rva, size)) != expected:
            raise ValueError('Original complete startup text consumer differs')
    found = {}
    for block in image.DIRECTORY_ENTRY_BASERELOC:
        for entry in block.entries:
            if entry.type != 3:
                continue
            value = struct.unpack('<I', image.get_data(entry.rva, 4))[0]
            if BASE <= value < BASE + SIZE:
                if image.get_data(entry.rva - 1, 1) != b'\x68':
                    raise ValueError('Original startup text reference is not an evidenced PUSH')
                found[entry.rva + image.OPTIONAL_HEADER.ImageBase] = value - BASE
    if found != NATIVE:
        raise ValueError('Original startup text incoming field operands differ')
    return image


def validate(root=ROOT, manifest_path=None):
    _, original = load_target(root)
    authenticate(original)
    binding = json.loads((root / 'decomp/matching.json').read_text())['global_symbols'].get(SPAN)
    if not binding or binding['va'] != BASE or not inside(root, binding['evidence']).is_file():
        raise ValueError('Startup text correspondence/evidence differs')
    result = dict(initialized_bytes=SIZE, startup_prefix_bytes=64, font_text_bytes=380,
                  native_references=18, compiled=False, function_match_certified=False,
                  exact_executable_equality=False)
    if manifest_path is None:
        return result
    path = Path(manifest_path).resolve()
    if not path.is_relative_to((root / 'build/matching').resolve()):
        raise ValueError('Startup text requires a production manifest')
    raw = path.read_bytes()
    manifest = json.loads(raw)
    functions = inventory(root)
    required = {f['source_path'] for f in functions if f['analysis_stage'] == 'reconstructed'}
    for source, rva, size, _ in ROOTS.values():
        rows = [f for f in functions if f['rva'] == rva]
        if (len(rows) != 1 or rows[0]['source_path'] != source
                or rows[0]['code_ranges'] != [dict(rva=rva, byte_size=size)]):
            raise ValueError('Startup text requires authenticated complete consumer owners/regions')
    if (set(manifest['objects']) != required or manifest['inputs'] != input_hashes(root)
            or manifest['toolchain_lock'] != sha((root / 'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Startup text requires all fresh complete owners and pinned inputs')
    coffs, hashes = {}, {}
    for source, item in manifest['objects'].items():
        if item['exit_code'] or not item['sha256']:
            raise ValueError('Startup text requires compiling every complete owner')
        data = inside(root, item['object']).read_bytes()
        if sha(data) != item['sha256']:
            raise ValueError('Startup text object differs from its manifest')
        coffs[source] = Coff(data)
        hashes[source] = sha(data)
    compiled_record(coffs[SOURCE])
    refs = compiled_consumers(coffs)
    result.update(compiled=True, source_references=len(refs), manifest_sha256=sha(raw),
                  source_object_sha256={s: hashes[s] for s in (SOURCE, PLATFORM)})
    return result


def verify_linked(original, linked, coffs, symbols):
    authenticate(original)
    compiled_record(coffs[SOURCE])
    refs = compiled_consumers(coffs)
    for name, source, function in [(SPAN, SOURCE, False), *[(n, v[0], True) for n, v in ROOTS.items()]]:
        if symbols[name]['owner'] != Path(source).with_suffix('.obj').name or symbols[name]['function'] != function:
            raise ValueError('Startup text linked source ownership differs')
    if set(LEGACY) & symbols.keys():
        raise ValueError('Legacy startup text linked backing remains')
    image = pefile.PE(data=linked, fast_load=True)
    base = image.OPTIONAL_HEADER.ImageBase
    address = symbols[SPAN]['address']
    if writable(image, address - base) != render():
        raise ValueError('Linked writable startup text span differs')
    for ref in refs:
        pointer = symbols[ref['owner']]['address'] - base + ref['offset']
        value = image.get_data(pointer, 4)
        if len(value) != 4 or struct.unpack('<I', value)[0] != address + ref['addend']:
            raise ValueError('Linked startup text actual field pointer differs')
    return dict(initialized_bytes=SIZE, actual_field_operands=18, relative_layout_recovered=True,
                linked_rva=address - base, original_va=hex(BASE),
                exact_original_placement=address == BASE, function_match_certified=False,
                exact_executable_equality=False)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest', type=Path)
    args = parser.parse_args()
    print(json.dumps(validate(manifest_path=args.manifest), indent=2))
