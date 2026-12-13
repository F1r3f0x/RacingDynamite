"""Authenticate complete original DirectInput GUID records, without code-match credit."""
import argparse
import json
from pathlib import Path
import struct

import pefile

from matching_build import ROOT, input_hashes
from matching_core import Coff, sha
from windows_tracking import inside, inventory, load_target

SOURCE = 'decomp/src/input.c'
EVIDENCE = 'docs/ghidra/windows_input_guid_storage.md'
BASE, SIZE = 0x479448, 17 * 16
# Semantic GUID fields, in authenticated address order. A36D02E5 has no
# established historical SDK name; do not substitute a guessed axis identity.
FIELDS = (
    ('_g_nativeCLSID_DirectInput', 0x25e609e0, 0xb259, 0x11cf),
    ('_g_nativeCLSID_DirectInputDevice', 0x25e609e1, 0xb259, 0x11cf),
    ('_g_nativeIID_IDirectInputA', 0x89521360, 0xaa8a, 0x11cf),
    ('_g_nativeIID_IDirectInputW', 0x89521361, 0xaa8a, 0x11cf),
    ('_g_nativeIID_IDirectInputDeviceA', 0x5944e680, 0xc92e, 0x11cf),
    ('_g_nativeIID_IDirectInputDeviceW', 0x5944e681, 0xc92e, 0x11cf),
    ('_g_nativeGUID_XAxis', 0xa36d02e0, 0xc9f3, 0x11cf),
    ('_g_nativeGUID_YAxis', 0xa36d02e1, 0xc9f3, 0x11cf),
    ('_g_nativeGUID_ZAxis', 0xa36d02e2, 0xc9f3, 0x11cf),
    ('_g_nativeGUID_RzAxis', 0xa36d02e3, 0xc9f3, 0x11cf),
    ('_g_nativeGUID_Slider', 0xa36d02e4, 0xc9f3, 0x11cf),
    ('_g_nativeInputGuidA36D02E5', 0xa36d02e5, 0xc9f3, 0x11cf),
    ('_g_nativeGUID_Button', 0xa36d02f0, 0xc9f3, 0x11cf),
    ('_g_nativeKeyGuid', 0x55728220, 0xd33c, 0x11cf),
    ('_g_nativeGUID_POV', 0xa36d02f2, 0xc9f3, 0x11cf),
    ('_g_nativeGUID_SysMouse', 0x6f1d2b60, 0xd5a0, 0x11cf),
    ('_g_nativeKeyboardDeviceGuid', 0x6f1d2b61, 0xd5a0, 0x11cf),
)
NAMES = {field[0] for field in FIELDS}
READONLY, FLAGS = 0x40000040, 0xe00000e0


def render():
    return b''.join(struct.pack('<IHH8B', *field[1:], 0xbf, 0xc7, 0x44,
                                0x45, 0x53, 0x54, 0, 0) for field in FIELDS)


def readonly(image, rva, size):
    section = image.get_section_by_rva(rva)
    data = image.get_data(rva, size)
    if (section is None or section.Characteristics & FLAGS != READONLY
            or rva < section.VirtualAddress
            or rva + size > section.VirtualAddress + min(section.SizeOfRawData, section.Misc_VirtualSize)
            or len(data) != size):
        raise ValueError('Input GUIDs require complete file-backed readonly non-code storage')
    image.parse_data_directories(directories=[5])
    if any(e.type and rva - 3 <= e.rva < rva + size
           for block in getattr(image, 'DIRECTORY_ENTRY_BASERELOC', []) for e in block.entries):
        raise ValueError('Input GUID span contains an overlapping base fixup')
    return data


def authenticate(original):
    image = pefile.PE(data=original, fast_load=True)
    if readonly(image, BASE - image.OPTIONAL_HEADER.ImageBase, SIZE) != render():
        raise ValueError('Original input GUID fields or relative layout differ')
    return image


