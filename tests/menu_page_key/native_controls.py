"""Native complete controls callback with authenticated original dispatch/data."""
import importlib.util,json,struct
from pathlib import Path
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM
from matching_core import Coff
from vendor_runtime import game_map,authenticate_entries
from windows_tracking import load_target
from build_directplay_imports import archive_records
from table_init.contract import digest
import port_leaf_contract as leaf

def native(out,variants,report,fixture,owner,compiler,env):
 path=Path(__file__).with_name('native_reference.py');spec=importlib.util.spec_from_file_location('key_native_reference',path);module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
 header,reference=module.render(leaf.ROOT)
 archive=(compiler/'lib/LIBC.LIB').read_bytes();lock=json.loads((leaf.ROOT/'decomp/toolchain.lock.json').read_bytes());assert digest(archive)==lock['files']['lib/LIBC.LIB']
 _,original=load_target(leaf.ROOT);runtime_entries=authenticate_entries(compiler,original);new_entry=runtime_entries['entries']['??2@YAPAXI@Z']
 new_member=next(member for offset,name,member in archive_records(archive) if offset==new_entry['archive_member_offset']);assert digest(new_member)==new_entry['archive_member_sha256']
 (out/'runtime-entries.json').write_text(json.dumps(runtime_entries,indent=2)+'\n')
 link_path=Path(__file__).with_name('native_link.py');link_spec=importlib.util.spec_from_file_location('key_canonical_link',link_path);link_module=importlib.util.module_from_spec(link_spec);link_spec.loader.exec_module(link_module)
 (out/'reference.h').write_text(header);(out/'reference-inputs.json').write_text(json.dumps(reference,indent=2)+'\n')
 driver=out/'native-fixture.c';driver.write_bytes(fixture.read_bytes())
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
  coff=Coff(caller_obj);assert coff.function(symbol)==function
  selected=(symbol,caller_symbol,'_Menu_ReadKeyTimer','_Menu_ReadKeyDelay','_Menu_SaveVehiclePreviewState','_Menu_ConsumeControlFlag','_Menu_UpdateCheatCodes','_Input_MatchCheatCode','_Menu_PlaySound','_Gfx_SetViewDistance')
  providers={n:authenticate((image.parent/names[n]['owner']).read_bytes(),n) for n in selected}
  assert names['??2@YAPAXI@Z']['owner'].lower()=='libc:new.obj';providers['??2@YAPAXI@Z']=authenticate(new_member,'??2@YAPAXI@Z');assert providers['??2@YAPAXI@Z']['bytes']==16
  code,refs=coff.function(caller_symbol);md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;seq=list(md.disasm(code,0));sites=[]
  for i,ins in enumerate(seq[:-3]):
   if ins.mnemonic=='call' and ins.operands[0].type!=CS_OP_IMM and seq[i+1].mnemonic=='add' and seq[i+1].op_str=='esp, 8' and seq[i+2].mnemonic=='cmp' and seq[i+2].op_str=='eax, 0x441':sites.append(dict(offset=ins.address,bytes=ins.bytes.hex(),text=ins.op_str,comparison_offset=seq[i+2].address,return_branch=seq[i+3].mnemonic))
  assert len(sites)==1 and sites[0]['return_branch']=='je'
  data={}
  for n,expected in [('_g_menuPageKeyTimers',struct.pack('<dd',1080.,1278.)),('_g_menuPageKeyDelayLimit',struct.pack('<d',200.))]:
   address=names[n]['address'];section=pe.get_section_by_rva(address-ib);assert section and not section.Characteristics&0x80000000 and pe.get_data(address-ib,len(expected))==expected
   data[n]=dict(address=address,bytes=len(expected),sha256=digest(expected),readonly=True)
  return dict(leaf_rva=names[symbol]['address']-ib,caller_rva=names[caller_symbol]['address']-ib,indirect_callback=sites[0],providers=providers,data=data,scope='Complete current production hybridControls consumer and its actual live callback/441 check;originalconsumer identity/shape checked separately. Real consume/save/cheats/matcher/sound/viewdistance dependencies. Empty character ring,audio disabled,boundedcredit/network/duplicate/zeroaction contexts;private incoming cache is preserved but its value is not consumed on these paths. No fullmenu/renderer/file/scene or native malformed-exclusion claim.')
 results=link_module.link_controls(out,variants,report,driver,owner,owner,'_Menu_ProcessControls','_Menu_ProcessPageKey',compiler,env,{}, {},{},checked)
 for name,result in results.items():
  lines=(out/name/'run.log').read_text().splitlines()
  if name=='candidate':assert result['exit_code']==0 and lines==['key-controls '+str(reference['total_cases'])+' original '+str(reference['total_cases'])],(result,lines)
  else:assert name=='negative' and result['exit_code']==181 and lines==['key-failure 0 3 6'],(result,lines)
  result.update(counts=lines,original_reference=reference,runtime_entry_authentication=runtime_entries,native_link_source_sha256=digest(link_path.read_bytes()),reference_header_sha256=digest(header.encode()),fixture_source_sha256=digest(fixture.read_bytes()))
 return results
