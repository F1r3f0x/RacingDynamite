"""Native original/repeated-original/C through the complete real frame caller."""
import json,struct
from pathlib import Path
import pefile
from matching_core import Coff
from vendor_runtime import game_map
from table_init.contract import digest
from native_reference import render
from oracle import PUBLIC
import port_leaf_contract as leaf

def native(out,variants,report,fixture,owner,compiler,env):
 header,reference=render(leaf.ROOT)
 (out/'reference.h').write_text(header);(out/'reference-inputs.json').write_text(json.dumps(reference,indent=2)+'\n')
 driver=out/'native-fixture.c';driver.write_bytes(fixture.read_bytes())
 def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
  names=game_map(map_path.read_text());pe=pefile.PE(str(image),fast_load=True);imagebase=pe.OPTIONAL_HEADER.ImageBase
  def authenticated(coff,s):
   code,refs=coff.function(s);entry=names[s]['address'];labels=coff.code_labels(s,entry);body=bytearray(code)
   for at,n,k in refs:
    add,=struct.unpack_from('<i',code,at);address=names[n]['address'] if n in names else labels[n];assert k in (6,20)
    if k==20:assert code[at-1] in (0xe8,0xe9);address-=entry+at+4
    struct.pack_into('<I',body,at,(address+add)&0xffffffff)
   assert pe.get_data(entry-imagebase,len(body))==body
   return dict(bytes=len(body),sha256=digest(body),relocations=refs)
  coff=Coff(caller_obj);providers={n:authenticated(coff,n) for n in (symbol,caller_symbol,'_Menu_UpdateAudio','_Menu_ExecuteRasterCommands')}
  providers['_Lisa_ExecuteRasterCommands']=authenticated(Coff((image.parent/'lisa3d.obj').read_bytes()),'_Lisa_ExecuteRasterCommands')
  caller=names[caller_symbol]['address'];target=names[symbol]['address'];code,refs=coff.function(caller_symbol);operand,=[at for at,n,k in refs if(n,k)==(symbol,20)]
  assert code[operand-1]==0xe8 and caller+operand+4+struct.unpack('<i',pe.get_data(caller-imagebase+operand,4))[0]==target
  env['RACING_BUILD_CALL_OPERAND']=str(operand);env['RACING_BUILD_CALLER_BYTES']=str(len(code))
  return dict(leaf_rva=target-imagebase,caller_rva=caller-imagebase,call_rva=caller+operand-1-imagebase,providers=providers,scope='Whole current Menu_RenderScriptPlayerFrame; only builder CALL operand patched and restored. Real disabled audio and real raster bridge/dispatcher/children remain identical dependencies. Original reference includes jump and selector tables.')
 old=leaf.check_linked_call;leaf.check_linked_call=checked
 try:results=leaf.native(out,variants,report,driver,owner,owner,'_Menu_RenderScriptPlayerFrame','_Menu_BuildScriptFrameCommands',compiler,env,{},PUBLIC,{})
 finally:leaf.check_linked_call=old
 for name,result in results.items():
  lines=(out/name/'run.log').read_text().splitlines();counts=[s for s in lines if s.startswith('build-controls ')];failures=[s for s in lines if s.startswith('build-failure ')];starts=[s for s in lines if s.startswith('build-start ')]
  expected=['build-start '+str(phase)+' '+str(i*24)+' '+str(op) for phase in (1,2,3) for i,op in enumerate([op for op in (7,11,13,15,17,18,19) for count in (0,1,2) for profile in (0,1)]+[255,255])]
  if name=='candidate':assert result['exit_code']==0 and counts==['build-controls 1056 original 1056'] and not failures and starts==expected,(result,lines)
  else:assert name=='negative' and result['exit_code']==181 and not counts and failures==['build-failure 0 3 12'] and starts==expected[:89],(result,lines)
  result.update(original_reference=reference,counts=counts,failures=failures,reference_header_sha256=digest(header.encode()),fixture_source_sha256=digest(fixture.read_bytes()))
 return results
