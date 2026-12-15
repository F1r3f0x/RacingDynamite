"""Check complete original caller and linked C body before native instrumentation."""
import struct
import pefile
from matching_core import Coff
from port_leaf_contract import bind_body
import port_leaf_contract as leaf
from vendor_runtime import game_map
from port_records import ROOT
from windows_tracking import load_target
from oracle import BASE,SHA,SIZE,ENTRY
from table_init.contract import digest
_check=leaf.check_linked_call
CALLER,LENGTH,HASH=0x40f050,1693,'8478cb4cfeaded61babb3d2bde7dcd1a66eb636e4aa4d5a3be0cfdb829d91ea4'
def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
 result=_check(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime)
 assert caller_symbol=='_sub_0040F050' and symbol=='_sub_0040FEE0'
 names=game_map(map_path.read_text());p=pefile.PE(str(image),fast_load=True);base=p.OPTIONAL_HEADER.ImageBase
 _,raw=load_target(ROOT);old=pefile.PE(data=raw);code=old.get_data(CALLER-BASE,LENGTH);assert digest(code)==HASH
 fn=Coff(caller_obj).function(caller_symbol);assert len(fn[0])==LENGTH;calls={};data={}
 for off,name,kind in fn[1]:
  addend=struct.unpack_from('<i',fn[0],off)[0]
  if kind==20:value=CALLER+off+4+struct.unpack_from('<i',code,off)[0]-addend;dest=calls
  else:assert kind==6;value=struct.unpack_from('<I',code,off)[0]-addend;dest=data
  if name in dest:assert dest[name]==value
  dest[name]=value
 assert calls[symbol]==ENTRY and bind_body(fn,CALLER,calls,data)==code
 native=bind_body(fn,names[caller_symbol]['address'],{n:names[n]['address'] for n in calls},{n:names[n]['address'] for n in data})
 assert p.get_data(names[caller_symbol]['address']-base,len(native))==native
 start=0x40f6cd-CALLER;operand=0x40f6d6-CALLER;continuation=0x40f6dd-CALLER
 assert (start,operand,continuation)==(1661,1670,1677) and code[start:operand-1]==bytes.fromhex('680000f03f6a0051') and code[1674:1677]==bytes.fromhex('83c40c')
 assert (operand,symbol,20) in fn[1] and names[symbol]['owner'].lower()=='race.obj'
 result.update(caller_body_sha256=digest(native),original_caller_sha256=HASH,native_caller_boundary=dict(entry_offset=start,call_operand=operand,cleanup_offset=1674,continuation_offset=continuation,original_entry=0x40f6cd,mode='Actual F050 push(camera ECX,scale1)/CALL/cleanup, RET at continuation in owned image; only CALL displacement changed for original phase, restored for C phase. Direct ABI route also tests variable scales. Full caller entry and remaining continuation excluded.'))
 return result
leaf.check_linked_call=checked
