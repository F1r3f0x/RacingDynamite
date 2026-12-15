"""Authenticate the actual dispatcher, C leaf and complete math/CRT providers."""
import pefile
from game_state_numeric import compiled_storage
import port_leaf_contract as leaf
from matching_core import Coff
from port_leaf_contract import bind_body
from vendor_runtime import game_map
from windows_tracking import load_target
from port_records import ROOT
from table_init.contract import digest
from original_controls import caller_boundary,PARENT_RVA,PARENT_SIZE,PARENT_SHA,SCALAR_RVA,SCALAR_SIZE,SCALAR_SHA
from oracle import BINDINGS,CALLS
_check=leaf.check_linked_call
def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
    result=_check(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime)
    assert caller_symbol=='_Game_StateDispatcher' and symbol=='_Race_UpdateWrongWayWarning'
    names=game_map(map_path.read_text());p=pefile.PE(str(image),fast_load=True);base=p.OPTIONAL_HEADER.ImageBase
    target,raw=load_target(ROOT);assert digest(raw)==target['sha256'].lower();original=pefile.PE(data=raw)
    assert digest(original.get_data(PARENT_RVA,PARENT_SIZE))==PARENT_SHA
    caller_coff=Coff(caller_obj);parent=caller_coff.function(caller_symbol)
    assert all(k in (6,20) for _,_,k in parent[1])
    data={n:names[n]['address'] for _,n,k in parent[1] if k==6 and n in names}
    private={}
    first,section=compiled_storage(caller_coff)
    anchor=names['_g_stateDispatcherNumeric'];assert anchor['owner'].lower()=='game_state.obj'
    section_base=anchor['address']-first['value']
    assert p.get_data(section_base-base,section['size'])==section['data'] and not p.get_section_by_rva(section_base-base).Characteristics&0x80000000
    for _,n,k in parent[1]:
        if k!=6 or n in data:continue
        symbol,=[v for v in caller_coff.symbols.values() if v['name']==n and v['section']>0]
        assert symbol['storage']==3 and symbol['section']==first['section'] and 0<=symbol['value']<section['size']
        data[n]=section_base+symbol['value']
        private[n]=dict(address=data[n],section=symbol['section'],offset=symbol['value'],anchor='_g_stateDispatcherNumeric',complete_readonly_section_bytes=section['size'],section_sha256=digest(section['data']))
    body=bind_body(parent,names[caller_symbol]['address'],{n:names[n]['address'] for _,n,k in parent[1] if k==20},data)
    assert p.get_data(names[caller_symbol]['address']-base,len(body))==body
    boundary=caller_boundary(caller_obj)
    scalar=Coff((image.parent/'scalar_math.obj').read_bytes()).function('_Math_WrapRange')
    old=original.get_data(SCALAR_RVA,SCALAR_SIZE);assert digest(old)==SCALAR_SHA
    assert bind_body(scalar,0x400000+SCALAR_RVA,{}, {'_g_mathWrapBoundary':0x47ada8})==old
    native=bind_body(scalar,names['_Math_WrapRange']['address'],{}, {'_g_mathWrapBoundary':names['_g_mathWrapBoundary']['address']})
    assert p.get_data(names['_Math_WrapRange']['address']-base,len(native))==native
    assert names['_Math_WrapRange']['owner'].lower()=='scalar_math.obj'
    spans={}
    for name,address,size in [('_g_raceWrongWayAngles',BINDINGS['_g_raceWrongWayAngles'],32),('_g_mathWrapBoundary',0x47ada8,8)]:
        at=names[name]['address']-base;data=original.get_data(address-0x400000,size)
        assert p.get_data(at,size)==data and not p.get_section_by_rva(at).Characteristics&0x80000000
        spans[name]=dict(bytes=size,sha256=digest(data),readonly=True)
    result.update(original_parent_sha256=PARENT_SHA,original_parent_bytes=PARENT_SIZE,caller_body_sha256=digest(body),caller_body_bytes=len(body),
        native_caller_boundary=boundary,caller_private_bindings=private,scalar_provider=dict(original_sha256=SCALAR_SHA,native_sha256=digest(native),bytes=SCALAR_SIZE,original_relocation_equal=True),numeric_spans=spans,
        native_caller_scope='Full actual C dispatcher COFF/relocations authenticated in the image; dispatcher remains unreviewed. Execute only measured stack-word loads, active-index load, argument pushes, direct CALL and12-byte cleanup. Private guard frame adapts to measured stack offsets/register allocation. Temporary continuation RET, only reference-phase CALL redirection; earlier routing/other calls/continuation excluded.')
    return result
leaf.check_linked_call=checked
