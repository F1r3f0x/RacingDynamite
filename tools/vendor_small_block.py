"""Whole locked sbheap.c: original allocator, semantic state and legacy labels."""
import json
import struct

import pefile

from linked_code import placement
from linked_private import fixups
from matching_core import Coff, compare_function, sha
from windows_debug import FPO, debug_overlay
from windows_tracking import inside, load_target

SOURCE = 'docs/library/crt_small_block_allocator.json'
OWNER = 'crt_small_block_allocator.obj'
FUNCTIONS = {
    '__get_sbh_threshold': ('Crt_GetSmallBlockThreshold',0x6af10,6,'uint32_t __cdecl (void)'),
    '__set_sbh_threshold': ('Crt_SetSmallBlockThreshold',0x6af20,31,'int32_t __cdecl (uint32_t)'),
    '___sbh_new_region': ('__sbh_new_region',0x6af40,368,'cdecl'),
    '___sbh_release_region': ('__sbh_release_region',0x6b0b0,94,'cdecl'),
    '___sbh_decommit_pages': ('__sbh_decommit_pages',0x6b110,215,'cdecl'),
    '___sbh_find_block': ('__sbh_find_block',0x6b1f0,81,'cdecl'),
    '___sbh_free_block': ('__sbh_free_block',0x6b250,70,'cdecl'),
    '___sbh_alloc_block': ('__sbh_alloc_block',0x6b2a0,635,'cdecl'),
    '___sbh_alloc_block_from_page': ('__sbh_alloc_block_from_page',0x6b520,380,'cdecl'),
    '___sbh_resize_block': ('__sbh_resize_block',0x6b6a0,200,'cdecl'),
    '___sbh_heap_check': ('__sbh_heap_check',0x6b770,460,'cdecl; int32_t(void); COFF ___sbh_heap_check authenticated by pinned LIBC.LIB member134 and original 460-byte body')}
ALIASES = [dict(coff_symbol='_'+logical,target=name) for name,(logical,*_) in list(FUNCTIONS.items())[:2]]
DATA = {
    '___small_block_heap': ('_g_crtSbhHead',0,2),
    '___sbh_p_starting_region$S7714': ('_g_crtSbhCurrentRegion',0x814,3),
    '___sbh_decommitable_pages$S7715': ('_g_crtSbhEmptyPages',0x818,3),
    '___sbh_threshold': ('_g_crtSmallBlockThreshold',0x81c,2)}
STATE = [dict(rva=0xbb408,byte_size=0x820,self_pointers=[0,4,0x814],
              sentinels=[0x10,0x410],threshold=dict(offset=0x81c,value=0x1e0))]
BINDINGS = ['__imp__HeapFree@12','__crtheap','__imp__VirtualFree@12','__imp__HeapAlloc@12','__imp__VirtualAlloc@16']
HEAP = '_g_crtHeapHandle'
CHECKPOINT_HEAP_OWNER = 'windows_zero_fill.obj'
GROUP_RVA, GROUP_SIZE = 0x6af10,0xa2c


def initializer(start):
    data=bytearray(0x820)
    for offset in (0,4,0x814):struct.pack_into('<I',data,offset,start)
    data[0x10]=data[0x410]=0xff
    struct.pack_into('<I',data,0x81c,0x1e0)
    return bytes(data)


