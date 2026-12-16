"""Native original/C settings through the actual Frame call and return discard."""
import importlib.util,json,struct
from pathlib import Path
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_32
from matching_core import Coff
from vendor_runtime import game_map
from table_init.contract import digest
import port_leaf_contract as leaf

def native(out,variants,report,fixture,owner,compiler,env):
 path=Path(__file__).with_name('native_reference.py');spec=importlib.util.spec_from_file_location('apply_reference',path);module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module);header,reference=module.render(leaf.ROOT)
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
  coff=Coff(caller_obj);assert coff.function(symbol)==function;providers={n:authenticate(caller_obj,n) for n in (symbol,caller_symbol)}
  code,refs=coff.function(caller_symbol);operand,=[at for at,key,k in refs if(key,k)==(symbol,20)];assert code[operand-1]==0xe8
  entry=names[caller_symbol]['address'];assert entry+operand+4+struct.unpack('<i',pe.get_data(entry-ib+operand,4))[0]==names[symbol]['address']
  md=Cs(CS_ARCH_X86,CS_MODE_32);sequence=list(md.disasm(code[operand-1:],operand-1));assert sequence[0].mnemonic=='call' and sequence[1].mnemonic=='xor' and sequence[1].op_str=='eax, eax';cut=sequence[2].address
  assert cut>operand+4 and cut<len(code);env['RACING_APPLY_PARENT_OPERAND']=str(operand);env['RACING_APPLY_PARENT_BYTES']=str(len(code));env['RACING_APPLY_SPAN_ENTRY']=str(operand-1);env['RACING_APPLY_CUT']=str(cut)
  tag_base=names['_g_menuExtraTextStorage']['address'];tags=bytes.fromhex(reference['driver_tags_hex']);assert pe.get_data(tag_base-ib,44)==tags
  pointer_base=names['_g_defaultDriverNames']['address'];pointers=struct.unpack('<11I',pe.get_data(pointer_base-ib,44));assert pointers==tuple(tag_base+i*4 for i in reversed(range(11)))
  return dict(leaf_rva=names[symbol]['address']-ib,caller_rva=entry-ib,call_rva=entry+operand-1-ib,return_discard_rva=entry+operand+4-ib,continuation_cut=cut,providers=providers,driver_data=dict(tag_rva=tag_base-ib,tags_sha256=digest(tags),pointer_rva=pointer_base-ib,pointers=pointers),scope=reference['limits'])
 old=leaf.check_linked_call;leaf.check_linked_call=checked
 try:results=leaf.native(out,variants,report,driver,owner,owner,'_Menu_DrawPageFrame','_Menu_ApplySettings',compiler,env,{}, {},{})
 finally:leaf.check_linked_call=old
 for name,result in results.items():
  lines=(out/name/'run.log').read_text().splitlines();result.update(counts=lines,original_reference=reference,reference_header_sha256=digest(header.encode()),fixture_source_sha256=digest(fixture.read_bytes()))
  if name=='candidate':assert result['exit_code']==0 and lines==['apply-controls '+str(reference['total_cases'])+' original '+str(reference['total_cases'])],(result['exit_code'],lines)
  else:assert name=='negative' and result['exit_code']==181 and lines==['apply-failure 0 3 1'],(result['exit_code'],lines)
 return results
