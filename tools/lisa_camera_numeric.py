"""Authenticate LISA calibration storage and complete engine/camera consumers."""
import argparse
import json
from pathlib import Path
import struct
from matching_build import ROOT,input_hashes
from matching_core import Coff,sha,compare_function
from windows_tracking import inside,inventory,load_target,pe_inventory
SOURCE='decomp/src/lisa3d.c'
SPAN='_g_lisaProjectionNumeric'
RADIANS='_g_lisaSceneAngleScale'
TRANSFORM_SCALES={
    '_g_lisaSceneScale1024': (0x47ae70,1024.0),
    '_g_lisaSceneScale262144': (0x47ae78,262144.0),
    '_g_lisaSceneScale4096': (0x47ae80,4096.0),
    '_g_lisaSceneScale256': (0x47ae88,256.0),
}
ORIENTATION_SCALES={
    '_g_lisaOrientationToTenths':(0x47ae20,572.957795130822),
    '_g_lisaOrientationAngle2700':(0x47ae28,2700.0),
    '_g_lisaOrientationAngle900':(0x47ae30,900.0),
    '_g_lisaOrientationAngle1800':(0x47ae38,1800.0),
}
SCALE='?fixed_scale@?1??Lisa_BuildVisibilityMatrix@@9@9'
NEGATIVE='?negative_fixed_scale@?1??Lisa_BuildVisibilityMatrix@@9@9'
# Natural binary64 alignment, not an opaque byte initializer in production.
CALIBRATION=struct.pack('<9df4xdf4x',0.1,0.017453292519943334,
    0.003125,253.0,0.005,207.45999999999998,1.0/240.0,1.0/3.0,40.0,
    0.5,0.0078125,2.0)
CELLS={SPAN:(0x47adc0,CALIBRATION),RADIANS:(0x47ae68,struct.pack('<d',-0.0017453292519943333)),
       **{name:(va,struct.pack('<d',number)) for name,(va,number) in TRANSFORM_SCALES.items()},
       **{name:(va,struct.pack('<d',number)) for name,(va,number) in ORIENTATION_SCALES.items()},
       SCALE:(0x47ae90,struct.pack('<d',16384.0)),NEGATIVE:(0x47ae98,struct.pack('<d',-16384.0))}
ROOTS={'_Lisa_InitEngineMemory':(0x468d0,863),'_Lisa_SetCameraViewport':(0x471e0,146),
       '_Lisa_UpdateCameraOrientation':(0x48990,657),
       '_Lisa_TransformVertices':(0x49e70,1366),'_Lisa_TransformVerticesPanorama':(0x4a3d0,1318),
       '_Lisa_BuildVisibilityMatrix':(0x4b340,294),'_Lisa_GenerateMipmaps':(0x47280,830)}
CONSUMERS={'_Lisa_InitEngineMemory':[(SPAN,0),(SPAN,8)],
           '_Lisa_SetCameraViewport':[(SPAN,i)for i in [16,24,32,40,48,56,64,72,72]],
           '_Lisa_GenerateMipmaps':[(SPAN,80),(SPAN,88),(SPAN,88)],
           '_Lisa_BuildVisibilityMatrix':[(RADIANS,0)]*3+[(SCALE,0),(NEGATIVE,0)]+[(SCALE,0)]*4+[(NEGATIVE,0)]+[(SCALE,0)]*2}
for consumer,scale in (('_Lisa_TransformVertices','_g_lisaSceneScale1024'),
                       ('_Lisa_TransformVerticesPanorama','_g_lisaSceneScale256')):
    CONSUMERS[consumer]=([(RADIANS,0)]*3+[(scale,0)]*2+
                         [('_g_lisaSceneScale262144',0)]*3+[('_g_lisaSceneScale4096',0)]*3)
