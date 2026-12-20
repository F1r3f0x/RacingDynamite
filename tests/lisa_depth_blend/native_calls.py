"""Verify the tested helper, four real wrappers and real indirect scene caller."""
import pefile
from lisa_left_clamp import native_binding
import port_leaf_contract as leaf
from lisa_visible_submeshes.dispatch import check as check_dispatch
from matching_core import Coff
from port_records import ROOT
from vendor_runtime import game_map
from windows_tracking import load_target
from table_init.contract import digest
_check=leaf.check_linked_call
WRAPPERS=('_Lisa_EmitTransparentDepthBlendTriangle','_Lisa_EmitShadedDepthBlendTriangle','_Lisa_EmitBiasedTransparentDepthBlendTriangle','_Lisa_EmitBiasedShadedDepthBlendTriangle')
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
 _,raw=load_target(ROOT);reference=pefile.PE(data=raw)
 dispatch=check_dispatch(ROOT,reference,p,names,caller_obj)
 slots=(18,19,22,23)
 assert tuple(dispatch['linked_slots'][i] for i in slots)==tuple(names[n]['address'] for n in WRAPPERS)
 assert all(names[n]['owner'].lower()=='lisa3d.obj' for n in (symbol,*WRAPPERS))
 result.update(wrappers=wrappers,scene_caller_rva=dispatch['caller_rva'],
  scene_caller_sha256=dispatch['caller_body_sha256'],dispatch_rva=dispatch['dispatch_rva'],
  initialized_dispatch_entries=dispatch['initialized_dispatch_entries'],dispatch_slots=list(slots))
 return result
leaf.check_linked_call=check