def order_object(raw,recipe):
    declared={f.get('coff_symbol'):(f.get('symbol'),f.get('rva'),f.get('byte_size'),f.get('abi')) for f in recipe['functions']}
    if (recipe['source_file']!='sbheap.c' or len(recipe['functions'])!=11 or declared!=FUNCTIONS or
            recipe['data']!=STATE or recipe['bindings']!=BINDINGS or recipe['code_aliases']!=ALIASES):
        raise ValueError('Small-block runtime requires its whole member, exact APIs, state and bindings')
    c=Coff(raw);functions={s['name']:s for s in c.symbols.values() if s['section']>0 and s['type']&32}
    undefined=[s for s in c.symbols.values() if s['section']==0]
    if (len(c.sections)!=23 or set(functions)!=set(FUNCTIONS) or
            [s['aux'].rstrip(b'\0') for s in c.symbols.values() if s['storage']==103]!=[b'sbheap.c'] or
            [s['name'] for s in undefined]!=BINDINGS or
            any(s['storage']!=2 or s['value'] or s['aux'] or s['type']!=(0 if s['name']=='__crtheap' else 32) for s in undefined)):
        raise ValueError('Small-block whole object or external identity differs')
    for i,(name,(_,_,size,_)) in enumerate(FUNCTIONS.items()):
        s=functions[name];code,frame=c.sections[2*i+1:2*i+3]
        if (s['section']!=2*i+2 or s['value'] or s['type']!=32 or s['storage']!=2 or
                len(c.function(name)[0])!=size or code['flags']!=0x60501020 or
                frame['flags']!=0x42101048 or frame['size']!=16 or frame['relocations']!=[(0,name,7)]):
            raise ValueError('Small-block complete code or native FPO differs')
    if (c.sections[0]!=dict(size=0x820,data=initializer(0),flags=0xc0400040,
            relocations=[(at,'___small_block_heap',6) for at in (0,4,0x814)]) or
            raw[20:28]!=b'.data\0\0\0' or c.symbols[2]['name']!='.data'):
        raise ValueError('Small-block entire initialized state or self relocations differ')
    for name,(_,offset,storage) in DATA.items():
        if [s for s in c.symbols.values() if s['name']==name]!=[dict(name=name,value=offset,section=1,type=0,storage=storage,aux=b'')]:
            raise ValueError('Small-block field definition differs')
    symoff,count=struct.unpack_from('<II',raw,8);strings_at=symoff+18*count
    if strings_at+struct.unpack_from('<I',raw,strings_at)[0]!=len(raw):raise ValueError('Unexpected small-block trailing metadata')
    table=bytearray(raw[symoff:strings_at]);strings=bytearray(raw[strings_at:])
    def name_record(name):
        offset=len(strings);strings.extend(name.encode('ascii')+b'\0');return struct.pack('<II',0,offset)
    section_name=name_record('.RTEXT$Y0');table[2*18:2*18+8]=section_name
    for i,s in c.symbols.items():
        if s['name']=='__crtheap':table[i*18:i*18+8]=name_record(HEAP)
    added={alias:dict(name=alias,value=offset,section=1,type=0,storage=2,aux=b'') for alias,offset,_ in DATA.values()}
    added.update({a['coff_symbol']:dict(name=a['coff_symbol'],value=0,section=functions[a['target']]['section'],type=0,storage=2,aux=b'') for a in ALIASES})
    for s in added.values():table.extend(name_record(s['name'])+struct.pack('<IhHBB',s['value'],s['section'],0,2,0))
    struct.pack_into('<I',strings,0,len(strings));result=bytearray(raw[:symoff])+table+strings
    struct.pack_into('<I',result,12,count+len(added))
    header_name=('/'+str(struct.unpack('<II',section_name)[1])).encode('ascii')
    if len(header_name)>8:raise ValueError('Small-block section name offset is not representable')
    result[20:28]=header_name.ljust(8,b'\0')
    derived=bytes(result);after=Coff(derived)
    expected=[dict(s,relocations=[(at,HEAP if n=='__crtheap' else n,k) for at,n,k in s['relocations']]) for s in c.sections]
    if after.sections!=expected:raise ValueError('Small-block conversion changed payloads or relocations')
    for i,s in c.symbols.items():
        name='.RTEXT$Y0' if i==2 else HEAP if s['name']=='__crtheap' else s['name']
        if after.symbols[i]!=dict(s,name=name):raise ValueError('Small-block conversion changed original symbol metadata')
    if {s['name']:s for i,s in after.symbols.items() if i>=count}!=added:raise ValueError('Small-block public field/API labels differ')
    return derived,dict(kind='whole_small_block_state_and_legacy_labels',derived_object_sha256=sha(derived),
        original_symbol_indices_unchanged=True,section_payloads_unchanged=True,relocation_records_unchanged=True,
        original_entry_values_unchanged=True,external_symbol_aliases={'__crtheap':HEAP},code_aliases=ALIASES,
        public_data_aliases={alias:offset for alias,offset,_ in DATA.values()},checkpoint_data_section='.RTEXT$Y0')


