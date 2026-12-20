"""Authenticate the complete linked target and actual menu callback CALL span."""
import importlib.util,json,struct
from pathlib import Path
import pefile
from matching_core import Coff
from vendor_runtime import game_map
from table_init.contract import digest
import port_leaf_contract as leaf

def native(out,variants,report,fixture,compiler,env):
 path=Path(__file__).with_name('native_reference.py');spec=importlib.util.spec_from_file_location('network_reference',path);module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module);header,reference=module.render(leaf.ROOT)
 (out/'reference.h').write_text(header);(out/'reference-inputs.json').write_text(json.dumps(reference,indent=2)+'\n');driver=out/'native-fixture.c';driver.write_bytes(fixture.read_bytes())
 def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
  names=game_map(map_path.read_text());pe=pefile.PE(str(image),fast_load=True);ib=pe.OPTIONAL_HEADER.ImageBase;pe.parse_data_directories(directories=[pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_IMPORT']])
  imports=[i.address for d in pe.DIRECTORY_ENTRY_IMPORT for i in d.imports if i.name==b'DialogBoxParamA'];assert len(imports)==1;iat=imports[0]
  def authenticate(raw,n):
   coff=Coff(raw);code,refs=coff.function(n);entry=names[n]['address'];body=bytearray(code);bases={};definitions={}
   for sym in coff.symbols.values():
    if sym['section']<=0:continue
    definitions[sym['name']]=sym
    if sym['storage']==2 and sym['name'] in names:bases.setdefault(sym['section'],set()).add(names[sym['name']]['address']-sym['value'])
   for at,key,kind in refs:
    assert kind in (6,20)
    if 'DialogBoxParamA' in key:address=iat
    elif key in names:address=names[key]['address']
    else:
     sym=definitions[key];values=bases[sym['section']];assert len(values)==1,(n,key,values);address=next(iter(values))+sym['value']
    add,=struct.unpack_from('<i',code,at)
    if kind==20:assert code[at-1] in (0xe8,0xe9);address-=entry+at+4
    struct.pack_into('<I',body,at,(address+add)&0xffffffff)
   assert pe.get_data(entry-ib,len(body))==body,n
   return dict(bytes=len(body),sha256=digest(body),relocations=refs)
  assert Coff((image.parent/names[symbol]['owner']).read_bytes()).function(symbol)==function
  providers={n:authenticate((image.parent/names[n]['owner']).read_bytes(),n) for n in (symbol,caller_symbol)}
  code,refs=Coff(caller_obj).function(caller_symbol);operands=[at for at,n,k in refs if(n,k)==(symbol,20)];assert len(operands)==1;at=operands[0];entry=names[caller_symbol]['address'];target=names[symbol]['address'];assert code[at-1]==0xe8 and entry+at+4+struct.unpack('<i',pe.get_data(entry-ib+at,4))[0]==target
  original={'_g_networkPlayerCount':0x50f7a8,'_g_networkPlayerIds':0x50f7b0,'_g_networkLocalState':0x50f810,'_g_networkEnumPlayerIds':0x50f8d8,'_g_networkEnumActive':0x50f988,'_g_multiplayerMode':0x50f9e4,'_g_networkEnumRecords':0x50f9f0,'_g_networkPlayerRecords':0x5102f0,'_g_networkEnumCount':0x510bec}
  for n,v in original.items():assert names[n]['address']-names['_g_networkPlayerCount']['address']==v-original['_g_networkPlayerCount'],n
  env['RACING_NET_CALL_RVA']=str(entry+at-1-ib);env['RACING_NET_IAT_RVA']=str(iat-ib)
  return dict(leaf_rva=target-ib,caller_rva=entry-ib,call_rva=entry+at-1-ib,iat_rva=iat-ib,providers=providers,layout=original,scope='Complete caller and target authenticated; actual call span terminates before continuation. Win32 dialog is a controlled IAT stub.')
 old=leaf.check_linked_call;leaf.check_linked_call=checked
 try:results=leaf.native(out,variants,report,driver,'decomp/src/network.c','decomp/src/menu.c','_Menu_ToggleScreenModeCallback','_Network_ResetSetupDialogState',compiler,env,{}, {},{})
 finally:leaf.check_linked_call=old
 for name,result in results.items():
  result.update(lines=(out/name/'run.log').read_text().splitlines(),reference=reference,fixture_sha256=digest(fixture.read_bytes()))
  if name=='candidate':assert result['exit_code']==0 and result['lines']==['network-setup-controls 384 original 384'],(result['exit_code'],result['lines'])
  else:assert name=='negative' and result['exit_code']==181 and result['lines']==['network-setup-failure 0 3 2'],(result['exit_code'],result['lines'])
 return results
