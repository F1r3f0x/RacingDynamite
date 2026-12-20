"""Bind complete C leaves and the actual still-hybrid production caller."""
import struct
import pefile
from matching_core import Coff
from port_leaf_contract import bind_body
import port_leaf_contract as leaf
from vendor_runtime import game_map
from windows_tracking import load_target
from port_records import ROOT
from oracle import Oracle,SPECS,BINDINGS,RO
from original_controls import caller_boundaries
from table_init.contract import digest
_check=leaf.check_linked_call
PARENT_RVA,PARENT_SIZE,PARENT_SHA=0x42030,1595,'d9e55e7e9610150e8c1cd6ea40e620d78562c5ace90fc9cef4a1dcb5af92b0bc'
def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
 result=_check(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime)
 assert caller_symbol=='_Race_ApplyVehicleControlSink' and symbol in ['_'+s[0] for s in SPECS.values()]
 names=game_map(map_path.read_text());p=pefile.PE(str(image),fast_load=True);base=p.OPTIONAL_HEADER.ImageBase;_,raw=load_target(ROOT);old=pefile.PE(data=raw);original=old.get_data(PARENT_RVA,PARENT_SIZE);assert digest(original)==PARENT_SHA
 parent=Coff(caller_obj).function(caller_symbol);calls={n:names[n]['address'] for off,n,k in parent[1] if k==20};data={n:names[n]['address'] for off,n,k in parent[1] if k==6};assert all(k in [6,20] for off,n,k in parent[1]);body=bind_body(parent,names[caller_symbol]['address'],calls,data);assert p.get_data(names[caller_symbol]['address']-base,len(body))==body
 boundaries=caller_boundaries(caller_obj);assert len(boundaries)==2
 coff=Coff((image.parent/'race.obj').read_bytes());leaves={}
 for rva,(name,size,sha) in SPECS.items():
  oracle=Oracle(ROOT,rva);code=bind_body(coff.function('_'+name),names['_'+name]['address'],{},{n:names[n]['address'] for n in oracle.bindings});assert p.get_data(names['_'+name]['address']-base,len(code))==code and names['_'+name]['owner'].lower()=='race.obj';leaves[hex(rva)]=dict(bytes=len(code),sha256=digest(code))
 spans={n:(8 if n in RO else 96 if n in ['_g_carSpeedThresholds492418','_g_carSpeedScales492478'] else 48) for n in list(RO)+['_g_carSpeedThresholds492418','_g_carSpeedScales492478','_g_carCameraDivisors4924D8']}
 for n,size in spans.items():
  original_data=old.get_data(BINDINGS[n]-0x400000,size);address=names[n]['address']-base;section=p.get_section_by_rva(address);assert p.get_data(address,size)==original_data and bool(section.Characteristics&0x80000000)==(n not in RO)
 result.update(original_parent_sha256=PARENT_SHA,original_parent_bytes=PARENT_SIZE,caller_body_sha256=digest(body),caller_body_bytes=len(body),compiled_leaf_bodies=leaves,native_caller_boundaries=boundaries,native_caller_scope='Measured actual production hybrid control caller, still unreviewed; complete COFF body/relocations match linked image. Execute only actual one-argument PUSH/CALL/cleanup spans with seeded EBX/EAX. TemporaryRET at each continuation and only reference-phase CALL redirection; candidate phase restores measured C calls. Full original parent is authenticated but not claimed instruction-identical or behaviorally accepted. Earlier entry/routing and continuation excluded.')
 return result
leaf.check_linked_call=checked