CONSUMERS['_Lisa_UpdateCameraOrientation']=[
    ('_g_lisaOrientation'+suffix,0)
    for suffix in ('ToTenths','ToTenths','Angle2700','ToTenths','ToTenths',
                   'Angle900','ToTenths','Angle1800','ToTenths','Angle2700')
]
PUBLIC_CELLS={SPAN,RADIANS,*TRANSFORM_SCALES,*ORIENTATION_SCALES}
RETIRED=('_s_lisaCameraViewportFactors$','_s_lisaCameraCenterFactor$',
         '_s_lisaMipEstimateScale$','_s_lisaMipEstimateGrowth$',
         '?rotation_to_radians@?1??Lisa_BuildVisibilityMatrix@@9@9')

def storage_definitions(coff,name):
    return [s for s in coff.symbols.values()if s['name']==name and(s['section']!=0 or s['value'])]

def compiled(coff):
    ranges=[]
    transform_cells=[]
    orientation_cells=[]
    if any(s['name'].startswith(RETIRED) and (s['section']!=0 or s['value']) for s in coff.symbols.values()):
        raise ValueError('Retired separate camera/mipmap numeric backing')
    for name,(_,payload)in CELLS.items():
        ss=storage_definitions(coff,name)
        if len(ss)!=1:raise ValueError('Missing or ambiguous camera numeric storage: '+name)
        s=ss[0]
        if s['section']<=0 or s['type']!=0 or s['storage']!=(2 if name in PUBLIC_CELLS else 3):
            raise ValueError('Camera numeric storage requires its canonical public/source-private data definition')
        sec=coff.sections[s['section']-1];start=s['value'];end=start+len(payload)
        if(sec['flags']&0x40000040!=0x40000040 or sec['flags']&0xa00000a0 or len(sec['data'])!=sec['size']):
            raise ValueError('Camera numeric storage requires readonly initialized non-code data')
        if start<0 or end>sec['size']:raise ValueError('Camera numeric storage exceeds complete contribution')
        if any(start-3<=o<end for o,_,_ in sec['relocations']):raise ValueError('Camera numeric initializer has pointer relocations')
        if any(t['storage']in(2,3)and t['section']==s['section']and start<=t['value']<end and t['name']!=name and not t['name'].startswith('.')for t in coff.symbols.values()):
            raise ValueError('Foreign storage inside camera numeric cell')
        if any(section==s['section']and max(start,left)<min(end,right)for section,left,right in ranges):
            raise ValueError('Overlapping camera numeric definitions')
        if sec['data'][start:end]!=payload:raise ValueError('Compiled camera numeric initializer differs')
        ranges.append((s['section'],start,end))
        if name==RADIANS or name in TRANSFORM_SCALES:
            transform_cells.append((s['section'],start))
        if name in ORIENTATION_SCALES:
            orientation_cells.append((s['section'],start))
    owner,anchor=orientation_cells[0]
    if orientation_cells!=[(owner,anchor+8*i) for i in range(4)]:
        raise ValueError('Camera orientation constants require a contiguous source span')
    owner,anchor=transform_cells[0]
    if transform_cells!=[(owner,anchor+8*i) for i in range(5)]:
        raise ValueError('Camera transform constants are not a contiguous source span')
    return sum(len(payload)for _,payload in CELLS.values())

def compiled_consumers(coff):
    count=0
    for name,expected in CONSUMERS.items():
        code,refs=coff.function(name);uses=[(target,struct.unpack_from('<I',code,off)[0],kind)for off,target,kind in refs if target in CELLS]
        if uses!=[(target,addend,6)for target,addend in expected]:raise ValueError('Native camera numeric address/addend differs: '+name)
        if name=='_Lisa_GenerateMipmaps':
            prefixes=[code[off-2:off]for off,target,kind in refs if target==SPAN]
            if prefixes!=[bytes.fromhex('dc0d'),bytes.fromhex('d80d'),bytes.fromhex('d80d')]:
                raise ValueError('Mipmap numeric operand precision differs')
        count+=len(uses)
    return count

