"""Whole pinned scanf members, original writable state and independent bindings."""
import json
import struct

import pefile

from linked_code import placement, read_map
from matching_core import Coff, compare_function, sha
from vendor_file_runtime import local_symbols
from windows_debug import FPO, debug_overlay
from windows_tracking import inside, inventory, load_target

INPUT = 'docs/library/crt_scan_input.json'
ENTRY = 'docs/library/crt_scan_entry.json'
FUNCTIONS = {'__input': ('_input',0x6fbd0,3225,2), '__hextodec': ('_hextodec',0x70870,62,3),
             '__inc': ('_inc',0x708b0,35,3), '__un_inc': ('_un_inc',0x708e0,24,3),
             '__whiteout': ('_whiteout',0x70900,43,3)}
ENTRY_FUNCTIONS = {'_sscanf': ('sscanf',0x6a800,68,2)}
# Exact stock external identity: logical inventory symbol, native region, source, ABI, both link owners.
CALLEES = {
    '__isctype': ('_isctype',0x6f950,145,'docs/ghidra/windows_manual_crt_retirement.md','cdecl','crt_locale.obj','LIBC:isctype.obj'),
    '_mbtowc': ('mbtowc',0x73060,259,'docs/ghidra/windows_manual_crt_retirement.md','cdecl; pinned stdlib.h wchar_t/size_t ABI','crt_locale.obj','LIBC:mbtowc.obj'),
    '_isspace': ('isspace',0x73280,45,'docs/ghidra/windows_manual_crt_retirement.md','int __cdecl (int)','crt_ctype_predicates.obj','LIBC:_ctype.obj'),
    '__filbuf': ('_filbuf',0x6aae0,240,'docs/ghidra/windows_manual_crt_retirement.md','cdecl','crt_stdio.obj','LIBC:_filbuf.obj'),
    '_ungetc': ('ungetc',0x734a0,136,'docs/library/crt_pushback.json','int __cdecl ungetc(int,FILE*)','crt_pushback.obj','LIBC:ungetc.obj'),
    '__allmul': ('_allmul',0x69730,52,'docs/library/crt_multiply.json','compiler-private four-DWORD arguments; EDX:EAX result; RET16; undecorated name','crt_multiply.obj','LIBC:llmul.obj'),
    '__input': ('_input',0x6fbd0,3225,INPUT,'int __cdecl _input(FILE*,const unsigned char*,va_list)','crt_scan_input.obj','LIBC:input.obj')}
GLOBALS = {
    '___mb_cur_max': ('_g_crtMultibyteMax',0x4bc584,4,'crt_locale.obj','LIBC:nlsdata1.obj'),
    '__pctype': ('_g_crtCharacterClass',0x4bc378,4,'crt_locale.obj','LIBC:ctype.obj'),
    '___decimal_point': ('_g_crtDecimalPoint',0x4bc588,1,'crt_locale.obj','LIBC:nlsdata1.obj'),
    '__cfltcvt_tab': ('_g_crtFloatingMain',0x4bbc28,24,'crt_startup.obj','LIBC:cmiscdat.obj')}
DATA_NAMES = {'_sbrackset$S608': ('_g_crtScanStringSet',0), '_cbrackset$S609': ('_g_crtScanCharacterSet',8)}
STATE = [dict(rva=0xbc590,byte_size=10,strings=[dict(offset=0,text=' \t-\r]'),dict(offset=8,text=']')],zero_padding=[6,7])]
INPUT_BINDINGS = ['__pctype','__isctype','___mb_cur_max','__allmul','_mbtowc','__cfltcvt_tab','___decimal_point','_isspace','__filbuf','_ungetc']
PROFILES = {
    'scan_input': dict(source=INPUT,file='input.c',functions=FUNCTIONS,bindings=INPUT_BINDINGS,
        data=STATE,owner='crt_scan_input.obj',vendor_owner='LIBC:input.obj',group=(0x6fbd0,3419,30)),
    'scan_entry': dict(source=ENTRY,file='sscanf.c',functions=ENTRY_FUNCTIONS,bindings=['__input'],
        data=[],owner='crt_scan_entry.obj',vendor_owner='LIBC:sscanf.obj',group=(0x6a800,68,0))}


