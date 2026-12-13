"""Whole pinned output.c, its semantic format table and original text backing."""
import json
import struct

import pefile

from linked_code import placement, read_map
from linked_private import fixups
from matching_core import Coff, compare_function, sha
from vendor_file_runtime import local_symbols
from windows_debug import FPO, debug_overlay
from windows_tracking import inside, inventory, load_target

SOURCE = 'docs/library/crt_formatted_output.json'
OWNER = 'crt_formatted_output.obj'
MEMBER_SHA = '1a20d668ecb55c20569b1b85553716ffde8029db7e09cbc06c4bdbf6f253d16d'
FUNCTIONS = {
    '__output': ('_output',0x6c2f0,2466,'int __cdecl (FILE *, const char *, va_list)'),
    '_write_char': ('write_char',0x6cca0,65,'void __cdecl (int, FILE *, int *)'),
    '_write_multi_char': ('write_multi_char',0x6ccf0,49,'void __cdecl (int, int, FILE *, int *)'),
    '_write_string': ('write_string',0x6cd30,55,'void __cdecl (const char *, int, FILE *, int *)'),
    '_get_int_arg': ('get_int_arg',0x6cd70,15,'int __cdecl (va_list *)'),
    '_get_int64_arg': ('get_int64_arg',0x6cd80,21,'__int64 __cdecl (va_list *); EDX:EAX return'),
    '_get_short_arg': ('get_short_arg',0x6cda0,16,'short __cdecl (va_list *); AX return, four-byte cursor advance')}
BINDINGS = ['_wctomb','__cfltcvt_tab','__aulldiv','__aullrem','__pctype','__flsbuf']
EXTERNAL_ALIASES = {'__cfltcvt_tab':'_g_crtFloatingMain','__pctype':'_g_crtCharacterClass'}
# Native C name, RVA/whole extent, source, exact inventory ABI and link owners.
CALLEES = {
    '_wctomb': ('wctomb',0x71f70,146,'docs/ghidra/windows_manual_crt_retirement.md','cdecl; pinned stdlib.h wchar_t/size_t ABI','crt_locale.obj','LIBC:wctomb.obj'),
    '__flsbuf': ('_flsbuf',0x6c1a0,328,'docs/ghidra/windows_manual_crt_retirement.md','cdecl','crt_stdio.obj','LIBC:_flsbuf.obj'),
    '__aulldiv': ('_aulldiv',0x72010,104,'docs/library/crt_unsigned_divide.json','Compiler-private four-DWORD stack operands; unsigned EDX:EAX return; RET16 cleanup; undecorated COFF name; naked assembly exception','crt_unsigned_divide.obj','LIBC:ulldiv.obj'),
    '__aullrem': ('_aullrem',0x72080,117,'docs/library/crt_unsigned_remainder.json','Compiler-private four-DWORD stack operands; unsigned EDX:EAX return; RET16 cleanup; undecorated COFF name; naked assembly exception','crt_unsigned_remainder.obj','LIBC:ullrem.obj')}
GLOBALS = {'__pctype':('_g_crtCharacterClass',0x4bc378,'crt_locale.obj','LIBC:ctype.obj'),
           '__cfltcvt_tab':('_g_crtFloatingMain',0x4bbc28,'crt_startup.obj','LIBC:cmiscdat.obj')}
TRANSITIONS = [[0,0,0,0,0,0,0,0],[1,0,0,0,0,0,0,1],[0,4,4,4,0,0,0,0],
    [0,3,3,0,5,0,0,0],[0,2,2,3,5,5,0,0],[0,3,3,3,5,5,0,0],
    [0,2,2,0,0,0,0,0],[0,6,6,6,6,6,6,0],[0,7,7,7,7,7,7,0]]
CLASSES = {'percent':'%','dot':'.','star':'*','zero':'0','digit':'123456789',
           'flag':' #+-','size':'FILNhlw','type':'BCEGSXZcdefginopsux'}
STATE = [dict(kind='wide_null',rva=0x7b040,text='(null)'),
    dict(kind='narrow_null',rva=0x7b050,text='(null)'),
    dict(kind='format_lookup',rva=0x7b058,first_ascii=32,last_ascii=120,
         state_transitions=TRANSITIONS,character_classes=CLASSES),
    dict(kind='mutable_null_pointers',rva=0xbbc4c,targets=['narrow_null','wide_null'])]
