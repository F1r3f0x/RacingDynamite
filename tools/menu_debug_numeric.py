"""Authenticate the readonly debug projection span and its complete native users."""
import argparse
import json
from pathlib import Path
import struct
from matching_build import ROOT, input_hashes
from matching_core import Coff, sha, compare_function
from windows_tracking import inside, inventory, load_target, pe_inventory
SOURCE = 'decomp/src/menu.c'
BASE_VA = 0x479760
SYMBOL = '_g_menuDebugNumeric'
HALF_SYMBOL = '$T28361'
HALF_VA = BASE_VA + 24
HALF_OPERAND = 23
CONSUMERS = {'_Menu_DrawDebugTrackRadar': [0,8,0,16,0,8,0,16]}
ROOTS = {'_Menu_DrawDebugCrosshair': (0x14e00,61),
         '_Menu_DrawDebugTrackRadar': (0x14c70,303),
         '_Menu_DrawDebugRacerBars': (0x14da0,91),
         '_Menu_DrawDebugPointStub': (0x160a0,1)}


def render():
    return struct.pack('<4d', 1.0 / 16.0, 100.0, 160.0, 1.0 / 2.0)


def storage_definitions(coff, name):
    return [s for s in coff.symbols.values()if s['name']==name and(s['section']!=0 or s['value'])]


def compiled_span(coff):
    definitions=storage_definitions(coff,SYMBOL)
    if len(definitions)!=1:raise ValueError('Missing or ambiguous debug numeric storage')
    first=definitions[0]
    if first['section']<=0 or first['type']!=0 or first['storage']!=2:
        raise ValueError('Debug numeric span requires ordinary external data storage')
    section=coff.sections[first['section']-1]
    if(section['flags']&0x40000040!=0x40000040 or section['flags']&0xa00000a0
       or len(section['data'])!=section['size']):
        raise ValueError('Debug numeric span requires readonly initialized non-code data')
    start=first['value'];end=start+len(render())
    if start<0 or end>section['size']:raise ValueError('Debug numeric span exceeds complete compiled contribution')
    if any(start-3<=o<end for o,_,_ in section['relocations']):
        raise ValueError('Debug numeric initializer cannot contain pointer relocations')
    if any(s['storage']in(2,3)and s['section']==first['section']and start<=s['value']<end
           and s['name']!=SYMBOL and not s['name'].startswith('.')for s in coff.symbols.values()):
        raise ValueError('Foreign storage inside debug numeric span')
    data=section['data'][start:end]
    if data!=render():raise ValueError('Compiled debug numeric initializer or relative layout differs')
    return data


def compiled_consumers(coff):
    count=0
    for name,expected in CONSUMERS.items():
        code,refs=coff.function(name);uses=[(o,k)for o,t,k in refs if t==SYMBOL]
        if len(uses)!=len(expected)or any(k!=6 for _,k in uses)or [struct.unpack_from('<I',code,o)[0]for o,_ in uses]!=expected:
            raise ValueError('Native debug numeric address/addend differs: '+name)
        count+=len(uses)
    compiled_half(coff)
    name='_Menu_DrawDebugCrosshair'
    code,refs=coff.function(name)
    uses=[(o,k)for o,t,k in refs if t==HALF_SYMBOL]
    if (len(code)!=ROOTS[name][1] or uses!=[(HALF_OPERAND,6)]
        or struct.unpack_from('<I',code,HALF_OPERAND)[0]!=0
        or any(t==SYMBOL for _,t,_ in refs)):
        raise ValueError('Native crosshair literal address/addend differs')
    definitions=storage_definitions(coff,name)
    if len(definitions)!=1 or definitions[0]['section']<=0:
        raise ValueError('Crosshair literal requires one defined consumer')
    function=definitions[0]
    all_uses=[(i+1,o,k)for i,s in enumerate(coff.sections)
              for o,t,k in s['relocations']if t==HALF_SYMBOL]
    if all_uses!=[(function['section'],function['value']+HALF_OPERAND,6)]:
        raise ValueError('Crosshair literal has a foreign or duplicate consumer')
    return count+1


def compiled_half(coff):
    """Retain the aggregate and authenticate the compiler's additional literal."""
    definitions=storage_definitions(coff,HALF_SYMBOL)
    if len(definitions)!=1:
        raise ValueError('Missing or ambiguous crosshair literal storage')
    symbol=definitions[0]
    if symbol['section']<=0 or symbol['type']!=0 or symbol['storage']!=3:
        raise ValueError('Crosshair literal requires compiler-local data storage')
    section=coff.sections[symbol['section']-1]
    if(section['flags']&0x40000040!=0x40000040 or section['flags']&0xa00000a0
       or len(section['data'])!=section['size']):
        raise ValueError('Crosshair literal requires readonly initialized non-code data')
    start=symbol['value'];end=start+8
    if start<0 or end>section['size']:
        raise ValueError('Crosshair literal exceeds complete compiled contribution')
    if any(start-3<=o<end for o,_,_ in section['relocations']):
        raise ValueError('Crosshair literal cannot contain pointer relocations')
    if any(s['storage']in(2,3)and s['section']==symbol['section']and start<=s['value']<end
           and s['name']!=HALF_SYMBOL and not s['name'].startswith('.')for s in coff.symbols.values()):
        raise ValueError('Foreign storage inside crosshair literal')
    data=section['data'][start:end]
    if data!=struct.pack('<d',1.0/2.0):
        raise ValueError('Compiled crosshair literal differs from original half')
    return data


