"""Authenticate native initializer debug metadata without changing instructions."""
import json
import re
import struct

import pefile

from matching_build import ROOT
from matching_core import Coff, compare_function, sha
from windows_debug import FPO, debug_overlay, verify_compiler_fpo_frame, verify_linked_fpo_frame

RECIPE = 'decomp/lisa_initializer_debug.json'
SOURCE = 'decomp/src/lisa3d.c'
PUBLIC_BRIDGE = '_Lisa_InitRasterizerBridge'
PUBLIC_BRIDGE_RVA = 0x3e6a0
PUBLIC_BRIDGE_FRAME = (0, 27, 0, 3, 0x202)
EVIDENCE = 'docs/ghidra/windows_lisa_initializer_debug_absence.md'
TARGET_SHA256 = '7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
REGIONS = {
    '_Lisa_InitRasterizerTables': (0x4f070, 121),
    '_Lisa_InitRasterizerWidthStepsC': (0x4f1e4, 23),
    '_Lisa_InitRasterizerWorkspacePrimary': (0x4ff20, 56),
    '_Lisa_InitRasterizerReciprocalAddressA': (0x50684, 15),
    '_Lisa_InitRasterizerWidthStepsA': (0x51730, 23),
    '_Lisa_InitRasterizerWorkspaceSecondary': (0x52010, 56),
    '_Lisa_InitRasterizerDispatch': (0x52770, 136),
    '_Lisa_InitRasterizerReciprocalAddressB': (0x52ebc, 15),
    '_Lisa_InitRasterizerPerspectiveTables': (0x53c33, 149),
    '_Lisa_InitRasterizerWidthStepsB': (0x5498c, 23),
}
PRESENT = frozenset({'_Lisa_InitRasterizerWorkspacePrimary', '_Lisa_InitRasterizerWorkspaceSecondary',
                     '_Lisa_InitRasterizerDispatch'})
ABSENT = frozenset(REGIONS) - PRESENT
# These are established original correspondences, not inferred linked addresses.
BINDINGS = {
    '_g_lisaRasterizerWidth': 0x49ca3c,
    '_g_lisaRasterizerHeight': 0x49ca40,
    '_g_lisaReciprocalTable': 0x49d3a8,
    '_g_lisaRasterizerCallbacks': 0x4abe6c,
    '_g_lisaRowOffsets': 0x49ca44,
    '_g_lisaWidthStepsA': 0x4b3cd6,
    '_g_lisaWidthStepsB': 0x4ba41c,
    '_g_lisaWidthStepsC': 0x4afd80,
    '_g_lisaReciprocalTableAddressA': 0x4afdec,
    '_g_lisaReciprocalTableAddressB': 0x4b630c,
    '_g_lisaRasterizerWorkspaceAllocated': 0x4b3ce4,
    '_g_lisaRasterizerWorkspaceA': 0x63b51c,
    '_g_lisaRasterizerWorkspaceB': 0x63b518,
    '_g_lisaRasterizerDispatch': 0x63b520,
    '_Lisa_DrawOpaqueSpanRows': 0x4559a8,
    '_malloc': 0x469400,
    '_g_lisaSavedControlWord': 0x4b6334,
    '_g_lisaPrecisionControlWord': 0x4b6336,
    '_g_lisaPerspectiveReciprocals': 0x4b6448,
    '_g_lisaPerspectiveSteps': 0x4b6498,
    '_g_lisaPerspectiveScratch': 0x4b6328,
    '_g_lisaPerspectiveScale': 0x4b6318,
}
FPO_FLAGS = 0x42101048
LNK_REMOVE = 0x800


def active(root=ROOT):
    return (root / RECIPE).is_file()


