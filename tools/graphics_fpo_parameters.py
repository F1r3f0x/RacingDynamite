"""Reconstruct three authenticated graphics FPO parameter counts, never code."""
import json
import re

import pefile

from matching_build import ROOT
from matching_core import compare_function, sha
from windows_debug import FPO, bind_compiler_frame, debug_overlay

RECIPE = 'decomp/graphics_fpo_parameters.json'
SOURCE = 'decomp/src/graphics_resources.c'
EVIDENCE = 'docs/ghidra/windows_graphics_fpo_parameters.md'
TARGET_SHA256 = '7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
# Complete, already matched native extents. These are debug data, not prototypes.
REGIONS = {
    '_Gfx_ResourceReturnZero': (0x61510, 3, (0, 3, 0, 0, 0), (0, 3, 0, 2, 0)),
    '_Gfx_ResourceReturnVoid': (0x61520, 1, (0, 1, 0, 0, 0), (0, 1, 0, 2, 0)),
    '_Gfx_FindOrAllocKeyedRecord': (0x63730, 45, (0, 45, 0, 3, 261), (0, 45, 0, 4, 261)),
}
BINDINGS = {'_Gfx_FindKeyedRecord': 0x463760, '_Gfx_AllocBytes': 0x45f4a0}
FPO_FLAGS = 0x42101048


def active(root=ROOT):
    return (root / RECIPE).is_file()


def recipe(root=ROOT):
    data = json.loads((root / RECIPE).read_text())
    if (not isinstance(data, dict) or
            set(data) != {'schema_version', 'target_sha256', 'source', 'entries'} or
            type(data['schema_version']) is not int or data['schema_version'] != 1 or
            data['target_sha256'] != TARGET_SHA256 or data['source'] != SOURCE or
            not isinstance(data['entries'], list) or len(data['entries']) != len(REGIONS)):
        raise ValueError('Graphics FPO parameter recipe has an unsupported scope')
    for entry, (symbol, (rva, size, before, after)) in zip(data['entries'], REGIONS.items(), strict=True):
        native = [rva, *after[1:]]
        if (not isinstance(entry, dict) or
                set(entry) != {'symbol', 'rva', 'byte_size', 'routine_sha256',
                               'compiler_fpo', 'original_fpo', 'evidence'} or
                entry['symbol'] != symbol or type(entry['rva']) is not int or
                type(entry['byte_size']) is not int or
                (entry['rva'], entry['byte_size']) != (rva, size) or
                entry['compiler_fpo'] != list(before) or entry['original_fpo'] != native or
                any(type(x) is not int for x in entry['compiler_fpo'] + entry['original_fpo']) or
                entry['evidence'] != EVIDENCE or not isinstance(entry['routine_sha256'], str) or
                not re.fullmatch('[0-9a-f]{64}', entry['routine_sha256'])):
            raise ValueError('Graphics FPO parameter entry differs from its pinned extent or fields')
    if not (root / EVIDENCE).is_file():
        raise ValueError('Graphics FPO parameter evidence is missing')
    return data


def original_spans(original, data):
    if sha(original) != TARGET_SHA256:
        raise ValueError('Graphics FPO parameters require the authenticated target')
    image = pefile.PE(data=original, fast_load=True)
    frames = list(FPO.iter_unpack(debug_overlay(original)[2]))
    spans = {}
    for entry in data['entries']:
        rva, size = entry['rva'], entry['byte_size']
        code = image.get_data(rva, size)
        if len(code) != size or sha(code) != entry['routine_sha256']:
            raise ValueError('Graphics FPO complete extent fingerprint differs')
        overlapping = [row for row in frames if row[0] < rva+size and row[0]+row[1] > rva]
        if overlapping != [tuple(entry['original_fpo'])]:
            raise ValueError('Original graphics FPO presence or fields differ')
        spans[entry['symbol']] = code
    return spans