GROUP_RVA, GROUP_SIZE = 0x6c2f0,2752
RO_RVA, RO_SIZE = 0x7b040,113


def lookup(state):
    if state!=STATE[2]:raise ValueError('Formatter semantic states or character classes differ')
    data=bytearray(state['last_ascii']-state['first_ascii']+1)
    for i,value in enumerate(v for row in state['state_transitions'] for v in row):data[i]=value<<4
    assigned=set()
    for value,text in enumerate(state['character_classes'].values(),1):
        for char in text:
            at=ord(char)-state['first_ascii']
            if char in assigned or not 0<=at<len(data):raise ValueError('Duplicate or foreign format class character')
            assigned.add(char);data[at]|=value
    return bytes(data)


def fields(coff):
    strings=[]
    for section in (1,2):
        names=[s['name'] for s in coff.symbols.values() if s['section']==section and s['storage']==2 and s['name'].startswith('??_C@')]
        if len(names)!=1:raise ValueError('Formatter requires one native literal key per whole string section')
        strings.append(names[0])
    wide,narrow=strings
    return {wide:('_g_crtFormatWideNullText',0x47b040,1,0),
        narrow:('_g_crtFormatNullText',0x47b050,2,0),
        '___lookuptable':('_g_crtFormatLookup',0x47b058,3,0),
        '___nullstring':('_g_crtFormatNullString',0x4bbc4c,4,0),
        '___wnullstring':('_g_crtFormatWideNullString',0x4bbc50,4,4)}


def payloads(coff):
    wide,narrow=list(fields(coff))[:2]
    return [dict(size=14,data='(null)\0'.encode('utf-16le'),flags=0x40301040,relocations=[]),
        dict(size=7,data=b'(null)\0',flags=0x40301040,relocations=[]),
        dict(size=89,data=lookup(STATE[2]),flags=0x40400040,relocations=[]),
        dict(size=8,data=bytes(8),flags=0xc0300040,relocations=[(0,narrow,6),(4,wide,6)])]