def initializer(state):
    result=bytearray(state['byte_size']);owned=set(state['zero_padding'])
    for entry in state['strings']:
        raw=entry['text'].encode('ascii')+b'\0';offset=entry['offset']
        slots=set(range(offset,offset+len(raw)))
        if owned & slots or min(slots)<0 or max(slots)>=len(result):
            raise ValueError('Overlapping or out-of-range scanner initializer')
        owned.update(slots);result[offset:offset+len(raw)]=raw
    if owned!=set(range(len(result))):raise ValueError('Incomplete semantic scanner initializer')
    return bytes(result)


def order_object(raw,recipe):
    profile=PROFILES.get(recipe['runtime_profile'])
    if profile is None:raise ValueError('Unknown whole scanner member')
    declared={f.get('coff_symbol'):(f.get('symbol'),f.get('rva'),f.get('byte_size')) for f in recipe['functions']}
    if (len(recipe['functions'])!=len(profile['functions']) or declared!={n:v[:3] for n,v in profile['functions'].items()} or
            recipe['source_file']!=profile['file'] or recipe['bindings']!=profile['bindings'] or recipe['data']!=profile['data']):
        raise ValueError('Scanner requires exact complete functions, bindings and semantic state')
    c=Coff(raw);data_sections=1 if profile['data'] else 0
    if (len(c.sections)!=2*len(declared)+data_sections or
            [s['aux'].rstrip(b'\0') for s in c.symbols.values() if s['storage']==103]!=[profile['file'].encode()]):
        raise ValueError('Scanner whole member or FILE scope differs')
    defined={s['name']:s for s in c.symbols.values() if s['section']>0 and s['type']&32}
    undefined=[s for s in c.symbols.values() if s['section']==0]
    if (set(defined)!=set(profile['functions']) or {s['name'] for s in undefined}!=set(profile['bindings']) or
            len(undefined)!=len(profile['bindings']) or any(s['storage']!=2 or s['value'] or s['aux'] or
                s['type']!=(0 if s['name'] in GLOBALS else 32) for s in undefined)):
        raise ValueError('Scanner code definitions or external types differ')
    for i,(name,(_,_,size,storage)) in enumerate(profile['functions'].items()):
        s=defined[name];section=2*i+1+data_sections;code,frame=c.sections[section-1:section+1]
        if (s['value'] or s['section']!=section or s['storage']!=storage or s['type']!=32 or
                len(c.function(name)[0])!=size or code['flags']!=0x60501020 or
                frame['flags']!=0x42101048 or frame['size']!=16 or frame['relocations']!=[(0,name,7)]):
            raise ValueError('Scanner whole code, visibility or FPO differs')
    if not data_sections:return raw,None
    data=c.sections[0]
    if (data!=dict(size=10,data=initializer(STATE[0]),flags=0xc0300040,relocations=[]) or
            raw[20:28]!=b'.data\0\0\0' or c.symbols[2]['name']!='.data'):
        raise ValueError('Scanner writable whole contribution differs')
    for name,(_,offset) in DATA_NAMES.items():
        found=[s for s in c.symbols.values() if s['name']==name]
        if found!=[dict(name=name,value=offset,section=1,type=0,storage=3,aux=b'')]:
            raise ValueError('Scanner private state definitions differ')
    symoff,count=struct.unpack_from('<II',raw,8);strings_at=symoff+count*18
    length=struct.unpack_from('<I',raw,strings_at)[0]
    if strings_at+length!=len(raw):raise ValueError('Unexpected scanner trailing metadata')
    table=bytearray(raw[symoff:strings_at]);strings=bytearray(raw[strings_at:])
    def long_name(name):
        offset=len(strings);strings.extend(name.encode('ascii')+b'\0');return struct.pack('<II',0,offset)
    section_name=long_name('.RTEXT$ZC');table[2*18:2*18+8]=section_name
    promotions=[]
    external_aliases={name:GLOBALS[name][0] for name in profile['bindings'] if name in GLOBALS}
    for index,s in c.symbols.items():
        if s['name'] in external_aliases:
            table[index*18:index*18+8]=long_name(external_aliases[s['name']])
        if s['name'] in FUNCTIONS and FUNCTIONS[s['name']][3]==3:
            table[index*18+16]=2;promotions.append(s['name'])
    for _,(alias,offset) in DATA_NAMES.items():
        table.extend(long_name(alias)+struct.pack('<IhHBB',offset,1,0,2,0))
    struct.pack_into('<I',strings,0,len(strings))
    result=bytearray(raw[:symoff])+table+strings
    struct.pack_into('<I',result,12,count+2)
    section_offset=struct.unpack('<II',section_name)[1]
    name=('/'+str(section_offset)).encode('ascii')
    if len(name)>8:raise ValueError('Scanner section name offset is not representable')
    result[20:28]=name.ljust(8,b'\0')
    derived=bytes(result);after=Coff(derived)
    expected_sections=[dict(section,relocations=[(off,external_aliases.get(name,name),kind)
        for off,name,kind in section['relocations']]) for section in c.sections]
    if after.sections!=expected_sections or len(promotions)!=4:
        raise ValueError('Scanner metadata conversion changed payloads or relocations')
    for index,s in c.symbols.items():
        expected=dict(s,name=external_aliases.get(s['name'],s['name']))
        if s['name'] in promotions:expected['storage']=2
        if index==2:expected['name']='.RTEXT$ZC'
        if after.symbols[index]!=expected:raise ValueError('Scanner conversion changed an original symbol')
    aliases={s['name']:s for i,s in after.symbols.items() if i>=count}
    expected={alias:dict(name=alias,value=offset,section=1,type=0,storage=2,aux=b'') for alias,offset in DATA_NAMES.values()}
    if aliases!=expected:raise ValueError('Scanner metadata aliases differ')
    return derived,dict(kind='scanner_private_order_keys_and_writable_section',derived_object_sha256=sha(derived),
        promotions=promotions,external_symbol_aliases=external_aliases,public_data_aliases={alias:offset for alias,offset in DATA_NAMES.values()},
        original_symbol_indices_unchanged=True,section_payloads_unchanged=True,relocation_records_unchanged=True,
        original_data_section='.data',checkpoint_data_section='.RTEXT$ZC')


