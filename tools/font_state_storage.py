"""Authenticate the writable font flag/context/signature span and complete consumers."""
import argparse
import json
from pathlib import Path
import struct
from matching_build import ROOT, input_hashes
from matching_core import Coff, sha, compare_function
from windows_tracking import inside, inventory, load_target, pe_inventory
SOURCE = 'decomp/src/font.c'
HEADER = 'decomp/include/geputget.h'
BASE_VA = 0x4ba6c4
VERSION = b'Font 1.00.2\0'
SYMBOL = '_g_fontSystemInitialized'
BACKINGS = {'_g_fontVersion': -len(VERSION), SYMBOL: 0, '_g_fontStrings': 4}
LEGACY_VIEWS = {'_g_fontSystemData': BASE_VA, '_g_fontExitContext': BASE_VA+4,
                '_g_fontFileSignature': BASE_VA+16}
CONSUMERS = {'_Font_InitSystem': [0,0,4], '_Font_Shutdown': [0,0], '_Font_Parse': [0,16]}

def render():
    return struct.pack('<I11sB4s', 0, b'fontExit()', 0, b'LFT\0')

def storage_definitions(coff, name):
    return [s for s in coff.symbols.values()if s['name']==name and(s['section']!=0 or s['value'])]

def compiled_span(coff):
    offsets = {}
    for name, relative in BACKINGS.items():
        definitions = storage_definitions(coff, name)
        if len(definitions) != 1:
            raise ValueError('Missing or ambiguous font state storage definition: ' + name)
        entry = definitions[0]
        if entry['section'] <= 0 or entry['type'] != 0 or entry['storage'] != 2:
            raise ValueError('Font state requires ordinary external data storage')
        offsets[name] = (entry['section'], entry['value'] - relative)
    if len(set(offsets.values())) != 1:
        raise ValueError('Font initializer relative layout differs')
    section_id, state_offset = offsets[SYMBOL]
    if any(storage_definitions(coff, name) for name in LEGACY_VIEWS):
        raise ValueError('Legacy font views must not have separate backing storage')
    section=coff.sections[section_id-1]
    if(section['flags']&0xc0000040!=0xc0000040 or section['flags']&0x200000a0
       or len(section['data'])!=section['size']):
        raise ValueError('Font state requires initialized writable non-code data')
    start=state_offset-len(VERSION);end=start+len(VERSION)+len(render())
    if start<0 or end>section['size']:raise ValueError('Font state exceeds its complete compiled contribution')
    if any(start-3<=o<end for o,_,_ in section['relocations']):
        raise ValueError('Font state cannot contain pointer relocations')
    if any(s['storage']==2 and s['section']==section_id and start<=s['value']<end and s['name'] not in BACKINGS for s in coff.symbols.values()):
        raise ValueError('Unexpected external storage inside font state')
    data=section['data'][start:end]
    if data!=VERSION+render():raise ValueError('Compiled font initializer or relative layout differs')
    return data[len(VERSION):]

def compiled_consumers(coff):
    count = 0
    for name, fields in CONSUMERS.items():
        code, refs = coff.function(name)
        actual = [(target, kind, struct.unpack_from('<I', code, pos)[0])
                  for pos, target, kind in refs if target in BACKINGS]
        if any(target in LEGACY_VIEWS for _, target, _ in refs):
            raise ValueError('Native font consumer uses a separate legacy view')
        expected = [(SYMBOL, 6, 0) if offset == 0 else ('_g_fontStrings', 6, offset-4)
                    for offset in fields]
        if actual != expected:
            raise ValueError('Native font consumer address/addend differs: ' + name)
        count += len(fields)
    return count

