"""Complete locked strgtold.c, preserving legacy APIs as public code labels."""
import json
import struct

import pefile

from linked_code import placement
from linked_private import fixups
from matching_core import Coff, compare_function, sha
from vendor_file_runtime import local_symbols
from windows_debug import FPO, debug_overlay
from windows_tracking import inside, inventory, load_target

SOURCE = 'docs/library/crt_float_parser.json'
FUNCTIONS = {
    '___strgtold12': ('Crt_StringToExtended',0x74030,1867,'cdecl'),
    '___STRINGTOLD': ('Crt_StringToLongDouble',0x74780,73,'int __cdecl (CrtLongDouble80*,char**,const char*,int)')}
ALIASES = [dict(coff_symbol='_'+logical,target=name) for name,(logical,*_) in FUNCTIONS.items()]
# logical name, original RVA/extent, source, ABI and checkpoint/default owners
CALLEES = {
    '___multtenpow12': ('Crt_ScaleExtendedPowerOfTen',0x764f0,123,'docs/ghidra/windows_manual_crt_retirement.md','cdecl','crt_extended_scale.obj','LIBC:tenpow.obj'),
    '___mtold12': ('Crt_DecimalDigitsToExtended',0x73f40,232,'docs/ghidra/windows_manual_crt_retirement.md','cdecl','crt_extended_arithmetic.obj','LIBC:mantold.obj'),
    '__isctype': ('_isctype',0x6f950,145,'docs/ghidra/windows_manual_crt_retirement.md','cdecl','crt_locale.obj','LIBC:isctype.obj'),
    '__ld12told': ('Crt_ConvertExtendedLongDouble',0x71ae0,129,'docs/ghidra/windows_manual_crt_retirement.md','int __cdecl (const CrtFloatingExtended*,CrtLongDouble80*)','crt_long_double_input.obj','LIBC:intrncvt.obj')}
GLOBALS = {'__pctype':('_g_crtCharacterClass',0x4bc378,'LIBC:ctype.obj'),
           '___mb_cur_max':('_g_crtMultibyteMax',0x4bc584,'LIBC:nlsdata1.obj'),
           '___decimal_point':('_g_crtDecimalPoint',0x4bc588,'LIBC:nlsdata1.obj')}
BINDINGS = ['___multtenpow12','___mtold12','__pctype','__isctype','___mb_cur_max','___decimal_point','__ld12told']
EXTERNAL_ALIASES = {name:'_'+v[0] for name,v in CALLEES.items() if name!='__isctype'}
EXTERNAL_ALIASES.update({name:v[0] for name,v in GLOBALS.items()})
GROUP_RVA, GROUP_SIZE = 0x74030,1945