def binding_addresses(root,recipe):
    profile=PROFILES[recipe['runtime_profile']]
    if recipe['bindings']!=profile['bindings']:raise ValueError('Scanner binding list differs')
    _,raw=load_target(root);image=pefile.PE(data=raw);rows=inventory(root)
    definitions=json.loads((root/'decomp/matching.json').read_text())['global_symbols']
    addresses,proofs={},[]
    for name in profile['bindings']:
        if name in CALLEES:
            logical,rva,size,source,abi,_,_=CALLEES[name]
            found=[f for f in rows if f['symbol_name']==logical]
            if len(found)!=1:raise ValueError('Missing or ambiguous scanner callee')
            f=found[0]
            if (f['classification']!='crt' or f['source_path'] is not None or f['analysis_stage']!='analyzed' or f['rva']!=rva or
                    f.get('runtime_provider')!=source or f['abi']!=abi or f['code_ranges']!=[dict(rva=rva,byte_size=size)] or
                    sha(image.get_data(rva,size))!=f['routine_sha256'] or not inside(root,f['evidence_path']).is_file()):
                raise ValueError('Scanner callee inventory, ABI, original region or evidence differs')
            addresses[name]=0x400000+rva
            proofs.append(dict(symbol=name,kind='function',inventory_symbol=logical,rva=rva,byte_size=size,
                source=source,abi=abi,evidence=f['evidence_path'],original_sha256=f['routine_sha256'],transitive_code_equality_certified=False))
        else:
            alias,va,extent,_,_=GLOBALS[name];definition=definitions.get(alias)
            if not definition or definition['va']!=va or not inside(root,definition['evidence']).is_file():
                raise ValueError('Missing authenticated scanner global identity')
            addresses[name]=addresses[alias]=va
            proofs.append(dict(symbol=name,kind='global',source_symbol=alias,va=va,bytes=extent,evidence=definition['evidence']))
    return addresses,proofs


