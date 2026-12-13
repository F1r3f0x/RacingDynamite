"""Authenticate private spatial-sound numbers without claiming a function match."""
import argparse
from collections import Counter
import json
from pathlib import Path
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_MEM
import pefile

from matching_build import ROOT, input_hashes
from matching_core import Coff, sha
from windows_tracking import inside, inventory, load_target
from race_native_assets import PRIVATE

SOURCE = 'decomp/src/race.c'
BODY = '_Race_PlaySpatialSound'
RVA, SIZE = 0x3e710, 673
BODY_HASH = 'bd0ebb9ee30780cc545b831f80df4a96fb526a4482c8266e07fd9a29cfe4ae23'
BASE = 0x47a868
FIELDS = tuple(('?kSpatial' + name + '@?1??Race_PlaySpatialSound@@9@9', offset)
               for name, offset in (('Zero', 0), ('DistanceScale', 8), ('Radius', 16), ('Attenuation', 24)))
# This operand is also authenticated in the complete race readonly contribution.
(TIMER,) = (name for name, offset, address, value in PRIVATE
            if (offset, address, value) == (3296, BASE - 8, 120.0))
ANCHORS = ('_g_raceLoadingProgressFactor', '_g_raceSmokeMinimumSpeed')
EXPECTED = Counter({(FIELDS[0][0], 'fcom'): 2, (FIELDS[1][0], 'fmul'): 4,
                    (FIELDS[2][0], 'fld'): 2, (FIELDS[2][0], 'fsubr'): 2,
                    (FIELDS[3][0], 'fmul'): 2, (TIMER, 'fcomp'): 1})
READONLY = 0x40000040
FLAGS = 0xe00000e0


def render():
    return struct.pack('<4d', 0.0, 0.8, 1500.0, 1.0 / 1500.0)


def definition(coff, name):
    matches = [s for s in coff.symbols.values() if s['name'] == name and (s['section'] or s['value'])]
    if len(matches) != 1 or matches[0]['section'] <= 0 or matches[0]['type'] != 0:
        raise ValueError('Missing/ambiguous spatial numeric definition: ' + name)
    return matches[0]


def compiled_storage(coff):
    first = definition(coff, FIELDS[0][0])
    section = coff.sections[first['section'] - 1]
    if (section['flags'] & FLAGS != READONLY or section['flags'] & 0x1000
            or len(section['data']) != section['size'] or section['relocations']):
        raise ValueError('Spatial numbers require a complete ordinary readonly pointer-free contribution')
    start, end = first['value'], first['value'] + 32
    if start < 0 or end > section['size'] or section['data'][start:end] != render():
        raise ValueError('Spatial numeric initializer or relative layout differs')
    for name, offset in FIELDS:
        field = definition(coff, name)
        if field['storage'] != 3 or field['section'] != first['section'] or field['value'] != start + offset:
            raise ValueError('Spatial private numeric field differs: ' + name)
    names = {name for name, _ in FIELDS}
    if any(s['section'] == first['section'] and start <= s['value'] < end
           and s['name'] not in names for s in coff.symbols.values()):
        raise ValueError('Foreign storage inside spatial numeric span')
    timer = definition(coff, TIMER)
    if (timer['storage'] != 3 or timer['section'] != first['section']
            or section['data'][timer['value']:timer['value'] + 8] != struct.pack('<d', 120.0)):
        raise ValueError('Spatial timer numeric identity differs')
    return first, section, timer


def compiled_consumers(coff):
    code, refs = coff.function(BODY)
    dis = Cs(CS_ARCH_X86, CS_MODE_32)
    dis.detail = True
    instructions = list(dis.disasm(code, 0))
    if sum(i.size for i in instructions) != len(code):
        raise ValueError('Incomplete spatial source consumer decode')
    slots = {i.address + i.disp_offset: i for i in instructions if i.disp_size == 4}
    names = {name for name, _ in FIELDS} | {TIMER}
    observed = Counter()
    for offset, name, kind in refs:
        if name not in names:
            continue
        ins = slots.get(offset)
        if (kind != 6 or ins is None or struct.unpack_from('<I', code, offset)[0]
                or not any(op.type == X86_OP_MEM and op.size == 8 for op in ins.operands)):
            raise ValueError('Spatial numeric operand/relocation differs')
        observed[name, ins.mnemonic] += 1
    if observed != EXPECTED:
        raise ValueError('Spatial numeric consumer identities/counts differ')
    return sum(observed.values())


def readonly(image, rva, size):
    section = image.get_section_by_rva(rva)
    data = image.get_data(rva, size)
    if (section is None or section.Characteristics & FLAGS != READONLY
            or rva + size > section.VirtualAddress + min(section.SizeOfRawData, section.Misc_VirtualSize)
            or len(data) != size):
        raise ValueError('Spatial numbers require file-backed readonly non-code storage')
    image.parse_data_directories(directories=[5])
    if any(e.type and rva - 3 <= e.rva < rva + size
           for block in getattr(image, 'DIRECTORY_ENTRY_BASERELOC', []) for e in block.entries):
        raise ValueError('Spatial numeric contribution contains a base fixup')
    return data


