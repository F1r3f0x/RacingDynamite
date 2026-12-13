"""Semantic, non-code reconstruction of the authenticated PE32 import section."""
import argparse
import copy
import hashlib
import json
from pathlib import Path
import re
import struct
import pefile
from windows_tracking import ROOT, load_target


def derive(data):
    pe = pefile.PE(data=data)
    if pe.FILE_HEADER.Machine != 0x14c or pe.OPTIONAL_HEADER.Magic != 0x10b:
        raise ValueError('Import recipe requires i386 PE32')
    directories = pe.OPTIONAL_HEADER.DATA_DIRECTORY
    if not getattr(pe, 'DIRECTORY_ENTRY_IMPORT', None):
        raise ValueError('No import descriptors')
    section = pe.get_section_by_rva(directories[1].VirtualAddress)
    if section is None:
        raise ValueError('Import directory is outside sections')
    recipe = dict(schema_version=1, target_sha256=hashlib.sha256(data).hexdigest(),
        image_base=pe.OPTIONAL_HEADER.ImageBase,
        import_directory=dict(rva=directories[1].VirtualAddress, size=directories[1].Size),
        iat_directory=dict(rva=directories[12].VirtualAddress, size=directories[12].Size),
        section=dict(name=section.Name.rstrip(b'\0').decode('ascii'),
            rva=section.VirtualAddress, virtual_size=section.Misc_VirtualSize,
            raw_offset=section.PointerToRawData, raw_size=section.SizeOfRawData,
            characteristics=section.Characteristics,
            sha256=hashlib.sha256(section.get_data()).hexdigest()), descriptors=[])
    for descriptor in pe.DIRECTORY_ENTRY_IMPORT:
        fields = descriptor.struct
        if not fields.OriginalFirstThunk:
            raise ValueError('Separate original lookup table required')
        item = dict(rva=pe.get_rva_from_offset(fields.get_file_offset()),
            lookup_rva=fields.OriginalFirstThunk, timestamp=fields.TimeDateStamp,
            forwarder_chain=fields.ForwarderChain, name_rva=fields.Name,
            iat_rva=fields.FirstThunk, dll=descriptor.dll.decode('ascii'), imports=[])
        for index, imported in enumerate(descriptor.imports):
            if imported.bound is not None:
                raise ValueError('Bound import addresses require a separate recipe')
            value = (0x80000000 | imported.ordinal if imported.name is None
                     else imported.hint_name_table_rva)
            lookup = fields.OriginalFirstThunk + index * 4
            iat = fields.FirstThunk + index * 4
            if pe.get_dword_at_rva(lookup) != value or pe.get_dword_at_rva(iat) != value:
                raise ValueError('Lookup/IAT cell differs from semantic import')
            item['imports'].append(dict(name=imported.name.decode('ascii') if imported.name else None,
                ordinal=imported.ordinal, hint=imported.hint,
                name_rva=imported.hint_name_table_rva if imported.name else None,
                lookup_rva=lookup, iat_rva=iat))
        recipe['descriptors'].append(item)
    return recipe


def render(recipe):
    section = recipe['section']
    if section['name'] != '.idata' or section['characteristics'] & 0x20000000:
        raise ValueError('Only a non-executable .idata section may be rendered')
    size = section['raw_size']
    if not 0 < size <= 1024 * 1024:
        raise ValueError('Invalid import section size')
    output = bytearray(size)
    occupied = set()
    def put(rva, payload):
        offset = rva - section['rva']
        if offset < 0 or offset + len(payload) > size:
            raise ValueError('Import metadata leaves its file-backed section')
        for index, value in enumerate(payload, offset):
            if index in occupied and output[index] != value:
                raise ValueError('Conflicting import metadata spans')
            output[index] = value
            occupied.add(index)
    def string(value):
        if '\0' in value:
            raise ValueError('Embedded NUL in import name')
        return value.encode('ascii') + b'\0'
    descriptors = recipe['descriptors']
    directory = recipe['import_directory']
    if directory['size'] != (len(descriptors) + 1) * 20:
        raise ValueError('Import directory extent does not cover all descriptors')
    for index, descriptor in enumerate(descriptors):
        if descriptor['rva'] != directory['rva'] + index * 20:
            raise ValueError('Nonconsecutive import descriptors')
        put(descriptor['rva'], struct.pack('<IIIII', descriptor['lookup_rva'],
            descriptor['timestamp'], descriptor['forwarder_chain'],
            descriptor['name_rva'], descriptor['iat_rva']))
        put(descriptor['name_rva'], string(descriptor['dll']))
        for index, imported in enumerate(descriptor['imports']):
            if (imported['lookup_rva'] != descriptor['lookup_rva'] + index * 4 or
                    imported['iat_rva'] != descriptor['iat_rva'] + index * 4):
                raise ValueError('Nonconsecutive import cells')
            if imported['name'] is None:
                ordinal = imported['ordinal']
                if not isinstance(ordinal, int) or not 0 <= ordinal <= 0xffff:
                    raise ValueError('Invalid import ordinal')
                value = 0x80000000 | ordinal
            else:
                value = imported['name_rva']
                put(value, struct.pack('<H', imported['hint']) + string(imported['name']))
            packed = struct.pack('<I', value)
            put(imported['lookup_rva'], packed)
            put(imported['iat_rva'], packed)
        count = len(descriptor['imports'])
        put(descriptor['lookup_rva'] + count * 4, b'\0' * 4)
        put(descriptor['iat_rva'] + count * 4, b'\0' * 4)
    put(directory['rva'] + len(descriptors) * 20, b'\0' * 20)
    return bytes(output)