def data_addresses(root,recipe,coff):
    if recipe['runtime_profile']!='scan_input':return {},set(),None
    if recipe['data']!=STATE:raise ValueError('Scanner semantic data declaration differs')
    _,raw=load_target(root);image=pefile.PE(data=raw)
    definitions=json.loads((root/'decomp/matching.json').read_text())['global_symbols'];addresses={}
    state=STATE[0];section=image.get_section_by_rva(state['rva'])
    if (section is None or section.Name.rstrip(b'\0')!=b'.data' or section.Characteristics!=0xc0000040 or
            image.get_data(state['rva'],state['byte_size'])!=initializer(state) or
            any(e.type and state['rva']-3<=e.rva<state['rva']+state['byte_size'] for b in image.DIRECTORY_ENTRY_BASERELOC for e in b.entries)):
        raise ValueError('Original scanner complete writable strings, padding or relocations differ')
    for name,(alias,offset) in DATA_NAMES.items():
        d=definitions.get(alias);va=0x400000+state['rva']+offset
        if not d or d['va']!=va or not inside(root,d['evidence']).is_file():
            raise ValueError('Scanner state lacks its existing authenticated correspondence')
        addresses[name]=addresses[alias]=va
    if coff.sections[0]['data']!=initializer(state):raise ValueError('Scanner whole member initializer differs')
    return addresses,{1},dict(original_rva=state['rva'],bytes=10,strings=2,alignment_zero_bytes=2,
                             source_correspondences={name:alias for name,(alias,_) in DATA_NAMES.items()})


def vendor_symbols(root,linked,map_text,publics,private):
    """Bind stock private functions by member scope and data through the COFF companion."""
    from linked_private import debug_symbols, runtime_mapping, mapped_rva
    from vendor_runtime import game_map
    result=dict(publics)
    needed={n for n,v in FUNCTIONS.items() if v[3]==3}
    found={n:[] for n in needed}
    for line in map_text.splitlines():
        for name in needed:
            if name in line:
                row=read_map(line).get(name)
                if row and row['owner']=='LIBC:input.obj':found[name].append(row)
    if any(len(rows)!=1 for rows in found.values()):raise ValueError('Missing or ambiguous scanner private function ownership')
    for name,rows in found.items():
        if name in result and result[name]!=rows[0]:raise ValueError('Conflicting scanner private function')
        result[name]=rows[0]
    if not isinstance(private,dict):raise ValueError('Scanner state requires the independent COFF companion')
    report_path=artifact_path(root,private['report']);report=json.loads(report_path.read_text())
    if sha(report_path.read_bytes())!=private['report_sha256'] or report['candidate_sha256']!=sha(linked):
        raise ValueError('Stale scanner companion report')
    companion=artifact_path(root,report['companion']).read_bytes()
    companion_map=artifact_path(root,report['companion_map']).read_bytes()
    candidate_map=artifact_path(root,report['candidate_map']).read_bytes()
    if (sha(companion)!=report['companion_sha256'] or sha(companion_map)!=report['companion_map_sha256'] or
            sha(candidate_map)!=report['candidate_map_sha256'] or
            candidate_map.decode('ascii').replace('\r\n','\n')!=map_text):
        raise ValueError('Scanner companion artifacts differ')
    mapping=runtime_mapping(linked,map_text,companion,companion_map.decode('ascii'),map_reader=game_map)
    image=pefile.PE(data=companion)
    entries=debug_symbols(companion)
    for name,(_,offset) in DATA_NAMES.items():
        rows=[r for r in entries if r['name']==name and r['owner']=='input.c' and r['storage']==3 and r['type']==0]
        if len(rows)!=1 or rows[0]['section']<=0:raise ValueError('Missing or ambiguous scanner private data scope')
        r=rows[0];section=image.sections[r['section']-1]
        if section.Name.rstrip(b'\0')!=b'.data':raise ValueError('Scanner private data left writable storage')
        rva=mapped_rva(r['value'],mapping)
        result[name]=dict(address=0x400000+rva,owner='LIBC:input.obj',function=False,segment=r['section'],offset=rva-section.VirtualAddress)
    return result


