"""Complete pinned byte-string members and their shared native copy group."""
import struct

import pefile

from linked_code import placement
from linked_private import fixups
from matching_core import Coff, sha
from windows_debug import FPO, debug_overlay

LENGTH = 'docs/library/crt_string_length.json'
COPY = 'docs/library/crt_string_copy.json'
BOUNDED = 'docs/library/crt_bounded_concat.json'
PROFILES = {
    'length': dict(source=LENGTH, file='intel\\strlen.asm', member_sha256='8404d2e581425ab99197ddcac39b02d17f9913f1bbdfa500e35aeed5b4d96c8f',
        key='_strlen', name='strlen', rva=0x77400, size=123, fpo_api='_strlen', fpo_offset=0, parameters=1,
        owner='crt_string_length.obj', vendor_owner='LIBC:strlen.obj'),
    'copy': dict(source=COPY, file='intel\\strcat.asm', member_sha256='e034a40008e66736c60f36861e8b1c70dfc075b9de159c6a535c9b5ccceb2c8c',
        key='_strcpy', name='strcpy', rva=0x77480, size=240, fpo_api='_strcat', fpo_offset=16, parameters=2,
        owner='crt_string_copy.obj', vendor_owner='LIBC:strcat.obj'),
    'bounded_concat': dict(source=BOUNDED, file='intel\\strncat.asm', member_sha256='f4d29d4098e3b1add5faa9cf84b3e8f954eb0e17621be7dd927705f6d6b5c978',
        key='_strncat', name='strncat', rva=0x6a850, size=291, fpo_api='_strncat', fpo_offset=0, parameters=3,
        owner='crt_bounded_concat.obj', vendor_owner='LIBC:strncat.obj'),
}

LOGICAL = {436304: {'rva': 436304,
          'byte_size': 291,
          'symbol_name': 'strncat',
          'code_ranges': [{'rva': 436304, 'byte_size': 291}],
          'routine_sha256': '32a4d488063c2dacce370bb4992ac15030125848360c5507e7b28c2f66d6ac3d',
          'routine_hash_format': 'sha256-bytes',
          'abi': 'char * __cdecl(char *destination,const char *source,size_t count); EAX destination; preserves '
                 'EBX/ESI/EDI/EBP',
          'source_path': 'docs/library/crt_bounded_concat.json'},
 488448: {'rva': 488448,
          'byte_size': 123,
          'symbol_name': 'strlen',
          'code_ranges': [{'rva': 488448, 'byte_size': 123}],
          'routine_sha256': 'ee3a394138000e43710e1f46da55d9eed3240ac7510488da765689c5aea446c7',
          'routine_hash_format': 'sha256-bytes',
          'abi': 'cdecl',
          'source_path': 'docs/library/crt_string_length.json'},
 488576: {'rva': 488576,
          'byte_size': 134,
          'symbol_name': 'strcpy',
          'code_ranges': [{'rva': 488576, 'byte_size': 7}, {'rva': 488689, 'byte_size': 127}],
          'routine_sha256': '6a3fdcbab8e2239ad99cb5206c9e0412f864d1deee6cb546f5ba5149c31b5fa0',
          'routine_hash_format': 'sha256-code-ranges-v1',
          'abi': 'cdecl',
          'source_path': 'docs/library/crt_string_copy.json'},
 488592: {'rva': 488592,
          'byte_size': 224,
          'symbol_name': 'strcat',
          'code_ranges': [{'rva': 488592, 'byte_size': 224}],
          'routine_sha256': '1983be947d7c0e54d60eb69cb4a53a60bdda9a2e1f5aa53979a2328e6e0be248',
          'routine_hash_format': 'sha256-bytes',
          'abi': 'cdecl',
          'source_path': 'docs/library/crt_string_copy.json'}}


def profile_for_source(source):
    return next((p for p in PROFILES.values() if p['source']==source), None)


