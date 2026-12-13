"""Check the source-built writable flare/projection/path data relationship."""
import argparse
import json
from pathlib import Path
import struct

from matching_build import ROOT, input_hashes
from matching_core import Coff, sha
from windows_tracking import inside, inventory, load_target, pe_inventory

SOURCE = 'decomp/src/race.c'
HEADER = 'decomp/include/race_scene_init.h'
BASE_VA = 0x498448
FIELDS = {'_g_sceneFlareMeshPrefix': (0, 48),
          '_g_raceProjectionScaleX498478': (48, 4),
          '_g_raceProjectionScaleY49847C': (52, 4),
          '_g_racePathIntervals498480': (56, 28)}
WORDS = (1, 1, 0, 0, 0, 7, 0, 0, 0, 16384, 16384, 0,
         6553500, 6553500, 6, 20, 2, 4, 12, 9, 12)


def render():
    return struct.pack('<21i', *WORDS)


def compiled_span(coff):
    """Keep ordinary canonical C symbols; enforce their physical contribution."""
    fields = {}
    for name in FIELDS:
        definitions = [s for s in coff.symbols.values()
                       if s['name'] == name and (s['section'] != 0 or s['value'])]
        if len(definitions) != 1:
            raise ValueError('Missing or ambiguous scene storage definition: ' + name)
        symbol = definitions[0]
        if symbol['section'] <= 0 or symbol['type'] != 0 or symbol['storage'] != 2:
            raise ValueError('Scene fields require ordinary external data storage')
        fields[name] = symbol
    first = fields['_g_sceneFlareMeshPrefix']
    section = coff.sections[first['section'] - 1]
    if (section['flags'] & 0xc0000040 != 0xc0000040
            or section['flags'] & 0x200000a0
            or len(section['data']) != section['size']):
        raise ValueError('Scene span requires initialized writable non-code data')
    start = first['value']
    end = start + len(render())
    if start < 0 or end > section['size']:
        raise ValueError('Scene span exceeds its complete compiled contribution')
    for name, (offset, size) in FIELDS.items():
        symbol = fields[name]
        if (symbol['section'] != first['section'] or symbol['value'] != start + offset
                or offset + size > len(render())):
            raise ValueError('Scene field adjacency differs: ' + name)
    if any(start - 3 <= offset < end for offset, _, _ in section['relocations']):
        raise ValueError('Scene numeric span must contain no pointer relocations')
    if any(s['storage'] == 2 and s['section'] == first['section']
           and start <= s['value'] < end and s['name'] not in FIELDS
           for s in coff.symbols.values()):
        raise ValueError('Unexpected external storage inside scene span')
    data = section['data'][start:end]
    if data != render():
        raise ValueError('Compiled scene numeric initializer differs')
    return data


def validate(root=ROOT, manifest_path=None):
    target, original = load_target(root)
    _, sections = pe_inventory(original)
    rva = BASE_VA - int(target['image_base'], 16)
    section = next(s for s in sections if s['rva'] <= rva and
                   rva + len(render()) <= s['rva'] + s['raw_size'])
    nt = struct.unpack_from('<I', original, 60)[0]
    optional_size = struct.unpack_from('<H', original, nt + 20)[0]
    flags = struct.unpack_from('<I', original, nt + 24 + optional_size + 40 * sections.index(section) + 36)[0]
    if flags & 0xc0000040 != 0xc0000040 or flags & 0x200000a0:
        raise ValueError('Original scene data is not writable initialized non-code storage')
    offset = section['raw_offset'] + rva - section['rva']
    if original[offset:offset + len(render())] != render():
        raise ValueError('Authenticated original scene initializer differs')
    config = json.loads((root / 'decomp/matching.json').read_text())
    for name, (offset, _) in FIELDS.items():
        binding = config['global_symbols'].get(name)
        if (not binding or binding['va'] != BASE_VA + offset
                or not inside(root, binding['evidence']).is_file()):
            raise ValueError('Scene address correspondence/evidence differs: ' + name)
    result = dict(initialized_bytes=len(render()), data_va=hex(BASE_VA),
                  source=SOURCE, fields=len(FIELDS), sha256=sha(render()),
                  compiled=False, exact_executable_equality=False)
    if manifest_path is None:
        return result
    path = Path(manifest_path).resolve()
    if not path.is_relative_to((root / 'build/matching').resolve()):
        raise ValueError('Scene storage requires a production matching manifest')
    raw = path.read_bytes()
    manifest = json.loads(raw)
    required = {f['source_path'] for f in inventory(root) if f['analysis_stage'] == 'reconstructed'}
    if (set(manifest['objects']) != required or manifest['inputs'] != input_hashes(root)
            or manifest['toolchain_lock'] != sha((root / 'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Scene storage requires every fresh complete owner and pinned inputs')
    owner = None
    owner_hash = None
    for source, item in manifest['objects'].items():
        if item['exit_code'] != 0 or not item['sha256']:
            raise ValueError('Scene storage requires compiling complete owners')
        data = inside(root, item['object']).read_bytes()
        if sha(data) != item['sha256']:
            raise ValueError('Scene storage owner object differs from manifest')
        coff = Coff(data)
        if source == SOURCE:
            owner, owner_hash = coff, sha(data)
        else:
            if any(s['name'] in FIELDS and (s['section'] != 0 or s['value'])
                   for s in coff.symbols.values()):
                raise ValueError('Duplicated scene storage in ' + source)
    if owner is None or compiled_span(owner) != render():
        raise ValueError('Missing complete scene data owner')
    result.update(compiled=True, manifest_sha256=sha(raw), source_object_sha256=owner_hash)
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest', type=Path)
    args = parser.parse_args()
    print(json.dumps(validate(manifest_path=args.manifest), indent=2))