def artifact_path(root,value):
    from pathlib import Path
    path=Path(value)
    return path if path.is_absolute() else inside(root,value)


def verify_external_state(native,image,addresses,records,vendor):
    from crt_locale_layout import character_data
    base=image.OPTIONAL_HEADER.ImageBase;start=addresses['__pctype']
    if (addresses['___mb_cur_max']!=start+524 or addresses['___decimal_point']!=start+528 or
            character_data(native,0xbc378)!=character_data(image,start-base)):
        raise ValueError('Scanner locale initializer or relative fields differ')
    name='__fptrap' if vendor else '_Crt_UninitializedFloatingEntry'
    owner='LIBC:crt0fp.obj' if vendor else 'crt_float_format.obj'
    callback=records[name];placement(image,name,callback,11,owner)
    for pe,at,target in ((native,0xbbc28,0x471530),(image,addresses['__cfltcvt_tab']-base,callback['address'])):
        if pe.get_data(at,24)!=struct.pack('<6I',*([target]*6)):
            raise ValueError('Scanner floating callback initializer differs')
        refs=[(e.rva-at,e.type) for b in pe.DIRECTORY_ENTRY_BASERELOC for e in b.entries if e.type and at-3<=e.rva<at+24]
        if sorted(refs)!=[(i,3) for i in range(0,24,4)]:
            raise ValueError('Scanner floating callback HIGHLOW sites differ')


