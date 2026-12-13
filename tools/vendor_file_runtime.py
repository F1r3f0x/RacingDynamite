"""Whole file enumeration/pushback members with existing authenticated bindings."""
import json
import struct

import pefile

from linked_code import placement
from matching_core import Coff, compare_function, sha
from windows_tracking import inside, inventory, load_target
from windows_imports import derive, verify_linked_layout
from windows_debug import FPO, debug_overlay

IMPORTS = {
    '__imp__GetLastError@0': 'GetLastError', '__imp__FindFirstFileA@8': 'FindFirstFileA',
    '__imp__FindNextFileA@8': 'FindNextFileA', '__imp__FindClose@4': 'FindClose',
    '__imp__FileTimeToSystemTime@8': 'FileTimeToSystemTime',
    '__imp__FileTimeToLocalFileTime@8': 'FileTimeToLocalFileTime'}
FUNCTION_BINDINGS = {
    '___loctotime_t': ('__loctotime_t', 0x6f9f0, 227, 'docs/ghidra/windows_manual_crt_retirement.md', 'crt_calendar.obj', 'LIBC:dtoxtime.obj'),
    '__getbuf': ('_getbuf', 0x70e40, 75, 'docs/ghidra/windows_manual_crt_retirement.md', 'crt_stdio.obj', 'LIBC:_getbuf.obj')}
FUNCTION_ABIS = {'___loctotime_t': 'cdecl', '__getbuf': 'void __cdecl (FILE *)'}
PROFILES = {
    'file_search': dict(source='docs/library/crt_file_search.json', file='findfile.c',
        functions={'__findfirst': ('_findfirst', 0x6a1b0, 321), '__findnext': ('_findnext', 0x6a300, 309),
                   '__findclose': ('_findclose', 0x6a440, 34), '___timet_from_ft': ('__timet_from_ft', 0x6a470, 137)},
        bindings=['_errno', '___loctotime_t', *IMPORTS], group=(0x6a1b0, 841, 40),
        owner='crt_file_search.obj', vendor_owner='LIBC:findfile.obj'),
    'pushback': dict(source='docs/library/crt_pushback.json', file='ungetc.c',
        functions={'_ungetc': ('ungetc', 0x734a0, 136)}, bindings=['__getbuf'],
        group=(0x734a0, 136, 0), owner='crt_pushback.obj', vendor_owner='LIBC:ungetc.obj')}


def validate_object(raw, recipe):
    profile = PROFILES.get(recipe['runtime_profile'])
    if profile is None:
        raise ValueError('Unknown complete file runtime profile')
    functions = recipe['functions']
    declared = {f.get('coff_symbol'): (f.get('symbol'), f.get('rva'), f.get('byte_size')) for f in functions}
    if (len(functions) != len(profile['functions']) or declared != profile['functions'] or
            recipe['source_file'] != profile['file'] or recipe['bindings'] != profile['bindings'] or recipe['data']):
        raise ValueError('File runtime requires its complete functions, exact bindings and no data')
    coff = Coff(raw)
    actual = {s['name']: s for s in coff.symbols.values() if s['section'] > 0 and s['type'] & 32}
    if (set(actual) != set(profile['functions']) or len(coff.sections) != 2*len(actual) or
            [s['aux'].rstrip(b'\0').decode('ascii') for s in coff.symbols.values() if s['storage'] == 103] != [profile['file']]):
        raise ValueError('Unexpected complete file runtime member')
    undefined = [s for s in coff.symbols.values() if s['section'] == 0]
    if ({s['name'] for s in undefined} != set(profile['bindings']) or len(undefined) != len(profile['bindings']) or
            any(s['storage'] != 2 or s['value'] or s['aux'] or
                s['type'] != (0 if s['name'] == '_errno' else 32) for s in undefined)):
        raise ValueError('File runtime has missing, ambiguous or foreign external symbols')
    for i, (name, (_, _, size)) in enumerate(profile['functions'].items()):
        s = actual[name]
        code, frame = coff.sections[2*i:2*i+2]
        if (s['value'] or s['storage'] != 2 or s['section'] != 2*i+1 or s['type'] != 32 or
                code['flags'] != 0x60501020 or len(coff.function(name)[0]) != size or
                frame['flags'] != 0x42101048 or frame['size'] != 16 or frame['relocations'] != [(0, name, 7)]):
            raise ValueError('File runtime whole code or FPO contribution differs')
    return profile