def order_object(raw,recipe):
    declared={f.get('coff_symbol'):(f.get('symbol'),f.get('rva'),f.get('byte_size'),f.get('abi')) for f in recipe['functions']}
    if (sha(raw)!=MEMBER_SHA or recipe['member_sha256']!=MEMBER_SHA or recipe['source_file']!='output.c' or
            len(recipe['functions'])!=7 or declared!=FUNCTIONS or recipe['data']!=STATE or recipe['bindings']!=BINDINGS):
        raise ValueError('Formatter requires its exact whole locked member, functions, bindings and semantic state')
    c=Coff(raw);functions={s['name']:s for s in c.symbols.values() if s['section']>0 and s['type']&32}
    undefined=[s for s in c.symbols.values() if s['section']==0]
    if (len(c.sections)!=18 or set(functions)!=set(FUNCTIONS) or c.sections[:4]!=payloads(c) or
            [s['aux'].rstrip(b'\0') for s in c.symbols.values() if s['storage']==103]!=[b'output.c'] or
            [s['name'] for s in undefined]!=BINDINGS or
            any(s['storage']!=2 or s['value'] or s['aux'] or s['type']!=(0 if s['name'] in GLOBALS else 32) for s in undefined)):
        raise ValueError('Formatter whole sections or external identities differ')
    for i,(name,(_,_,size,_)) in enumerate(FUNCTIONS.items()):
        s=functions[name];code,frame=c.sections[4+2*i:6+2*i]
        if (s['section']!=5+2*i or s['value'] or s['type']!=32 or s['storage']!=(2 if i==0 else 3) or
                len(c.function(name)[0])!=size or code['flags']!=0x60501020 or
                frame['size']!=16 or frame['flags']!=0x42101048 or frame['relocations']!=[(0,name,7)]):
            raise ValueError('Formatter whole function, visibility or native FPO differs')
    data_fields=fields(c)
    for name,(_,_,section,offset) in data_fields.items():
        if [s for s in c.symbols.values() if s['name']==name]!=[dict(name=name,value=offset,section=section,type=0,storage=2,aux=b'')]:
            raise ValueError('Formatter native field entry differs')
    symoff,count=struct.unpack_from('<II',raw,8);strings_at=symoff+18*count
    if strings_at+struct.unpack_from('<I',raw,strings_at)[0]!=len(raw):raise ValueError('Unexpected formatter trailing metadata')
    table=bytearray(raw[symoff:strings_at]);strings=bytearray(raw[strings_at:])
    def name_record(name):
        at=len(strings);strings.extend(name.encode('ascii')+b'\0');return struct.pack('<II',0,at)
    section_name=name_record('.RTEXT$Y3');table[11*18:11*18+8]=section_name
    for i,s in c.symbols.items():
        if s['name'] in EXTERNAL_ALIASES:table[i*18:i*18+8]=name_record(EXTERNAL_ALIASES[s['name']])
        if s['name'] in functions and s['storage']==3:table[i*18+16]=2
    added={alias:dict(name=alias,value=offset,section=section,type=0,storage=2,aux=b'') for alias,_,section,offset in data_fields.values()}
    for s in added.values():table.extend(name_record(s['name'])+struct.pack('<IhHBB',s['value'],s['section'],0,2,0))
    struct.pack_into('<I',strings,0,len(strings));result=bytearray(raw[:symoff])+table+strings
    struct.pack_into('<I',result,12,count+len(added));header_name=('/'+str(struct.unpack('<II',section_name)[1])).encode('ascii')
    if len(header_name)>8:raise ValueError('Formatter subsection offset is not representable')
    result[140:148]=header_name.ljust(8,b'\0');derived=bytes(result);after=Coff(derived)
    if after.sections!=[dict(s,relocations=[(at,EXTERNAL_ALIASES.get(n,n),k) for at,n,k in s['relocations']]) for s in c.sections]:
        raise ValueError('Formatter conversion changed payloads or symbolic relocations')
    for i,s in c.symbols.items():
        expected=dict(s,name='.RTEXT$Y3' if i==11 else EXTERNAL_ALIASES.get(s['name'],s['name']))
        if s['name'] in functions:expected['storage']=2
        if after.symbols[i]!=expected:raise ValueError('Formatter conversion changed original symbol metadata')
    if {s['name']:s for i,s in after.symbols.items() if i>=count}!=added:raise ValueError('Formatter public data aliases differ')
    return derived,dict(kind='whole_formatter_private_order_keys_and_data_labels',derived_object_sha256=sha(derived),
        promotions=list(FUNCTIONS)[1:],public_data_aliases={n:dict(section=s['section'],offset=s['value']) for n,s in added.items()},
        external_symbol_aliases=EXTERNAL_ALIASES,original_symbol_indices_unchanged=True,
        section_payloads_unchanged=True,relocation_records_unchanged=True,checkpoint_data_section='.RTEXT$Y3')


def binding_addresses(root,recipe):
    if recipe['bindings']!=BINDINGS:raise ValueError('Formatter binding list differs')
    definitions=json.loads((root/'decomp/matching.json').read_text())['global_symbols'];rows=inventory(root)
    _,raw=load_target(root);image=pefile.PE(data=raw);addresses={};proofs=[]
    for name in BINDINGS:
        if name in CALLEES:
            logical,rva,size,source,abi,_,_=CALLEES[name];found=[f for f in rows if f['symbol_name']==logical]
            if len(found)!=1:raise ValueError('Missing or ambiguous formatter callee')
            f=found[0]
            if (f['classification']!='crt' or f['source_path'] is not None or f['analysis_stage']!='analyzed' or f['rva']!=rva or f.get('runtime_provider')!=source or
                    f['abi']!=abi or f['code_ranges']!=[dict(rva=rva,byte_size=size)] or not inside(root,f['evidence_path']).is_file() or
                    sha(image.get_data(rva,size))!=f['routine_sha256']):raise ValueError('Formatter callee ownership, ABI, region or hash differs')
            addresses[name]=0x400000+rva;proofs.append(dict(symbol=name,kind='function',inventory_symbol=logical,rva=rva,bytes=size,
                source=source,abi=abi,evidence=f['evidence_path'],original_sha256=f['routine_sha256'],transitive_code_equality_certified=False))
        else:
            alias,va,_,_=GLOBALS[name];d=definitions.get(alias)
            if not d or d['va']!=va or not inside(root,d['evidence']).is_file():raise ValueError('Missing authored formatter global correspondence')
            addresses[name]=addresses[alias]=va;proofs.append(dict(symbol=name,kind='global',source_symbol=alias,va=va,evidence=d['evidence']))
    return addresses,proofs