def verify_consumers(root,target,original,coff,config):
    from verify_matching import address_correspondences,placed_region
    functions=inventory(root);mapped=address_correspondences(root,target,functions,config['global_symbols']);_,sections=pe_inventory(original)
    for symbol,(rva,size)in ROOTS.items():
        fn=next(f for f in functions if '_'+f['symbol_name']==symbol)
        if fn['source_path']!=SOURCE or fn['code_ranges']!=[dict(rva=rva,byte_size=size)]:raise ValueError('Camera consumer requires its entire authenticated region')
        va=int(target['image_base'],16)+rva;sec=next(s for s in sections if s['rva']<=rva and rva+size<=s['rva']+s['raw_size']);offset=sec['raw_offset']+rva-sec['rva'];(code,refs),resolved=placed_region(coff,symbol,va,size,mapped)
        if compare_function(original[offset:offset+size],code,va,refs,resolved)['state']!='relocation_match':raise ValueError('Complete native camera consumer differs: '+symbol)

def validate(root=ROOT,manifest_path=None):
    target,original=load_target(root);_,sections=pe_inventory(original);cfg=json.loads((root/'decomp/matching.json').read_text())
    nt=struct.unpack_from('<I',original,60)[0];optional=struct.unpack_from('<H',original,nt+20)[0]
    for name,(va,payload)in CELLS.items():
        rv=va-int(target['image_base'],16);owners=[s for s in sections if s['rva']<=rv and rv+len(payload)<=s['rva']+s['raw_size']]
        if len(owners)!=1:raise ValueError('Original camera numeric cell requires one file-backed section')
        sec=owners[0];flags=struct.unpack_from('<I',original,nt+24+optional+40*sections.index(sec)+36)[0]
        if flags&0x40000040!=0x40000040 or flags&0xa00000a0:raise ValueError('Original camera numeric cell requires readonly initialized storage')
        offset=sec['raw_offset']+rv-sec['rva']
        if original[offset:offset+len(payload)]!=payload:raise ValueError('Original camera numeric value differs')
        binding=cfg['global_symbols'].get(name)
        if not binding or binding['va']!=va or not inside(root,binding['evidence']).is_file():raise ValueError('Camera numeric address correspondence/evidence differs')
    result=dict(initialized_bytes=184,calibration_relative_bytes=96,viewport_relative_bytes=60,matrix_independent_cells=2,transform_relative_bytes=40,orientation_relative_bytes=32,source=SOURCE,compiled=False,exact_executable_equality=False)
    if manifest_path is None:return result
    path=Path(manifest_path).resolve()
    if not path.is_relative_to((root/'build/matching').resolve()):raise ValueError('Camera numeric check requires production matching manifest')
    raw=path.read_bytes();m=json.loads(raw);required={f['source_path']for f in inventory(root)if f['analysis_stage']=='reconstructed'}
    if(set(m['objects'])!=required or m['inputs']!=input_hashes(root)or m['toolchain_lock']!=sha((root/'decomp/toolchain.lock.json').read_bytes())):
        raise ValueError('Camera numeric check requires every fresh complete owner and pinned inputs')
    owner=None;refs=0
    for source,item in m['objects'].items():
        if item['exit_code']!=0 or not item['sha256']:raise ValueError('Camera numeric check requires compiling complete owners')
        data=inside(root,item['object']).read_bytes()
        if sha(data)!=item['sha256']:raise ValueError('Camera numeric object differs from manifest')
        coff=Coff(data)
        if source==SOURCE:compiled(coff);refs=compiled_consumers(coff);verify_consumers(root,target,original,coff,cfg);owner=sha(data)
        elif any(storage_definitions(coff,n)for n in CELLS)or any(s['name'].startswith(RETIRED)and(s['section']!=0 or s['value'])for s in coff.symbols.values()):raise ValueError('Duplicate camera numeric backing in '+source)
    if owner is None or refs!=58:raise ValueError('Missing complete camera numeric owner or consumer')
    result.update(compiled=True,native_references=refs,source_object_sha256=owner,manifest_sha256=sha(raw));return result

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--manifest',type=Path);args=parser.parse_args();print(json.dumps(validate(manifest_path=args.manifest),indent=2))
