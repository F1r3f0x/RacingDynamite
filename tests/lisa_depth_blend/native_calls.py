"""Verify the tested helper, four real wrappers and real indirect scene caller."""
import struct,json
import pefile
from lisa_left_clamp import native_binding
import port_leaf_contract as leaf
from matching_core import Coff
from port_records import ROOT
from vendor_runtime import game_map
from windows_tracking import load_target
from table_init.contract import BASE,digest
from original_controls import CALLER,SIZE,CALLER_SHA
_check=leaf.check_linked_call
WRAPPERS=('_Lisa_EmitPolygon4CAA0','_Lisa_EmitPolygon4CAC0','_Lisa_EmitPolygon4CAE0','_Lisa_EmitPolygon4CB00')
def check(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
 result=_check(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime)
 names=game_map(map_path.read_text());p=pefile.PE(str(image),fast_load=True);base=p.OPTIONAL_HEADER.ImageBase
 obj=Coff(caller_obj);wrappers={}
 for wrapper in WRAPPERS:
  binding=_check(image,map_path,function,caller_obj,wrapper,symbol,targets,data_targets,runtime)
  code,refs=obj.function(wrapper)
  calls={n:names[n]['address'] for _,n,k in refs if k==20};data={n:names[n]['address'] for _,n,k in refs if k==6}
  assert set(calls)=={symbol} and {k for _,_,k in refs}<={6,20}
  full=leaf.bind_body((code,refs),names[wrapper]['address'],calls,data)
  assert p.get_data(names[wrapper]['address']-base,len(full))==full
  wrappers[wrapper]=dict(binding=binding,body_sha256=digest(full))
 caller='_Lisa_RenderVisibleSubmeshes';code,refs=obj.function(caller)
 calls={n:names[n]['address'] for _,n,k in refs if k==20};data={n:names[n]['address'] for _,n,k in refs if k==6}
 full=leaf.bind_body((code,refs),names[caller]['address'],calls,data)
 assert len(full)==SIZE and p.get_data(names[caller]['address']-base,SIZE)==full
 sites=[off for off,n,k in refs if n=='_g_lisaScenePolygonDispatch' and k==6];assert len(sites)==1
 off=sites[0];assert code[off-6:off]==bytes.fromhex('0fbe28ff14ad')
 table=names['_g_lisaScenePolygonDispatch']['address'];assert struct.unpack_from('<I',full,off)[0]==table
 _,raw=load_target(ROOT);reference=pefile.PE(data=raw)
 assert digest(reference.get_data(CALLER-BASE,SIZE))==CALLER_SHA
 baseline={BASE+r['rva']:'_'+r['symbol'] for r in map(json.loads,(ROOT/'tracking/baseline.jsonl').read_text().splitlines())}
 old=struct.unpack('<24I',reference.get_data(0x9c8e0,96));actual=struct.unpack('<24I',p.get_data(table-base,96))
 assert actual==tuple(names[baseline[v]]['address'] for v in old)
 assert tuple(actual[i] for i in (18,19,22,23))==tuple(names[n]['address'] for n in WRAPPERS)
 assert all(names[n]['owner'].lower()=='lisa3d.obj' for n in (symbol,caller,*WRAPPERS,'_g_lisaScenePolygonDispatch'))
 result.update(wrappers=wrappers,scene_caller_rva=names[caller]['address']-base,
  scene_caller_sha256=digest(full),dispatch_rva=table-base,initialized_dispatch_entries=24,dispatch_slots=[18,19,22,23])
 return result
leaf.check_linked_call=check