def verify_consumers(root,target,original,coff,config):
    from verify_matching import address_correspondences,placed_region
    functions=inventory(root);mapped=address_correspondences(root,target,functions,config['global_symbols']);_,sections=pe_inventory(original)
    for symbol in CONSUMERS:
        fn=next(f for f in functions if '_'+f['symbol_name']==symbol)
        if fn['source_path']!=SOURCE or fn['code_ranges']!=[dict(rva=fn['rva'],byte_size=fn['byte_size'])]:
            raise ValueError('Font state consumer requires its complete original region')
        rva=fn['rva'];size=fn['byte_size'];va=int(target['image_base'],16)+rva
        section=next(s for s in sections if s['rva']<=rva and rva+size<=s['rva']+s['raw_size'])
        offset=section['raw_offset']+rva-section['rva'];(code,refs),resolved=placed_region(coff,symbol,va,size,mapped)
        result=compare_function(original[offset:offset+size],code,va,refs,resolved)
        if result['state']!='relocation_match':raise ValueError('Complete native font consumer differs: '+symbol)

def validate(root=ROOT, manifest_path=None):
    target, original = load_target(root)
    _, sections = pe_inventory(original)
    rva = BASE_VA - len(VERSION) - int(target['image_base'], 16)
    initializer = VERSION + render()
    owners = [s for s in sections if s['rva'] <= rva
              and rva + len(initializer) <= s['rva'] + s['raw_size']]
    if len(owners) != 1:
        raise ValueError('Original font state span requires one file-backed section')
    section = owners[0]
    nt = struct.unpack_from('<I', original, 60)[0]
    optional_size = struct.unpack_from('<H', original, nt + 20)[0]
    flags = struct.unpack_from('<I', original, nt + 24 + optional_size + 40 * sections.index(section) + 36)[0]
    if flags & 0xc0000040 != 0xc0000040 or flags & 0x200000a0:
        raise ValueError('Original font state data must be writable initialized non-code storage')
    offset = section['raw_offset'] + rva - section['rva']
    if original[offset:offset + len(initializer)] != initializer:
        raise ValueError('Authenticated original font state initializer differs')
    config = json.loads((root / 'decomp/matching.json').read_text())
    for name, address in [(n, BASE_VA + off) for n, off in BACKINGS.items()] + list(LEGACY_VIEWS.items()):
        binding = config['global_symbols'].get(name)
        if (not binding or binding['va'] != address
                or not inside(root, binding['evidence']).is_file()):
            raise ValueError('Font state address correspondence/evidence differs: ' + name)
    result = dict(initialized_bytes=len(render()), version_bytes=len(VERSION), data_va=hex(BASE_VA), source=SOURCE,
                  context_offset=4, signature_offset=16, backward_signature_prefix=render()[13:16].hex(),
                  sha256=sha(render()), compiled=False, exact_executable_equality=False)
    if manifest_path is None:
        return result
    path = Path(manifest_path).resolve()
    if not path.is_relative_to((root / 'build/matching').resolve()):
        raise ValueError('Font state storage requires a production matching manifest')
    raw = path.read_bytes()
    manifest = json.loads(raw)
    required = {f['source_path'] for f in inventory(root) if f['analysis_stage'] == 'reconstructed'}
    if (set(manifest['objects']) != required or manifest['inputs'] != input_hashes(root)
            or manifest['toolchain_lock'] != sha((root / 'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Font state storage requires every fresh complete owner and pinned inputs')
    owner_hash = None
    consumers = 0
    for source, item in manifest['objects'].items():
        if item['exit_code'] != 0 or not item['sha256']:
            raise ValueError('Font state storage requires compiling complete owners')
        data = inside(root, item['object']).read_bytes()
        if sha(data) != item['sha256']:
            raise ValueError('Font state owner object differs from manifest')
        coff = Coff(data)
        if source == SOURCE:
            compiled_span(coff)
            owner_hash = sha(data)
        elif any(storage_definitions(coff, name) for name in (*BACKINGS, *LEGACY_VIEWS)):
            raise ValueError('Duplicated font state backing in ' + source)
        if source == SOURCE:
            consumers += compiled_consumers(coff)
            verify_consumers(root, target, original, coff, config)
    if owner_hash is None or consumers != sum(len(v)for v in CONSUMERS.values()):
        raise ValueError('Missing complete font state owner or native consumer')
    result.update(compiled=True, native_references=consumers,
                  manifest_sha256=sha(raw), source_object_sha256=owner_hash)
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest', type=Path)
    args = parser.parse_args()
    print(json.dumps(validate(manifest_path=args.manifest), indent=2))