def verify_bodies(coff, original, data):
    spans = original_spans(original, data)
    for entry in data['entries']:
        body, refs = coff.function(entry['symbol'])
        if len(body) != entry['byte_size']:
            raise ValueError('Graphics FPO parameters require complete matching bodies')
        if compare_function(spans[entry['symbol']], body, 0x400000+entry['rva'], refs,
                            BINDINGS)['state'] != 'relocation_match':
            raise ValueError('Graphics FPO parameters require complete matching bodies')


def fpo_slot(coff, entry, bound):
    symbol = entry['symbol']
    found = [(i, section) for i, section in enumerate(coff.sections)
             if coff.take(20+40*i, 8) == b'.debug$F' and
             any(name == symbol for _, name, _ in section['relocations'])]
    if len(found) != 1:
        raise ValueError('Graphics FPO parameters require one owned compiler record')
    index, section = found[0]
    expected = [0, *entry['original_fpo'][1:]] if bound else entry['compiler_fpo']
    if (section['flags'] != FPO_FLAGS or section['size'] != FPO.size or
            section['data'] != FPO.pack(*expected) or
            section['relocations'] != [(0, symbol, 7)]):
        raise ValueError('Graphics FPO placeholder, flags, fields or ownership differs')
    return index


def verify_object(coff, original, addresses, root=ROOT):
    data = recipe(root)
    if any(addresses.get(name) != value for name, value in BINDINGS.items()):
        raise ValueError('Graphics FPO callee correspondence differs')
    verify_bodies(coff, original, data)
    for entry in data['entries']:
        fpo_slot(coff, entry, False)
    return dict(functions=len(REGIONS), native_bytes=49, corrected_parameter_records=3,
                source_signatures_are_original_abi=False, recipe=RECIPE,
                recipe_sha256=sha((root / RECIPE).read_bytes()))


def bind_parameter_records(raw, original, root=ROOT):
    from matching_core import Coff
    data = recipe(root)
    coff = Coff(raw)
    verify_bodies(coff, original, data)
    indices = [fpo_slot(coff, entry, False) for entry in data['entries']]
    if len(set(indices)) != len(REGIONS):
        raise ValueError('Graphics FPO placeholders overlap')
    result = raw
    for entry in data['entries']:
        result = bind_compiler_frame(result, entry['symbol'], tuple(entry['compiler_fpo']),
                                     (0, *entry['original_fpo'][1:]))
    after = Coff(result)
    for entry in data['entries']:
        fpo_slot(after, entry, True)
    if coff.symbols != after.symbols or len(coff.sections) != len(after.sections):
        raise ValueError('Graphics FPO conversion changed symbol or section ownership')
    for index, (before, bound) in enumerate(zip(coff.sections, after.sections, strict=True)):
        if index not in indices and before != bound:
            raise ValueError('Graphics FPO conversion changed a foreign section')
    return result


def verify_linked(original, linked, symbols, root=ROOT):
    data = recipe(root)
    original_spans(original, data)
    base = pefile.PE(data=linked, fast_load=True).OPTIONAL_HEADER.ImageBase
    frames = list(FPO.iter_unpack(debug_overlay(linked)[2]))
    entries = []
    for entry in data['entries']:
        symbol = symbols.get(entry['symbol'])
        if not symbol or not symbol['function'] or symbol['owner'] != 'graphics_resources.obj':
            raise ValueError('Linked graphics FPO code owner differs')
        rva, size = symbol['address']-base, entry['byte_size']
        overlapping = [row for row in frames if row[0] < rva+size and row[0]+row[1] > rva]
        expected = (rva, *entry['original_fpo'][1:])
        if overlapping != [expected]:
            raise ValueError('Linked graphics FPO presence or fields differ')
        entries.append(dict(symbol=entry['symbol'], original_rva=entry['rva'], linked_rva=rva,
                            native_bytes=size, linked_fpo=list(expected)))
    return dict(functions=3, native_bytes=49, corrected_parameter_records=3, entries=entries,
                source_signatures_are_original_abi=False,
                original_absolute_placement_recovered=all(e['original_rva'] == e['linked_rva'] for e in entries))
