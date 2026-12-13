"""Audit six real LIBC BSS contributions; never supply or relocate their code/data."""
import json
import struct

import pefile

from build_directplay_imports import archive_records
from import_thunks import relocated_operands
from matching_build import ROOT, toolchain
from matching_core import Coff, sha

# Authenticated original operands identify these complete unmodified archive
# contributions. Names below are explicit identities, not underscore heuristics.
MEMBERS = (
    ('handler.obj', 355276, 'e063de0fdddd28db41ddadb12387be2e5bc6b5df57d5dd0d6b88d12f3023dabf', 1, 0x525c1c, 4,
     (('?_set_new_handler@@YAP6AHI@ZP6AHI@Z@Z', 'Crt_SetNewHandler'),
      ('?_query_new_handler@@YAP6AHI@ZXZ', 'Crt_QueryNewHandler'), ('__callnewh', 'Crt_CallNewHandler'))),
    ('cvt.obj', 790446, '698cfdb4738c5ed08205564c7c1f781cb4981c0391b9259f8b64a5ee987ad9fc', 13, 0x525c20, 4,
     (('__cftoe', '_cftoe'), ('__cftof', '_cftof'), ('__cftog', '_cftog'))),
    ('87cdisp.obj', 812012, 'cce8c425c61e89484a79d88ce236fcd56c8a2eec6df88591aa253cb4d35efeab', 4, 0x525c30, 9,
     (('__cintrindisp2', '_cintrindisp2'), ('__cintrindisp1', '_cintrindisp1'),
      ('__ctrandisp2', '_ctrandisp2'), ('__ctrandisp1', '_ctrandisp1'), ('__fload', '_fload'))),
    ('stdargv.obj', 586400, '552c2abc24eb6e67081e182b31d8e3be895cbd50ea3c56a05f55a63ffb15d410', 2, 0x525c40, 260,
     (('__setargv', '_setargv'),)),
    ('cfout.obj', 788416, '1eb347875b4ce1051de1e1967765e99761641be80701a24753bd0a1e4c8496a7', 2, 0x525d48, 48,
     (('__fltout', '_fltout'),)),
    ('tzset.obj', 777688, '7f493cbb6b94f9246a12a18f940e150083d3efcf048375c4006b04a50cabf735', 6, 0x525d78, 180,
     (('___tzset', '__tzset'), ('__tzset', '_tzset'), ('__isindst', '_isindst'))),
)
# Complete locked initialized-data members whose order is required by scanner
# and character-table views. These are selected from LIBC, never emitted here.
LOCALE_SELECTION = (
    ('ctype.obj', 474028, '3b67b8a52cf684cbd48c19bd5e2d19cf4d043dedb27ded8b69a96a23bd5ea57e', '__pctype'),
    ('nlsdata1.obj', 524494, 'c905aa5db303fe989375da1fb4e63b8fc9c9f6477a9522696b406f8cce998d2a', '___mb_cur_max'),
)
PRIVATE_SELECTION = (
    ('handler.obj', '__callnewh'), ('cvt.obj', '__cftoe'),
    ('87cdisp.obj', '__cintrindisp2'), ('stdargv.obj', '__setargv'),
    ('cfout.obj', '__fltout'), ('tzset.obj', '__tzset'),
)
START, END = 0x525c1c, 0x525e2c
REFERENCE_COUNTS = {'handler.obj': 4, 'cvt.obj': 5, '87cdisp.obj': 6,
                    'stdargv.obj': 1, 'cfout.obj': 9, 'tzset.obj': 41}


def inputs(root=ROOT):
    """Read locked archives for evidence only; produce no extracted linker input."""
    library = (toolchain(root) / 'lib/LIBC.LIB').read_bytes()
    records = {offset: raw for offset, _, raw in archive_records(library)}
    result = {}
    for name, offset, fingerprint, section, _, size, _ in MEMBERS:
        raw = records.get(offset)
        if raw is None or sha(raw) != fingerprint:
            raise ValueError('Pinned private BSS archive member differs: ' + name)
        c = Coff(raw)
        s = c.sections[section - 1]
        if s['size'] != size or not s['flags'] & 0x80 or s['flags'] & 0x60 or s['data'] or s['relocations']:
            raise ValueError('Private runtime BSS is not a complete virtual-zero contribution')
        result[name] = c
    providers = json.loads((root / 'decomp/runtime_providers.json').read_text())['functions']
    return result, {f['symbol_name']: f for f in providers}, sha(library)


