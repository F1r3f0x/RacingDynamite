"""Retain production alias binding and bind all three actual parent call sites."""
from lisa_left_clamp import native_binding
import port_leaf_contract as leaf
_check=leaf.check_linked_call

def all_callers(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
    result=_check(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime)
    if symbol=='_Lisa_BuildRasterPackets':
        result['additional_callers']={name:_check(image,map_path,function,caller_obj,name,symbol,targets,data_targets,runtime)
          for name in ('_Lisa_DrawRasterCompositedTriangle','_Lisa_DrawRasterWrappedUvTriangle')}
    elif symbol in ('_Lisa_InitRasterEdgeSteps','_Lisa_EmitRasterPackets'):
        name='_Lisa_BuildClippedRasterPackets'
        result['additional_callers']={name:_check(image,map_path,function,caller_obj,name,symbol,targets,data_targets,runtime)}
    return result
leaf.check_linked_call=all_callers
