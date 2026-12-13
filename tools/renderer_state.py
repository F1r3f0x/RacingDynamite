"""Source-proven renderer storage, typed views and native span bridge frames."""
import argparse
import json
from pathlib import Path
import re
import shutil
import struct
import uuid
from typing import NamedTuple

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from capstone.x86 import X86_OP_IMM, X86_OP_MEM

from matching_build import ROOT, build as compile_units, input_hashes, toolchain, write_json
from matching_core import Coff, sha
from windows_tracking import inside, inventory, load_target
from windows_zero_fill import validate_consumers as check_consumers

RECIPE = 'decomp/renderer_state.json'
SOURCE = 'decomp/metadata/renderer_state.c'
FLAGS = 0xc0600040  # writable initialized data,32-byte alignment, no code
SPAN_BRIDGE_EVIDENCE = 'docs/ghidra/windows_renderer_span_c_frames.md'
SPAN_BRIDGE_FRAMES = {
    '_Gfx_SetWorkspaceATriangleSpanState': (0x5d7e0, (0, 20, 0, 3, 0x101)),
    '_Gfx_SetTriangleSpanState': (0x5c990, (0, 24, 0, 4, 0x101)),
    '_Gfx_DrawClippedTriangleSpan': (0x5c9d0, (0, 28, 0, 4, 0x303)),
    '_Gfx_DrawWorkspaceAClippedTriangleSpan': (0x5d820, (0, 28, 0, 4, 0x303)),
    '_Gfx_DrawTriangleSpan': (0x5c9b0, (0, 32, 0, 5, 0x303)),
    '_Gfx_DrawWorkspaceATriangleSpan': (0x5d800, (0, 32, 0, 5, 0x303)),
}


def verify_span_bridge_frames(coff, original, addresses, root=ROOT):
    """Require complete source matches and their naturally emitted native frames."""
    from windows_debug import verify_compiler_fpo_frame
    if not (root / SPAN_BRIDGE_EVIDENCE).is_file():
        raise ValueError('Renderer span bridge frame evidence is missing')
    frames = [verify_compiler_fpo_frame(coff, original, name, rva, frame, addresses)
              for name, (rva, frame) in SPAN_BRIDGE_FRAMES.items()]
    return dict(functions=len(frames), native_bytes=sum(row['bytes'] for row in frames), frames=frames)


def verify_linked_span_bridge_frames(original, linked, symbols, root=ROOT):
    """Require actual renderer owners, full extents and unique native linked FPOs."""
    from windows_debug import verify_linked_fpo_frame
    if not (root / SPAN_BRIDGE_EVIDENCE).is_file():
        raise ValueError('Renderer span bridge frame evidence is missing')
    frames = [verify_linked_fpo_frame(original, linked, symbols, name, rva, frame, 'renderer.obj')
              for name, (rva, frame) in SPAN_BRIDGE_FRAMES.items()]
    return dict(functions=len(frames), native_bytes=sum(row['bytes'] for row in frames), frames=frames)


class Region(NamedTuple):
    recipe: str
    source: str
    owner: str
    alignment: int = 32
    element_bytes: int = 4


RENDERER = Region(RECIPE, SOURCE, 'decomp/src/renderer.c')
LISA = Region('decomp/lisa_raster_state.json', 'decomp/metadata/lisa_raster_state.c',
              'decomp/src/lisa3d.c')
PROOF_FILES = ('object', 'source_manifest', 'source_object', 'source_log')


SHADED = Region('decomp/lisa_shaded_state.json', 'decomp/metadata/lisa_shaded_state.c',
                'decomp/src/lisa3d.c', 8)
# Metadata spans in their authenticated order. The original renderer manifest
# fields remain on the top level for existing callers.
LINE = Region('decomp/lisa_line_state.json', 'decomp/metadata/lisa_line_state.c',
              'decomp/src/lisa3d.c', element_bytes=2)
QUAD = Region('decomp/lisa_quad_state.json', 'decomp/metadata/lisa_quad_state.c',
              'decomp/src/lisa3d.c', alignment=4)
CONTEXT = Region('decomp/lisa_context_state.json', 'decomp/metadata/lisa_context_state.c',
                 'decomp/src/lisa3d.c', alignment=4)
PERSPECTIVE = Region('decomp/lisa_perspective_state.json', 'decomp/metadata/lisa_perspective_state.c',
                     'decomp/src/lisa3d.c', alignment=4)