def recipe(root=ROOT):
    data = json.loads((root / RECIPE).read_text())
    if (not isinstance(data, dict) or
            set(data) != {'schema_version', 'target_sha256', 'source', 'entries'} or
            type(data['schema_version']) is not int or data['schema_version'] != 2 or
            data['target_sha256'] != TARGET_SHA256 or
            data['source'] != SOURCE or not isinstance(data['entries'], list) or
            len(data['entries']) != len(REGIONS)):
        raise ValueError('Native initializer debug recipe has an unsupported scope')
    for entry, (symbol, (rva, size)) in zip(data['entries'], REGIONS.items(), strict=True):
        original_fpo = [rva, size, 0, 0, 0] if symbol in PRESENT else 'absent'
        if (not isinstance(entry, dict) or
                set(entry) != {'symbol', 'rva', 'byte_size', 'routine_sha256',
                               'compiler_fpo', 'original_fpo', 'evidence'} or
                entry['symbol'] != symbol or type(entry['rva']) is not int or
                type(entry['byte_size']) is not int or
                (entry['rva'], entry['byte_size']) != (rva, size) or
                entry['compiler_fpo'] != [0, size, 0, 3, 0] or
                any(type(value) is not int for value in entry['compiler_fpo']) or
                entry['original_fpo'] != original_fpo or
                (symbol in PRESENT and any(type(value) is not int for value in entry['original_fpo'])) or
                entry['evidence'] != EVIDENCE or not isinstance(entry['routine_sha256'], str) or
                not re.fullmatch('[0-9a-f]{64}', entry['routine_sha256'])):
            raise ValueError('Native initializer debug entry differs from its complete pinned extent')
    if not (root / EVIDENCE).is_file():
        raise ValueError('Native initializer debug evidence is missing')
    return data


def original_spans(original, data):
    if sha(original) != TARGET_SHA256:
        raise ValueError('Native initializer debug evidence requires the authenticated target')
    image = pefile.PE(data=original, fast_load=True)
    frames = list(FPO.iter_unpack(debug_overlay(original)[2]))
    spans = {}
    for entry in data['entries']:
        rva, size = entry['rva'], entry['byte_size']
        before = image.get_data(rva, size)
        if len(before) != size or sha(before) != entry['routine_sha256']:
            raise ValueError('Native initializer extent fingerprint differs')
        overlapping = [row for row in frames if row[0] < rva+size and row[0]+row[1] > rva]
        expected = [] if entry['original_fpo'] == 'absent' else [tuple(entry['original_fpo'])]
        if overlapping != expected:
            raise ValueError('Original initializer FPO presence or fields differ')
        spans[entry['symbol']] = before
    return spans


def verify_bodies(coff, original, data):
    spans = original_spans(original, data)
    for entry in data['entries']:
        body, refs = coff.function(entry['symbol'])
        result = compare_function(spans[entry['symbol']], body, 0x400000+entry['rva'], refs, BINDINGS)
        if result['state'] != 'relocation_match':
            raise ValueError('Native initializer debug binding requires its complete matching body')


def fpo_slot(coff, entry, bound):
    symbol = entry['symbol']
    sections = [(i, section) for i, section in enumerate(coff.sections)
                if coff.take(20+40*i, 8) == b'.debug$F' and
                any(name == symbol for _, name, _ in section['relocations'])]
    if len(sections) != 1:
        raise ValueError('Native initializer requires exactly one compiler FPO placeholder')
    index, section = sections[0]
    frame = list(entry['compiler_fpo'])
    if bound and symbol in PRESENT:
        frame[3] = entry['original_fpo'][3]
    if (section['flags'] != FPO_FLAGS | (LNK_REMOVE if bound and symbol in ABSENT else 0) or
            section['size'] != FPO.size or section['data'] != FPO.pack(*frame) or
            section['relocations'] != [(0, symbol, 7)]):
        raise ValueError('Native initializer FPO placeholder, flags or ownership differs')
    return index


def owns_discarded_section(coff, index):
    return any(name in REGIONS for _, name, _ in coff.sections[index]['relocations'])


