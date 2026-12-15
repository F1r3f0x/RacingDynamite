"""Bind both measured C leaves, the real coordinator and the original call boundary."""
import struct
import pefile
from matching_core import Coff
from port_leaf_contract import bind_body
import port_leaf_contract as leaf
from vendor_runtime import game_map
from port_records import ROOT
from windows_tracking import load_target
from oracle import SPECS,Oracle,BASE,CALLER,CALLER_SIZE,CALLER_SHA,CONSTANTS
from table_init.contract import digest
_check=leaf.check_linked_call

def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
 result=_check(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime)
 assert caller_symbol=='_sub_00422680' and symbol in ['_'+s[0] for s in SPECS.values()]
 names=game_map(map_path.read_text());p=pefile.PE(str(image),fast_load=True);base=p.OPTIONAL_HEADER.ImageBase
 _,raw=load_target(ROOT);old=pefile.PE(data=raw);original_code=old.get_data(CALLER-BASE,CALLER_SIZE);assert digest(original_code)==CALLER_SHA
 caller=Coff(caller_obj).function(caller_symbol);assert len(caller[0])==CALLER_SIZE
 calls={};data={}
 for off,name,kind in caller[1]:
  addend=struct.unpack_from('<i',caller[0],off)[0]
  if kind==20:value=CALLER+off+4+struct.unpack_from('<i',original_code,off)[0]-addend;dest=calls
  else:assert kind==6;value=struct.unpack_from('<I',original_code,off)[0]-addend;dest=data
  if name in dest:assert dest[name]==value
  dest[name]=value
 assert calls['_sub_00423F00']==0x423f00 and calls['_sub_00423EA0']==0x423ea0
 assert bind_body(caller,CALLER,calls,data)==original_code
 full=bind_body(caller,names[caller_symbol]['address'],{n:names[n]['address'] for n in calls},{n:names[n]['address'] for n in data})
 assert p.get_data(names[caller_symbol]['address']-base,len(full))==full
 assert original_code[584:585]==b'\x57' and original_code[590:594]==bytes.fromhex('83c40457')
 assert original_code[599:601]==bytes.fromhex('eb3b') and original_code[660:663]==bytes.fromhex('83c404')
 for off,target in [(586,'_sub_00423F00'),(595,'_sub_00423EA0')]:assert (off,target,20) in caller[1]
 owner=Coff((image.parent/'race.obj').read_bytes());bodies={}
 for rva,(name,size,sha) in SPECS.items():
  oracle=Oracle(ROOT,rva);fn=owner.function('_'+name);native=bind_body(fn,names['_'+name]['address'],{}, {n:names[n]['address'] for n in oracle.bindings})
  assert p.get_data(names['_'+name]['address']-base,len(native))==native and names['_'+name]['owner'].lower()=='race.obj'
  bodies[hex(rva)]=dict(bytes=len(native),sha256=digest(native))
 for name,(va,bits) in CONSTANTS.items():
  at=names[name]['address']-base;s=p.get_section_by_rva(at);assert s and not s.Characteristics&0x80000000 and p.get_data(at,8)==bits
 result.update(caller_body_sha256=digest(full),original_caller_sha256=CALLER_SHA,compiled_leaf_bodies=bodies,
  native_caller_boundary=dict(entry_offset=584,continuation_offset=663,original_entry=0x4228c8,call_operands=[586,595],cleanup_offset=660,
  mode='Actual coordinator two-call path with seeded EDI index; temporary RET at continuation. Reference phase changes only the two CALL displacements to authenticated generated original bodies; candidate phase restores both measured CALLs. Full coordinator entry/routing/remaining continuation excluded.'))
 return result
leaf.check_linked_call=checked