FLAT_TAIL = Region('decomp/lisa_flat_tail_state.json', 'decomp/metadata/lisa_flat_tail_state.c',
                   'decomp/src/lisa3d.c', alignment=2, element_bytes=2)
SPRITE_SCRATCH = Region('decomp/renderer_sprite_scratch.json', 'decomp/metadata/renderer_sprite_scratch.c',
                        'decomp/src/renderer.c', alignment=4)
INPUT_GEAR = Region('decomp/input_gear_state.json', 'decomp/metadata/input_gear_state.c',
                    'decomp/src/input.c', alignment=4)
INPUT_AXES = Region('decomp/input_axis_state.json', 'decomp/metadata/input_axis_state.c',
                    'decomp/src/input.c', alignment=4)
INPUT_TIMERS = Region('decomp/input_timer_state.json', 'decomp/metadata/input_timer_state.c',
                      'decomp/src/input.c', alignment=4)
REGIONS = (('input_gear', INPUT_GEAR), ('input_axes', INPUT_AXES),
           ('lisa_context', CONTEXT), ('lisa_line', LINE), ('lisa_flat_tail', FLAT_TAIL), ('lisa_shaded', SHADED),
           ('lisa_perspective', PERSPECTIVE), ('lisa_quad', QUAD), ('lisa_raster', LISA),
           ('input_timers', INPUT_TIMERS), ('renderer', RENDERER), ('sprite_scratch', SPRITE_SCRATCH))
BUNDLE_SCHEMA = 7
NATIVE_SPANS = {
    PERSPECTIVE: ('_Ignition_LisaPerspectiveState', 0xb630c, 0xb6440),
    FLAT_TAIL: ('_Ignition_LisaFlatTailState', 0xb3cde, 0xb3ce8),
    SPRITE_SCRATCH: ('_Ignition_TransformedSpriteScratch', 0xbaf1c, 0xbaf90),
    INPUT_GEAR: ('_Ignition_InputGearState', 0x9499c, 0x949a0),
    INPUT_AXES: ('_Ignition_InputAxisState', 0x949cc, 0x949dc),
    INPUT_TIMERS: ('_Ignition_InputTimerState', 0xba658, 0xba660),
}


def numeric_payload(recipe):
    """Semantic numeric values; the older renderer regions remain zero-only."""
    shape(recipe)
    data = bytearray(recipe['region_bytes'])
    if recipe['anchor'] == '_Ignition_LisaPerspectiveState':
        if (recipe['region_rva'], recipe['end_rva'], recipe.get('alignment')) != (0xb630c, 0xb6440, 4):
            raise ValueError('Perspective initializer requires its complete native span')
        for offset, value in ((0x24, 12582912), (0x38, 15), (0x3c, 16)):
            struct.pack_into('<I', data, offset, value)
    return bytes(data)


def regions_in(bundle):
    for key, region in REGIONS:
        yield region, bundle if region == RENDERER else bundle[key]


def data_flags(recipe):
    return {2: 0xc0200040, 4: 0xc0300040, 8: 0xc0400040, 32: FLAGS}[recipe.get('alignment', 32)]