def verify_linked(root,original,linked,records,*,vendor_map=None,private=None):
    from vendor_objects import read_recipe
    vendor=vendor_map is not None
    if vendor:records=vendor_symbols(root,linked,vendor_map,records,private)
    else:
        records=dict(records)
        for name,(alias,*_) in {**GLOBALS,**DATA_NAMES}.items():
            if name in records and records[name]!=records[alias]:raise ValueError('Conflicting scanner checkpoint data alias')
            records[name]=records[alias]
    image,native=pefile.PE(data=linked),pefile.PE(data=original);base=image.OPTIONAL_HEADER.ImageBase
    frames=list(FPO.iter_unpack(debug_overlay(linked)[2]));old_frames={r[0]:r[1:] for r in FPO.iter_unpack(debug_overlay(original)[2])}
    result={}
    for key,profile in PROFILES.items():
        _,raw,_,original_addresses=read_recipe(root,profile['source']);coff=Coff(raw)
        names=set(profile['functions'])|set(profile['bindings'])|(set(DATA_NAMES) if profile['data'] else set())
        addresses={n:records[n]['address'] for n in names}
        addresses.update({GLOBALS[name][0]:addresses[name] for name in profile['bindings'] if name in GLOBALS})
        owner=profile['vendor_owner'] if vendor else profile['owner']
        for name in profile['bindings']:
            r=records[name]
            if name in CALLEES:
                _,_,size,_,_,check_owner,vendor_owner=CALLEES[name];expected=vendor_owner if vendor else check_owner
                placement(image,name,r,size,expected)
            else:
                alias,_,size,check_owner,vendor_owner=GLOBALS[name];expected=vendor_owner if vendor else check_owner
                if not vendor:r=records[alias];addresses[name]=r['address']
                section=image.get_section_by_rva(r['address']-base)
                if (r['owner']!=expected or r['function'] or section is None or section.Name.rstrip(b'\0')!=b'.data' or
                        section.Characteristics!=0xc0000040 or r['address']-base+size>section.VirtualAddress+min(section.Misc_VirtualSize,section.SizeOfRawData)):
                    raise ValueError('Scanner external data owner or writable extent differs')
        if profile['data']:
            verify_external_state(native,image,addresses,records,vendor)
            start=records['_sbrackset$S608']['address']
            for name,(alias,offset) in DATA_NAMES.items():
                r=records[name]
                if (r['address']!=start+offset or r['owner']!=owner or r['function'] or
                        not vendor and records[alias]['address']!=r['address']):raise ValueError('Scanner state owner, alias or relative layout differs')
            section=image.get_section_by_rva(start-base)
            if (section is None or section.Name.rstrip(b'\0')!=b'.data' or section.Characteristics!=0xc0000040 or
                    image.get_data(start-base,10)!=initializer(STATE[0]) or
                    any(e.type and start-base-3<=e.rva<start-base+10 for b in image.DIRECTORY_ENTRY_BASERELOC for e in b.entries)):
                raise ValueError('Scanner linked strings, alignment or relocation set differs')
        rva,size,padding=profile['group'];first=next(iter(profile['functions']));start=records[first]['address']
        expected=bytearray(native.get_data(rva,size));highlow=set();native_highlow=set();compared={}
        for index,(name,(_,at,length,_)) in enumerate(profile['functions'].items()):
            r=records[name]
            if r['owner']!=owner or r['address']!=start+at-rva:raise ValueError('Scanner complete group ownership or relative placement differs')
            actual=placement(image,name,r,length,owner);body,refs=coff.function(name)
            original_symbols=local_symbols(coff,name,0x400000+at,original_addresses)
            mapped=local_symbols(coff,name,r['address'],addresses)
            a=compare_function(native.get_data(at,length),body,0x400000+at,refs,original_symbols)
            b=compare_function(actual,body,r['address'],refs,mapped)
            if a['state']!='relocation_match' or b['state']!='relocation_match':raise ValueError('Scanner complete original or linked function differs')
            frame_index=2*index+2 if profile['data'] else 2*index+1
            addend,*f=FPO.unpack(coff.sections[frame_index]['data'])
            if addend or old_frames.get(at)!=tuple(f) or frames.count((r['address']-base,*f))!=1:raise ValueError('Scanner original FPO contribution differs')
            for site,target,kind in refs:
                value=mapped[target]+struct.unpack_from('<I',body,site)[0]-(r['address']+site+4 if kind==20 else 0)
                struct.pack_into('<I',expected,at-rva+site,value&0xffffffff)
                if kind==6:highlow.add(r['address']-base+site);native_highlow.add(at+site)
                elif kind!=20:raise ValueError('Unsupported scanner relocation')
            compared[name]=dict(original=a,linked_object=b)
        if image.get_data(start-base,size)!=expected:raise ValueError('Scanner whole group or padding differs')
        for pe,at,sites in ((image,start-base,highlow),(native,rva,native_highlow)):
            entries=[e for b in pe.DIRECTORY_ENTRY_BASERELOC for e in b.entries if e.type and at<=e.rva<at+size]
            if any(e.type!=3 for e in entries) or {e.rva for e in entries}!=sites or len(entries)!=len(sites):
                raise ValueError('Scanner complete HIGHLOW site set differs')
        result[key]=dict(functions=len(profile['functions']),code_bytes=sum(v[2] for v in profile['functions'].values()),
            group_bytes=size,padding_bytes=padding,original_frame_records=len(profile['functions']),highlow_sites=len(highlow),
            writable_state_bytes=10 if profile['data'] else 0,
            external_locale_bytes=529 if profile['data'] else 0,floating_callback_bytes=24 if profile['data'] else 0,comparisons=compared,
            absolute_original_placement_recovered=start==0x400000+rva,transitive_callee_code_equality_certified=False)
    return result
