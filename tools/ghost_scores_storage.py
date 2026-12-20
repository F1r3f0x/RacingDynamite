"""Authenticate the numeric style/score overlap and all complete native consumers."""
import argparse
import json
from pathlib import Path
import struct

from matching_build import ROOT, input_hashes
from matching_core import Coff, sha
from windows_tracking import inside, inventory, load_target, pe_inventory

SOURCE = 'decomp/src/race_ghost_save.c'
HEADER = 'decomp/include/race_ghost_scores.h'
BASE_VA = 0x492a08
SYMBOL = '_g_raceGhostStyleScores'
LEGACY_VIEW = '_g_ghostSavePointWords'
SCORE_OFFSET = 28
CONSUMERS = {
    SOURCE: ('_Race_SaveGhostAndStandings', 1, SCORE_OFFSET),
    'decomp/src/race_results_ui.c': ('_Race_UpdateResultsUi', 12, SCORE_OFFSET),
    'decomp/src/race_physics_tick.c': ('_Race_UpdateVehiclePhysics', 1, 0),
    'decomp/src/race_vehicle_contacts.c': ('_Race_ResolveVehicleContacts', 1, 0),
}


def render():
    return struct.pack('<4d8i', 1.0, 1.15, 1.3, 1.3, 10, 7, 5, 3, 2, 1, 3, 7)


def storage_definitions(coff, name):
    return [s for s in coff.symbols.values()
            if s['name'] == name and (s['section'] != 0 or s['value'])]


def compiled_span(coff):
    definitions = storage_definitions(coff, SYMBOL)
    if len(definitions) != 1:
        raise ValueError('Missing or ambiguous style/score storage definition')
    first = definitions[0]
    if first['section'] <= 0 or first['type'] != 0 or first['storage'] != 2:
        raise ValueError('Style/score span requires ordinary external data storage')
    if storage_definitions(coff, LEGACY_VIEW):
        raise ValueError('Legacy score view must not have duplicate backing storage')
    section = coff.sections[first['section'] - 1]
    if (section['flags'] & 0xc0000040 != 0xc0000040
            or section['flags'] & 0x200000a0
            or len(section['data']) != section['size']):
        raise ValueError('Style/score span requires initialized writable non-code data')
    start = first['value']
    end = start + len(render())
    if start < 0 or end > section['size']:
        raise ValueError('Style/score span exceeds its complete compiled contribution')
    if any(start - 3 <= offset < end for offset, _, _ in section['relocations']):
        raise ValueError('Style/score numeric span must contain no pointer relocations')
    if any(s['storage'] == 2 and s['section'] == first['section']
           and start <= s['value'] < end and s['name'] != SYMBOL
           for s in coff.symbols.values()):
        raise ValueError('Unexpected external storage inside style/score span')
    data = section['data'][start:end]
    if data != render():
        raise ValueError('Compiled style/score initializer or physical overlap differs')
    return data


def compiled_consumer(coff, source):
    name, count, addend = CONSUMERS[source]
    code, refs = coff.function(name)
    uses = [(offset, kind) for offset, target, kind in refs if target == SYMBOL]
    if len(uses) != count or any(kind != 6 or struct.unpack_from('<I', code, off)[0] != addend
                                 for off, kind in uses):
        raise ValueError('Style/score native address/addend correspondence differs: ' + name)
    if any(target == LEGACY_VIEW for _, target, _ in refs):
        raise ValueError('Native consumer must use the canonical shared span: ' + name)
    return count


def validate(root=ROOT, manifest_path=None):
    target, original = load_target(root)
    _, sections = pe_inventory(original)
    rva = BASE_VA - int(target['image_base'], 16)
    owners = [s for s in sections if s['rva'] <= rva
              and rva + len(render()) <= s['rva'] + s['raw_size']]
    if len(owners) != 1:
        raise ValueError('Original style/score span requires one file-backed section')
    section = owners[0]
    nt = struct.unpack_from('<I', original, 60)[0]
    optional_size = struct.unpack_from('<H', original, nt + 20)[0]
    flags = struct.unpack_from('<I', original, nt + 24 + optional_size + 40 * sections.index(section) + 36)[0]
    if flags & 0xc0000040 != 0xc0000040 or flags & 0x200000a0:
        raise ValueError('Original style/score data must be writable initialized non-code storage')
    offset = section['raw_offset'] + rva - section['rva']
    if original[offset:offset + len(render())] != render():
        raise ValueError('Authenticated original style/score initializer differs')
    config = json.loads((root / 'decomp/matching.json').read_text())
    for name, address in [(SYMBOL, BASE_VA), (LEGACY_VIEW, BASE_VA + SCORE_OFFSET)]:
        binding = config['global_symbols'].get(name)
        if (not binding or binding['va'] != address
                or not inside(root, binding['evidence']).is_file()):
            raise ValueError('Style/score address correspondence/evidence differs: ' + name)
    result = dict(initialized_bytes=len(render()), newly_recovered_bytes=28,
                  score_view_offset=SCORE_OFFSET, data_va=hex(BASE_VA), source=SOURCE,
                  sha256=sha(render()), compiled=False, exact_executable_equality=False)
    if manifest_path is None:
        return result
    path = Path(manifest_path).resolve()
    if not path.is_relative_to((root / 'build/matching').resolve()):
        raise ValueError('Style/score storage requires a production matching manifest')
    raw = path.read_bytes()
    manifest = json.loads(raw)
    required = {f['source_path'] for f in inventory(root) if f['analysis_stage'] == 'reconstructed'}
    if (set(manifest['objects']) != required or manifest['inputs'] != input_hashes(root)
            or manifest['toolchain_lock'] != sha((root / 'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Style/score storage requires every fresh complete owner and pinned inputs')
    owner_hash = None
    consumers = 0
    for source, item in manifest['objects'].items():
        if item['exit_code'] != 0 or not item['sha256']:
            raise ValueError('Style/score storage requires compiling complete owners')
        data = inside(root, item['object']).read_bytes()
        if sha(data) != item['sha256']:
            raise ValueError('Style/score owner object differs from manifest')
        coff = Coff(data)
        if source == SOURCE:
            compiled_span(coff)
            owner_hash = sha(data)
        elif storage_definitions(coff, SYMBOL) or storage_definitions(coff, LEGACY_VIEW):
            raise ValueError('Duplicated style/score backing in ' + source)
        if source in CONSUMERS:
            consumers += compiled_consumer(coff, source)
    if owner_hash is None or consumers != sum(v[1] for v in CONSUMERS.values()):
        raise ValueError('Missing complete style/score owner or native consumer')
    result.update(compiled=True, native_references=consumers,
                  manifest_sha256=sha(raw), source_object_sha256=owner_hash)
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest', type=Path)
    args = parser.parse_args()
    print(json.dumps(validate(manifest_path=args.manifest), indent=2))