def shape(recipe):
    keys = {'schema_version','target_sha256','section','region_rva','end_rva',
            'region_bytes','anchor','aliases'}
    alignment = recipe.get('alignment', 32)
    element_bytes = recipe.get('element_bytes', 4)
    if 'element_bytes' in recipe:
        keys.add('element_bytes')
    if type(element_bytes) is not int or element_bytes not in (2, 4):
        raise ValueError('Unsupported renderer-state element width')
    if 'alignment' in recipe:
        keys.add('alignment')
    if type(alignment) is not int or alignment not in (2, 4, 8, 32):
        raise ValueError('Unsupported renderer-state alignment')
    if set(recipe) != keys or recipe['schema_version'] != 1 or recipe['section'] != '.data':
        raise ValueError('Unsupported renderer-state recipe')
    for key in ('region_rva','end_rva','region_bytes'):
        if type(recipe[key]) is not int or not 0 <= recipe[key] <= 0xffffffff:
            raise ValueError('Expected unsigned renderer-state extent')
    a,b = recipe['region_rva'],recipe['end_rva']
    if not a < b or a % alignment or b-a != recipe['region_bytes'] or (b-a) % element_bytes:
        raise ValueError('Invalid renderer-state span/alignment')
    if not re.fullmatch(r'[0-9a-f]{64}',recipe['target_sha256']):
        raise ValueError('Missing renderer-state target identity')
    names = [recipe['anchor'],*recipe['aliases']]
    if (not recipe['aliases'] or len(names) != len(set(names)) or
            any(not isinstance(n,str) or not re.fullmatch(r'_[A-Za-z_]\w*',n) for n in names)):
        raise ValueError('Invalid or duplicate renderer-state data labels')
    for name,entry in recipe['aliases'].items():
        if set(entry) != {'rva','bytes','operand_rva','evidence','declaration'}:
            raise ValueError('Incomplete renderer-state view')
        rva,size = entry['rva'],entry['bytes']
        if (type(rva) is not int or type(size) is not int or size <= 0 or
                not a <= rva < rva+size <= b):
            raise ValueError('Typed renderer view is outside its backing: '+name)
        if type(entry['operand_rva']) is not int or not 0 <= entry['operand_rva'] <= 0xffffffff:
            raise ValueError('Missing original renderer operand location')
        declaration = entry['declaration']
        if set(declaration) != {'source','text'}:
            raise ValueError('Missing typed renderer declaration')
        text = declaration['text']
        if (not isinstance(text,str) or not text.startswith('extern ') or not text.endswith(';') or
                text.count(';') != 1 or any(c in text for c in '={}\n') or
                not re.search(r'\b'+re.escape(name[1:])+r'\b',text)):
            raise ValueError('Expected one uninitialized typed renderer extern')
    return recipe


def authenticate(root=ROOT, region=RENDERER):
    recipe = shape(json.loads((root/region.recipe).read_text()))
    if recipe.get('alignment', 32) != region.alignment:
        raise ValueError('Renderer producer alignment differs from its recipe')
    if recipe.get('element_bytes', 4) != region.element_bytes:
        raise ValueError('Renderer producer element width differs from its recipe')
    if region in NATIVE_SPANS and (recipe['anchor'], recipe['region_rva'], recipe['end_rva']) != NATIVE_SPANS[region]:
        raise ValueError('Native scratch state requires its complete authenticated span')
    if region == CONTEXT and (recipe['region_rva'], recipe['end_rva']) != (0x9c9e4, 0xabe10):
        raise ValueError('LISA context state must cover the dispatcher publications through the reciprocal table')
    if region == LINE:
        from lisa_line_tables import BANKS, BANK_BYTES
        lookup_end = BANKS[0][3] + BANK_BYTES
        flat_begin = BANKS[1][3]
        if (recipe['region_rva'], recipe['end_rva']) != (lookup_end, flat_begin):
            raise ValueError('LISA line state must span the interval between the lookup and flat banks')
    if region == QUAD:
        from lisa_line_tables import BANKS, BANK_BYTES
        shaded_end = BANKS[2][3] + BANK_BYTES
        if (recipe['region_rva'], recipe['end_rva']) != (shaded_end, shaded_end + 140):
            raise ValueError('LISA quad state must immediately follow the shaded dispatch bank')
    target,raw = load_target(root)
    if sha(raw) != recipe['target_sha256']:
        raise ValueError('Renderer-state target differs')
    image = pefile.PE(data=raw)
    if image.FILE_HEADER.Machine != 0x14c or image.OPTIONAL_HEADER.Magic != 0x10b:
        raise ValueError('Renderer state requires i386 PE32')
    sections = [s for s in image.sections if s.Name.rstrip(b'\0') == b'.data']
    if len(sections) != 1:
        raise ValueError('Expected one original initialized data section')
    s = sections[0]
    a,b = recipe['region_rva'],recipe['end_rva']
    if s.Characteristics != 0xc0000040 or not s.VirtualAddress <= a < b <= s.VirtualAddress+min(s.SizeOfRawData,s.Misc_VirtualSize):
        raise ValueError('Renderer state is not entirely file-backed writable data')
    payload = image.get_data(a,b-a)
    if len(payload) != b-a or payload != numeric_payload(recipe):
        raise ValueError('Original renderer state differs from numeric initialization')
    if region in (CONTEXT, LINE, QUAD, PERSPECTIVE, FLAT_TAIL, SPRITE_SCRATCH,
                  INPUT_GEAR, INPUT_AXES, INPUT_TIMERS) and any(
            entry.type and a - 4 < entry.rva < b
            for block in image.DIRECTORY_ENTRY_BASERELOC for entry in block.entries):
        raise ValueError('Unexpected original relocation inside LISA line state')
    definitions = json.loads((root/'decomp/matching.json').read_text())['global_symbols']
    regions = [r for f in inventory(root) if f['source_path']==region.owner
               for r in f['code_ranges']]
    decoder = Cs(CS_ARCH_X86,CS_MODE_32)
    decoder.detail = True
    producer = (root/region.source).read_text()
    decoded = {}
    for name,entry in recipe['aliases'].items():
        if definitions.get(name) != dict(va=int(target['image_base'],16)+entry['rva'],evidence=entry['evidence']):
            raise ValueError('Renderer-state correspondence differs: '+name)
        if not inside(root,entry['evidence']).is_file():
            raise ValueError('Missing renderer-state address evidence')
        declaration = entry['declaration']
        path = inside(root,declaration['source'])
        if (not declaration['source'].startswith('decomp/') or path.suffix not in ('.c','.h') or
                declaration['text'] not in path.read_text()):
            raise ValueError('Typed renderer extern differs: '+name)
        check = ('typedef char RendererState_'+name[1:]+'[(sizeof('+name[1:]+')=='+
                 str(entry['bytes'])+') ? 1 : -1];')
        if check not in producer:
            raise ValueError('Missing compiled typed renderer size check: '+name)
        owners = [r for r in regions if r['rva'] <= entry['operand_rva'] < r['rva']+r['byte_size']]
        if len(owners) != 1:
            raise ValueError('Renderer operand lacks one authenticated code owner')
        owner = owners[0]
        if owner['rva'] not in decoded:
            decoded[owner['rva']] = {i.address-int(target['image_base'],16):i for i in
                decoder.disasm(image.get_data(owner['rva'],owner['byte_size']),
                               int(target['image_base'],16)+owner['rva'])}
        instruction = decoded[owner['rva']].get(entry['operand_rva'])
        va = int(target['image_base'],16)+entry['rva']
        if instruction is None or not any(
                op.type==X86_OP_MEM and op.mem.disp==va or
                instruction.mnemonic=='mov' and op.type==X86_OP_IMM and op.imm==va
                for op in instruction.operands):
            raise ValueError('Original instruction does not bind renderer data: '+name)
    return recipe


