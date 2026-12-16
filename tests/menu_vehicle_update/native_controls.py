"""Compare the complete preview through two actual Tick CALLs and its return consumer."""
import json,struct
from pathlib import Path
import pefile
from matching_core import Coff
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM
from vendor_runtime import game_map
from table_init.contract import digest
import importlib.util
_reference_spec=importlib.util.spec_from_file_location("preview_private_reference",Path(__file__).with_name("native_reference.py"))
_reference_module=importlib.util.module_from_spec(_reference_spec);_reference_spec.loader.exec_module(_reference_module)
render=_reference_module.render
from font_scan.contract import locked_conversion
import port_leaf_contract as leaf

def native(out,variants,report,fixture,owner,compiler,env):
 header,reference=render(leaf.ROOT)
 from windows_tracking import load_target
 _,original_bytes=load_target(leaf.ROOT);original_pe=pefile.PE(data=original_bytes);locked=locked_conversion(leaf.ROOT,original_pe.get_memory_mapped_image())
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
  coff=Coff(caller_obj);providers={n:authenticate((image.parent/names[n]['owner']).read_bytes(),n) for n in (symbol,caller_symbol,'_Menu_ReadVehiclePreviewDeltaTime','_Menu_GetVehiclePreviewDeltaTime','_Menu_SaveVehiclePreviewState','_Menu_ProcessControls','_Menu_ConsumeControlFlag','_Menu_PollAudio','_Menu_SetViewDistanceA','_Gfx_SetViewDistance')}
  for n,(member,expected) in locked.items():
   entry=names[n]['address'];actual_owner=names[n]['owner'];assert actual_owner.lower()==('libc:'+member).lower() and pe.get_data(entry-ib,len(expected))==expected
   providers[n]=dict(owner=actual_owner,bytes=len(expected),sha256=digest(expected))
  code,refs=coff.function(caller_symbol);operands=sorted(at for at,n,k in refs if(n,k)==(symbol,20));assert len(operands)==2;entry=names[caller_symbol]['address'];target=names[symbol]['address']
  for i,at in enumerate(operands):
   assert code[at-1]==0xe8 and entry+at+4+struct.unpack('<i',pe.get_data(entry-ib+at,4))[0]==target
   env[f'RACING_PREVIEW_SPAN_ENTRY_{i}']=str(at-1);env[f'RACING_PREVIEW_CALL_OPERAND_{i}']=str(at);env[f'RACING_PREVIEW_CONTINUATION_{i}']=str(at+4)
  md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;seq=list(md.disasm(code[operands[0]-1:],operands[0]-1))
  assert seq[0].mnemonic=='call' and seq[1].mnemonic=='cmp' and seq[1].op_str=='eax, -1'
  assert seq[2].mnemonic=='jne' and seq[2].operands[0].type==CS_OP_IMM
  assert [(i.mnemonic,i.op_str) for i in seq[3:5]]==[('push','6'),('push','0')]
  assert seq[5].mnemonic=='call' and (seq[5].address+1,'_Menu_SetViewDistanceA',20) in refs
  assert seq[6].mnemonic=='add' and seq[6].op_str=='esp, 8'
  cuts=[seq[7].address,seq[2].operands[0].imm,operands[1]+4]
  assert cuts[0]<cuts[1]<cuts[2]<len(code) and seq[7].mnemonic=='mov'
  for i,cut in enumerate(cuts):env[f'RACING_PREVIEW_CUT_{i}']=str(cut)
  env['RACING_PREVIEW_CALLER_BYTES']=str(len(code))
  return dict(leaf_rva=target-ib,caller_rva=entry-ib,call_rvas=[entry+at-1-ib for at in operands],providers=providers,scope='Both actual Tick CALLs. First span includes actualCMP/JNE,realMenu_SetViewDistanceA(0,6) andGfx_SetViewDistance on -1;cuts before Tickepilogue/normal-page routing. Secondspan stops afterCALL. All operands/cutbytes restored. Real clock/save/audio/control/FTOL;emptyflags,syntheticframecallback. No wholeTick/gameplay claim.',continuation_cuts=cuts)
 old=leaf.check_linked_call;leaf.check_linked_call=checked
 try:results=leaf.native(out,variants,report,driver,owner,owner,'_Menu_Tick','_Menu_UpdateVehiclePreview',compiler,env,{}, {},{})
 finally:leaf.check_linked_call=old
 for name,result in results.items():
  lines=(out/name/'run.log').read_text().splitlines()
  if name=='candidate':assert result['exit_code']==0 and lines==['preview-controls 3600 original 3600'],(result,lines)
  else:assert name=='negative' and result['exit_code']==181 and len(lines)==1 and lines[0].startswith('preview-failure ') and lines[0].split()[2:]==['3','20'],(result,lines)
  result.update(counts=lines,original_reference=reference,reference_header_sha256=digest(header.encode()),fixture_source_sha256=digest(fixture.read_bytes()))
 return results