def order_object(raw,recipe):
    declared={f.get('coff_symbol'):(f.get('symbol'),f.get('rva'),f.get('byte_size'),f.get('abi')) for f in recipe['functions']}
    if (recipe['source_file']!='strgtold.c' or recipe['data'] or recipe['code_aliases']!=ALIASES or
            recipe['bindings']!=BINDINGS or len(recipe['functions'])!=2 or declared!=FUNCTIONS):
        raise ValueError('Extended parser requires its two whole functions, exact aliases and bindings')
    c=Coff(raw)
    if (len(c.sections)!=4 or [s['aux'].rstrip(b'\0') for s in c.symbols.values() if s['storage']==103]!=[b'strgtold.c']):
        raise ValueError('Expected the complete strgtold.c member')
    functions={s['name']:s for s in c.symbols.values() if s['section']>0 and s['type']&32}
    undefined=[s for s in c.symbols.values() if s['section']==0]
    if (set(functions)!=set(FUNCTIONS) or {s['name'] for s in undefined}!=set(BINDINGS) or len(undefined)!=len(BINDINGS) or
            any(s['storage']!=2 or s['value'] or s['aux'] or s['type']!=(0 if s['name'] in GLOBALS else 32) for s in undefined)):
        raise ValueError('Extended-parser function definitions or external symbol types differ')
    for index,(name,(_,_,size,_)) in enumerate(FUNCTIONS.items()):
        s=functions[name];code,frame=c.sections[2*index:2*index+2]
        if (s['value'] or s['section']!=2*index+1 or s['storage']!=2 or s['type']!=32 or
                len(c.function(name)[0])!=size or code['flags']!=0x60501020 or
                frame['flags']!=0x42101048 or frame['size']!=16 or frame['relocations']!=[(0,name,7)]):
            raise ValueError('Extended-parser whole code or native frame contribution differs')
    symoff,count=struct.unpack_from('<II',raw,8);strings_at=symoff+count*18
    length=struct.unpack_from('<I',raw,strings_at)[0]
    if strings_at+length!=len(raw):raise ValueError('Extended parser has unexpected trailing metadata')
    table=bytearray(raw[symoff:strings_at]);strings=bytearray(raw[strings_at:])
    def name_record(name):
        offset=len(strings);strings.extend(name.encode('ascii')+b'\0');return struct.pack('<II',0,offset)
    for index,s in c.symbols.items():
        if s['name'] in EXTERNAL_ALIASES:table[index*18:index*18+8]=name_record(EXTERNAL_ALIASES[s['name']])
    for alias in ALIASES:
        s=functions[alias['target']]
        table.extend(name_record(alias['coff_symbol'])+struct.pack('<IhHBB',0,s['section'],0,2,0))
    struct.pack_into('<I',strings,0,len(strings));derived=bytearray(raw[:symoff])+table+strings
    struct.pack_into('<I',derived,12,count+2);derived=bytes(derived);after=Coff(derived)
    expected=[dict(section,relocations=[(o,EXTERNAL_ALIASES.get(n,n),k) for o,n,k in section['relocations']]) for section in c.sections]
    if after.sections!=expected:raise ValueError('Extended-parser conversion changed payloads or semantic relocations')
    for index,s in c.symbols.items():
        if after.symbols[index]!=dict(s,name=EXTERNAL_ALIASES.get(s['name'],s['name'])):
            raise ValueError('Extended-parser conversion changed original symbol metadata beyond aliases')
    added={s['name']:s for i,s in after.symbols.items() if i>=count}
    expected={a['coff_symbol']:dict(name=a['coff_symbol'],value=0,section=functions[a['target']]['section'],type=0,storage=2,aux=b'') for a in ALIASES}
    if added!=expected:raise ValueError('Extended-parser public code labels differ')
    return derived,dict(kind='whole_extended_parser_legacy_code_labels',derived_object_sha256=sha(derived),
        code_aliases=ALIASES,external_symbol_aliases=EXTERNAL_ALIASES,original_symbol_indices_unchanged=True,
        section_payloads_unchanged=True,relocation_records_unchanged=True,original_entry_values_unchanged=True)


def binding_addresses(root,recipe):
    if recipe['bindings']!=BINDINGS or recipe['code_aliases']!=ALIASES:
        raise ValueError('Extended-parser binding or alias list differs')
    _,raw=load_target(root);image=pefile.PE(data=raw);rows=inventory(root)
    definitions=json.loads((root/'decomp/matching.json').read_text())['global_symbols'];addresses={};proofs=[]
    for name in BINDINGS:
        if name in CALLEES:
            logical,rva,size,source,abi,_,_=CALLEES[name];found=[f for f in rows if f['symbol_name']==logical]
            if len(found)!=1:raise ValueError('Missing or ambiguous extended-parser callee')
            f=found[0]
            if (f['classification']!='crt' or f['source_path'] is not None or f['analysis_stage']!='analyzed' or f.get('runtime_provider')!=source or
                    f['rva']!=rva or f['abi']!=abi or f['code_ranges']!=[dict(rva=rva,byte_size=size)] or
                    not inside(root,f['evidence_path']).is_file() or sha(image.get_data(rva,size))!=f['routine_sha256']):
                raise ValueError('Extended-parser callee ownership, ABI, original region or hash differs')
            addresses[name]=0x400000+rva
            proofs.append(dict(symbol=name,kind='function',inventory_symbol=logical,rva=rva,byte_size=size,source=source,
                abi=abi,evidence=f['evidence_path'],original_sha256=f['routine_sha256'],transitive_code_equality_certified=False))
        else:
            alias,va,_=GLOBALS[name];definition=definitions.get(alias)
            if not definition or definition['va']!=va or not inside(root,definition['evidence']).is_file():
                raise ValueError('Missing authenticated extended-parser locale correspondence')
            addresses[name]=va;proofs.append(dict(symbol=name,kind='global',source_symbol=alias,va=va,evidence=definition['evidence']))
        if name in EXTERNAL_ALIASES:addresses[EXTERNAL_ALIASES[name]]=addresses[name]
    for alias in ALIASES:
        rva=FUNCTIONS[alias['target']][1];addresses[alias['coff_symbol']]=0x400000+rva
        proofs.append(dict(symbol=alias['coff_symbol'],kind='same_section_code_label',target=alias['target'],rva=rva))
    return addresses,proofs