def labels(recipe):
    shape(recipe)
    return [(recipe['anchor'],0)]+[(name,entry['rva']-recipe['region_rva'])
                                   for name,entry in sorted(recipe['aliases'].items())]


def render(recipe):
    """Numeric initialized storage only; never an original instruction payload."""
    shape(recipe)
    payload = numeric_payload(recipe)
    section_name = b'.data$KD' if recipe['anchor'] == '_Ignition_InputTimerState' else b'.data$RI'
    table = 60+len(payload)
    strings = bytearray(bytes(4))
    symbols = bytearray()
    for name,value in labels(recipe):
        encoded = name.encode('ascii')
        if len(encoded) <= 8:
            field = encoded.ljust(8,b'\0')
        else:
            field = struct.pack('<II',0,len(strings))
            strings.extend(encoded+b'\0')
        symbols.extend(field+struct.pack('<IhHBB',value,1,0,2,0))
    struct.pack_into('<I',strings,0,len(strings))
    return (struct.pack('<HHIIIHH',0x14c,1,0,table,len(labels(recipe)),0,0)+
            struct.pack('<8sIIIIIIHHI',section_name,0,0,len(payload),60,0,0,0,0,data_flags(recipe))+
            payload+symbols+strings)


def validate_object(raw,recipe):
    if raw != render(recipe):
        raise ValueError('Renderer-state COFF differs from semantic recipe')
    c = Coff(raw)
    if len(c.sections) != 1:
        raise ValueError('Expected one initialized renderer contribution')
    s = c.sections[0]
    if s['size'] != recipe['region_bytes'] or s['flags'] != data_flags(recipe) or s['relocations'] or s['data'] != numeric_payload(recipe):
        raise ValueError('Renderer contribution has code, pointers or changed numeric bytes')
    expected = [dict(name=n,value=v,section=1,type=0,storage=2,aux=b'') for n,v in labels(recipe)]
    if list(c.symbols.values()) != expected:
        raise ValueError('Unexpected renderer data label, absolute, function or auxiliary record')
    return dict(data_labels=len(recipe['aliases']),initialized_bytes=recipe['region_bytes'],
                runtime_code_bytes=0,section_relative_only=True,required_linker_arguments=[])