def binding_addresses(root, recipe):
    """Use authenticated inventory/global/import identities, never inferred operands."""
    profile = PROFILES[recipe['runtime_profile']]
    if recipe['bindings'] != profile['bindings']:
        raise ValueError('Unsupported file runtime correspondence list')
    _, raw = load_target(root)
    image = pefile.PE(data=raw)
    definitions = json.loads((root/'decomp/matching.json').read_text())['global_symbols']
    imports = json.loads((root/'decomp/imports.json').read_text())
    if imports != derive(raw):
        raise ValueError('File runtime import identities differ from authenticated PE')
    rows = inventory(root)
    addresses, proofs = {}, []
    for name in profile['bindings']:
        if name in FUNCTION_BINDINGS:
            logical, rva, size, source, _, _ = FUNCTION_BINDINGS[name]
            found = [f for f in rows if f['symbol_name'] == logical]
            if len(found) != 1:
                raise ValueError('Missing or ambiguous file runtime callee identity')
            f = found[0]
            if (f['classification'] != 'crt' or f['analysis_stage'] != 'analyzed' or
                    f['source_path'] is not None or f.get('runtime_provider') != source or f['rva'] != rva or f['abi'] != FUNCTION_ABIS[name] or
                    f['code_ranges'] != [dict(rva=rva, byte_size=size)] or
                    not inside(root, f['evidence_path']).is_file() or
                    sha(image.get_data(rva,size)) != f['routine_sha256']):
                raise ValueError('File runtime callee ownership, original region or evidence differs')
            addresses[name] = image.OPTIONAL_HEADER.ImageBase+rva
            proofs.append(dict(symbol=name, kind='function', rva=rva, byte_size=size,
                inventory_symbol=logical, source=source, abi=f['abi'], evidence=f['evidence_path'],
                original_sha256=f['routine_sha256'], linked_callee_code_equality_certified=False))
            continue
        definition = definitions.get(name)
        if not definition or not inside(root, definition['evidence']).is_file():
            raise ValueError('Missing authenticated file runtime global/import correspondence')
        address = definition['va']
        if name == '_errno':
            section = image.get_section_by_rva(address-image.OPTIONAL_HEADER.ImageBase)
            if (address != 0x4bb0b0 or section is None or section.Name.rstrip(b'\0') != b'.data' or
                    section.Characteristics != 0xc0000040 or image.get_data(address-0x400000,4) != bytes(4)):
                raise ValueError('Original errno must be its four-byte writable zero initializer')
            proofs.append(dict(symbol=name, kind='global', va=address, bytes=4, initializer=0,
                               evidence=definition['evidence']))
        else:
            api = IMPORTS[name]
            slots = [(d,i) for d in imports['descriptors'] for i in d['imports']
                     if d['dll'] == 'KERNEL32.dll' and i['name'] == api and i['ordinal'] is None]
            if len(slots) != 1 or address != imports['image_base']+slots[0][1]['iat_rva']:
                raise ValueError('File runtime import is not its authenticated named IAT slot')
            proofs.append(dict(symbol=name, kind='iat', dll='KERNEL32.dll', name=api,
                               va=address, evidence=definition['evidence']))
        addresses[name] = address
    return addresses, proofs


def local_symbols(coff, name, base, addresses):
    result = dict(addresses)
    for label, address in coff.code_labels(name, base).items():
        if label in result and result[label] != address:
            raise ValueError('Conflicting complete file runtime code label')
        result[label] = address
    return result


def writable_zero(image, record, expected_owner):
    rva = record['address']-image.OPTIONAL_HEADER.ImageBase
    section = image.get_section_by_rva(rva)
    if (record['owner'] != expected_owner or record['function'] or section is None or
            section.Name.rstrip(b'\0') != b'.data' or section.Characteristics != 0xc0000040 or
            record['segment'] != image.sections.index(section)+1 or
            record['offset'] != rva-section.VirtualAddress or rva+4 > section.VirtualAddress+section.Misc_VirtualSize):
        raise ValueError('Linked errno owner, writable section or extent differs')
    offset = rva-section.VirtualAddress
    stored = min(4,max(0,section.SizeOfRawData-offset))
    actual = image.get_data(rva,stored) if stored else b''
    if len(actual) != stored or actual+bytes(4-stored) != bytes(4):
        raise ValueError('Linked errno initializer differs')


