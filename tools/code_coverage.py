"""Partition authenticated .text into mapped contributions and explicit gap evidence."""
import argparse
from collections import Counter
import json
from pathlib import Path

import pefile

import code_order
from import_thunks import GROUPS, SIZE, jump_slot, relocated_operands
import keyboard_format
from matching_build import ROOT
from matching_core import sha
from windows_tracking import load_target

FRAGMENTS = {
    0x67fcc: (97, 'f1539b5db972692919207a09dd15f468fad7ca462b0f807a9e09da3cca743133'),
    0x68122: (78, '03709496e8a22a2f48807d6654298f66daf60927e27177c8ed2e0370044c253a'),
}


def partition(start, size, regions):
    """Return every uncovered interval; reject overlaps and out-of-section extents."""
    end = start + size
    if type(start) is not int or type(size) is not int or start < 0 or size <= 0:
        raise ValueError('Invalid section extent')
    result, cursor = [], start
    for row in sorted(regions, key=lambda r: r['rva']):
        rva, length = row['rva'], row['byte_size']
        if type(rva) is not int or type(length) is not int or length <= 0 or rva < cursor or rva + length > end:
            raise ValueError('Overlapping, invalid or out-of-section code contribution')
        if rva > cursor:
            result.append(dict(rva=cursor, byte_size=rva - cursor))
        cursor = rva + length
    if cursor < end:
        result.append(dict(rva=cursor, byte_size=end - cursor))
    return result


def classify(rva, data):
    """Recognize evidence only; this routine never supplies a linker payload."""
    if not data:
        raise ValueError('Empty gap')
    result = []
    if rva in FRAGMENTS:
        size, digest = FRAGMENTS[rva]
        if len(data) < size or sha(data[:size]) != digest:
            raise ValueError('Renderer fragment fingerprint differs')
        result.append(dict(rva=rva, byte_size=size, kind='unproduced_renderer_fragment'))
        rva, data = rva + size, data[size:]
    if data:
        if data == b'\xcc' * len(data):
            kind = 'int3_gap'
        else:
            raise ValueError('Unclassified .text gap at ' + hex(rva))
        result.append(dict(rva=rva, byte_size=len(data), kind=kind))
    return result


def validate(root=ROOT, renderer_bundle=None):
    _, original = load_target(root)
    image = pefile.PE(data=original)
    sections = [s for s in image.sections if s.Name.rstrip(b'\0') == b'.text']
    if len(sections) != 1 or sections[0].Characteristics != 0x60000020:
        raise ValueError('Expected the original RX .text section')
    section = sections[0]
    start, size = section.VirtualAddress, section.Misc_VirtualSize
    if size > section.SizeOfRawData:
        raise ValueError('Text virtual extent is not completely file-backed')
    definitions = json.loads((root / 'decomp/matching.json').read_text())['global_symbols']
    rows = [dict(row, kind='mapped_source_code') for row in code_order.authenticate(root)['regions']
            if start <= row['rva'] < start + size]
    from runtime_providers import physical_regions
    rows += [dict(row, kind=('compiler_library_marker' if row['symbol'] == '_g_crtSehTextMarker'
                             else 'compiler_library_code')) for row in physical_regions(root, original)]
    relocs, seen = relocated_operands(image), set()
    for first, count in GROUPS:
        for rva in range(first, first + count * SIZE, SIZE):
            slot = jump_slot(image, rva, relocs)
            if slot in seen:
                raise ValueError('Repeated original SDK thunk slot')
            seen.add(slot)
            rows.append(dict(rva=rva, byte_size=SIZE, kind='sdk_import_thunk'))
    iat = {i.address - image.OPTIONAL_HEADER.ImageBase for d in image.DIRECTORY_ENTRY_IMPORT for i in d.imports}
    if seen != iat:
        raise ValueError('SDK thunk coverage differs from original imports')
    rows.append(dict(keyboard_format.order_region(original, definitions), kind='source_keyboard_data'))
    gaps = partition(start, size, rows)
    evidence = []
    for gap in gaps:
        rva, length = gap['rva'], gap['byte_size']
        if any(rva - 3 <= site < rva + length for site in relocs):
            raise ValueError('Relocation overlaps a classified text gap')
        evidence.extend(classify(rva, image.get_data(rva, length)))
    renderer = None
    if renderer_bundle is not None:
        import renderer_fragments
        bundle = renderer_fragments.validate_bundle(renderer_bundle, root)
        expected = {(r['rva'], r['byte_size']) for r in renderer_fragments.REGIONS}
        found = {(r['rva'], r['byte_size']) for r in evidence if r['kind'] == 'unproduced_renderer_fragment'}
        if found != expected:
            raise ValueError('Complete renderer source spans differ from uncovered instruction evidence')
        for row in evidence:
            if row['kind'] == 'unproduced_renderer_fragment':
                row['kind'] = 'source_renderer_fragment'
        renderer = dict(bundle=bundle['validation'], manifest=str(renderer_bundle),
                        manifest_sha256=sha(Path(renderer_bundle).read_bytes()))
    totals = Counter()
    for row in rows + evidence:
        totals[row['kind']] += row['byte_size']
    if renderer is not None:
        totals['unproduced_renderer_fragment'] = 0
    if sum(totals.values()) != size:
        raise ValueError('Text coverage does not partition the complete virtual extent')
    tail = section.SizeOfRawData - size
    if (image.get_data(start + size, tail) != bytes(tail)
            or any(start + size - 3 <= site < start + size + tail for site in relocs)):
        raise ValueError('Text raw alignment tail differs')
    return dict(section_rva=start, virtual_bytes=size, raw_alignment_zero_bytes=tail,
                mapped_contributions=len(rows), gap_intervals=len(gaps), byte_categories=dict(totals),
                gap_evidence=evidence, original_sha256=sha(original),
                renderer_fragments=renderer,
                all_virtual_bytes_classified=True, all_instruction_bytes_source_built=False,
                original_absolute_placement_recovered=False, exact_executable_equality=False)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output')
    args = parser.parse_args()
    result = validate()
    text = json.dumps(result, indent=2, sort_keys=True) + '\n'
    if args.output:
        from pathlib import Path
        Path(args.output).write_text(text)
        result.pop('gap_evidence')
        print(json.dumps(result, sort_keys=True))
    else:
        print(text, end='')
