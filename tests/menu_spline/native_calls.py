"""Authenticate complete actual caller bodies and the executed interior spans."""
import pefile
from matching_core import Coff
from port_leaf_contract import bind_body
import port_leaf_contract as leaf
from vendor_runtime import game_map
from table_init.contract import digest
from original_controls import boundary
check=leaf.check_linked_call
def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
    result=check(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime)
    names=game_map(map_path.read_text());pe=pefile.PE(str(image),fast_load=True);base=pe.OPTIONAL_HEADER.ImageBase
    coff=Coff(caller_obj);parent=coff.function(caller_symbol);entry=names[caller_symbol]['address'];labels=coff.code_labels(caller_symbol,entry)
    assert all(k in (6,20) for _,_,k in parent[1])
    data={n:(names[n]['address'] if n in names else labels[n]) for _,n,k in parent[1] if k==6}
    body=leaf.bind_body(parent,entry,{n:names[n]['address'] for _,n,k in parent[1] if k==20},data)
    assert pe.get_data(entry-base,len(body))==body
    rva=0x15ee0 if symbol=='_Menu_ComputeTrackCentroid' else 0x160b0
    span=boundary(caller_obj,rva)
    result.update(caller_body_bytes=len(body),caller_body_sha256=digest(body),native_boundary=span,
        scope='Full actual caller COFF body, complete extent/data table/relocations authenticated. Execute measured bare centroid CALL or AI positive-step argument pushes/CALL/cleanup with documented EBX+4/EBP+2 effects. Temporary continuation RET and reference-only CALL redirection; full routing/other calls/continuation excluded.')
    return result
leaf.check_linked_call=checked
