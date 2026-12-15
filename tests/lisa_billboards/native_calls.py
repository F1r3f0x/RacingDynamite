"""Bind tested billboards, original scene caller and private readonly operands."""
import json,struct
import pefile
from lisa_left_clamp import native_binding
import port_leaf_contract as leaf
from matching_core import Coff
from port_records import ROOT
from vendor_runtime import game_map
from windows_tracking import load_target
from oracle import SPECS,CONSTANTS,BASE,CALLER,CALLER_SIZE,CALLER_SHA
from table_init.contract import digest
_check=leaf.check_linked_call

def indirect(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
 matching=[(r,s) for r,s in SPECS.items() if '_'+s[0]==symbol]
 if not matching:return _check(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime)
 assert len(matching)==1 and caller_symbol=='_Lisa_RenderVisibleSubmeshes'
 assert set(targets)==set(runtime)=={'__ftol'}
 rva,spec=matching[0];names=game_map(map_path.read_text());p=pefile.PE(str(image),fast_load=True);base=p.OPTIONAL_HEADER.ImageBase
 address=names[symbol]['address'];caller_address=names[caller_symbol]['address'];table=names['_g_lisaScenePolygonDispatch']['address']
 assert all(names[n]['owner'].lower()=='lisa3d.obj' for n in (symbol,caller_symbol,'_g_lisaScenePolygonDispatch'))
 obj=Coff(caller_obj);assert obj.function(symbol)==function
 resolved={};readonly={};code,refs=function
 for n in data_targets:
  if n not in CONSTANTS:
   resolved[n]=names[n]['address'];continue
  old,expected=CONSTANTS[n]
  positions=[off for off,name,kind in refs if name==n and kind==6];assert positions
  addresses={(struct.unpack('<I',p.get_data(address-base+off,4))[0]-struct.unpack_from('<I',code,off)[0])&0xffffffff for off in positions}
  assert len(addresses)==1
  location=addresses.pop();resolved[n]=location
  if n in names:assert names[n]['address']==location and names[n]['owner'].lower()=='lisa3d.obj'
  section=p.get_section_by_rva(location-base);assert section is not None
  assert section.Characteristics&0x40000000 and not section.Characteristics&0xa0000000
  assert p.get_data(location-base,len(expected))==expected
  values=[s for s in obj.symbols.values() if s['name']==n and s['section']>0];assert len(values)==1
  s=values[0];section=obj.sections[s['section']-1]
  assert section['data'][s['value']:s['value']+len(expected)]==expected and not section['flags']&0xa0000000
  readonly[n]=dict(rva=location-base,bytes=expected.hex(),original_va=old,refs=len(positions))
 calls={n:names[n]['address'] for n in targets}
 full=leaf.bind_body(function,address,calls,resolved);assert p.get_data(address-base,len(full))==full
 providers={}
 for n,(member,body) in runtime.items():
  assert names[n]['owner'].lower()==('libc:'+member).lower()
  assert p.get_data(calls[n]-base,len(body))==body
  providers[n]=dict(owner=names[n]['owner'],rva=calls[n]-base,body_sha256=digest(body))
 _,raw=load_target(ROOT);original=pefile.PE(data=raw)
 assert digest(original.get_data(CALLER-BASE,CALLER_SIZE))==CALLER_SHA
 caller=obj.function(caller_symbol)
 callmap={n:names[n]['address'] for _,n,k in caller[1] if k==20}
 datamap={n:names[n]['address'] for _,n,k in caller[1] if k==6}
 assert {k for _,_,k in caller[1]}<={6,20}
 full_caller=leaf.bind_body(caller,caller_address,callmap,datamap)
 assert len(full_caller)==CALLER_SIZE and p.get_data(caller_address-base,CALLER_SIZE)==full_caller
 records=list(map(json.loads,(ROOT/'tracking/baseline.jsonl').read_text().splitlines()))
 oldnames={'_'+r['symbol']:BASE+r['rva'] for r in records}
 mapping=json.loads((ROOT/'decomp/matching.json').read_bytes())['global_symbols']
 old_caller=leaf.bind_body(caller,CALLER,{n:oldnames[n] for n in callmap},{n:mapping[n]['va'] for n in datamap})
 assert digest(old_caller)==CALLER_SHA
 positions=[off for off,n,k in caller[1] if n=='_g_lisaScenePolygonDispatch' and k==6];assert len(positions)==1
 off=positions[0];assert caller[0][off-6:off]==bytes.fromhex('0fbe28ff14ad') and struct.unpack_from('<I',full_caller,off)[0]==table
 old_entries=struct.unpack('<24I',original.get_data(0x9c8e0,96));actual=struct.unpack('<24I',p.get_data(table-base,96))
 baseline={BASE+r['rva']:'_'+r['symbol'] for r in records}
 assert actual==tuple(names[baseline[v]]['address'] for v in old_entries)
 assert old_entries[spec[2]]==BASE+rva and actual[spec[2]]==address
 return dict(leaf_rva=address-base,caller_rva=caller_address-base,
  call_rva=caller_address+off-3-base,call_rvas=[caller_address+off-3-base],
  call_kind='signed-opcode-indirect-dispatch',dispatch_rva=table-base,dispatch_slot=spec[2],
  initialized_dispatch_entries=24,caller_body_sha256=digest(full_caller),original_caller_sha256=digest(old_caller),
  call_targets={n:a-base for n,a in calls.items()},data_targets={n:a-base for n,a in resolved.items()},
  readonly_operands=readonly,runtime_providers=providers)
leaf.check_linked_call=indirect
