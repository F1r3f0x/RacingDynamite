"""Build source-proven, code-free shared data backing from authenticated PE layout."""
import argparse
import json
from pathlib import Path
import re
import shutil
import struct
import uuid

import pefile

from matching_build import ROOT, build as compile_units, input_hashes, toolchain, write_json
from matching_core import Coff, sha
from windows_tracking import inside, inventory, load_target

RECIPE = 'decomp/zero_fill.json'
SOURCE = 'decomp/metadata/windows_zero_fill.c'
HEADER = 'decomp/include/windows_zero_fill.h'
INITIALIZED = 0xc0600040  # readable/writable,32-byte alignment, initialized data
LINKER_ARGUMENTS = ['/MERGE:.ignz=.data']
UNINITIALIZED = 0xc0600080  # same alignment/permissions, virtual zero data


def shape(recipe):
    """Validate semantic labels and the two adjacent, non-executable contributions."""
    keys = {'schema_version','target_sha256','section','region_rva','tail_rva','end_rva',
            'file_zero_bytes','zero_fill_bytes','region_bytes','anchor','tail_anchor','aliases'}
    version = recipe.get('schema_version')
    if version == 2:
        keys.add('runtime_common_rva')
    if set(recipe) != keys or version not in (1, 2) or recipe['section'] != '.data':
        raise ValueError('Unsupported zero-region recipe')
    for key in ('region_rva','tail_rva','end_rva','file_zero_bytes','zero_fill_bytes','region_bytes'):
        if type(recipe[key]) is not int or recipe[key] < 0:
            raise ValueError('Expected unsigned layout integers')
    a,b,c = (recipe[k] for k in ('region_rva','tail_rva','end_rva'))
    if (not 0 <= a < b < c <= 0xffffffff or a % 32 or b % 32 or
            b-a != recipe['file_zero_bytes'] or c-b != recipe['zero_fill_bytes'] or
            c-a != recipe['region_bytes']):
        raise ValueError('Invalid adjacent zero-region spans/alignment')
    game_end = recipe.get('runtime_common_rva', c)
    if version == 2:
        from vendor_common_layout import SIZE
        if (type(game_end) is not int or not b < game_end < c or c - game_end != SIZE or
                recipe['aliases'].get('_g_fonts', {}).get('rva') != game_end - 48000):
            raise ValueError('Game and runtime zero-region ownership differs')
    if not re.fullmatch(r'[0-9a-f]{64}',recipe['target_sha256']):
        raise ValueError('Missing target identity')
    names = [recipe['anchor'],recipe['tail_anchor'],*recipe['aliases']]
    if (len(set(names)) != len(names) or not recipe['aliases'] or
            any(not isinstance(n,str) or not re.fullmatch(r'_[A-Za-z_]\w*',n) for n in names)):
        raise ValueError('Invalid or duplicate data labels')
    for name,entry in recipe['aliases'].items():
        if set(entry) != {'rva','evidence','declaration'} or type(entry['rva']) is not int or not a <= entry['rva'] < game_end:
            raise ValueError('Data label is outside authenticated region: '+name)
        declaration = entry['declaration']
        if set(declaration) != {'source','text'}:
            raise ValueError('Missing typed external declaration')
        text = declaration['text']
        if (not isinstance(text,str) or not text.startswith('extern ') or
                not text.endswith(';') or text.count(';') != 1 or
                any(ch in text for ch in '={}\n') or not re.search(r'\b'+re.escape(name[1:])+r'\b',text)):
            raise ValueError('Expected one uninitialized typed extern: '+name)
    return recipe


