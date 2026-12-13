"""Complete pinned search members, including the pre-entry character-search code."""
import struct

import pefile

from linked_code import placement
from linked_private import fixups
from matching_core import Coff, compare_function, sha
from windows_debug import FPO, debug_overlay

CHARACTER = 'docs/library/crt_character_search.json'
SUBSTRING = 'docs/library/crt_substring_search.json'
GROUP = '_Crt_CharacterSearchGroup'
HELPER = '___from_strstr_to_strchr'
PROFILES = {
    'character': dict(source=CHARACTER,file='intel\\strchr.asm',sha256='0352cc8fc0af4813e98f40cc376b4ecb23008e4dea5b323344bcbe8973dd6c02',
        logical='strchr',entry=0x6f6b0,rva=0x6f6a0,size=204,key=GROUP,api='_strchr',offset=16,bindings=[],
        abi='cdecl',ranges=[dict(rva=0x6f6b0,byte_size=188)],routine_sha256='6979c6178f67a389b905ed0e7c5328630a49bc83d5660fb2758fd6de07864049',owner='crt_character_search.obj',vendor_owner='LIBC:strchr.obj'),
    'substring': dict(source=SUBSTRING,file='intel\\strstr.asm',sha256='5d4af355270f45ebf6a53fd280b9ec6a9d06408c38c92ff76c4fa039cbb3f3d2',
        logical='strstr',entry=0x69ca0,rva=0x69ca0,size=128,key='_strstr',api='_strstr',offset=0,bindings=[HELPER],
        abi='x86 cdecl; haystack and needle pointers; EAX pointer or NULL; one-byte branch shares strchr+6',
        ranges=[dict(rva=0x69ca0,byte_size=128),dict(rva=0x6f6a0,byte_size=5)],routine_sha256='049a55e0d628d62f9a31599d1ed1dfb061cbbf477bd8cbcd044d608684cc1e76',owner='crt_substring_search.obj',vendor_owner='LIBC:strstr.obj')}


def profile_for_source(source):
    return next((p for p in PROFILES.values() if p['source']==source),None)


