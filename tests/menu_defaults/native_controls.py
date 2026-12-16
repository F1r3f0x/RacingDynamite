"""Native DF/FP/alias behavior through the actual complete Restore Settings caller."""
import importlib.util,json,struct
from pathlib import Path
import pefile
from matching_core import Coff
from vendor_runtime import game_map
from table_init.contract import digest
import port_leaf_contract as leaf

def native(out,variants,report,fixture,owner,compiler,env):
 path=Path(__file__).with_name('native_reference.py');spec=importlib.util.spec_from_file_location('defaults_reference',path);module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module);header,reference=module.render(leaf.ROOT)
 (out/'reference.h').write_text(header);(out/'reference-inputs.json').write_text(json.dumps(reference,indent=2)+'\n');driver=out/'native-fixture.c';driver.write_bytes(fixture.read_bytes())
 def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
  names=game_map(map_path.read_text());pe=pefile.PE(str(image),fast_load=True);ib=pe.OPTIONAL_HEADER.ImageBase
  def authenticate(n):
   raw=(image.parent/names[n]['owner']).read_bytes();code,refs=Coff(raw).function(n);entry=names[n]['address'];body=leaf.bind_body((code,refs),entry,{key:names[key]['address'] for at,key,k in refs if k==20},{key:names[key]['address'] for at,key,k in refs if k==6});assert pe.get_data(entry-ib,len(body))==body
   return dict(owner=names[n]['owner'],bytes=len(body),sha256=digest(body),relocations=refs)
  providers={n:authenticate(n) for n in (symbol,caller_symbol)};assert Coff(caller_obj).function(symbol)==function
  code,refs=Coff(caller_obj).function(caller_symbol);operand,=[at for at,key,k in refs if(key,k)==(symbol,20)];assert code[operand-1]==0xe8
  entry=names[caller_symbol]['address'];assert entry+operand+4+struct.unpack('<i',pe.get_data(entry-ib+operand,4))[0]==names[symbol]['address']
  env['RACING_DEFAULTS_PARENT_OPERAND']=str(operand);env['RACING_DEFAULTS_PARENT_BYTES']=str(len(code))
  return dict(leaf_rva=names[symbol]['address']-ib,caller_rva=entry-ib,call_rva=entry+operand-1-ib,providers=providers,scope=reference['limits'])
 old=leaf.check_linked_call;leaf.check_linked_call=checked
 try:results=leaf.native(out,variants,report,driver,owner,owner,'_Menu_RestoreSettingsCallback','_Menu_InitDefaultSettings',compiler,env,{}, {},{})
 finally:leaf.check_linked_call=old
 for name,result in results.items():
  lines=(out/name/'run.log').read_text().splitlines();result.update(counts=lines,original_reference=reference,reference_header_sha256=digest(header.encode()),fixture_source_sha256=digest(fixture.read_bytes()))
  if name=='candidate':assert result['exit_code']==0 and lines==['defaults-controls '+str(reference['total_cases'])+' original '+str(reference['total_cases'])],(result['exit_code'],lines)
  else:assert name=='negative' and result['exit_code']==181 and lines==['defaults-failure 0 3 1'],(result['exit_code'],lines)
 return results
