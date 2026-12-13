"""Whole locked xtoa.c ownership, independently bounded callees and group layout."""
import struct

import pefile

from linked_code import placement, read_map
from matching_core import Coff, compare_function, sha
from windows_tracking import inventory
from windows_debug import FPO, debug_overlay

SOURCE = 'docs/library/crt_integer_strings.json'
# COFF name: (logical inventory name, original RVA, whole COMDAT size, raw storage).
FUNCTIONS = {
    '__itoa': ('_itoa', 0x78850, 60, 2), '_xtoa': ('xtoa', 0x78890, 96, 3),
    '__ltoa': ('_ltoa', 0x788f0, 47, 2), '__ultoa': ('_ultoa', 0x78920, 30, 2),
    '__i64toa': ('_i64toa', 0x78940, 61, 2), '_x64toa@20': ('x64toa', 0x78980, 160, 3),
    '__ui64toa': ('_ui64toa', 0x78a20, 32, 2)}
CALLEES = {
    '__aulldiv': ('docs/library/crt_unsigned_divide.json', 0x72010, 104,
                 'crt_unsigned_divide.obj', 'LIBC:ulldiv.obj'),
    '__aullrem': ('docs/library/crt_unsigned_remainder.json', 0x72080, 117,
                 'crt_unsigned_remainder.obj', 'LIBC:ullrem.obj')}
GROUP_RVA, GROUP_SIZE = 0x78850, 496


def order_object(raw, functions):
    """Expose only the two complete private order keys on a checkpoint copy."""
    if (not isinstance(functions, list) or len(functions) != len(FUNCTIONS) or
            any(not isinstance(f, dict) for f in functions)):
        raise ValueError('Integer runtime requires all seven complete functions')
    declared = {f.get('coff_symbol'): (f.get('symbol'), f.get('rva'), f.get('byte_size')) for f in functions}
    if declared != {name: value[:3] for name, value in FUNCTIONS.items()}:
        raise ValueError('Integer runtime function ownership or complete ranges differ')
    coff = Coff(raw)
    actual = {s['name']: s for s in coff.symbols.values() if s['section'] > 0 and s['type'] & 32}
    if (set(actual) != set(FUNCTIONS) or len(coff.sections) != 14 or
            [s['aux'].rstrip(b'\0') for s in coff.symbols.values() if s['storage'] == 103] != [b'xtoa.c']):
        raise ValueError('Expected the whole compiler xtoa.c member')
    undefined = [s for s in coff.symbols.values() if s['section'] == 0]
    if ({s['name'] for s in undefined} != set(CALLEES) or len(undefined) != 2 or
            any(s['value'] or s['type'] != 32 or s['storage'] != 2 or s['aux'] for s in undefined)):
        raise ValueError('Integer member must have only its two actual arithmetic imports')
    for index, (name, (_, _, size, storage)) in enumerate(FUNCTIONS.items()):
        s = actual[name]
        code, frame = coff.sections[2*index:2*index+2]
        if (s['section'] != 2*index+1 or s['value'] or s['storage'] != storage or s['type'] != 32 or
                len(coff.function(name)[0]) != size or code['flags'] != 0x60501020 or
                frame['flags'] != 0x42101048 or frame['size'] != 16 or
                frame['relocations'] != [(0, name, 7)]):
            raise ValueError('Integer runtime code/private ABI/FPO contribution differs')
    symoff = struct.unpack_from('<I', raw, 8)[0]
    result = bytearray(raw)
    changes = []
    for index, symbol in coff.symbols.items():
        if symbol['name'] not in FUNCTIONS or FUNCTIONS[symbol['name']][3] != 3:
            continue
        offset = symoff + index*18 + 16
        if raw[offset] != 3:
            raise ValueError('Integer order-key visibility differs')
        result[offset] = 2
        changes.append(dict(symbol=symbol['name'], symbol_index=index, metadata_offset=offset,
                            original_storage=3, checkpoint_storage=2))
    derived = bytes(result)
    after = Coff(derived)
    if (len(changes) != 2 or after.sections != coff.sections or
            any(after.function(n) != coff.function(n) for n in FUNCTIONS)):
        raise ValueError('Integer order-key conversion changed section payloads or relocations')
    permitted = {c['metadata_offset'] for c in changes}
    if {i for i, (a, b) in enumerate(zip(raw, derived)) if a != b} != permitted:
        raise ValueError('Unexpected integer runtime metadata change')
    return derived, dict(kind='integer_private_order_keys', derived_object_sha256=sha(derived),
        promotions=changes, section_payloads_unchanged=True, relocation_records_unchanged=True)


def callee_addresses(root, callees):
    """Only the two independently matched, registered whole assembly providers."""
    expected = [dict(coff_symbol=name, source=values[0]) for name, values in CALLEES.items()]
    if callees != expected:
        raise ValueError('Integer runtime requires its two explicit arithmetic providers')
    from vendor_objects import read_recipe
    rows = inventory(root)
    addresses, proofs = {}, []
    for name, (source, rva, size, _, _) in CALLEES.items():
        recipe, raw, provenance, symbols = read_recipe(root, source)
        fs = recipe['functions']
        if (recipe['schema_version'] != 2 or len(fs) != 1 or fs[0]['coff_symbol'] != name or
                fs[0]['rva'] != rva or fs[0]['byte_size'] != size or
                Coff(raw).function(name)[1] or symbols.get(name) != 0x400000+rva):
            raise ValueError('Arithmetic provider is not the complete authenticated callee')
        found = [f for f in rows if f['symbol_name'] == fs[0]['symbol']]
        if len(found) != 1:
            raise ValueError('Missing or ambiguous arithmetic provider inventory')
        row = found[0]
        if (row['classification'] != 'crt' or row['analysis_stage'] != 'analyzed' or
                row['source_path'] is not None or row.get('runtime_provider') != source or
                row['rva'] != rva or row['abi'] != fs[0]['abi'] or
                row['code_ranges'] != [dict(rva=rva, byte_size=size)]):
            raise ValueError('Arithmetic provider ownership, ABI or region differs')
        addresses[name] = symbols[name]
        proofs.append(dict(source=source, recipe_sha256=sha((root/source).read_bytes()),
                           coff_symbol=name, rva=rva, byte_size=size, archive_provenance=provenance))
    return addresses, proofs


