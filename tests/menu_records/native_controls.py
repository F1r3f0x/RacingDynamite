"""Real record rendering through both actual menu frame CALLs."""
import json,struct
from pathlib import Path
import pefile
from matching_core import Coff
from vendor_runtime import game_map
from table_init.contract import digest
from native_reference import render
import port_leaf_contract as leaf

def native(out,variants,report,fixture,owner,compiler,env):
 header,reference=render(leaf.ROOT)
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
  coff=Coff(caller_obj);providers={n:authenticate(caller_obj,n) for n in (symbol,caller_symbol,'_Menu_ClearBackgroundNodes','_Menu_AddBackgroundNode','_Menu_DrawBackground','_Menu_FormatLapTime')}
  for n in ('_Font_DrawText','_Gfx_ConfigureDispatch','_Gfx_SpriteConfigureNative','_Gfx_DrawSpriteNative'):
   providers[n]=authenticate((image.parent/names[n]['owner']).read_bytes(),n)
  code,refs=coff.function(caller_symbol);operands=sorted(at for at,n,k in refs if(n,k)==(symbol,20));assert len(operands)==2;entry=names[caller_symbol]['address'];target=names[symbol]['address']
  for i,at in enumerate(operands):
   assert code[at-1]==0xe8 and entry+at+4+struct.unpack('<i',pe.get_data(entry-ib+at,4))[0]==target
   env[f'RACING_RECORDS_SPAN_ENTRY_{i}']=str(at-1);env[f'RACING_RECORDS_CALL_OPERAND_{i}']=str(at);env[f'RACING_RECORDS_CONTINUATION_{i}']=str(at+4)
  env['RACING_RECORDS_CALLER_BYTES']=str(len(code))
  return dict(leaf_rva=target-ib,caller_rva=entry-ib,call_rvas=[entry+at-1-ib for at in operands],providers=providers,scope='Actual two no-argument CALLs in full authenticated current Menu_DrawPageFrame;earlier routing and continuation excluded. Original CALL operands and one temporary RET per continuation patched/restored. Real background nodes/CRT/font/formatter/Gfx dispatch/rendering remain.')
 old=leaf.check_linked_call;leaf.check_linked_call=checked
 try:results=leaf.native(out,variants,report,driver,owner,owner,'_Menu_DrawPageFrame','_Menu_DrawTrackRecords',compiler,env,{}, {},{})
 finally:leaf.check_linked_call=old
 for name,result in results.items():
  lines=(out/name/'run.log').read_text().splitlines()
  if name=='candidate':assert result['exit_code']==0 and lines==['records-controls 864 original 864'],(result,lines)
  else:assert name=='negative' and result['exit_code']==181 and lines==['records-failure 0 3 12'],(result,lines)
  result.update(counts=lines,original_reference=reference,reference_header_sha256=digest(header.encode()),fixture_source_sha256=digest(fixture.read_bytes()))
 return results
