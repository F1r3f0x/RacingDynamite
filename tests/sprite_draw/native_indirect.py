"""Bind the real dispatch slot/call and initializer, plus a direct ABI probe."""
import struct
import pefile
from matching_core import Coff
from vendor_runtime import game_map
import port_leaf_contract as leaf
from table_init.contract import words

_original_check=leaf.check_linked_call

def check_indirect(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
    driver=(image.parent.parent/'driver.obj').read_bytes()
    result=_original_check(image,map_path,function,driver,'_SpriteDrawDirectProbe',symbol,targets,data_targets,runtime)
    pe=pefile.PE(str(image),fast_load=True)
    base=pe.OPTIONAL_HEADER.ImageBase
    symbols=game_map(map_path.read_text())
    obj=Coff(caller_obj)
    def bound(name):
        body=obj.function(name)
        calls={n:symbols[n]['address'] for _,n,k in body[1] if k==20}
        data={n:symbols[n]['address'] for _,n,k in body[1] if k==6}
        address=symbols[name]['address']
        code=leaf.bind_body(body,address,calls,data)
        if pe.get_data(address-base,len(code))!=code:
            raise ValueError('Changed production dispatch or installer body')
        return body,address-base
    (code,refs),dispatch=bound('_Gfx_DrawDispatch')
    slots=[offset for offset,name,kind in refs if (name,kind)==('_g_spriteDraw',6)]
    if len(slots)!=1 or code[slots[0]-2:slots[0]]!=b'\xff\x15':
        raise ValueError('Expected the real call through the installed sprite slot')
    slot=symbols['_g_spriteDraw']['address']-base
    if pe.get_data(dispatch+slots[0],4)!=words(base+slot):
        raise ValueError('Dispatch call does not read its installed slot')
    (_,refs),installer=bound('_Gfx_InstallSpriteDispatch')
    stores=[offset for offset,name,kind in refs if (name,kind)==(symbol,6)]
    if len(stores)!=1 or pe.get_data(installer+stores[0],4)!=words(base+result['leaf_rva']):
        raise ValueError('Installer does not publish the tested draw function')
    result.update(dispatch_rva=dispatch,dispatch_slot_rva=slot,indirect_call_rva=dispatch+slots[0]-2,
                  installer_rva=installer,installed_target_rva=installer+stores[0])
    return result

leaf.check_linked_call=check_indirect