def authenticate(root=ROOT):
    recipe = shape(json.loads((root/RECIPE).read_text()))
    if (root/'tools/vendor_common_layout.py').is_file() and recipe['schema_version'] != 2:
        raise ValueError('Runtime common ownership requires zero-region recipe version 2')
    target,raw = load_target(root)
    if sha(raw) != recipe['target_sha256']:
        raise ValueError('Zero-region target differs')
    pe = pefile.PE(data=raw)
    sections = [s for s in pe.sections if s.Name.rstrip(b'\0') == b'.data']
    if len(sections) != 1:
        raise ValueError('Expected one original data section')
    section = sections[0]
    a,b,c = (recipe[k] for k in ('region_rva','tail_rva','end_rva'))
    if (section.Characteristics != 0xc0000040 or
            section.VirtualAddress+section.SizeOfRawData != b or
            section.VirtualAddress+section.Misc_VirtualSize != c or
            not section.VirtualAddress <= a < b):
        raise ValueError('Original writable data/virtual-zero header differs')
    if 'runtime_common_rva' in recipe:
        from vendor_common_layout import START
        if int(target['image_base'], 16) + recipe['runtime_common_rva'] != START:
            raise ValueError('Incorrect original runtime common boundary')
    prefix = pe.get_data(a,b-a)
    if len(prefix) != b-a or any(prefix):
        raise ValueError('Crossing file-backed prefix is not entirely zero')
    config = json.loads((root/'decomp/matching.json').read_text())['global_symbols']
    for name,entry in recipe['aliases'].items():
        if config.get(name) != dict(va=int(target['image_base'],16)+entry['rva'],evidence=entry['evidence']):
            raise ValueError('Data address correspondence differs: '+name)
        if not inside(root,entry['evidence']).is_file():
            raise ValueError('Missing label evidence: '+name)
        declaration = entry['declaration']
        path = inside(root,declaration['source'])
        if (not declaration['source'].startswith('decomp/') or path.suffix not in ('.c','.h') or
                declaration['text'] not in path.read_text()):
            raise ValueError('Typed extern declaration differs: '+name)
    return recipe


def labels(recipe):
    shape(recipe)
    result = [(recipe['anchor'],1,0),(recipe['tail_anchor'],2,0)]
    for name,entry in sorted(recipe['aliases'].items()):
        section = 1 if entry['rva'] < recipe['tail_rva'] else 2
        base = recipe['region_rva'] if section == 1 else recipe['tail_rva']
        result.append((name,section,entry['rva']-base))
    return result


def game_tail_bytes(recipe):
    return recipe.get('runtime_common_rva', recipe['end_rva']) - recipe['tail_rva']


def render(recipe):
    """Only numeric zeros and section-relative data labels; no original payload."""
    shape(recipe)
    prefix = bytes(recipe['file_zero_bytes'])
    table_offset = 20+80+len(prefix)
    names = bytearray(b'\0'*4)
    records = bytearray()
    for name,section,value in labels(recipe):
        encoded = name.encode('ascii')+b'\0'
        if len(encoded)-1 <= 8:
            field = encoded[:-1].ljust(8,b'\0')
        else:
            field = struct.pack('<II',0,len(names))
            names.extend(encoded)
        records.extend(field+struct.pack('<IhHBB',value,section,0,2,0))
    struct.pack_into('<I',names,0,len(names))
    header = struct.pack('<HHIIIHH',0x14c,2,0,table_offset,len(labels(recipe)),0,0)
    def section(name,size,pointer,flags):
        return struct.pack('<8sIIIIIIHHI',name,0,0,size,pointer,0,0,0,0,flags)
    return (header+section(b'.data$ZA',len(prefix),100,INITIALIZED)+
            section(b'.ignz',game_tail_bytes(recipe),0,UNINITIALIZED)+prefix+records+names)


def validate_object(raw,recipe):
    if raw != render(recipe):
        raise ValueError('Zero-region COFF differs from semantic recipe')
    c = Coff(raw)
    if len(c.sections) != 2:
        raise ValueError('Expected exactly two data contributions')
    for section,size,flags,payload in zip(c.sections,
            [recipe['file_zero_bytes'],game_tail_bytes(recipe)],
            [INITIALIZED,UNINITIALIZED],[bytes(recipe['file_zero_bytes']),b'']):
        if section['size'] != size or section['flags'] != flags or section['data'] != payload or section['relocations']:
            raise ValueError('Non-code section extent, permissions or payload differ')
    expected = [dict(name=n,value=v,section=s,type=0,storage=2,aux=b'') for n,s,v in labels(recipe)]
    if list(c.symbols.values()) != expected:
        raise ValueError('Unexpected label, code, absolute symbol or auxiliary record')
    return dict(data_labels=len(recipe['aliases']),runtime_code_bytes=0,
                initialized_zero_bytes=recipe['file_zero_bytes'],virtual_zero_bytes=game_tail_bytes(recipe),
                default_runtime_zero_bytes=recipe['zero_fill_bytes'] - game_tail_bytes(recipe),
                logical_region_bytes=recipe['region_bytes'],section_relative_only=True,
                required_linker_arguments=list(LINKER_ARGUMENTS))


