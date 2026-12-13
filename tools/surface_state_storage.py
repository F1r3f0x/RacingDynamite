"""Authenticate the writable surface clipper/depth/message span and native views."""
import argparse
import json
from pathlib import Path
import struct

from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_IMM, X86_OP_MEM
from font_state_storage import storage_definitions
from matching_build import ROOT, input_hashes
from matching_core import Coff, sha, compare_function
from windows_tracking import inside, inventory, load_target, pe_inventory

SOURCE = 'decomp/src/surface.c'
BASE_VA = 0x4bac8c
SYMBOL = '_g_nativeSurfaceState'
LEGACY_VIEWS = {'_g_nativeClipper': BASE_VA, '_g_nativeDesktopBitDepth': BASE_VA+4,
                '_g_nativeBackbufferMessage': BASE_VA+8,
                '_g_nativeBackbufferLimitMessage': BASE_VA+40}
# Complete compiled owners: the constructor remains different, but must use
# these exact field views; the other two retain their complete instruction matches.
CONSUMERS = {'_Gfx_SurfaceOpenNative': [4,40,8,40,0,0,0],
             '_Gfx_SurfaceRebuildNative': [40,8], '_Gfx_SurfaceShutdownNative': [0,0]}
ORIGINAL_USES = {'_Gfx_SurfaceOpenNative': [0x45b86b,0x45ba33,0x45bb73,0x45bc2e,0x45bca7,0x45bcd7,0x45bcf7],
                 '_Gfx_SurfaceRebuildNative': [0x45becd,0x45c003],
                 '_Gfx_SurfaceShutdownNative': [0x45c06b,0x45c074]}
MATCHED = {'_Gfx_SurfaceRebuildNative', '_Gfx_SurfaceShutdownNative'}


def render():
    """Semantic initializer only: pointer null, depth8, text and two tail zeros."""
    return struct.pack('<II32s46s2x', 0, 8, b"Backbuffer couldn't be obtained",
                       b'The maximum amount of backbuffers is exceeded')


def compiled_span(coff):
    definitions = storage_definitions(coff, SYMBOL)
    if len(definitions) != 1:
        raise ValueError('Missing or ambiguous surface state storage definition')
    first = definitions[0]
    if first['section'] <= 0 or first['type'] != 0 or first['storage'] != 2:
        raise ValueError('Surface state requires ordinary external data storage')
    if any(storage_definitions(coff, n) for n in LEGACY_VIEWS):
        raise ValueError('Legacy surface views must not have separate backing storage')
    section = coff.sections[first['section']-1]
    if (section['flags'] & 0xc0000040 != 0xc0000040 or section['flags'] & 0x200000a0
            or len(section['data']) != section['size']):
        raise ValueError('Surface state requires initialized writable non-code data')
    start = first['value']; end = start+len(render())
    if start < 0 or end > section['size']:
        raise ValueError('Surface state exceeds its complete compiled contribution')
    if any(start-3 <= o < end for o,_,_ in section['relocations']):
        raise ValueError('Surface state cannot contain pointer relocations')
    if any(s['storage'] == 2 and s['section'] == first['section'] and
           start <= s['value'] < end and s['name'] != SYMBOL for s in coff.symbols.values()):
        raise ValueError('Unexpected external storage inside surface state')
    data = section['data'][start:end]
    if data != render():
        raise ValueError('Compiled surface initializer or relative layout differs')
    return data


def compiled_consumers(coff):
    count = 0
    for name, expected in CONSUMERS.items():
        code, refs = coff.function(name)
        uses = [(o,k) for o,t,k in refs if t == SYMBOL]
        if any(t in LEGACY_VIEWS for _,t,_ in refs):
            raise ValueError('Native surface consumer uses a separate legacy view')
        if (len(uses) != len(expected) or any(k != 6 for _,k in uses) or
                [struct.unpack_from('<I',code,o)[0] for o,_ in uses] != expected):
            raise ValueError('Native surface consumer address/addend differs: '+name)
        count += len(uses)
    return count


def runtime_references(coff):
    count = 0
    for i, section in enumerate(coff.sections):
        name = coff.take(20+i*40,8).rstrip(b'\0')
        if name.startswith(b'.debug') or name == b'.drectve':
            continue
        count += sum(t == SYMBOL for _,t,_ in section['relocations'])
    return count