def selection_arguments(root=ROOT):
    """Select real locked members; no archive extraction or object generation."""
    members, _, _ = inputs(root)
    library = (toolchain(root) / 'lib/LIBC.LIB').read_bytes()
    records = {offset: raw for offset, _, raw in archive_records(library)}
    selected = []
    for name, offset, fingerprint, symbol in LOCALE_SELECTION:
        raw = records.get(offset)
        if raw is None or sha(raw) != fingerprint:
            raise ValueError('Pinned locale selection member differs: ' + name)
        members[name] = Coff(raw)
        selected.append((name, symbol, False))
    selected.extend((name, symbol, True) for name, symbol in PRIVATE_SELECTION)
    result = []
    for name, symbol, function in selected:
        definitions = [s for s in members[name].symbols.values() if s['name'] == symbol]
        if len(definitions) != 1:
            raise ValueError('Missing or ambiguous runtime selection root: ' + symbol)
        definition = definitions[0]
        if (definition['storage'] != 2 or definition['section'] <= 0 or
                bool(definition['type'] & 0x20) != function or
                bool(members[name].sections[definition['section']-1]['flags'] & 0x20) != function):
            raise ValueError('Incorrect runtime selection root identity: ' + symbol)
        result.append('/INCLUDE:' + symbol)
    return tuple(result)


