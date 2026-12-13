"""Check complete compiled function retention and independently bound linked bytes."""
from collections import Counter
from pathlib import Path
import re
import struct

import pefile
from matching_core import Coff, sha


def read_map(text):
    result = {}
    pattern = r'^\s*([0-9a-fA-F]{4}):([0-9a-fA-F]{8})\s+(\S+)\s+([0-9a-fA-F]{8})\s+(?:(f)\s+)?(.+)$'
    for line in text.splitlines():
        match = re.match(pattern, line)
        if not match:
            continue
        segment, offset, name, address, function, owner = match.groups()
        value = dict(segment=int(segment, 16), offset=int(offset, 16),
                     address=int(address, 16), function=bool(function), owner=owner.strip())
        if name in result and result[name] != value:
            raise ValueError('Ambiguous linked map symbol: ' + name)
        result[name] = value
    if not result:
        raise ValueError('Missing linked map symbols')
    return result


def function_symbols(coff):
    return [s for s in coff.symbols.values()
            if s['section'] > 0 and s['type'] & 0x20 and s['storage'] in (2, 3)]


def placement(image, name, record, size, object_name):
    owner = record['owner'].replace('\\', '/').rsplit('/', 1)[-1]
    if not record['function'] or owner.lower() != object_name.lower():
        raise ValueError('Linked function owner differs: ' + name)
    segment = record['segment']
    if not 1 <= segment <= len(image.sections):
        raise ValueError('Linked function segment is outside image: ' + name)
    section = image.sections[segment - 1]
    base = image.OPTIONAL_HEADER.ImageBase
    if record['address'] != base + section.VirtualAddress + record['offset']:
        raise ValueError('Linked function segment/address disagree: ' + name)
    if size <= 0 or record['offset'] + size > min(section.Misc_VirtualSize, section.SizeOfRawData):
        raise ValueError('Complete linked function exceeds file-backed extent: ' + name)
    data = image.get_data(record['address'] - base, size)
    if len(data) != size:
        raise ValueError('Incomplete linked function bytes: ' + name)
    return data


def section_bases(coff, symbols):
    result = {}
    for symbol in coff.symbols.values():
        if symbol['section'] <= 0 or symbol['name'] not in symbols:
            continue
        base = symbols[symbol['name']]['address'] - symbol['value']
        section = symbol['section']
        if section in result and result[section] != base:
            raise ValueError('Conflicting public section anchors')
        result[section] = base
    return result


def verify_function(coff, name, linked, address, symbols, bases, absolute, private=None):
    code, refs = coff.function(name)
    if len(code) != len(linked):
        raise ValueError('Complete linked function length differs: ' + name)
    expected = bytearray(code)
    occupied = set()
    unresolved = []
    for offset, target, kind in refs:
        if kind not in (6, 20) or offset < 0 or offset + 4 > len(code):
            raise ValueError('Unsupported linked-code relocation: ' + name)
        if occupied.intersection(range(offset, offset + 4)):
            raise ValueError('Overlapping linked-code relocation: ' + name)
        occupied.update(range(offset, offset + 4))
        target_va = None
        if target in symbols:
            target_va = symbols[target]['address']
            if target in absolute and target_va != absolute[target]:
                raise ValueError('Absolute/public linked binding conflict: ' + target)
        elif target in absolute:
            target_va = absolute[target]
        else:
            definitions = [s for s in coff.symbols.values() if s['name'] == target]
            if len(definitions) == 1:
                symbol = definitions[0]
                section = symbol['section']
                if section in bases and 0 <= symbol['value'] <= coff.sections[section - 1]['size']:
                    target_va = bases[section] + symbol['value']
        if private and target in private:
            if type(private[target]) is not int or not 0 <= private[target] <= 0xffffffff:
                raise ValueError('Private binding is outside i386: ' + target)
            if target_va is not None and target_va != private[target]:
                raise ValueError('Conflicting independently bound private address: ' + target)
            target_va = private[target]
        if target_va is None:
            unresolved.append(dict(offset=offset, symbol=target))
            continue
        addend = struct.unpack_from('<I', code, offset)[0]
        value = target_va + addend - (address + offset + 4 if kind == 20 else 0)
        struct.pack_into('<I', expected, offset, value & 0xffffffff)
    unknown = {i for r in unresolved for i in range(r['offset'], r['offset'] + 4)}
    if any(expected[i] != linked[i] for i in range(len(code)) if i not in unknown):
        raise ValueError('Compiled function differs in linked image: ' + name)
    # Unresolved operands remain explicit blockers. They never produce a byte-proof pass.
    return dict(state='blocked' if unresolved else 'verified', unresolved=unresolved,
                complete_bytes=len(code), references=len(refs), linked_sha256=sha(linked))


def audit(objects, image_path, map_path, absolute=None, private=None, map_reader=read_map):
    image_path, map_path = Path(image_path), Path(map_path)
    raw, map_raw = image_path.read_bytes(), map_path.read_bytes()
    try:
        image = pefile.PE(data=raw)
    except pefile.PEFormatError as exc:
        raise ValueError('Linked output is not a valid PE image') from exc
    if image.FILE_HEADER.Machine != 0x14c or image.OPTIONAL_HEADER.Magic != 0x10b:
        raise ValueError('Linked output is not i386 PE32')
    symbols = map_reader(map_raw.decode('ascii'))
    if private and set(private) - set(objects):
        raise ValueError('Private binding has no complete source owner')
    functions, spans = [], []
    for source, path in sorted(objects.items()):
        path = Path(path)
        coff = Coff(path.read_bytes())
        bases = section_bases(coff, symbols)
        for symbol in function_symbols(coff):
            name = symbol['name']
            if name not in symbols:
                raise ValueError('Complete compiled function was discarded: ' + name)
            code, _ = coff.function(name)
            record = symbols[name]
            linked = placement(image, name, record, len(code), path.name)
            check = verify_function(coff, name, linked, record['address'], symbols, bases, absolute or {}, (private or {}).get(source, {}))
            functions.append(dict(source=source, symbol=name, linked_va=record['address'], **check))
            spans.append((record['address'], record['address'] + len(code), name))
    if not functions:
        raise ValueError('No complete compiled functions retained')
    spans.sort()
    if any(a[1] > b[0] for a, b in zip(spans, spans[1:])):
        raise ValueError('Complete linked function extents overlap')
    return dict(retained_functions=len(functions), verified_functions=sum(f['state'] == 'verified' for f in functions),
                blocked_functions=sum(f['state'] == 'blocked' for f in functions), functions=functions,
                image=str(image_path), image_sha256=sha(raw), map=str(map_path), map_sha256=sha(map_raw),
                original_layout_verified=False, exact_executable_equality=False)


def check_imports(image_path, recipe):
    image = pefile.PE(str(image_path))
    expected = Counter((d['dll'].lower(), i['name'] if i['name'] is not None else '#' + str(i['ordinal']))
                       for d in recipe['descriptors'] for i in d['imports'])
    actual = Counter((d.dll.decode('ascii').lower(), i.name.decode('ascii') if i.name is not None else '#' + str(i.ordinal))
                     for d in getattr(image, 'DIRECTORY_ENTRY_IMPORT', []) for i in d.imports)
    if actual != expected:
        raise ValueError('Linked import lookup multiset differs from authenticated recipe')
    return dict(imports=sum(actual.values()), dlls=len({dll for dll, name in actual}), exact_lookup_multiset=True,
                original_iat_placement_verified=False)