def binding_addresses(root,recipe):
    if recipe['bindings']!=BINDINGS:raise ValueError('Small-block external binding list differs')
    definitions=json.loads((root/'decomp/matching.json').read_text())['global_symbols']
    addresses={};proofs=[]
    from windows_imports import derive
    imports=json.loads((root/'decomp/imports.json').read_text())
    if imports!=derive(load_target(root)[1]):raise ValueError('Small-block imports lack authenticated original metadata')
    # LINK reports this four-byte vendor definition as <common>, not heapinit.obj.
    from build_directplay_imports import archive_records
    from matching_build import toolchain
    common=[raw for _,_,raw in archive_records((toolchain(root)/'lib/LIBC.LIB').read_bytes())
            if sha(raw)=='62279a7952474ca46e137b65f28d76d066e8fb0c2bddcf056776f85969f2c66b']
    if len(common)!=1 or [s for s in Coff(common[0]).symbols.values() if s['name']=='__crtheap']!=[
            dict(name='__crtheap',value=4,section=0,type=0,storage=2,aux=b'')]:
        raise ValueError('Pinned heapinit.c common heap-handle definition differs')
    proofs.append(dict(symbol='__crtheap',kind='pinned_common_definition',source_file='heapinit.c',
        member_sha256=sha(common[0]),bytes=4,linked_vendor_owner='<common>',
        checkpoint_owner=CHECKPOINT_HEAP_OWNER,checkpoint_recipe='decomp/zero_fill.json'))
    imported={imports['image_base']+item['iat_rva']:(group['dll'],item) for group in imports['descriptors'] for item in group['imports']}
    for name in BINDINGS:
        alias=HEAP if name=='__crtheap' else name;d=definitions.get(alias)
        if not d or not inside(root,d['evidence']).is_file():raise ValueError('Missing authored small-block external correspondence')
        if name!='__crtheap':
            api=name[len('__imp__'):].split('@')[0];entry=imported.get(d['va'])
            if not entry or entry[0]!='KERNEL32.dll' or entry[1].get('name')!=api:raise ValueError('Small-block IAT identity differs')
        addresses[name]=addresses[alias]=d['va'];proofs.append(dict(symbol=name,source_symbol=alias,va=d['va'],evidence=d['evidence']))
    for a in ALIASES:addresses[a['coff_symbol']]=0x400000+FUNCTIONS[a['target']][1]
    return addresses,proofs


def data_addresses(root,recipe,coff):
    if recipe['data']!=STATE:raise ValueError('Small-block whole semantic state differs')
    definitions=json.loads((root/'decomp/matching.json').read_text())['global_symbols'];addresses={};start=0x4bb408
    _,raw=load_target(root);image=pefile.PE(data=raw);rva=start-0x400000;section=image.get_section_by_rva(rva)
    if (section is None or section.Name.rstrip(b'\0')!=b'.data' or section.Characteristics!=0xc0000040 or
            image.get_data(rva,0x820)!=initializer(start) or coff.sections[0]['data']!=initializer(0) or
            {s for s in fixups(image,raw) if rva-3<=s<rva+0x820}!={rva+at for at in (0,4,0x814)}):
        raise ValueError('Original small-block state, self pointers or relocations differ')
    for name,(alias,offset,_) in DATA.items():
        d=definitions.get(alias)
        if not d or d['va']!=start+offset or not inside(root,d['evidence']).is_file():raise ValueError('Missing authored small-block field correspondence')
        addresses[name]=addresses[alias]=start+offset
    return addresses,{1},dict(original_rva=rva,bytes=0x820,self_pointers=3,sentinels=2,initial_threshold=480)