def verify_linked(root, original, linked, records, *, vendor=False):
    from vendor_objects import read_recipe
    image, native = pefile.PE(data=linked), pefile.PE(data=original)
    base, original_base = image.OPTIONAL_HEADER.ImageBase, native.OPTIONAL_HEADER.ImageBase
    import_recipe = json.loads((root/'decomp/imports.json').read_text())
    import_layout = verify_linked_layout(linked, import_recipe)
    original_frames = {r[0]: r[1:] for r in FPO.iter_unpack(debug_overlay(original)[2])}
    linked_frames = list(FPO.iter_unpack(debug_overlay(linked)[2]))
    result = {}
    for kind, profile in PROFILES.items():
        _, raw, _, original_addresses = read_recipe(root, profile['source'])
        coff = Coff(raw)
        required = set(profile['functions']) | set(profile['bindings'])
        if not required <= records.keys():
            raise ValueError('Missing linked file runtime function/global/import identities')
        addresses = {name: records[name]['address'] for name in required}
        owner = profile['vendor_owner'] if vendor else profile['owner']
        for name in profile['bindings']:
            record = records[name]
            if name in FUNCTION_BINDINGS:
                _, _, size, _, checkpoint_owner, vendor_owner = FUNCTION_BINDINGS[name]
                expected = vendor_owner if vendor else checkpoint_owner
                if record['owner'] != expected:
                    raise ValueError('Linked file runtime callee owner differs')
                placement(image,name,record,size,expected)  # Identity/extent, not a transitive code-equality claim.
            elif name == '_errno':
                writable_zero(image,record,'LIBC:crt0dat.obj' if vendor else 'crt_stdio.obj')
            elif (record['function'] or record['address'] != original_addresses[name]+import_layout['section_rva_delta']):
                raise ValueError('Linked file runtime IAT slot differs from authenticated import identity')
        group_rva, group_size, padding = profile['group']
        first = next(iter(profile['functions']))
        start = records[first]['address']
        comparisons = {}
        expected_group = bytearray(native.get_data(group_rva,group_size))
        expected_highlow, original_highlow = set(), set()
        for index,(name,(_,rva,size)) in enumerate(profile['functions'].items()):
            record = records[name]
            if record['owner'] != owner or record['address'] != start+rva-group_rva:
                raise ValueError('File runtime function owner or original relative layout differs')
            actual = placement(image,name,record,size,owner)
            body, refs = coff.function(name)
            orig = local_symbols(coff,name,original_base+rva,original_addresses)
            mapped = local_symbols(coff,name,record['address'],addresses)
            a = compare_function(native.get_data(rva,size),body,original_base+rva,refs,orig)
            b = compare_function(actual,body,record['address'],refs,mapped)
            if a['state'] != 'relocation_match' or b['state'] != 'relocation_match':
                raise ValueError('Complete original/linked file runtime bytes or references differ')
            addend,*frame = FPO.unpack(coff.sections[2*index+1]['data'])
            if (addend or original_frames.get(rva) != tuple(frame) or
                    linked_frames.count((record['address']-base,*frame)) != 1):
                raise ValueError('File runtime original FPO range/arguments/frame differ')
            for site,target,reloc in refs:
                addend = struct.unpack_from('<I',body,site)[0]
                value = mapped[target]+addend-(record['address']+site+4 if reloc==20 else 0)
                struct.pack_into('<I',expected_group,rva-group_rva+site,value&0xffffffff)
                if reloc==6:
                    expected_highlow.add(record['address']-base+site)
                    original_highlow.add(rva+site)
                elif reloc!=20:raise ValueError('Unsupported file runtime code relocation')
            comparisons[name] = dict(original=a,linked_object=b)
        if image.get_data(start-base,group_size) != expected_group:
            raise ValueError('Whole file runtime group or inter-function padding differs')
        for pe,first,sites in ((image,start-base,expected_highlow),(native,group_rva,original_highlow)):
            entries = [e for block in pe.DIRECTORY_ENTRY_BASERELOC for e in block.entries
                       if first<=e.rva<first+group_size and e.type!=0]
            if (any(e.type != 3 for e in entries) or {e.rva for e in entries} != sites or
                    len(entries) != len(sites)):
                raise ValueError('File runtime complete HIGHLOW site set differs')
        result[kind] = dict(functions=len(profile['functions']),code_bytes=sum(v[2] for v in profile['functions'].values()),
            group_bytes=group_size,padding_bytes=padding,original_frame_records=len(profile['functions']),
            highlow_sites=len(expected_highlow),comparisons=comparisons,
            absolute_original_placement_recovered=start==original_base+group_rva,
            transitive_callee_code_equality_certified=False)
    return result