def check_bindings(recipe, definitions):
    names = {}
    for descriptor in recipe['descriptors']:
        for imported in descriptor['imports']:
            if imported['name'] is not None:
                names.setdefault(imported['name'], []).append(
                    recipe['image_base'] + imported['iat_rva'])
    count = 0
    for symbol, definition in definitions.items():
        if not symbol.startswith('__imp__'):
            continue
        match = re.fullmatch(r'__imp__([A-Za-z_]\w*)@(\d+)', symbol)
        if match is None:
            raise ValueError('Unsupported import decoration: ' + symbol)
        candidates = names.get(match[1], [])
        if len(candidates) != 1:
            raise ValueError('Missing or ambiguous named import: ' + symbol)
        if definition['va'] != candidates[0]:
            raise ValueError('Import correspondence is not its IAT slot: ' + symbol)
        count += 1
    return count


def verify_linked_layout(data, original):
    """Render the authenticated metadata at the section RVA selected by LINK."""
    actual = derive(data)
    section = actual['section']
    if any(section[key] != original['section'][key] for key in
           ('name', 'virtual_size', 'raw_size', 'characteristics')):
        raise ValueError('Linked import section extent or characteristics differ')
    delta = section['rva'] - original['section']['rva']
    expected = copy.deepcopy(original)
    expected['section']['rva'] += delta
    for key in ('import_directory', 'iat_directory'):
        expected[key]['rva'] += delta
        if actual[key] != expected[key]:
            raise ValueError('Linked import directory placement differs: ' + key)
    for descriptor in expected['descriptors']:
        for key in ('rva', 'lookup_rva', 'iat_rva', 'name_rva'):
            descriptor[key] += delta
        for item in descriptor['imports']:
            item['lookup_rva'] += delta
            item['iat_rva'] += delta
            if item['name_rva'] is not None:
                item['name_rva'] += delta
    start = section['raw_offset']
    if data[start:start + section['raw_size']] != render(expected):
        raise ValueError('Complete linked import section differs from authenticated layout')
    return dict(original_section_relative_slots_verified=True,
                section_bytes_verified=section['raw_size'], section_rva_delta=delta,
                original_iat_placement_verified=(delta == 0 and actual['image_base'] == original['image_base']))


def validate(root=ROOT):
    _, data = load_target(root)
    recipe = json.loads((root / 'decomp/imports.json').read_text())
    if recipe != derive(data):
        raise ValueError('Import recipe differs from authenticated target metadata')
    rebuilt = render(recipe)
    section = recipe['section']
    original = data[section['raw_offset']:section['raw_offset'] + section['raw_size']]
    if rebuilt != original:
        raise ValueError('Semantic .idata reconstruction differs')
    config = json.loads((root / 'decomp/matching.json').read_text())
    checked = check_bindings(recipe, config['global_symbols'])
    return dict(descriptors=len(recipe['descriptors']),
        imports=sum(len(d['imports']) for d in recipe['descriptors']),
        section_bytes=len(rebuilt), section_sha256=hashlib.sha256(rebuilt).hexdigest(),
        checked_iat_correspondences=checked)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--write', action='store_true', help='Regenerate semantic recipe from authenticated input')
    args = parser.parse_args()
    if args.write:
        _, data = load_target()
        (ROOT / 'decomp/imports.json').write_text(json.dumps(derive(data), indent=2) + '\n')
    print(json.dumps(validate(), sort_keys=True))


if __name__ == '__main__':
    main()