def source_initializer(raw,recipe):
    """Accept the entire compiled numeric C producer, never a code-bearing substitute."""
    c = Coff(raw)
    storage = [s for s in c.symbols.values() if s['storage']==2 and s['section']>0]
    if len(storage) != 1 or storage[0]['name'] != recipe['anchor'] or storage[0]['value'] or storage[0]['type'] & 32:
        raise ValueError('Data source must define only its numeric array')
    owner = storage[0]['section']
    for i,section in enumerate(c.sections,1):
        name = c.take(20+(i-1)*40,8).rstrip(b'\0')
        if name.startswith(b'.debug') or name == b'.drectve':
            continue
        if i == owner:
            if (name != b'.ignzero' or section['size'] != recipe['region_bytes'] or
                    len(section['data']) != recipe['region_bytes'] or any(section['data']) or
                    section['relocations'] or section['flags'] & 0x20 or not section['flags'] & 0x80000000):
                raise ValueError('Complete source numeric initializer differs')
        elif section['size']:
            raise ValueError('Data source contains another runtime contribution')
    return dict(complete_translation_units=1,numeric_initializer_bytes=recipe['region_bytes'],runtime_code_bytes=0)


def validate_consumers(manifest_path,recipe,root=ROOT):
    manifest = json.loads(Path(manifest_path).read_text())
    expected = {f['source_path'] for f in inventory(root) if f['analysis_stage']=='reconstructed'}
    if (manifest['inputs'] != input_hashes(root) or set(manifest['objects']) != expected or
            manifest['toolchain_lock'] != sha((root/'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Expected every fresh complete code owner')
    config = json.loads((root/'decomp/matching.json').read_text())['global_symbols']
    base = int(load_target(root)[0]['image_base'],16)
    references = {}
    for source,item in manifest['objects'].items():
        path = inside(root,item['object'])
        if item['exit_code'] or item['sha256'] is None or sha(path.read_bytes()) != item['sha256']:
            raise ValueError('Code owner is missing or changed: '+source)
        c = Coff(path.read_bytes())
        for symbol in c.symbols.values():
            if symbol['name'] in recipe['aliases'] and (symbol['section'] != 0 or symbol['value']):
                raise ValueError('Duplicated source backing for '+symbol['name'])
            if symbol['storage'] not in (2,3) or symbol['type'] & 32 or symbol['name'] not in config:
                continue
            if symbol['section']>0 and not c.sections[symbol['section']-1]['flags'] & 0x20:
                sec = c.sections[symbol['section']-1]
                ends = [s['value'] for s in c.symbols.values() if s['section']==symbol['section'] and
                        s['storage'] in (2,3) and s['value']>symbol['value']]
                size = min(ends+[sec['size']])-symbol['value']
            elif symbol['section']==0:
                size = symbol['value']
            else:
                continue
            address = config[symbol['name']]['va']-base
            if size and address < recipe['end_rva'] and address+size > recipe['region_rva']:
                raise ValueError('Known source storage overlaps reconstructed region: '+symbol['name'])
        for i,section in enumerate(c.sections):
            name = c.take(20+i*40,8).rstrip(b'\0')
            if name.startswith(b'.debug') or name == b'.drectve':
                continue
            for offset,target,kind in section['relocations']:
                if target in recipe['aliases']:
                    if kind != 6:
                        raise ValueError('Unsupported data-label relocation')
                    references[target] = references.get(target,0)+1
    return dict(complete_code_units=len(expected),runtime_references=sum(references.values()),
                referenced_labels=len(references),unreferenced_labels=len(recipe['aliases'])-len(references),
                duplicate_source_definitions=0,code_objects_unmodified=True)


def validate_bundle(path,production_manifest,root=ROOT):
    toolchain(root)
    path = Path(path)
    d = json.loads(path.read_text())
    recipe = authenticate(root)
    if (d['inputs'] != input_hashes(root) or d['recipe_sha256'] != sha((root/RECIPE).read_bytes()) or
            d['production_manifest_sha256'] != sha(Path(production_manifest).read_bytes())):
        raise ValueError('Stale zero-region support')
    object_path = inside(root,d['object'])
    if sha(object_path.read_bytes()) != d['object_sha256']:
        raise ValueError('Zero-region object hash differs')
    if d['validation'] != validate_object(object_path.read_bytes(),recipe):
        raise ValueError('Zero-region validation differs')
    source_manifest = inside(root,d['source_manifest'])
    if sha(source_manifest.read_bytes()) != d['source_manifest_sha256']:
        raise ValueError('Compiled data source manifest differs')
    source = json.loads(source_manifest.read_text())
    if (source['inputs'] != input_hashes(root) or set(source['objects']) != {SOURCE} or
            source['toolchain_lock'] != sha((root/'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Expected current pinned complete data translation unit')
    item = source['objects'][SOURCE]
    proof = inside(root,d['source_object'])
    if item['exit_code'] or item['sha256'] != d['source_object_sha256'] or sha(proof.read_bytes()) != item['sha256']:
        raise ValueError('Numeric source object differs')
    if d['source_validation'] != source_initializer(proof.read_bytes(),recipe):
        raise ValueError('Source initializer validation differs')
    log = inside(root,d['source_log'])
    if sha(log.read_bytes()) != d['source_log_sha256']:
        raise ValueError('Source compiler log differs')
    if d['consumers'] != validate_consumers(production_manifest,recipe,root):
        raise ValueError('Production data consumers differ')
    return d


def build(production_manifest,root=ROOT):
    toolchain(root)
    recipe = authenticate(root)
    consumers = validate_consumers(production_manifest,recipe,root)
    inputs = input_hashes(root)
    original_manifest = compile_units(root,sources=[SOURCE])
    source_manifest = json.loads(original_manifest.read_text())
    item = source_manifest['objects'][SOURCE]
    if item['exit_code'] or item['sha256'] is None:
        raise ValueError('Complete numeric data source did not compile: '+item['log'])
    proof = inside(root,item['object'])
    source_validation = source_initializer(proof.read_bytes(),recipe)
    directory = root/'build/matching'/uuid.uuid4().hex
    directory.mkdir(parents=True)
    # Literal captured compiler outputs; only the separately rendered object links.
    shutil.copy2(original_manifest,directory/'source-build.json')
    shutil.copy2(proof,directory/'source.obj')
    shutil.copy2(inside(root,item['log']),directory/'source.log')
    obj = directory/'windows_zero_fill.obj'
    obj.write_bytes(render(recipe))
    validation = validate_object(obj.read_bytes(),recipe)
    rel = lambda name:(directory/name).relative_to(root).as_posix()
    d = dict(schema_version=1,inputs=inputs,recipe_sha256=sha((root/RECIPE).read_bytes()),
             production_manifest_sha256=sha(Path(production_manifest).read_bytes()),
             object=rel(obj.name),object_sha256=sha(obj.read_bytes()),validation=validation,
             source_manifest=rel('source-build.json'),source_manifest_sha256=sha((directory/'source-build.json').read_bytes()),
             source_object=rel('source.obj'),source_object_sha256=sha((directory/'source.obj').read_bytes()),
             source_log=rel('source.log'),source_log_sha256=sha((directory/'source.log').read_bytes()),
             source_validation=source_validation,consumers=consumers,original_instruction_bytes_used=False,
             individual_allocation_extents_proven=False,whole_executable_equality=False)
    path = directory/'zero-fill.json'
    write_json(path,d)
    validate_bundle(path,production_manifest,root)
    print('Validated original shared zero-region support:',path)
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
