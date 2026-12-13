"""Authenticate the writable LISA path span and its complete native users."""
import argparse
import json
from pathlib import Path
import struct
from matching_build import ROOT, input_hashes
from matching_core import Coff, sha, compare_function
from windows_tracking import inside, inventory, load_target, pe_inventory
SOURCE = 'decomp/src/lisa3d.c'
BASE_VA = 0x49c9c4
SYMBOL = '_g_lisaLookupPaths'
CONSUMERS = {SOURCE: {'_Lisa_LoadOrCreateShadingTable': [20,12,4,0]},
             'decomp/src/file.c': {'_File_Write': [0]},
             'decomp/src/log.c': {'_Log_Init': [0], '_Log_Printf': [0]}}
ROOTS = {SOURCE: {'_Lisa_LoadOrCreateShadingTable': (0x48620,567)},
         'decomp/src/file.c': {'_File_Write': (0x57590,84)},
         'decomp/src/log.c': {'_Log_Init': (0x5b550,62), '_Log_Printf': (0x5b5c0,206)}}
WRITE_LITERAL = '??_C@_02NGAF@wb?$AA@'


def render():
    return b''.join(text+b'\0'*(width-len(text)) for text,width in
                    [(b'wb',4),(b'.tab',8),(b'conv',8),(b'.\\levels\\',12)])


def storage_definitions(coff, name):
    return [s for s in coff.symbols.values()if s['name']==name and(s['section']!=0 or s['value'])]


def compiled_span(coff):
    definitions=storage_definitions(coff,SYMBOL)
    if len(definitions)!=1:raise ValueError('Missing or ambiguous LISA lookup path storage')
    first=definitions[0]
    if first['section']<=0 or first['type']!=0 or first['storage']!=2:
        raise ValueError('LISA lookup path span requires ordinary external data storage')
    section=coff.sections[first['section']-1]
    if(section['flags']&0xc0000040!=0xc0000040 or section['flags']&0x200000a0
       or len(section['data'])!=section['size']):
        raise ValueError('LISA lookup path span requires writable initialized non-code data')
    start=first['value'];end=start+len(render())
    if start<0 or end>section['size']:raise ValueError('LISA lookup path span exceeds complete compiled contribution')
    if any(start-3<=o<end for o,_,_ in section['relocations']):
        raise ValueError('LISA lookup path initializer cannot contain pointer relocations')
    if any(s['storage']in(2,3)and s['section']==first['section']and start<=s['value']<end
           and s['name']!=SYMBOL and not s['name'].startswith('.')for s in coff.symbols.values()):
        raise ValueError('Foreign storage inside LISA lookup path span')
    data=section['data'][start:end]
    if data!=render():raise ValueError('Compiled LISA lookup path initializer or relative layout differs')
    return data


def compiled_consumers(coff, source=SOURCE):
    count=0
    for name,expected in CONSUMERS[source].items():
        code,refs=coff.function(name);uses=[(o,k)for o,t,k in refs if t==SYMBOL]
        if len(uses)!=len(expected)or any(k!=6 for _,k in uses)or [struct.unpack_from('<I',code,o)[0]for o,_ in uses]!=expected:
            raise ValueError('Native LISA lookup path address/addend differs: '+name)
        count+=len(uses)
    return count


def verify_consumers(root,target,original,coff,config,source=SOURCE):
    from verify_matching import address_correspondences,placed_region
    functions=inventory(root);mapped=address_correspondences(root,target,functions,config['global_symbols']);_,sections=pe_inventory(original)
    for symbol,(rva,size)in ROOTS[source].items():
        fn=next(f for f in functions if '_'+f['symbol_name']==symbol)
        if fn['source_path']!=source or fn['code_ranges']!=[dict(rva=rva,byte_size=size)]:
            raise ValueError('LISA lookup path consumer requires its entire authenticated region')
        va=int(target['image_base'],16)+rva
        section=next(s for s in sections if s['rva']<=rva and rva+size<=s['rva']+s['raw_size'])
        offset=section['raw_offset']+rva-section['rva'];(code,refs),resolved=placed_region(coff,symbol,va,size,mapped)
        result=compare_function(original[offset:offset+size],code,va,refs,resolved)
        if result['state']!='relocation_match':raise ValueError('Complete native debug consumer differs: '+symbol)


def reject_duplicate_write_mode(coff):
    if storage_definitions(coff,WRITE_LITERAL):
        raise ValueError('Duplicate pooled write-mode backing instead of canonical path field')


def validate(root=ROOT, manifest_path=None):
    target,original=load_target(root);_,sections=pe_inventory(original)
    rva=BASE_VA-int(target['image_base'],16)
    owners=[s for s in sections if s['rva']<=rva and rva+len(render())<=s['rva']+s['raw_size']]
    if len(owners)!=1:raise ValueError('Original LISA lookup path span requires one file-backed section')
    section=owners[0];nt=struct.unpack_from('<I',original,60)[0];optional=struct.unpack_from('<H',original,nt+20)[0]
    flags=struct.unpack_from('<I',original,nt+24+optional+40*sections.index(section)+36)[0]
    if flags&0xc0000040!=0xc0000040 or flags&0x200000a0:
        raise ValueError('Original LISA lookup path span requires writable initialized non-code storage')
    offset=section['raw_offset']+rva-section['rva']
    if original[offset:offset+len(render())]!=render():raise ValueError('Original LISA lookup path values differ')
    config=json.loads((root/'decomp/matching.json').read_text());binding=config['global_symbols'].get(SYMBOL)
    if not binding or binding['va']!=BASE_VA or not inside(root,binding['evidence']).is_file():
        raise ValueError('LISA lookup path address correspondence/evidence differs')
    result=dict(initialized_bytes=len(render()),data_va=hex(BASE_VA),source=SOURCE,sha256=sha(render()),
                compiled=False,exact_executable_equality=False)
    if manifest_path is None:return result
    path=Path(manifest_path).resolve()
    if not path.is_relative_to((root/'build/matching').resolve()):raise ValueError('LISA lookup path check requires production matching manifest')
    raw=path.read_bytes();manifest=json.loads(raw);required={f['source_path']for f in inventory(root)if f['analysis_stage']=='reconstructed'}
    if(set(manifest['objects'])!=required or manifest['inputs']!=input_hashes(root)
       or manifest['toolchain_lock']!=sha((root/'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('LISA lookup path check requires every fresh complete owner and pinned inputs')
    owner_hash=None;consumers=0
    for source,item in manifest['objects'].items():
        if item['exit_code']!=0 or not item['sha256']:raise ValueError('LISA lookup path check requires compiling complete owners')
        data=inside(root,item['object']).read_bytes()
        if sha(data)!=item['sha256']:raise ValueError('LISA lookup path object differs from manifest')
        coff=Coff(data)
        reject_duplicate_write_mode(coff)
        if source==SOURCE:
            compiled_span(coff);owner_hash=sha(data)
        elif storage_definitions(coff,SYMBOL):raise ValueError('Duplicated LISA lookup path backing in '+source)
        if source in CONSUMERS:
            consumers+=compiled_consumers(coff,source);verify_consumers(root,target,original,coff,config,source)
    if owner_hash is None or consumers!=7:raise ValueError('Missing complete LISA lookup path owner or consumer')
    result.update(compiled=True,native_references=consumers,manifest_sha256=sha(raw),source_object_sha256=owner_hash)
    return result


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--manifest',type=Path);args=parser.parse_args()
    print(json.dumps(validate(manifest_path=args.manifest),indent=2))
