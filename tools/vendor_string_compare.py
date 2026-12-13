"""Whole stricmp.asm member; colocated names remain one complete code body."""
import json
import struct

import pefile

from linked_code import placement
from matching_core import Coff, compare_function, sha
from windows_debug import FPO, debug_overlay
from windows_tracking import inside, inventory, load_target

SOURCE = 'docs/library/crt_string_compare.json'
PRIMARY, ALTERNATE = '__strcmpi', '__stricmp'
RVA, SIZE = 0x78b00, 140
BINDINGS = ['___lc_handle', '_tolower']
ALIASES = [dict(coff_symbol=ALTERNATE, target=PRIMARY)]
LOCALE = '_g_crtLocaleAllHandle'
CALLEE_RVA, CALLEE_SIZE = 0x71550, 229
PERMUTATION = [0,1,2,3,8,4,5,6,7,9]


def order_object(raw,recipe):
    """Change only linker metadata; keep the complete section and both entry values."""
    if (recipe['source_file']!='intel\\stricmp.asm' or recipe['data'] or recipe['bindings']!=BINDINGS or
            recipe['code_aliases']!=ALIASES or len(recipe['functions'])!=1 or
            {k:recipe['functions'][0].get(k) for k in ('symbol','coff_symbol','rva','byte_size')}!=
            dict(symbol='_strcmpi',coff_symbol=PRIMARY,rva=RVA,byte_size=SIZE)):
        raise ValueError('String comparison requires the whole fixed member and its colocated alias')
    c=Coff(raw);symoff,count=struct.unpack_from('<II',raw,8)
    if (count!=10 or set(c.symbols)!={0,2,4,6,7,8,9} or len(c.sections)!=2 or
            c.symbols[0]!=dict(name='.file',value=0,section=-2,type=0,storage=103,aux=b'intel\\stricmp.asm\0')):
        raise ValueError('Unexpected complete string-comparison member')
    code,data=c.sections
    for i,name,section,kind,storage,aux in (
        (2,'.text',1,0,3,struct.pack('<IHHIHB3x',SIZE,3,0,0,0,0)),
        (4,'.data',2,0,3,bytes(18)), (6,'___lc_handle',0,0,2,b''),
        (7,'_tolower',0,0,2,b''), (8,PRIMARY,1,32,2,b''), (9,ALTERNATE,1,32,2,b'')):
        if c.symbols[i]!=dict(name=name,value=0,section=section,type=kind,storage=storage,aux=aux):
            raise ValueError('String-comparison symbol, extent or colocated public alias differs')
    if (code['flags']!=0x60500020 or code['size']!=SIZE or
            code['relocations']!=[(14,'___lc_handle',6),(109,'_tolower',20),(119,'_tolower',20)] or
            data!=dict(size=0,data=b'',flags=0xc0500040,relocations=[]) or
            raw[20:28]!=b'.text\0\0\0' or raw[60:68]!=b'.data\0\0\0' or
            any(struct.unpack_from('<H',raw,p)[0] for p in (54,94))):
        raise ValueError('String comparison requires every whole code/data contribution and original relocation')
    strings_at=symoff+count*18;length=struct.unpack_from('<I',raw,strings_at)[0]
    if strings_at+length!=len(raw):raise ValueError('Unexpected string-comparison trailing metadata')
    table=bytearray(raw[symoff:strings_at]);strings=bytearray(raw[strings_at:])
    # The alternate name stays public at the same value, represented as a label.
    struct.pack_into('<H',table,9*18+14,0)
    table[3*18+14]=1  # NODUPLICATES for the complete section.
    struct.pack_into('<II',table,6*18,0,len(strings));strings.extend(LOCALE.encode('ascii')+b'\0')
    struct.pack_into('<I',strings,0,len(strings))
    result=bytearray(raw[:symoff])+b''.join(table[i*18:(i+1)*18] for i in PERMUTATION)+strings
    struct.pack_into('<I',result,56,code['flags']|0x1000)
    inverse={old:new for new,old in enumerate(PERMUTATION)};relptr=struct.unpack_from('<I',raw,44)[0];rewrites=[]
    for i in range(3):
        at=relptr+10*i+4;old=struct.unpack_from('<I',raw,at)[0];new=inverse[old]
        struct.pack_into('<I',result,at,new);rewrites.append(dict(record=i,old_symbol_index=old,new_symbol_index=new))
    derived=bytes(result);after=Coff(derived)
    expected=dict(code,flags=code['flags']|0x1000,relocations=[(o,LOCALE if n=='___lc_handle' else n,k) for o,n,k in code['relocations']])
    if after.sections!=[expected,data] or after.function(PRIMARY)!=(code['data'],expected['relocations']):
        raise ValueError('String-comparison metadata conversion changed payloads or semantic references')
    for old,s in c.symbols.items():
        expected_symbol=dict(s)
        if old==2:expected_symbol['aux']=bytes(table[3*18:4*18])
        elif old==6:expected_symbol['name']=LOCALE
        elif old==9:expected_symbol['type']=0
        if after.symbols[inverse[old]]!=expected_symbol:
            raise ValueError('String-comparison conversion changed another symbol')
    return derived,dict(kind='whole_assembly_colocated_code_alias',derived_object_sha256=sha(derived),
        section_payloads_unchanged=True,original_entry_values_unchanged=True,code_aliases=ALIASES,
        alternate_symbol_type=dict(before=32,after=0),symbol_record_order=PERMUTATION,
        relocation_index_rewrites=rewrites,external_symbol_aliases={'___lc_handle':LOCALE},selection='NODUPLICATES')