def verify_consumers(root,target,original,coff,config):
    from verify_matching import address_correspondences,placed_region
    functions=inventory(root);mapped=address_correspondences(root,target,functions,config['global_symbols']);_,sections=pe_inventory(original)
    for symbol,(rva,size)in ROOTS.items():
        fn=next(f for f in functions if '_'+f['symbol_name']==symbol)
        if fn['source_path']!=SOURCE or fn['code_ranges']!=[dict(rva=rva,byte_size=size)]:
            raise ValueError('Debug numeric consumer requires its entire authenticated region')
        va=int(target['image_base'],16)+rva
        section=next(s for s in sections if s['rva']<=rva and rva+size<=s['rva']+s['raw_size'])
        offset=section['raw_offset']+rva-section['rva'];(code,refs),resolved=placed_region(coff,symbol,va,size,mapped)
        result=compare_function(original[offset:offset+size],code,va,refs,resolved)
        if result['state']!='relocation_match':raise ValueError('Complete native debug consumer differs: '+symbol)


def validate(root=ROOT, manifest_path=None):
    target,original=load_target(root);_,sections=pe_inventory(original)
    rva=BASE_VA-int(target['image_base'],16)
    owners=[s for s in sections if s['rva']<=rva and rva+len(render())<=s['rva']+s['raw_size']]
    if len(owners)!=1:raise ValueError('Original debug numeric span requires one file-backed section')
    section=owners[0];nt=struct.unpack_from('<I',original,60)[0];optional=struct.unpack_from('<H',original,nt+20)[0]
    flags=struct.unpack_from('<I',original,nt+24+optional+40*sections.index(section)+36)[0]
    if flags&0x40000040!=0x40000040 or flags&0xa00000a0:
        raise ValueError('Original debug numeric span requires readonly initialized non-code storage')
    offset=section['raw_offset']+rva-section['rva']
    if original[offset:offset+len(render())]!=render():raise ValueError('Original debug numeric values differ')
    config=json.loads((root/'decomp/matching.json').read_text());binding=config['global_symbols'].get(SYMBOL)
    if not binding or binding['va']!=BASE_VA or not inside(root,binding['evidence']).is_file():
        raise ValueError('Debug numeric address correspondence/evidence differs')
    half=config['global_symbols'].get(HALF_SYMBOL)
    if not half or half['va']!=HALF_VA or not inside(root,half['evidence']).is_file():
        raise ValueError('Crosshair literal address correspondence/evidence differs')
    result=dict(initialized_bytes=len(render()),data_va=hex(BASE_VA),source=SOURCE,sha256=sha(render()),
                compiled=False,exact_executable_equality=False)
    if manifest_path is None:return result
    path=Path(manifest_path).resolve()
    if not path.is_relative_to((root/'build/matching').resolve()):raise ValueError('Debug numeric check requires production matching manifest')
    raw=path.read_bytes();manifest=json.loads(raw);required={f['source_path']for f in inventory(root)if f['analysis_stage']=='reconstructed'}
    if(set(manifest['objects'])!=required or manifest['inputs']!=input_hashes(root)
       or manifest['toolchain_lock']!=sha((root/'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Debug numeric check requires every fresh complete owner and pinned inputs')
    owner_hash=None;consumers=0
    for source,item in manifest['objects'].items():
        if item['exit_code']!=0 or not item['sha256']:raise ValueError('Debug numeric check requires compiling complete owners')
        data=inside(root,item['object']).read_bytes()
        if sha(data)!=item['sha256']:raise ValueError('Debug numeric object differs from manifest')
        coff=Coff(data)
        if source==SOURCE:
            compiled_span(coff);owner_hash=sha(data);consumers+=compiled_consumers(coff);verify_consumers(root,target,original,coff,config)
        elif (storage_definitions(coff,SYMBOL)or storage_definitions(coff,HALF_SYMBOL)
              or any(t==HALF_SYMBOL for s in coff.sections for _,t,_ in s['relocations'])):
            raise ValueError('Duplicated or foreign debug numeric backing/reference in '+source)
    if owner_hash is None or consumers!=9:raise ValueError('Missing complete debug numeric owner or consumer')
    result.update(compiled=True,native_references=consumers,compiler_literal_bytes=8,literal_original_va=hex(HALF_VA),
                  manifest_sha256=sha(raw),source_object_sha256=owner_hash)
    return result


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--manifest',type=Path);args=parser.parse_args()
    print(json.dumps(validate(manifest_path=args.manifest),indent=2))