def order_object(raw,recipe):
    p=PROFILES.get(recipe['runtime_profile'])
    if p is None:raise ValueError('Unknown whole byte-string member')
    function=dict(symbol=p['name'],coff_symbol=p['key'],rva=p['rva'],byte_size=p['size'],abi=LOGICAL[p['rva']]['abi'])
    if (recipe['functions']!=[function] or recipe['data'] or recipe['bindings'] or
            recipe['source_file']!=p['file'] or recipe['member_sha256']!=p['member_sha256'] or sha(raw)!=p['member_sha256']):
        raise ValueError('Byte-string recipe requires its exact complete locked member')
    c=Coff(raw);copy=p['source']==COPY
    if (len(c.sections)!=3 or c.sections[0]['size']!=p['size'] or c.sections[0]['flags']!=0x60500020 or c.sections[0]['relocations'] or
            c.sections[1]!=dict(size=0,data=b'',flags=0xc0500040,relocations=[]) or
            c.sections[2]!=dict(size=16,data=FPO.pack(0,p['size']-p['fpo_offset'],0,p['parameters'],0),flags=0x42100040,relocations=[(0,p['fpo_api'],7)]) or
            [s['aux'].rstrip(b'\0') for s in c.symbols.values() if s['storage']==103]!=[p['file'].encode()] or
            c.symbols[8]!=dict(name=p['key'],value=0,section=1,type=32,storage=2,aux=b'') or
            set(c.symbols)!={0,2,4,6,8}|({9} if copy else set())):
        raise ValueError('Byte-string complete sections, public entry, FILE scope or native frame differs')
    if copy and c.symbols[9]!=dict(name='_strcat',value=16,section=1,type=32,storage=2,aux=b''):
        raise ValueError('Native concat +16 entry differs')
    symoff,count=struct.unpack_from('<II',raw,8);strings_at=symoff+18*count
    if strings_at+struct.unpack_from('<I',raw,strings_at)[0]!=len(raw):raise ValueError('Unexpected byte-string trailing metadata')
    records=[];indices={};next_index=0;order=[0,2,8,4,6]+([9] if copy else [])
    for i in order:
        symbol=c.symbols[i];record=bytearray(raw[symoff+i*18:symoff+(i+1+len(symbol['aux'])//18)*18])
        indices[i]=next_index
        if i==2:record[18+14]=1
        if copy and i==9:struct.pack_into('<H',record,14,0)
        records.append(record);next_index+=len(record)//18
    result=bytearray(raw[:symoff])+b''.join(records)+raw[strings_at:]
    struct.pack_into('<I',result,56,c.sections[0]['flags']|0x1000)
    for i,section in enumerate(c.sections):
        pointer=struct.unpack_from('<I',raw,20+40*i+24)[0]
        for j in range(len(section['relocations'])):
            at=pointer+10*j+4;index=struct.unpack_from('<I',raw,at)[0];struct.pack_into('<I',result,at,indices[index])
    derived=bytes(result);after=Coff(derived)
    if after.sections!=[dict(s,flags=s['flags']|0x1000 if i==0 else s['flags']) for i,s in enumerate(c.sections)]:
        raise ValueError('Byte-string conversion changed a complete payload or semantic relocation')
    for i,symbol in c.symbols.items():
        expected=dict(symbol)
        if i==2:
            aux=bytearray(symbol['aux']);aux[14]=1;expected['aux']=bytes(aux)
        if copy and i==9:expected['type']=0
        if after.symbols[indices[i]]!=expected:raise ValueError('Byte-string conversion changed an original symbol value or metadata')
    if after.function(p['key'])!=(c.sections[0]['data'],[]):raise ValueError('Byte-string complete COMDAT differs')
    return derived,dict(kind='whole_byte_string_assembly_comdat',derived_object_sha256=sha(derived),
        symbol_index_map={str(k):v for k,v in indices.items()},section_payloads_unchanged=True,
        original_entry_values_unchanged=True,relocation_sites_types_targets_addends_unchanged=True,
        native_fpo_payload_and_target_unchanged=True,complete_code_bytes=p['size'])


def binding_addresses(recipe,coff):
    if recipe['runtime_profile']!='copy':return {},[]
    entry=next(s for s in coff.symbols.values() if s['name']=='_strcat')
    if entry!=dict(name='_strcat',value=16,section=1,type=0,storage=2,aux=b'') or len(coff.function('_strcpy')[0])!=240:
        raise ValueError('Concat binding requires the defined native label in its complete group')
    return {'_strcat':0x477480+entry['value']},[dict(symbol='_strcat',physical_rva=0x77480,
        defined_entry_offset=entry['value'],complete_provider_bytes=240,inferred_from_instruction_operand=False)]


def verify_linked(root,original,linked,records,*,vendor=False):
    from vendor_objects import read_recipe
    native,image=pefile.PE(data=original),pefile.PE(data=linked);base=image.OPTIONAL_HEADER.ImageBase
    old_frames=list(FPO.iter_unpack(debug_overlay(original)[2]));frames=list(FPO.iter_unpack(debug_overlay(linked)[2]));actual=[]
    for p in PROFILES.values():
        _,raw,_,_=read_recipe(root,p['source']);coff=Coff(raw);body,refs=coff.function(p['key']);owner=p['vendor_owner'] if vendor else p['owner']
        entry=records[p['key']];code=placement(image,p['key'],entry,p['size'],owner);start=entry['address']-base
        if refs or body!=native.get_data(p['rva'],p['size']) or code!=body:raise ValueError('Complete native byte-string group differs')
        if p['source']==COPY:
            concat=records['_strcat']
            if (concat['owner']!=owner or concat['function']!=vendor or concat['address']!=entry['address']+16 or
                    concat['segment']!=entry['segment'] or concat['offset']!=entry['offset']+16):
                raise ValueError('Concat public +16 entry moved or changed owner')
        addend,*fields=FPO.unpack(coff.sections[2]['data'])
        old=[row for row in old_frames if p['rva']<=row[0]<p['rva']+p['size']]
        new=[row for row in frames if start<=row[0]<start+p['size']]
        if addend or old!=[(p['rva']+p['fpo_offset'],*fields)] or new!=[(start+p['fpo_offset'],*fields)]:
            raise ValueError('Byte-string native FPO extent or entry identity differs')
        actual.append((start,p['size']))
    for pe,payload,positions in ((native,original,[(p['rva'],p['size']) for p in PROFILES.values()]),(image,linked,actual)):
        sites=fixups(pe,payload)
        if any(start-3<=site<start+size for start,size in positions for site in sites):raise ValueError('Byte-string members have unexpected HIGHLOW relocation')
    return dict(functions=4,whole_members_verified=3,physical_code_bytes=654,logical_inventory_bytes=772,
        unique_logical_code_bytes=645,shared_copy_tail_bytes=127,shared_tail_offset=113,concat_public_offset=16,
        internal_alignment_bytes=9,original_frame_records=3,copy_public_frame_records=0,highlow_sites=0,
        absolute_original_placement_recovered=all(start==p['rva'] for (start,_),p in zip(actual,PROFILES.values())))