def verify_object(coff, original, addresses, root=ROOT):
    data = recipe(root)
    if any(addresses.get(name) != va for name, va in BINDINGS.items()):
        raise ValueError('Native initializer state/callee correspondence differs')
    verify_bodies(coff, original, data)
    for entry in data['entries']:
        fpo_slot(coff, entry, False)
    return dict(functions=len(REGIONS), native_bytes=sum(size for _, size in REGIONS.values()),
                original_fpo_records=len(PRESENT), compiler_placeholders=len(REGIONS),
                absent_records=len(ABSENT), corrected_parameter_records=len(PRESENT),
                omitted_debug_bytes=len(ABSENT)*FPO.size,
                recipe=RECIPE, recipe_sha256=sha((root / RECIPE).read_bytes()),
                source_parameter_words_are_original_abi=False,
                public_bridge_frame=verify_compiler_fpo_frame(
                    coff, original, PUBLIC_BRIDGE, PUBLIC_BRIDGE_RVA, PUBLIC_BRIDGE_FRAME, addresses))


def bind_fpo_records(raw, original, root=ROOT):
    coff = Coff(raw)
    data = recipe(root)
    verify_bodies(coff, original, data)
    indices = [fpo_slot(coff, entry, False) for entry in data['entries']]
    if len(set(indices)) != len(REGIONS):
        raise ValueError('Native initializer FPO placeholders overlap')
    result = bytearray(raw)
    for entry, index in zip(data['entries'], indices, strict=True):
        if entry['symbol'] in ABSENT:
            struct.pack_into('<I', result, 20+40*index+36, FPO_FLAGS | LNK_REMOVE)
        else:
            payload = struct.unpack_from('<I', raw, 20+40*index+20)[0]
            struct.pack_into('<H', result, payload+12, entry['original_fpo'][3])
    return bytes(result)


def verify_discarded_fpo(coff, index, original, source, root=ROOT):
    if source != SOURCE:
        raise ValueError('A foreign source cannot omit native initializer FPO records')
    data = recipe(root)
    verify_bodies(coff, original, data)
    matches = [entry for entry in data['entries'] if entry['symbol'] in ABSENT and
               any(name == entry['symbol'] for _, name, _ in coff.sections[index]['relocations'])]
    if len(matches) != 1 or fpo_slot(coff, matches[0], True) != index:
        raise ValueError('An unqualified debug contribution cannot be discarded')


def verify_linked(original, linked, symbols, root=ROOT):
    data = recipe(root)
    original_spans(original, data)
    frames = list(FPO.iter_unpack(debug_overlay(linked)[2]))
    base = pefile.PE(data=linked, fast_load=True).OPTIONAL_HEADER.ImageBase
    result = []
    for entry in data['entries']:
        symbol = symbols.get(entry['symbol'])
        if not symbol or not symbol['function'] or symbol['owner'] != 'lisa3d.obj':
            raise ValueError('Linked native initializer code owner differs')
        rva, size = symbol['address']-base, entry['byte_size']
        overlapping = [row for row in frames if row[0] < rva+size and row[0]+row[1] > rva]
        expected = [] if entry['symbol'] in ABSENT else [(rva, size, 0, 0, 0)]
        if overlapping != expected:
            raise ValueError('Linked initializer FPO presence or fields differ')
        result.append(dict(symbol=entry['symbol'], original_rva=entry['rva'], linked_rva=rva,
                           native_bytes=size, linked_fpo=[list(row) for row in overlapping]))
    return dict(functions=len(result), native_bytes=sum(row['native_bytes'] for row in result),
                absent_records=len(ABSENT), corrected_parameter_records=len(PRESENT),
                omitted_debug_bytes=len(ABSENT)*FPO.size, entries=result,
                public_bridge_frame=verify_linked_fpo_frame(
                    original, linked, symbols, PUBLIC_BRIDGE, PUBLIC_BRIDGE_RVA,
                    PUBLIC_BRIDGE_FRAME, 'lisa3d.obj'),
                original_absolute_placement_recovered=all(row['original_rva'] == row['linked_rva']
                                                          for row in result))
