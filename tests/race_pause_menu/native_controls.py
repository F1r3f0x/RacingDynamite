"""Private native dispatcher CALL comparison; retain complete provider audits."""
import importlib.util,json,struct
from pathlib import Path
import pefile
from matching_core import Coff,compare_function
from vendor_runtime import game_map
from build_directplay_imports import archive_records
from windows_tracking import load_target
from table_init.contract import digest
import port_leaf_contract as leaf

def native(out,variants,report,fixture,compiler,env):
 path=Path(__file__).with_name('native_reference.py');spec=importlib.util.spec_from_file_location('pause_reference',path);module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module);header,reference=module.render(leaf.ROOT)
 (out/'reference.h').write_text(header);(out/'reference-inputs.json').write_text(json.dumps(reference,indent=2)+'\n');driver=out/'native-fixture.c';driver.write_bytes(fixture.read_bytes())
 def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
  names=game_map(map_path.read_text());pe=pefile.PE(str(image),fast_load=True);ib=pe.OPTIONAL_HEADER.ImageBase
  def authenticate(raw,n):
   coff=Coff(raw);code,refs=coff.function(n);entry=names[n]['address'];body=bytearray(code);bases={};definitions={}
   for sym in coff.symbols.values():
    if sym['section']<=0:continue
    definitions[sym['name']]=sym
    if sym['storage']==2 and sym['name'] in names:
     at=names[sym['name']]['address']-sym['value'];bases.setdefault(sym['section'],set()).add(at)
   for at,key,kind in refs:
    assert kind in (6,20)
    if key in names:address=names[key]['address']
    else:
     sym=definitions[key];values=bases[sym['section']];assert len(values)==1,(n,key,values);address=next(iter(values))+sym['value']
    add,=struct.unpack_from('<i',code,at)
    if kind==20:assert code[at-1] in (0xe8,0xe9);address-=entry+at+4
    struct.pack_into('<I',body,at,(address+add)&0xffffffff)
   assert pe.get_data(entry-ib,len(body))==body
   return dict(bytes=len(body),sha256=digest(body),relocations=refs)
  assert Coff((image.parent/names[symbol]['owner']).read_bytes()).function(symbol)==function
  selected=(symbol,caller_symbol,'_Gfx_ConfigureDispatch','_Font_GetTextWidth','_Menu_AddBackgroundNode','_Menu_DrawBackground','_Menu_DrawBackgroundNode','_Menu_ClearBackgroundNodes','_Font_DrawText','_Gfx_DrawDispatch','_Race_ShadeBlit')
  providers={n:authenticate((image.parent/names[n]['owner']).read_bytes(),n) for n in selected}
  archive=(compiler/'lib/LIBC.LIB').read_bytes();lock=json.loads((leaf.ROOT/'decomp/toolchain.lock.json').read_bytes());assert digest(archive)==lock['files']['lib/LIBC.LIB']
  members=[]
  for offset,name,raw in archive_records(archive):
   if b'_sprintf\0' not in raw:continue
   try:
    member=Coff(raw);fn,relocs=member.function('_sprintf');members.append((offset,name,raw,member,fn,relocs))
   except (ValueError,KeyError):pass
  assert len(members)==1
  offset,member_name,member_raw,member,body,relocs=members[0];_,original=load_target(leaf.ROOT);original_pe=pefile.PE(data=original);original_body=original_pe.get_data(0x695c0,103);assert len(body)==len(original_body)==103
  addresses={'_sprintf':0x4695c0};addresses.update(member.code_labels('_sprintf',0x4695c0))
  for at,key,kind in relocs:
   assert kind in (6,20);add=struct.unpack_from('<I',body,at)[0];value=struct.unpack_from('<I',original_body,at)[0];resolved=(value-add+(0x4695c0+at+4 if kind==20 else 0))&0xffffffff
   assert key not in addresses or addresses[key]==resolved;addresses[key]=resolved
  comparison=compare_function(original_body,body,0x4695c0,relocs,addresses);assert comparison['state']=='relocation_match'
  runtime_entry=names['_sprintf'];assert runtime_entry['owner'].lower()=='libc:sprintf.obj';linked=bytearray(body)
  for at,key,kind in relocs:
   assert kind==20 and key in names;add=struct.unpack_from('<i',body,at)[0];value=(names[key]['address']-(runtime_entry['address']+at+4)+add)&0xffffffff;struct.pack_into('<I',linked,at,value)
  assert pe.get_data(runtime_entry['address']-ib,len(linked))==linked
  providers['_sprintf']=dict(owner=runtime_entry['owner'],rva=runtime_entry['address']-ib,archive_sha256=digest(archive),member_offset=offset,member_sha256=digest(member_raw),original_sha256=digest(original_body),linked_sha256=digest(linked),relocations=relocs,original_correspondences=addresses,original_comparison=comparison)
  code,refs=Coff(caller_obj).function(caller_symbol);operands=sorted(at for at,n,k in refs if(n,k)==(symbol,20));assert len(operands)==2;entry=names[caller_symbol]['address'];target=names[symbol]['address']
  for i,at in enumerate(operands):
   assert code[at-1]==0xe8 and entry+at+4+struct.unpack('<i',pe.get_data(entry-ib+at,4))[0]==target
   env[f'RACING_PAUSE_SPAN_ENTRY_{i}']=str(at-1);env[f'RACING_PAUSE_CALL_OPERAND_{i}']=str(at);env[f'RACING_PAUSE_CONTINUATION_{i}']=str(at+4)
  env['RACING_PAUSE_CALLER_BYTES']=str(len(code));literal=names['??_C@_02EEGL@00?$AA@']['address'];assert pe.get_data(literal-ib,3)==b'00\0';env['RACING_PAUSE_LITERAL']=str(literal)
  data_checks={}
  for name,rva,size in (('_g_pauseMenuStrings',0x94d58,1260),('_g_logStringFormat',0x920e8,3),('_g_hudPositionFormat',0x93c78,3)):
   original_value=original_pe.get_data(rva,size);linked_value=pe.get_data(names[name]['address']-ib,size);assert len(original_value)==size and linked_value==original_value
   data_checks[name]=dict(original_rva=rva,linked_rva=names[name]['address']-ib,bytes=size,sha256=digest(original_value))
  return dict(leaf_rva=target-ib,caller_rva=entry-ib,call_rvas=[entry+at-1-ib for at in operands],providers=providers,data_values=data_checks,literal_rva=literal-ib,scope='Private preparatory native fixture:both actual no-arg dispatcher call sites,cut before each continuation. Full target,caller and selected production providers authenticated;locked sprintf member independently matched against original and linked runtime.')
 old=leaf.check_linked_call;leaf.check_linked_call=checked
 try:results=leaf.native(out,variants,report,driver,'decomp/src/race.c','decomp/src/game_state.c','_Game_StateDispatcher','_Race_DrawPauseMenu',compiler,env,{}, {},{})
 finally:leaf.check_linked_call=old
 for name,result in results.items():
  lines=(out/name/'run.log').read_text().splitlines();result.update(counts=lines,original_reference=reference,reference_header_sha256=digest(header.encode()),fixture_source_sha256=digest(fixture.read_bytes()))
  if name=='candidate':assert result['exit_code']==0 and lines==['pause-controls 3456 original 3456'],(result['exit_code'],lines)
  else:assert name=='negative' and result['exit_code']==181 and len(lines)==1 and lines[0].startswith('pause-failure ') and lines[0].split()[2:]==['3','12'],(result['exit_code'],lines)
 return results