def vendor_symbols(map_text, publics):
    """Read private functions only from the actual xtoa member's map scope."""
    lines = [line for line in map_text.splitlines() if line.rstrip().endswith(' LIBC:xtoa.obj')]
    scoped = read_map('\n'.join(lines))
    if set(scoped) != set(FUNCTIONS):
        raise ValueError('Vendor integer member map must contain exactly seven functions')
    for name in FUNCTIONS:
        if scoped[name]['owner'] != 'LIBC:xtoa.obj' or not scoped[name]['function']:
            raise ValueError('Vendor integer function map owner differs')
        if FUNCTIONS[name][3] == 2 and scoped[name] != publics.get(name):
            raise ValueError('Vendor integer public anchor differs from the audited map')
    return {**publics, **scoped}


def verify_linked(root, original, linked, symbols, *, vendor_map=None):
    from vendor_objects import read_recipe
    _, raw, _, original_symbols = read_recipe(root, SOURCE)
    coff = Coff(raw)
    image, native = pefile.PE(data=linked), pefile.PE(data=original)
    original_base, base = native.OPTIONAL_HEADER.ImageBase, image.OPTIONAL_HEADER.ImageBase
    vendor = vendor_map is not None
    records = vendor_symbols(vendor_map, symbols) if vendor else symbols
    expected_owner = 'LIBC:xtoa.obj' if vendor else 'crt_integer_strings.obj'
    if not set((*FUNCTIONS, *CALLEES)) <= records.keys():
        raise ValueError('Missing linked integer functions or independent arithmetic callees')
    start = records['__itoa']['address']
    addresses = {name: records[name]['address'] for name in (*FUNCTIONS, *CALLEES)}
    compared = {}
    native_frames = {r[0]: r[1:] for r in FPO.iter_unpack(debug_overlay(original)[2])}
    linked_frames = list(FPO.iter_unpack(debug_overlay(linked)[2]))
    for index, (name, (_, rva, size, _)) in enumerate(FUNCTIONS.items()):
        record = records[name]
        if (record['owner'] != expected_owner or record['address'] != start + rva-GROUP_RVA):
            raise ValueError('Integer function owner or original group layout differs')
        actual = placement(image, name, record, size, expected_owner)
        body, refs = coff.function(name)
        native_result = compare_function(native.get_data(rva, size), body, original_base+rva,
                                         refs, original_symbols)
        linked_result = compare_function(actual, body, record['address'], refs, addresses)
        if native_result['state'] != 'relocation_match' or linked_result['state'] != 'relocation_match':
            raise ValueError('Complete original/linked integer function differs: '+name)
        addend, *fields = FPO.unpack(coff.sections[2*index+1]['data'])
        if (addend or native_frames.get(rva) != tuple(fields) or
                linked_frames.count((record['address']-base, *fields)) != 1):
            raise ValueError('Integer function FPO range, arguments or native frame differs')
        compared[name] = dict(original=native_result, linked_object=linked_result)
    for name, (_, rva, size, checkpoint_owner, vendor_owner) in CALLEES.items():
        expected = vendor_owner if vendor else checkpoint_owner
        if records[name]['owner'] != expected:
            raise ValueError('Linked arithmetic callee owner differs')
        actual = placement(image, name, records[name], size, expected)
        if actual != native.get_data(rva, size):  # Both providers are whole, relocation-free assembly.
            raise ValueError('Complete linked arithmetic callee differs from original')
    expected = bytearray(native.get_data(GROUP_RVA, GROUP_SIZE))
    for name, (_, rva, _, _) in FUNCTIONS.items():
        body, refs = coff.function(name)
        for site, target, kind in refs:
            if kind != 20:
                raise ValueError('Integer group requires its actual REL32 calls')
            addend = struct.unpack_from('<I', body, site)[0]
            value = addresses[target] + addend - (addresses[name]+site+4)
            struct.pack_into('<I', expected, rva-GROUP_RVA+site, value & 0xffffffff)
    if image.get_data(start-base, GROUP_SIZE) != expected:
        raise ValueError('Whole integer group code or ten inter-function padding bytes differ')
    for pe, first in ((native, GROUP_RVA), (image, start-base)):
        if any(first <= e.rva < first+GROUP_SIZE and e.type != 0
               for block in pe.DIRECTORY_ENTRY_BASERELOC for e in block.entries):
            raise ValueError('Unexpected absolute relocation in the REL32-only integer group')
    return dict(functions=7, complete_code_bytes=486, complete_group_bytes=GROUP_SIZE,
        inter_function_padding_bytes=10, independent_arithmetic_callees=2, arithmetic_code_bytes=221,
        original_frame_records=7,
        original_absolute_placement_recovered=start == original_base+GROUP_RVA, comparisons=compared)