def binding_addresses(root,recipe):
    if recipe['bindings']!=BINDINGS or recipe['code_aliases']!=ALIASES:
        raise ValueError('String-comparison correspondences or alias declaration differs')
    _,raw=load_target(root);image=pefile.PE(data=raw);rows=inventory(root)
    found=[f for f in rows if f['symbol_name']=='tolower']
    if len(found)!=1:raise ValueError('Missing or ambiguous string-comparison tolower identity')
    f=found[0]
    if (f['rva']!=CALLEE_RVA or f['classification']!='crt' or f['analysis_stage']!='analyzed' or
            f['source_path'] is not None or f.get('runtime_provider')!='docs/ghidra/windows_manual_crt_retirement.md' or f['abi']!='cdecl' or
            f['code_ranges']!=[dict(rva=CALLEE_RVA,byte_size=CALLEE_SIZE)] or
            not inside(root,f['evidence_path']).is_file() or sha(image.get_data(CALLEE_RVA,CALLEE_SIZE))!=f['routine_sha256']):
        raise ValueError('String-comparison callee ownership, ABI, original range or hash differs')
    definition=json.loads((root/'decomp/matching.json').read_text())['global_symbols'].get(LOCALE)
    if (not definition or definition['va']!=0x4bc6d0 or not inside(root,definition['evidence']).is_file()):
        raise ValueError('Missing authenticated locale-handle array identity')
    from crt_locale_layout import references
    references(image,definition['va'])  # Complete initialized writable 28-byte state, no relocations.
    return {ALTERNATE:0x400000+RVA,'_tolower':0x400000+CALLEE_RVA,'___lc_handle':definition['va'],LOCALE:definition['va']},[
        dict(symbol='_tolower',kind='function',inventory_symbol='tolower',source=f['runtime_provider'],rva=CALLEE_RVA,
             byte_size=CALLEE_SIZE,abi=f['abi'],evidence=f['evidence_path'],original_sha256=f['routine_sha256'],transitive_code_equality_certified=False),
        dict(symbol='___lc_handle',kind='global',source_symbol=LOCALE,va=definition['va'],bytes=28,evidence=definition['evidence']),
        dict(symbol=ALTERNATE,kind='colocated_code_alias',target=PRIMARY,rva=RVA,byte_size=SIZE)]


def verify_linked(root,original,linked,records,*,vendor=False):
    from vendor_objects import read_recipe
    from crt_locale_layout import references
    recipe,raw,_,original_symbols=read_recipe(root,SOURCE);coff=Coff(raw)
    native,image=pefile.PE(data=original),pefile.PE(data=linked);base=image.OPTIONAL_HEADER.ImageBase
    owner='LIBC:stricmp.obj' if vendor else 'crt_string_compare.obj'
    primary,alias=records[PRIMARY],records[ALTERNATE]
    if primary['owner']!=owner or alias['owner']!=owner or any(primary[k]!=alias[k] for k in ('address','segment','offset')):
        raise ValueError('String-comparison complete member or colocated public alias placement differs')
    actual=placement(image,PRIMARY,primary,SIZE,owner)
    callee=records['_tolower'];callee_owner='LIBC:tolower.obj' if vendor else 'crt_case_conversion.obj'
    placement(image,'_tolower',callee,CALLEE_SIZE,callee_owner)
    locale_name='___lc_handle' if vendor else LOCALE;locale=records[locale_name]
    if locale['owner']!=('LIBC:nlsdata2.obj' if vendor else 'crt_locale.obj') or locale['function']:
        raise ValueError('String-comparison locale ownership differs')
    references(image,locale['address']);references(native,0x4bc6d0)
    addresses={PRIMARY:primary['address'],ALTERNATE:alias['address'],'_tolower':callee['address'],
               '___lc_handle':locale['address'],LOCALE:locale['address']}
    body,refs=coff.function(PRIMARY)
    a=compare_function(native.get_data(RVA,SIZE),body,0x400000+RVA,refs,original_symbols)
    b=compare_function(actual,body,primary['address'],refs,addresses)
    if a['state']!='relocation_match' or b['state']!='relocation_match':
        raise ValueError('Complete string-comparison instructions, alignments or references differ')
    from linked_private import fixups
    for pe,raw_image,start in ((native,original,RVA),(image,linked,primary['address']-base)):
        try:
            sites=fixups(pe,raw_image)  # Read raw records; PE parsers can collapse duplicates.
        except ValueError as exc:
            raise ValueError('String-comparison HIGHLOW structure differs: '+str(exc)) from exc
        if {at-start for at in sites if start<=at<start+SIZE}!={14}:
            raise ValueError('String-comparison complete HIGHLOW site set differs')
    for raw,start in ((original,RVA),(linked,primary['address']-base)):
        if any(start<=r[0]<start+SIZE for r in FPO.iter_unpack(debug_overlay(raw)[2])):
            raise ValueError('String-comparison assembly must not acquire a nonexistent native FPO record')
    return dict(functions=1,public_code_names=2,code_bytes=SIZE,highlow_sites=1,relative_calls=2,
        locale_initializer_bytes=28,original_frame_records=0,comparisons=dict(original=a,linked_object=b),
        absolute_original_placement_recovered=primary['address']==0x400000+RVA,transitive_callee_code_equality_certified=False)
