"""Authenticate the writable menu scene paths and complete initializer."""
import argparse
import json
from pathlib import Path
import struct
from matching_build import ROOT, input_hashes
from matching_core import Coff, sha, compare_function
from windows_tracking import inside, inventory, load_target, pe_inventory
SOURCE = 'decomp/src/menu.c'
BASE_VA = 0x49211c
SYMBOL = '_g_menuSceneResourcePaths'
CONSUMERS = {SOURCE: {'_Menu_InitSceneResources': [108,108,84,84,56,56,28,28,0,0]}}
ROOTS = {SOURCE: {'_Menu_InitSceneResources': (0xca60,760)}}
POOLED = ('??_C@_0BK@KJH@baltazar?2data?2menucar?4tex?$AA@',
          '??_C@_0BK@FNHI@baltazar?2data?2menucar?4msh?$AA@',
          '??_C@_0BK@ODEC@baltazar?2data?2menucar?4plc?$AA@',
          '??_C@_0BH@FFDA@baltazar?2data?2test?4pfm?$AA@',
          '??_C@_0BK@PIO@baltazar?2data?2default?4psq?$AA@')
FIELDS = ((b'baltazar\\data\\menucar.tex',28),
          (b'baltazar\\data\\menucar.msh',28),
          (b'baltazar\\data\\menucar.plc',28),
          (b'baltazar\\data\\test.pfm',24),
          (b'baltazar\\data\\default.psq',26))


def render():
    return b''.join(text+bytes(width-len(text)) for text,width in FIELDS)


def storage_definitions(coff, name):
    return [s for s in coff.symbols.values()if s['name']==name and(s['section']!=0 or s['value'])]


def compiled_span(coff):
    definitions=storage_definitions(coff,SYMBOL)
    if len(definitions)!=1:raise ValueError('Missing or ambiguous Scene path storage')
    first=definitions[0]
    if first['section']<=0 or first['type']!=0 or first['storage']!=2:
        raise ValueError('Scene path span requires ordinary external data storage')
    section=coff.sections[first['section']-1]
    if(section['flags']&0xc0000040!=0xc0000040 or section['flags']&0x200000a0
       or len(section['data'])!=section['size']):
        raise ValueError('Scene path span requires writable initialized non-code data')
    start=first['value'];end=start+len(render())
    if start<0 or end>section['size']:raise ValueError('Scene path span exceeds complete compiled contribution')
    if any(start-3<=o<end for o,_,_ in section['relocations']):
        raise ValueError('Scene path initializer cannot contain pointer relocations')
    if any(s['storage']in(2,3)and s['section']==first['section']and start<=s['value']<end
           and s['name']!=SYMBOL and not s['name'].startswith('.')for s in coff.symbols.values()):
        raise ValueError('Foreign storage inside Scene path span')
    data=section['data'][start:end]
    if data!=render():raise ValueError('Compiled Scene path initializer or relative layout differs')
    return data


def compiled_consumers(coff, source=SOURCE):
    count=0
    for name,expected in CONSUMERS[source].items():
        code,refs=coff.function(name);uses=[(o,k)for o,t,k in refs if t==SYMBOL]
        if len(uses)!=len(expected)or any(k!=6 for _,k in uses)or [struct.unpack_from('<I',code,o)[0]for o,_ in uses]!=expected:
            raise ValueError('Native Scene path address/addend differs: '+name)
        count+=len(uses)
    return count


def verify_consumers(root,target,original,coff,config,source=SOURCE):
    from verify_matching import address_correspondences,placed_region
    functions=inventory(root);mapped=address_correspondences(root,target,functions,config['global_symbols']);_,sections=pe_inventory(original)
    for symbol,(rva,size)in ROOTS[source].items():
        fn=next(f for f in functions if '_'+f['symbol_name']==symbol)
        if fn['source_path']!=source or fn['code_ranges']!=[dict(rva=rva,byte_size=size)]:
            raise ValueError('Scene path consumer requires its entire authenticated region')
        va=int(target['image_base'],16)+rva
        section=next(s for s in sections if s['rva']<=rva and rva+size<=s['rva']+s['raw_size'])
        offset=section['raw_offset']+rva-section['rva'];(code,refs),resolved=placed_region(coff,symbol,va,size,mapped)
        result=compare_function(original[offset:offset+size],code,va,refs,resolved)
        if result['state']!='relocation_match':raise ValueError('Complete native scene consumer differs: '+symbol)


def reject_duplicate_paths(coff):
    if any(storage_definitions(coff,name) for name in POOLED):
        raise ValueError('Duplicate pooled scene path backing')


def validate(root=ROOT, manifest_path=None):
    target,original=load_target(root);_,sections=pe_inventory(original)
    rva=BASE_VA-int(target['image_base'],16)
    owners=[s for s in sections if s['rva']<=rva and rva+len(render())<=s['rva']+s['raw_size']]
    if len(owners)!=1:raise ValueError('Original Scene path span requires one file-backed section')
    section=owners[0];nt=struct.unpack_from('<I',original,60)[0];optional=struct.unpack_from('<H',original,nt+20)[0]
    flags=struct.unpack_from('<I',original,nt+24+optional+40*sections.index(section)+36)[0]
    if flags&0xc0000040!=0xc0000040 or flags&0x200000a0:
        raise ValueError('Original Scene path span requires writable initialized non-code storage')
    offset=section['raw_offset']+rva-section['rva']
    if original[offset:offset+len(render())]!=render():raise ValueError('Original Scene path values differ')
    config=json.loads((root/'decomp/matching.json').read_text());binding=config['global_symbols'].get(SYMBOL)
    if not binding or binding['va']!=BASE_VA or not inside(root,binding['evidence']).is_file():
        raise ValueError('Scene path address correspondence/evidence differs')
    result=dict(initialized_bytes=len(render()),data_va=hex(BASE_VA),source=SOURCE,sha256=sha(render()),
                compiled=False,exact_executable_equality=False)
    if manifest_path is None:return result
    path=Path(manifest_path).resolve()
    if not path.is_relative_to((root/'build/matching').resolve()):raise ValueError('Scene path check requires production matching manifest')
    raw=path.read_bytes();manifest=json.loads(raw);required={f['source_path']for f in inventory(root)if f['analysis_stage']=='reconstructed'}
    if(set(manifest['objects'])!=required or manifest['inputs']!=input_hashes(root)
       or manifest['toolchain_lock']!=sha((root/'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Scene path check requires every fresh complete owner and pinned inputs')
    owner_hash=None;consumers=0
    for source,item in manifest['objects'].items():
        if item['exit_code']!=0 or not item['sha256']:raise ValueError('Scene path check requires compiling complete owners')
        data=inside(root,item['object']).read_bytes()
        if sha(data)!=item['sha256']:raise ValueError('Scene path object differs from manifest')
        coff=Coff(data)
        reject_duplicate_paths(coff)
        if source==SOURCE:
            compiled_span(coff);owner_hash=sha(data)
        elif storage_definitions(coff,SYMBOL):raise ValueError('Duplicated Scene path backing in '+source)
        if source in CONSUMERS:
            consumers+=compiled_consumers(coff,source);verify_consumers(root,target,original,coff,config,source)
    if owner_hash is None or consumers!=10:raise ValueError('Missing complete Scene path owner or consumer')
    result.update(compiled=True,native_references=consumers,manifest_sha256=sha(raw),source_object_sha256=owner_hash)
    return result


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--manifest',type=Path);args=parser.parse_args()
    print(json.dumps(validate(manifest_path=args.manifest),indent=2))