def verify_consumers(root, target, original, coff, config):
    from verify_matching import address_correspondences, placed_region
    functions = inventory(root)
    mapped = address_correspondences(root,target,functions,config['global_symbols'])
    _, sections = pe_inventory(original)
    decoder = Cs(CS_ARCH_X86,CS_MODE_32); decoder.detail = True
    base = int(target['image_base'],16)
    for symbol, expected in CONSUMERS.items():
        fn = next(f for f in functions if '_'+f['symbol_name'] == symbol)
        if fn['source_path'] != SOURCE or fn['code_ranges'] != [dict(rva=fn['rva'],byte_size=fn['byte_size'])]:
            raise ValueError('Surface state consumer requires its complete original region')
        rva = fn['rva']; size = fn['byte_size']; va = base+rva
        section = next(s for s in sections if s['rva'] <= rva and rva+size <= s['rva']+s['raw_size'])
        offset = section['raw_offset']+rva-section['rva']
        native = original[offset:offset+size]
        decoded = {i.address:i for i in decoder.disasm(native,va)}
        for address, addend in zip(ORIGINAL_USES[symbol],expected):
            instruction = decoded.get(address)
            if instruction is None or not any(
                    op.type == X86_OP_MEM and op.mem.disp == BASE_VA+addend or
                    op.type == X86_OP_IMM and op.imm == BASE_VA+addend
                    for op in instruction.operands):
                raise ValueError('Original surface field operand differs: '+hex(address))
        if symbol in MATCHED:
            (code,refs),resolved = placed_region(coff,symbol,va,size,mapped)
            if compare_function(native,code,va,refs,resolved)['state'] != 'relocation_match':
                raise ValueError('Complete native surface consumer differs: '+symbol)


def validate(root=ROOT, manifest_path=None):
    target, original = load_target(root)
    _, sections = pe_inventory(original)
    rva = BASE_VA-int(target['image_base'],16)
    owners = [s for s in sections if s['rva'] <= rva and rva+len(render()) <= s['rva']+s['raw_size']]
    if len(owners) != 1:
        raise ValueError('Original surface state span requires one file-backed section')
    section = owners[0]
    nt = struct.unpack_from('<I',original,60)[0]
    optional_size = struct.unpack_from('<H',original,nt+20)[0]
    flags = struct.unpack_from('<I',original,nt+24+optional_size+40*sections.index(section)+36)[0]
    if flags != 0xc0000040:
        raise ValueError('Original surface state requires writable initialized non-code storage')
    offset = section['raw_offset']+rva-section['rva']
    if original[offset:offset+len(render())] != render():
        raise ValueError('Authenticated original surface state initializer differs')
    config = json.loads((root/'decomp/matching.json').read_text())
    for name,address in [(SYMBOL,BASE_VA),*LEGACY_VIEWS.items()]:
        binding = config['global_symbols'].get(name)
        if not binding or binding['va'] != address or not inside(root,binding['evidence']).is_file():
            raise ValueError('Surface state address correspondence/evidence differs: '+name)
    result = dict(initialized_bytes=len(render()), data_va=hex(BASE_VA), source=SOURCE,
                  desktop_offset=4,message_offsets=[8,40],tail_alignment_bytes=2,
                  sha256=sha(render()),compiled=False,exact_executable_equality=False)
    if manifest_path is None:
        return result
    path = Path(manifest_path).resolve()
    if not path.is_relative_to((root/'build/matching').resolve()):
        raise ValueError('Surface state storage requires a production matching manifest')
    raw = path.read_bytes(); manifest = json.loads(raw)
    required = {f['source_path'] for f in inventory(root) if f['analysis_stage'] == 'reconstructed'}
    if (set(manifest['objects']) != required or manifest['inputs'] != input_hashes(root) or
            manifest['toolchain_lock'] != sha((root/'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Surface state requires every fresh complete owner and pinned inputs')
    owner_hash = None; consumers = 0
    for source,item in manifest['objects'].items():
        if item['exit_code'] != 0 or not item['sha256']:
            raise ValueError('Surface state requires compiling complete owners')
        data = inside(root,item['object']).read_bytes()
        if sha(data) != item['sha256']:
            raise ValueError('Surface state owner object differs from manifest')
        coff = Coff(data)
        if source == SOURCE:
            compiled_span(coff); owner_hash = sha(data)
            consumers += compiled_consumers(coff)
            verify_consumers(root,target,original,coff,config)
            if runtime_references(coff) != consumers:
                raise ValueError('Unexpected surface state consumer outside declared complete bodies')
        elif storage_definitions(coff,SYMBOL) or any(storage_definitions(coff,v) for v in LEGACY_VIEWS):
            raise ValueError('Duplicated surface state backing in '+source)
        elif runtime_references(coff):
            raise ValueError('Undeclared surface state consumer in '+source)
    if owner_hash is None or consumers != 11:
        raise ValueError('Missing complete surface state owner or native consumer')
    result.update(compiled=True,native_references=consumers,complete_matched_consumers=len(MATCHED),
                  differing_constructor_retained=True,manifest_sha256=sha(raw),source_object_sha256=owner_hash)
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest',type=Path)
    args = parser.parse_args()
    print(json.dumps(validate(manifest_path=args.manifest),indent=2))