def authenticate(original):
    image = pefile.PE(data=original)
    base = image.OPTIONAL_HEADER.ImageBase
    if (readonly(image, BASE - base, 32) != render()
            or readonly(image, BASE - base - 8, 8) != struct.pack('<d', 120.0)
            or sha(image.get_data(RVA, SIZE)) != BODY_HASH):
        raise ValueError('Original spatial numeric/code evidence differs')
    addresses = {BASE + offset: name for name, offset in FIELDS}
    addresses[BASE - 8] = TIMER
    dis = Cs(CS_ARCH_X86, CS_MODE_32)
    dis.detail = True
    decoded = {i.address + i.disp_offset: i for i in dis.disasm(image.get_data(RVA, SIZE), base + RVA)
               if i.disp_size == 4}
    observed = Counter()
    for block in image.DIRECTORY_ENTRY_BASERELOC:
        for entry in block.entries:
            if entry.type != 3:
                continue
            value = struct.unpack('<I', image.get_data(entry.rva, 4))[0]
            if not BASE - 8 <= value < BASE + 32:
                continue
            ins = decoded.get(base + entry.rva)
            if value not in addresses or ins is None or not any(op.type == X86_OP_MEM and op.size == 8 for op in ins.operands):
                raise ValueError('Foreign original reference into spatial numeric span')
            observed[addresses[value], ins.mnemonic] += 1
    if observed != EXPECTED:
        raise ValueError('Original spatial numeric reference evidence differs')
    return image


def validate(root=ROOT, manifest_path=None):
    _, original = load_target(root)
    authenticate(original)
    config = json.loads((root / 'decomp/matching.json').read_text())['global_symbols']
    for name, va in [(name, BASE + offset) for name, offset in FIELDS] + [(TIMER, BASE - 8)]:
        if name not in config or config[name]['va'] != va or not inside(root, config[name]['evidence']).is_file():
            raise ValueError('Spatial numeric correspondence/evidence differs: ' + name)
    result = dict(initialized_bytes=32, independent_timer_bytes=8, native_references=13,
                  source=SOURCE, compiled=False, function_match_certified=False, exact_executable_equality=False)
    if manifest_path is None:
        return result
    path = Path(manifest_path).resolve()
    if not path.is_relative_to((root / 'build/matching').resolve()):
        raise ValueError('Spatial numeric check requires a production manifest')
    raw = path.read_bytes()
    manifest = json.loads(raw)
    required = {f['source_path'] for f in inventory(root) if f['analysis_stage'] == 'reconstructed'}
    if (set(manifest['objects']) != required or manifest['inputs'] != input_hashes(root)
            or manifest['toolchain_lock'] != sha((root / 'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Spatial numeric check requires all fresh complete owners and pinned inputs')
    for source, item in manifest['objects'].items():
        if item['exit_code'] or not item['sha256']:
            raise ValueError('Spatial numeric check requires compiling complete owners')
        data = inside(root, item['object']).read_bytes()
        if sha(data) != item['sha256']:
            raise ValueError('Spatial numeric source object differs from manifest')
        coff = Coff(data)
        if source == SOURCE:
            compiled_storage(coff)
            compiled_consumers(coff)
            result.update(compiled=True, source_object_sha256=sha(data), manifest_sha256=sha(raw))
        elif any(name in {n for n, _ in FIELDS} | {TIMER} for s in coff.sections for _, name, _ in s['relocations']):
            raise ValueError('Foreign source references a spatial private numeric name')
    if not result['compiled']:
        raise ValueError('Missing complete spatial numeric owner')
    return result


def verify_linked(original, linked, coff, symbols):
    authenticate(original)
    first, section, timer = compiled_storage(coff)
    compiled_consumers(coff)
    image = pefile.PE(data=linked, fast_load=True)
    anchors = [definition(coff, name) for name in ANCHORS]
    if any(a['section'] != first['section'] or a['storage'] != 2 for a in anchors):
        raise ValueError('Spatial numeric source anchors differ')
    if not anchors[0]['value'] < first['value'] < first['value'] + 32 <= anchors[1]['value']:
        raise ValueError('Spatial source anchors do not bracket the private span')
    bases = set()
    for name, anchor in zip(ANCHORS, anchors):
        placed = symbols[name]
        if placed['function'] or placed['owner'] != 'race.obj':
            raise ValueError('Spatial numeric linked anchor ownership differs')
        bases.add(placed['address'] - anchor['value'])
    if len(bases) != 1:
        raise ValueError('Spatial readonly contribution placement differs')
    [base] = bases
    rva = base - image.OPTIONAL_HEADER.ImageBase
    if readonly(image, rva, section['size']) != section['data']:
        raise ValueError('Complete linked spatial readonly contribution differs')
    return dict(initialized_bytes=32, independent_timer_bytes=8, native_references=13,
                readonly_contribution_bytes=section['size'], linked_rva=rva + first['value'],
                linked_timer_rva=rva + timer['value'], anchors=list(ANCHORS), original_va=hex(BASE),
                exact_executable_equality=False)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest', type=Path)
    args = parser.parse_args()
    print(json.dumps(validate(manifest_path=args.manifest), indent=2))