def compiled_storage(coff):
    definitions = {}
    for name in NAMES:
        found = [s for s in coff.symbols.values() if s['name'] == name
                 and (s['section'] or s['value'])]
        if (len(found) != 1 or not 1 <= found[0]['section'] <= len(coff.sections)
                or found[0]['type'] != 0 or found[0]['storage'] != 2):
            raise ValueError('Missing/ambiguous public input GUID definition: ' + name)
        definitions[name] = found[0]
    first = definitions[FIELDS[0][0]]
    section = coff.sections[first['section'] - 1]
    if (section['flags'] & FLAGS != READONLY or section['flags'] & 0x1000
            or len(section['data']) != section['size'] or section['relocations']):
        raise ValueError('Input GUIDs require a complete ordinary readonly pointer-free contribution')
    start, end = first['value'], first['value'] + SIZE
    if start < 0 or end > section['size'] or section['data'][start:end] != render():
        raise ValueError('Input GUID initializer or complete span differs')
    for index, (name, *_) in enumerate(FIELDS):
        field = definitions[name]
        if field['section'] != first['section'] or field['value'] != start + index * 16:
            raise ValueError('Input GUID relative position differs: ' + name)
    for symbol in coff.symbols.values():
        if symbol['section'] != first['section'] or not start <= symbol['value'] < end:
            continue
        # The ordinary section symbol describes the contribution, not an alias.
        if symbol['name'] in NAMES or (symbol['storage'] == 3 and symbol['aux']
                                      and symbol['value'] == 0 and symbol['name'] == '.rdata'):
            continue
        raise ValueError('Foreign storage label inside input GUID span')
    return first, section


def validate(root=ROOT, manifest_path=None):
    _, original = load_target(root)
    authenticate(original)
    config = json.loads((root / 'decomp/matching.json').read_text())['global_symbols']
    for index, (name, *_) in enumerate(FIELDS):
        item = config.get(name, {})
        if item.get('va') != BASE + index * 16 or not inside(root, item.get('evidence', '')).is_file():
            raise ValueError('Input GUID correspondence/evidence differs: ' + name)
    result = dict(source=SOURCE, records=17, initialized_bytes=SIZE, recovered_records=15,
                  additional_original_bytes=240, original_va=hex(BASE), compiled=False,
                  function_match_certified=False, exact_executable_equality=False)
    if manifest_path is None:
        return result
    path = Path(manifest_path).resolve()
    if not path.is_relative_to((root / 'build/matching').resolve()):
        raise ValueError('Input GUID check requires a production manifest')
    raw = path.read_bytes()
    manifest = json.loads(raw)
    required = {f['source_path'] for f in inventory(root) if f['analysis_stage'] == 'reconstructed'}
    if (set(manifest['objects']) != required or manifest['inputs'] != input_hashes(root)
            or manifest['toolchain_lock'] != sha((root / 'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Input GUID check requires all fresh complete owners and pinned inputs')
    for source, item in manifest['objects'].items():
        if item['exit_code'] or not item['sha256']:
            raise ValueError('Input GUID check requires compiling complete owners')
        data = inside(root, item['object']).read_bytes()
        if sha(data) != item['sha256']:
            raise ValueError('Input GUID source object differs from manifest')
        coff = Coff(data)
        if source == SOURCE:
            compiled_storage(coff)
            result.update(compiled=True, source_object_sha256=sha(data), manifest_sha256=sha(raw))
        elif any(s['name'] in NAMES and (s['section'] or s['value']) for s in coff.symbols.values()):
            raise ValueError('Foreign owner defines an input GUID')
    if not result['compiled']:
        raise ValueError('Missing complete input GUID owner')
    return result


def verify_linked(original, linked, coff, symbols):
    authenticate(original)
    first, section = compiled_storage(coff)
    image = pefile.PE(data=linked, fast_load=True)
    bases = set()
    for index, (name, *_) in enumerate(FIELDS):
        placed = symbols.get(name, {})
        if placed.get('function') is not False or placed.get('owner') != 'input.obj':
            raise ValueError('Input GUID linked identity/ownership differs: ' + name)
        bases.add(placed['address'] - first['value'] - index * 16)
    if len(bases) != 1:
        raise ValueError('Input GUID linked relative placement differs')
    [base] = bases
    rva = base - image.OPTIONAL_HEADER.ImageBase
    # Compare the entire *source* contribution, including the pre-existing tail.
    # Only the 272-byte GUID span is authenticated as contiguous original data.
    if readonly(image, rva, section['size']) != section['data']:
        raise ValueError('Complete linked input readonly contribution differs')
    return dict(records=17, initialized_bytes=SIZE, additional_original_bytes=240,
                original_va=hex(BASE), linked_rva=rva + first['value'],
                source_readonly_contribution_bytes=section['size'], owner='input.obj',
                full_original_contribution_layout_certified=False, exact_executable_equality=False)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest', type=Path)
    args = parser.parse_args()
    print(json.dumps(validate(manifest_path=args.manifest), indent=2))