def order_object(raw,recipe):
    p=PROFILES.get(recipe['runtime_profile'])
    if p is None:raise ValueError('Unknown complete search member')
    expected=[dict(symbol=p['logical'],coff_symbol=p['key'],rva=p['rva'],byte_size=p['size'],abi=p['abi'])]
    if (recipe['functions']!=expected or recipe['data'] or recipe['bindings']!=p['bindings'] or
            recipe['source_file']!=p['file'] or recipe['member_sha256']!=p['sha256'] or sha(raw)!=p['sha256']):
        raise ValueError('Search recipe requires its exact whole locked member and logical ABI')
    c=Coff(raw);character=p['offset']==16;code,data=c.sections[:2]
    if (len(c.sections)!=(3 if character else 2) or code['size']!=p['size'] or code['flags']!=0x60500020 or
            data!=dict(size=0,data=b'',flags=0xc0500040,relocations=[]) or
            [s['aux'].rstrip(b'\0') for s in c.symbols.values() if s['storage']==103]!=[p['file'].encode()]):
        raise ValueError('Search complete section, alignment or FILE scope differs')
    if character:
        if (code['relocations'] or c.sections[2]['size']!=16 or c.sections[2]['flags']!=0x42100040 or
                c.sections[2]['relocations']!=[(0,'_strchr',7)] or
                c.symbols[8]!=dict(name=HELPER,value=22,section=1,type=0,storage=2,aux=b'') or
                c.symbols[9]!=dict(name='_strchr',value=16,section=1,type=32,storage=2,aux=b'')):
            raise ValueError('Search shared entry, public entry or native FPO differs')
        order=[0,2,None,4,6,8,9]
    else:
        if (code['relocations']!=[(111,HELPER,20)] or
                c.symbols[6]!=dict(name=HELPER,value=0,section=0,type=32,storage=2,aux=b'') or
                c.symbols[7]!=dict(name='_strstr',value=0,section=1,type=32,storage=2,aux=b'')):
            raise ValueError('Substring complete primary or sole cross-member reference differs')
        order=[0,2,7,4,6]
    symoff,count=struct.unpack_from('<II',raw,8);strings_at=symoff+18*count
    if strings_at+struct.unpack_from('<I',raw,strings_at)[0]!=len(raw):raise ValueError('Unexpected search trailing metadata')
    strings=bytearray(raw[strings_at:]);records=[];indices={};next_index=0
    for old_index in order:
        if old_index is None:
            name_at=len(strings);strings.extend(GROUP.encode()+b'\0')
            record=struct.pack('<IIIhHBB',0,name_at,0,1,32,2,0)
        else:
            s=c.symbols[old_index];record=bytearray(raw[symoff+old_index*18:symoff+(old_index+1+len(s['aux'])//18)*18])
            indices[old_index]=next_index
            if old_index==2:record[18+14]=1  # Entire .text NODUPLICATES COMDAT.
            if character and s['name']=='_strchr':struct.pack_into('<H',record,14,0)
        records.append(bytes(record));next_index+=len(record)//18
    struct.pack_into('<I',strings,0,len(strings));result=bytearray(raw[:symoff])+b''.join(records)+strings
    struct.pack_into('<I',result,12,next_index);struct.pack_into('<I',result,56,code['flags']|0x1000)
    for i,section in enumerate(c.sections):
        pointer=struct.unpack_from('<I',raw,20+40*i+24)[0]
        for j in range(len(section['relocations'])):
            at=pointer+10*j+4;old_index=struct.unpack_from('<I',raw,at)[0]
            struct.pack_into('<I',result,at,indices[old_index])
    derived=bytes(result);after=Coff(derived)
    if after.sections!=[dict(s,flags=s['flags']|0x1000 if i==0 else s['flags']) for i,s in enumerate(c.sections)]:
        raise ValueError('Search conversion changed a payload or semantic relocation')
    for old_index,s in c.symbols.items():
        expected=dict(s)
        if old_index==2:
            aux=bytearray(s['aux']);aux[14]=1;expected['aux']=bytes(aux)
        if character and s['name']=='_strchr':expected['type']=0
        if after.symbols[indices[old_index]]!=expected:raise ValueError('Search conversion changed an original value or symbol')
    if after.function(p['key'])!=(code['data'],code['relocations']):raise ValueError('Search complete code contribution differs')
    return derived,dict(kind='whole_search_assembly_comdat',derived_object_sha256=sha(derived),
        symbol_index_map={str(k):v for k,v in indices.items()},section_payloads_unchanged=True,
        relocation_sites_types_targets_addends_unchanged=True,original_entry_values_unchanged=True,
        public_entry_symbol=p['api'],public_entry_offset=p['offset'],complete_code_bytes=p['size'])


def binding_addresses(root,recipe):
    p=PROFILES[recipe['runtime_profile']]
    if recipe['bindings']!=p['bindings']:raise ValueError('Search cross-member bindings differ')
    if p['offset']==16:
        return {'_strchr':0x46f6b0,HELPER:0x46f6b6},[dict(kind='whole_member_defined_entries',
            physical_rva=0x6f6a0,public_entry_offset=16,private_entry_offset=22)]
    from vendor_objects import read_recipe
    _,_,proof,symbols=read_recipe(root,CHARACTER)
    return {HELPER:symbols[HELPER]},[dict(symbol=HELPER,provider=CHARACTER,provider_member_sha256=proof['member_sha256'],
        provider_code_bytes=204,provider_whole_comparison=proof['original_comparisons'][GROUP],
        derived_from_defined_symbol_offset=True,inferred_from_instruction_operand=False)]


def verify_linked(root,original,linked,records,*,vendor=False):
    from vendor_objects import read_recipe
    native,image=pefile.PE(data=original),pefile.PE(data=linked);base=image.OPTIONAL_HEADER.ImageBase
    coffs={};addresses={};original_addresses={}
    for p in PROFILES.values():
        _,raw,_,bound=read_recipe(root,p['source']);coffs[p['source']]=Coff(raw);original_addresses.update(bound)
        entry=records[p['api']];owner=p['vendor_owner'] if vendor else p['owner']
        if entry['owner']!=owner:raise ValueError('Search public entry owner differs')
        if p['offset']:
            if vendor:
                placement(image,p['api'],entry,188,owner);start=entry['address']-16
            else:
                group=records[GROUP];placement(image,GROUP,group,204,owner);start=group['address']
                if entry['function'] or entry['address']!=start+16 or entry['segment']!=group['segment'] or entry['offset']!=group['offset']+16:
                    raise ValueError('Character-search public +16 label moved')
            helper=records[HELPER]
            if helper['owner']!=owner or helper['function'] or helper['address']!=start+22 or helper['segment']!=entry['segment'] or helper['offset']!=entry['offset']+6:
                raise ValueError('Search private +22 entry moved')
            addresses[HELPER]=helper['address'];addresses['_strchr']=entry['address']
        else:start=entry['address'];placement(image,p['api'],entry,128,owner)
        addresses[p['key']]=start
    frames=list(FPO.iter_unpack(debug_overlay(linked)[2]));old_frames=list(FPO.iter_unpack(debug_overlay(original)[2]))
    for p in PROFILES.values():
        coff=coffs[p['source']];body,refs=coff.function(p['key']);start=addresses[p['key']]
        for payload,at,bound in ((native.get_data(p['rva'],p['size']),0x400000+p['rva'],original_addresses),
                                 (image.get_data(start-base,p['size']),start,addresses)):
            if compare_function(payload,body,at,refs,bound)['state']!='relocation_match':raise ValueError('Complete search member or cross-member edge differs')
        if p['offset']:
            addend,*fields=FPO.unpack(coff.sections[2]['data'])
            old=[row for row in old_frames if p['rva']<=row[0]<p['rva']+204]
            actual=[row for row in frames if start-base<=row[0]<start-base+204]
            if addend or fields[0]!=188 or old!=[(p['entry'],*fields)] or actual!=[(addresses['_strchr']-base,*fields)]:
                raise ValueError('Character-search native public-entry FPO differs')
        else:
            if any(p['rva']<=row[0]<p['rva']+128 for row in old_frames) or any(start-base<=row[0]<start-base+128 for row in frames):
                raise ValueError('Native substring member must have no FPO record')
    for pe,payload,positions in ((native,original,[(p['rva'],p['size']) for p in PROFILES.values()]),
                                 (image,linked,[(addresses[p['key']]-base,p['size']) for p in PROFILES.values()])):
        sites=fixups(pe,payload)
        if any(start-3<=site<start+size for start,size in positions for site in sites):raise ValueError('Search members have unexpected HIGHLOW relocation')
    return dict(functions=2,physical_code_bytes=332,logical_inventory_bytes=321,shared_return_bytes=5,
        internal_alignment_bytes=11,public_entry_offset=16,private_entry_offset=22,
        original_frame_records=1,substring_original_frame_records=0,highlow_sites=0,
        whole_members_verified=2,absolute_original_placement_recovered=addresses[GROUP]==0x46f6a0 and addresses['_strstr']==0x469ca0)