def data_addresses(root,recipe,coff):
    if recipe['data']!=STATE:raise ValueError('Formatter semantic state differs')
    _,raw=load_target(root);image=pefile.PE(data=raw);definitions=json.loads((root/'decomp/matching.json').read_text())['global_symbols']
    addresses={};data_fields=fields(coff)
    if coff.sections[:4]!=payloads(coff):raise ValueError('Formatter whole initialized sections differ')
    for name,(alias,va,_,_) in data_fields.items():
        d=definitions.get(alias)
        if not d or d['va']!=va or not inside(root,d['evidence']).is_file():raise ValueError('Missing authored formatter field correspondence')
        addresses[name]=addresses[alias]=va
    ro='(null)\0'.encode('utf-16le')+bytes(2)+b'(null)\0'+bytes(1)+lookup(STATE[2])
    if image.get_data(RO_RVA,RO_SIZE)!=ro or image.get_data(0xbbc4c,8)!=struct.pack('<II',0x47b050,0x47b040):
        raise ValueError('Original formatter complete readonly group or pointer initializers differ')
    sites=fixups(image,raw)
    if any(RO_RVA-3<=s<RO_RVA+RO_SIZE for s in sites) or {s for s in sites if 0xbbc49<=s<0xbbc54}!={0xbbc4c,0xbbc50}:
        raise ValueError('Original formatter data HIGHLOW sites differ')
    return addresses,{1,2,3,4},dict(initialized_bytes=118,readonly_group_bytes=RO_SIZE,readonly_padding_bytes=3,
        packed_lookup_bytes=89,strings=2,mutable_pointer_bytes=8,highlow_sites=2)


def vendor_symbols(records,map_text):
    result=dict(records);needed=set(FUNCTIONS)-{'__output'};found={n:[] for n in needed}
    for line in map_text.splitlines():
        for name in needed:
            if name in line:
                r=read_map(line).get(name)
                if r and r['owner']=='LIBC:output.obj':found[name].append(r)
    if any(len(v)!=1 for v in found.values()):raise ValueError('Missing or ambiguous owner-scoped formatter private key')
    for name,rows in found.items():
        if name in result and result[name]!=rows[0]:raise ValueError('Conflicting formatter private function')
        result[name]=rows[0]
    return result