def verify_linked(root,original,linked,records,*,vendor=False):
    from vendor_objects import read_recipe
    from vendor_file_runtime import writable_zero
    from windows_imports import verify_linked_layout
    _,raw,_,old=read_recipe(root,SOURCE);coff=Coff(raw)
    native,image=pefile.PE(data=original),pefile.PE(data=linked);base=image.OPTIONAL_HEADER.ImageBase
    owner='LIBC:sbheap.obj' if vendor else OWNER;addresses={};records=dict(records)
    import_layout=verify_linked_layout(linked,json.loads((root/'decomp/imports.json').read_text()))
    for name in BINDINGS:
        actual='__crtheap' if vendor and name=='__crtheap' else HEAP if name=='__crtheap' else name
        r=records[actual]
        if r['function']:
            raise ValueError('Small-block external heap or IAT owner differs')
        if name=='__crtheap':writable_zero(image,r,'<common>' if vendor else CHECKPOINT_HEAP_OWNER)
        elif r['address']!=old[name]+import_layout['section_rva_delta']:
            raise ValueError('Small-block linked named IAT identity differs')
        addresses[name]=addresses[HEAP if name=='__crtheap' else name]=r['address']
    for name in FUNCTIONS:addresses[name]=records[name]['address']
    start=records['___small_block_heap']['address']
    section=image.get_section_by_rva(start-base)
    if (section is None or section.Name.rstrip(b'\0')!=b'.data' or section.Characteristics!=0xc0000040 or
            start-base+0x820>section.VirtualAddress+min(section.SizeOfRawData,section.Misc_VirtualSize) or
            image.get_data(start-base,0x820)!=initializer(start)):
        raise ValueError('Small-block whole linked initializer differs')
    segment=image.sections.index(section)+1;base_offset=start-base-section.VirtualAddress
    def check_field(record,at):
        if (record['owner']!=owner or record['function'] or record['address']!=start+at or
                record['segment']!=segment or record['offset']!=base_offset+at):
            raise ValueError('Small-block data field owner, segment or offset differs')
    for name,(alias,offset,storage) in DATA.items():
        if storage==2:
            check_field(records[name],offset)
        if not vendor:
            check_field(records[alias],offset)
        addresses[name]=addresses[alias]=start+offset
    for a in ALIASES:
        addresses[a['coff_symbol']]=addresses[a['target']]
        if not vendor:
            r=records[a['coff_symbol']];target=records[a['target']]
            if r['owner']!=owner or any(r[k]!=target[k] for k in ('address','segment','offset')):raise ValueError('Small-block legacy API label differs')
    first=addresses[next(iter(FUNCTIONS))];expected=bytearray(native.get_data(GROUP_RVA,GROUP_SIZE));sites=set();original_sites=set()
    frames=list(FPO.iter_unpack(debug_overlay(linked)[2]));native_frames={r[0]:r[1:] for r in FPO.iter_unpack(debug_overlay(original)[2])}
    for i,(name,(_,rva,size,_)) in enumerate(FUNCTIONS.items()):
        r=records[name];body,refs=coff.function(name)
        if r['address']!=first+rva-GROUP_RVA:raise ValueError('Small-block original whole-member relative placement differs')
        actual=placement(image,name,r,size,owner)
        if any(compare_function(a,body,at,refs,bindings)['state']!='relocation_match' for a,at,bindings in
                ((native.get_data(rva,size),0x400000+rva,old),(actual,r['address'],addresses))):
            raise ValueError('Small-block complete instructions or operands differ')
        addend,*frame=FPO.unpack(coff.sections[2*i+2]['data'])
        if addend or native_frames.get(rva)!=tuple(frame) or frames.count((r['address']-base,*frame))!=1:raise ValueError('Small-block native FPO differs')
        for at,target,kind in refs:
            value=addresses[target]+struct.unpack_from('<I',body,at)[0]-(r['address']+at+4 if kind==20 else 0)
            struct.pack_into('<I',expected,rva-GROUP_RVA+at,value&0xffffffff)
            if kind==6:sites.add(r['address']-base+at);original_sites.add(rva+at)
            elif kind!=20:raise ValueError('Unsupported small-block code relocation')
    if image.get_data(first-base,GROUP_SIZE)!=expected:raise ValueError('Small-block whole code group or padding differs')
    for pe,payload,code_at,code_sites,data_at in ((native,original,GROUP_RVA,original_sites,0xbb408),(image,linked,first-base,sites,start-base)):
        all_sites=fixups(pe,payload)
        if ({r for r in all_sites if code_at<=r<code_at+GROUP_SIZE}!=code_sites or
                {r for r in all_sites if data_at-3<=r<data_at+0x820}!={data_at+at for at in (0,4,0x814)}):raise ValueError('Small-block complete HIGHLOW sites differ')
    return dict(functions=11,code_bytes=2540,group_bytes=GROUP_SIZE,padding_bytes=GROUP_SIZE-2540,
        original_frame_records=11,code_highlow_sites=len(sites),data_highlow_sites=3,initialized_bytes=0x820,
        public_field_labels=0 if vendor else 4,legacy_api_labels=0 if vendor else 2,
        private_data_offsets_from_complete_member=True,absolute_original_placement_recovered=first==0x400000+GROUP_RVA)