def verify_linked(root,original,linked,records,*,vendor=False):
    from vendor_objects import read_recipe
    from crt_locale_layout import character_data
    _,raw,_,original_symbols=read_recipe(root,SOURCE);coff=Coff(raw)
    native,image=pefile.PE(data=original),pefile.PE(data=linked);base=image.OPTIONAL_HEADER.ImageBase
    records=dict(records);owner='LIBC:strgtold.obj' if vendor else 'crt_float_parser.obj'
    addresses={}
    for name,(_,_,_,_,_,checkpoint_owner,vendor_owner) in CALLEES.items():
        actual_name=name if vendor else EXTERNAL_ALIASES.get(name,name);record=records[actual_name]
        placement(image,actual_name,record,CALLEES[name][2],vendor_owner if vendor else checkpoint_owner)
        addresses[name]=record['address']
        if name in EXTERNAL_ALIASES:addresses[EXTERNAL_ALIASES[name]]=record['address']
    for name,(alias,_,vendor_owner) in GLOBALS.items():
        record=records[name if vendor else alias]
        if record['owner']!=(vendor_owner if vendor else 'crt_locale.obj') or record['function']:
            raise ValueError('Extended-parser locale owner differs')
        addresses[name]=addresses[alias]=record['address']
    start=addresses['__pctype']
    if (addresses['___mb_cur_max']!=start+524 or addresses['___decimal_point']!=start+528 or
            character_data(native,0xbc378)!=character_data(image,start-base)):
        raise ValueError('Extended-parser complete locale initializer or relative fields differ')
    for name in FUNCTIONS:
        addresses[name]=records[name]['address']
    for alias in ALIASES:
        name,target=alias['coff_symbol'],alias['target'];r=records[target]
        if not vendor:
            a=records[name]
            if a['owner']!=owner or any(a[k]!=r[k] for k in ('address','segment','offset')):
                raise ValueError('Extended-parser legacy API label moved or changed owner')
        addresses[name]=r['address']
    start=addresses[next(iter(FUNCTIONS))];expected=bytearray(native.get_data(GROUP_RVA,GROUP_SIZE));highlow=set();native_highlow=set()
    frames=list(FPO.iter_unpack(debug_overlay(linked)[2]));old_frames={r[0]:r[1:] for r in FPO.iter_unpack(debug_overlay(original)[2])};comparisons={}
    for index,(name,(_,rva,size,_)) in enumerate(FUNCTIONS.items()):
        r=records[name]
        if r['owner']!=owner or r['address']!=start+rva-GROUP_RVA:
            raise ValueError('Extended-parser complete member ownership or original relative placement differs')
        actual=placement(image,name,r,size,owner);body,refs=coff.function(name)
        old=local_symbols(coff,name,0x400000+rva,original_symbols);mapped=local_symbols(coff,name,r['address'],addresses)
        a=compare_function(native.get_data(rva,size),body,0x400000+rva,refs,old)
        b=compare_function(actual,body,r['address'],refs,mapped)
        if a['state']!='relocation_match' or b['state']!='relocation_match':
            raise ValueError('Complete extended-parser instructions, tables or references differ')
        addend,*frame=FPO.unpack(coff.sections[2*index+1]['data'])
        if addend or old_frames.get(rva)!=tuple(frame) or frames.count((r['address']-base,*frame))!=1:
            raise ValueError('Extended-parser native FPO range, arguments or frame differs')
        for site,target,kind in refs:
            value=mapped[target]+struct.unpack_from('<I',body,site)[0]-(r['address']+site+4 if kind==20 else 0)
            struct.pack_into('<I',expected,rva-GROUP_RVA+site,value&0xffffffff)
            if kind==6:highlow.add(r['address']-base+site);native_highlow.add(rva+site)
            elif kind!=20:raise ValueError('Unsupported extended-parser relocation')
        comparisons[name]=dict(original=a,linked_object=b)
    if image.get_data(start-base,GROUP_SIZE)!=expected:raise ValueError('Extended-parser whole group or alignment padding differs')
    for pe,raw_image,at,sites in ((native,original,GROUP_RVA,native_highlow),(image,linked,start-base,highlow)):
        try:all_sites=fixups(pe,raw_image)
        except ValueError as exc:raise ValueError('Extended-parser HIGHLOW structure differs: '+str(exc)) from exc
        if {r for r in all_sites if at<=r<at+GROUP_SIZE}!=sites:raise ValueError('Extended-parser complete HIGHLOW site set differs')
    return dict(functions=2,code_bytes=1940,group_bytes=GROUP_SIZE,padding_bytes=5,original_frame_records=2,
        highlow_sites=len(highlow),legacy_api_labels=2 if not vendor else 0,external_locale_bytes=529,comparisons=comparisons,
        absolute_original_placement_recovered=start==0x400000+GROUP_RVA,transitive_callee_code_equality_certified=False)