def source_initializer(raw,recipe):
    shape(recipe)
    c = Coff(raw)
    definitions = [s for s in c.symbols.values() if s['storage']==2 and s['section']>0]
    if (len(definitions) != 1 or definitions[0]['name'] != recipe['anchor'] or
            definitions[0]['value'] or definitions[0]['type'] & 32):
        raise ValueError('Renderer producer must define only its complete numeric array')
    owner = definitions[0]['section']
    for i,s in enumerate(c.sections,1):
        name = c.take(20+(i-1)*40,8).rstrip(b'\0')
        if i != owner and (name.startswith(b'.debug') or name == b'.drectve'):
            continue
        if i == owner:
            if (name != b'.ignrend' or s['size'] != recipe['region_bytes'] or
                    len(s['data']) != s['size'] or s['data'] != numeric_payload(recipe) or s['relocations'] or
                    s['flags'] & 0xe00000e0 != 0xc0000040):
                raise ValueError('Complete initialized numeric renderer producer differs')
        elif s['size']:
            raise ValueError('Renderer producer contains another runtime contribution')
    return dict(complete_translation_units=1,numeric_initializer_bytes=recipe['region_bytes'],runtime_code_bytes=0)


def validate_consumers(manifest,recipe,root=ROOT):
    # The existing whole-owner validator rejects COMMON/defined duplicate views,
    # known overlapping storage, stale/missing objects and unsupported references.
    checked = dict(recipe,aliases={recipe['anchor']:{},**recipe['aliases']})
    return check_consumers(manifest,checked,root)