def verify_linked(root,original,linked,records,*,vendor_map=None):
    from vendor_objects import read_recipe
    from crt_locale_layout import character_data
    _,raw,_,old=read_recipe(root,SOURCE);coff=Coff(raw);vendor=vendor_map is not None
    records=vendor_symbols(records,vendor_map) if vendor else dict(records)
    native,image=pefile.PE(data=original),pefile.PE(data=linked);base=image.OPTIONAL_HEADER.ImageBase
    owner='LIBC:output.obj' if vendor else OWNER;addresses={}
    for name,(_,_,size,_,_,checkpoint_owner,vendor_owner) in CALLEES.items():
        r=records[name];placement(image,name,r,size,vendor_owner if vendor else checkpoint_owner);addresses[name]=r['address']
    for name,(alias,_,checkpoint_owner,vendor_owner) in GLOBALS.items():
        r=records[name if vendor else alias]
        if r['owner']!=(vendor_owner if vendor else checkpoint_owner) or r['function']:raise ValueError('Formatter external data owner differs')
        addresses[name]=addresses[alias]=r['address']
    if character_data(native,0xbc378)!=character_data(image,addresses['__pctype']-base):raise ValueError('Formatter complete locale initializer differs')
    target=records['__fptrap' if vendor else '_Crt_UninitializedFloatingEntry']
    placement(image,'floating callback trap',target,11,'LIBC:crt0fp.obj' if vendor else 'crt_float_format.obj')
    callback=addresses['__cfltcvt_tab']-base
    if image.get_data(callback,24)!=struct.pack('<6I',*([target['address']]*6)):raise ValueError('Formatter shared floating callback initializer differs')
    for name,(alias,_,section,offset) in fields(coff).items():
        r=records[name if vendor else alias];container=image.get_section_by_rva(r['address']-base)
        if (r['owner']!=owner or r['function'] or container is None or r['segment']!=image.sections.index(container)+1 or
                r['offset']!=r['address']-base-container.VirtualAddress):raise ValueError('Formatter data owner or coordinates differ')
        if container.Name.rstrip(b'\0')!=(b'.data' if section==4 else b'.rdata') or container.Characteristics!=(0xc0000040 if section==4 else 0x40000040):
            raise ValueError('Formatter readonly or writable storage differs')
        if not vendor:
            actual=records[name]
            if actual!=r:raise ValueError('Formatter native and legacy field labels disagree')
        addresses[name]=addresses[alias]=r['address']
    ro_start=addresses['_g_crtFormatWideNullText'];rw_start=addresses['_g_crtFormatNullString']
    if (addresses['_g_crtFormatNullText']!=ro_start+16 or addresses['_g_crtFormatLookup']!=ro_start+24 or
            addresses['_g_crtFormatWideNullString']!=rw_start+4 or
            image.get_data(ro_start-base,RO_SIZE)!=native.get_data(RO_RVA,RO_SIZE) or
            image.get_data(rw_start-base,8)!=struct.pack('<II',ro_start+16,ro_start)):
        raise ValueError('Formatter whole readonly group, padding or pointer backing differs')
    for name in FUNCTIONS:addresses[name]=records[name]['address']
    start=addresses['__output'];expected=bytearray(native.get_data(GROUP_RVA,GROUP_SIZE));sites=set();native_sites=set()
    frames=list(FPO.iter_unpack(debug_overlay(linked)[2]));native_frames={r[0]:r[1:] for r in FPO.iter_unpack(debug_overlay(original)[2])}
    for i,(name,(_,rva,size,_)) in enumerate(FUNCTIONS.items()):
        r=records[name];body,refs=coff.function(name)
        if r['address']!=start+rva-GROUP_RVA:raise ValueError('Formatter original relative function placement differs')
        actual=placement(image,name,r,size,owner)
        for payload,at,symbols in ((native.get_data(rva,size),0x400000+rva,old),(actual,r['address'],addresses)):
            if compare_function(payload,body,at,refs,local_symbols(coff,name,at,symbols))['state']!='relocation_match':
                raise ValueError('Formatter complete instructions, tables or operands differ')
        addend,*frame=FPO.unpack(coff.sections[5+2*i]['data'])
        if addend or native_frames.get(rva)!=tuple(frame) or frames.count((r['address']-base,*frame))!=1:raise ValueError('Formatter native FPO differs')
        mapped=local_symbols(coff,name,r['address'],addresses)
        for at,n,kind in refs:
            value=mapped[n]+struct.unpack_from('<I',body,at)[0]-(r['address']+at+4 if kind==20 else 0)
            struct.pack_into('<I',expected,rva-GROUP_RVA+at,value&0xffffffff)
            if kind==6:sites.add(r['address']-base+at);native_sites.add(rva+at)
            elif kind!=20:raise ValueError('Unsupported formatter relocation')
    if image.get_data(start-base,GROUP_SIZE)!=expected:raise ValueError('Formatter whole code group or padding differs')
    for pe,payload,code_at,code_sites,ro_at,rw_at,cb_at in (
            (native,original,GROUP_RVA,native_sites,RO_RVA,0xbbc4c,0xbbc28),
            (image,linked,start-base,sites,ro_start-base,rw_start-base,callback)):
        all_sites=fixups(pe,payload)
        if ({r for r in all_sites if code_at-3<=r<code_at+GROUP_SIZE}!=code_sites or
                any(ro_at-3<=r<ro_at+RO_SIZE for r in all_sites) or
                {r for r in all_sites if rw_at-3<=r<rw_at+8}!={rw_at,rw_at+4} or
                {r for r in all_sites if cb_at-3<=r<cb_at+24}!={cb_at+4*i for i in range(6)}):
            raise ValueError('Formatter complete raw HIGHLOW sites differ')
    return dict(functions=7,code_bytes=2687,group_bytes=GROUP_SIZE,padding_bytes=65,original_frame_records=7,
        code_highlow_sites=len(sites),initialized_bytes=118,data_highlow_sites=2,readonly_group_bytes=RO_SIZE,
        readonly_padding_bytes=3,packed_lookup_bytes=89,shared_locale_bytes=529,shared_callback_slots=6,
        public_data_labels=0 if vendor else 5,transitive_callee_code_equality_certified=False,
        absolute_original_placement_recovered=start==0x400000+GROUP_RVA)