def audit_lane(raw, members, providers, symbols=None):
    """Infer every BSS base from real code operands and audit all incoming fixups.

    Complete nonrelocated instruction bytes are checked. External code relocation
    identities remain the responsibility of the existing library/link audits;
    this check grants no function match or high-level source credit.
    """
    image = pefile.PE(data=raw)
    base = image.OPTIONAL_HEADER.ImageBase
    fixups = relocated_operands(image)
    rows, incoming = [], set()
    for name, _, _, bss, old_address, size, anchors in MEMBERS:
        c = members[name]
        placements = {}
        for symbol, provider in anchors:
            definitions = [s for s in c.symbols.values() if s['name'] == symbol]
            if len(definitions) != 1 or definitions[0]['section'] <= 0:
                raise ValueError('Missing library code anchor: ' + symbol)
            definition = definitions[0]
            section = definition['section']
            f = providers[provider]
            if symbols is None:
                address = base + f['rva']
                if sha(image.get_data(f['rva'], f['byte_size'])) != f['routine_sha256']:
                    raise ValueError('Authenticated runtime anchor differs: ' + provider)
            else:
                item = symbols.get(symbol)
                if not item or item['owner'] != 'LIBC:' + name or not item['function']:
                    raise ValueError('Incorrect private runtime code owner: ' + symbol)
                address = item['address']
            start = address - definition['value']
            if section in placements and placements[section] != start:
                raise ValueError('Conflicting complete library code contribution')
            placements[section] = start
        for section, address in placements.items():
            s = c.sections[section - 1]
            actual = image.get_data(address - base, s['size'])
            operands = {i for off, _, _ in s['relocations'] for i in range(off, off + 4)}
            if (not s['flags'] & 0x20 or len(actual) != s['size'] or
                    any(a != b for i, (a, b) in enumerate(zip(actual, s['data'])) if i not in operands)):
                raise ValueError('Complete private runtime code contribution differs: ' + name)
        candidates, references = set(), []
        for section, address in placements.items():
            s = c.sections[section - 1]
            for offset, target, kind in s['relocations']:
                definitions = [x for x in c.symbols.values() if x['name'] == target and x['section'] == bss]
                if not definitions:
                    continue
                if len(definitions) != 1 or kind != 6:
                    raise ValueError('Unsupported private BSS operand')
                definition = definitions[0]
                addend = struct.unpack_from('<I', s['data'], offset)[0]
                site = address - base + offset
                if site not in fixups:
                    raise ValueError('Private BSS operand lacks HIGHLOW relocation')
                value = image.get_dword_at_rva(site)
                start = (value - addend - definition['value']) & 0xffffffff
                if not 0 <= definition['value'] + addend < size:
                    raise ValueError('Private BSS reference escapes its complete contribution')
                candidates.add(start)
                references.append((site, value))
        if len(candidates) != 1 or len(references) != REFERENCE_COUNTS[name]:
            raise ValueError('Private BSS address/reference correspondence differs: ' + name)
        start = candidates.pop()
        if symbols is None and start != old_address:
            raise ValueError('Authenticated original private BSS address differs: ' + name)
        flags = c.sections[bss - 1]['flags']
        alignment_code = (flags >> 20) & 15
        if not 1 <= alignment_code <= 14 or start % (1 << (alignment_code - 1)):
            raise ValueError('Private BSS contribution alignment differs')
        alignment = 1 << (alignment_code - 1)
        section = image.get_section_by_rva(start - base)
        if (section is None or section.Name.rstrip(b'\0') != b'.data' or
                section.Characteristics != 0xc0000040 or
                start - base < section.VirtualAddress + section.SizeOfRawData or
                start - base + size > section.VirtualAddress + section.Misc_VirtualSize or
                any(start - base - 3 <= r < start - base + size for r in fixups)):
            raise ValueError('Private BSS is outside writable relocation-free loader zeros')
        if symbols is not None:
            for definition in c.symbols.values():
                if definition['section'] != bss or definition['storage'] != 2:
                    continue
                item = symbols.get(definition['name'])
                if (not item or item['owner'] != 'LIBC:' + name or item['function'] or
                        item['address'] != start + definition['value']):
                    raise ValueError('Incorrect private runtime data owner/address')
            for symbol, item in symbols.items():
                if start <= item['address'] < start + size and not item['owner'].startswith('LIBC:'):
                    raise ValueError('Game or foreign symbol overlaps private runtime BSS: ' + symbol)
        incoming.update(site for site, _ in references)
        rows.append(dict(member=name, address=start, size=size, alignment=alignment, references=len(references)))
    spans = sorted((r['address'], r['address'] + r['size']) for r in rows)
    if any(a[1] > b[0] for a, b in zip(spans, spans[1:])):
        raise ValueError('Private runtime BSS contributions overlap')
    lo, hi = spans[0][0], spans[-1][1]
    ordered = sorted(rows, key=lambda r: r['address'])
    for a, b in zip(ordered, ordered[1:]):
        end = a['address'] + a['size']
        if b['address'] != ((end + b['alignment'] - 1) & -b['alignment']):
            raise ValueError('Private BSS contributions are separated by unexplained storage')
    actual_incoming = {site for site in fixups if lo <= image.get_dword_at_rva(site) < hi}
    if actual_incoming != incoming:
        raise ValueError('Private BSS incoming reference inventory differs')
    # Gaps are natural linker alignment, not new source storage. Audit them too.
    if any(lo - base - 3 <= site < hi - base for site in fixups):
        raise ValueError('Relocation overlaps private BSS alignment gaps')
    return dict(members=rows, contribution_bytes=sum(r['size'] for r in rows),
                span_bytes=hi - lo, alignment_bytes=hi - lo - sum(r['size'] for r in rows),
                references=len(incoming), start=lo, end=hi)


def verify_linked(original, linked, symbols):
    members, providers, fingerprint = inputs()
    before = audit_lane(original, members, providers)
    after = audit_lane(linked, members, providers, symbols)
    original_positions = {r['member']: r['address'] - START for r in before['members']}
    relative = all(r['address'] - after['start'] == original_positions[r['member']] for r in after['members'])
    original_order = [r['member'] for r in sorted(before['members'], key=lambda r: r['address'])]
    linked_order = [r['member'] for r in sorted(after['members'], key=lambda r: r['address'])]
    return dict(library_sha256=fingerprint, original=before, linked=after,
                original_member_order=linked_order == original_order,
                original_relative_layout=relative, exact_original_placement=all(
                    r['address'] == START + original_positions[r['member']] for r in after['members']),
                source_reconstruction_credit=0, library_objects_extracted_for_linking=0)


def verify_production_linked(original, linked, symbols):
    """Require recovered member order while retaining diagnostic old-image reads."""
    result = verify_linked(original, linked, symbols)
    if result.get('original_member_order') is not True:
        raise ValueError('Private runtime BSS member order differs from original')
    return result