def validate_region(d, production_manifest, root, region):
    recipe = authenticate(root, region)
    if (d['inputs'] != input_hashes(root) or d['recipe_sha256'] != sha((root/region.recipe).read_bytes()) or
            d['production_manifest_sha256'] != sha(Path(production_manifest).read_bytes())):
        raise ValueError('Stale initialized renderer support')
    for key in PROOF_FILES:
        if sha(inside(root,d[key]).read_bytes()) != d[key+'_sha256']:
            raise ValueError('Renderer support artifact differs: '+key)
    if d['validation'] != validate_object(inside(root,d['object']).read_bytes(),recipe):
        raise ValueError('Renderer data validation differs')
    source = json.loads(inside(root,d['source_manifest']).read_text())
    if (source['inputs'] != input_hashes(root) or set(source['objects']) != {region.source} or
            source['toolchain_lock'] != sha((root/'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Expected current pinned complete renderer data translation unit')
    item = source['objects'][region.source]
    if item['exit_code'] or item['sha256'] != d['source_object_sha256']:
        raise ValueError('Renderer source proof differs from compiler manifest')
    if d['source_validation'] != source_initializer(inside(root,d['source_object']).read_bytes(),recipe):
        raise ValueError('Renderer numeric source validation differs')
    if d['consumers'] != validate_consumers(production_manifest,recipe,root):
        raise ValueError('Renderer consumer evidence differs')
    return recipe['region_rva'], recipe['end_rva']


def validate_bundle(path, production_manifest, root=ROOT):
    toolchain(root)
    bundle = json.loads(Path(path).read_text())
    if (bundle.get('schema_version') != BUNDLE_SCHEMA or
            any(key not in bundle for key, region in REGIONS if region != RENDERER)):
        raise ValueError('Missing initialized raster support')
    spans = sorted(validate_region(proof, production_manifest, root, region)
                   for region, proof in regions_in(bundle))
    if any(end > following for (_, end), (following, _) in zip(spans, spans[1:])):
        raise ValueError('Initialized raster data spans overlap')
    return bundle


def verify_linked(image, symbols, recipe, region):
    """Check the complete initialized span and every typed view in the linked PE."""
    pe = pefile.PE(data=image)
    anchor = symbols.get(recipe['anchor'])
    owner = Path(region.source).with_suffix('.obj').name
    if not anchor or anchor['owner'] != owner or anchor['function']:
        raise ValueError('Missing linked renderer data anchor: ' + recipe['anchor'])
    start = anchor['address']
    rva = start - pe.OPTIONAL_HEADER.ImageBase
    size = recipe['region_bytes']
    section = pe.get_section_by_rva(rva)
    if (section is None or section.Name.rstrip(b'\0') != b'.data' or
            section.Characteristics != 0xc0000040 or rva % region.alignment or
            rva + size > section.VirtualAddress + min(section.Misc_VirtualSize, section.SizeOfRawData)):
        raise ValueError('Linked renderer span must be aligned, writable and file-backed')
    if pe.get_data(rva, size) != numeric_payload(recipe):
        raise ValueError('Linked renderer initializer differs')
    for name, offset in labels(recipe):
        view = symbols.get(name)
        if (not view or view['function'] or view['owner'] != owner or
                view['segment'] != anchor['segment'] or view['address'] != start + offset):
            raise ValueError('Linked renderer data label differs: ' + name)
    return dict(original_rva=recipe['region_rva'], linked_rva=rva,
                initialized_bytes=size, typed_labels=len(recipe['aliases']))


def verify_native_layout(symbols, root=ROOT):
    """Retain the adjoining halfword tail, shaded data and perspective state."""
    group = (FLAT_TAIL, SHADED, PERSPECTIVE)
    recipes = [authenticate(root, region) for region in group]
    previous = None
    total = 0
    for region, recipe in zip(group, recipes):
        anchor = symbols.get(recipe['anchor'])
        if (not anchor or anchor['function'] or
                anchor['owner'] != Path(region.source).with_suffix('.obj').name):
            raise ValueError('Missing native raster data layout anchor')
        if previous is not None:
            before, before_anchor = previous
            if (before['end_rva'] != recipe['region_rva'] or
                    anchor['segment'] != before_anchor['segment'] or
                    anchor['address'] != before_anchor['address'] + before['region_bytes']):
                raise ValueError('Native shaded/perspective data adjacency differs')
        previous = recipe, anchor
        total += recipe['region_bytes']
    return dict(verified_regions=len(group), verified_relative_bytes=total,
                original_begin=recipes[0]['region_rva'], original_end=recipes[-1]['end_rva'],
                original_absolute_placement_verified=False)


def build_region(production_manifest, root, region):
    recipe = authenticate(root, region)
    consumers = validate_consumers(production_manifest,recipe,root)
    inputs = input_hashes(root)
    compiled = compile_units(root,sources=[region.source])
    m = json.loads(compiled.read_text())
    item = m['objects'][region.source]
    if item['exit_code'] or item['sha256'] is None:
        raise ValueError('Complete renderer numeric producer did not compile: '+item['log'])
    source = inside(root,item['object'])
    source_validation = source_initializer(source.read_bytes(),recipe)
    directory = root/'build/matching'/uuid.uuid4().hex
    directory.mkdir(parents=True)
    shutil.copy2(compiled,directory/'source-build.json')
    shutil.copy2(source,directory/'source.obj')
    shutil.copy2(inside(root,item['log']),directory/'source.log')
    obj = directory/Path(region.source).with_suffix('.obj').name
    obj.write_bytes(render(recipe))
    validation = validate_object(obj.read_bytes(),recipe)
    rel = lambda n:(directory/n).relative_to(root).as_posix()
    d = dict(schema_version=1,inputs=inputs,recipe_sha256=sha((root/region.recipe).read_bytes()),
             production_manifest_sha256=sha(Path(production_manifest).read_bytes()),
             validation=validation,source_validation=source_validation,consumers=consumers,
             original_instruction_bytes_used=False,individual_allocation_extents_proven=False,
             whole_executable_equality=False)
    for key,name in [('object',obj.name),('source_manifest','source-build.json'),('source_object','source.obj'),('source_log','source.log')]:
        d[key]=rel(name)
        d[key+'_sha256']=sha((directory/name).read_bytes())
    return d


def build(production_manifest, root=ROOT):
    toolchain(root)
    d = build_region(production_manifest, root, RENDERER)
    d['schema_version'] = BUNDLE_SCHEMA
    for key, region in REGIONS:
        if region != RENDERER:
            d[key] = build_region(production_manifest, root, region)
    path = inside(root, d['object']).parent/'renderer-state.json'
    write_json(path,d)
    validate_bundle(path,production_manifest,root)
    print('Validated initialized renderer-state support:',path)
    return path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--manifest',type=Path,required=True)
    parser.add_argument('--validate',type=Path)
    args = parser.parse_args()
    if args.validate:
        validate_bundle(args.validate,args.manifest)
    else:
        build(args.manifest)


if __name__ == '__main__':
    main()
