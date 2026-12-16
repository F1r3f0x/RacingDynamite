"""Authenticate full game caller, numeric literal section and actual callees."""
import struct
import pefile
from matching_core import Coff
from vendor_runtime import game_map
from table_init.contract import digest
from original_controls import boundary
import native_controls
import port_leaf_contract as leaf
check=leaf.check_linked_call
def authenticate_body(coff,symbol,pe,names):
    fn=coff.function(symbol);entry=names[symbol]['address'];labels=coff.code_labels(symbol,entry)
    assert all(k in (6,20) for _,_,k in fn[1])
    data={n:names[n]['address'] if n in names else labels[n] for _,n,k in fn[1] if k==6}
    body=leaf.bind_body(fn,entry,{n:names[n]['address'] for _,n,k in fn[1] if k==20},data)
    assert pe.get_data(entry-pe.OPTIONAL_HEADER.ImageBase,len(body))==body
    return dict(bytes=len(body),sha256=digest(body))
def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,crt):
    result=check(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,crt)
    assert caller_symbol=='_Menu_DrawPageFrame' and symbol=='_Menu_DrawCarModel'
    names=game_map(map_path.read_text());pe=pefile.PE(str(image),fast_load=True);base=pe.OPTIONAL_HEADER.ImageBase;coff=Coff(caller_obj);fn=coff.function(caller_symbol);entry=names[caller_symbol]['address']
    anchor,=[s for s in coff.symbols.values() if s['name']=='_g_menuCarCameraCoefficients' and s['section']>0 and s['storage']==2]
    sec=coff.sections[anchor['section']-1];assert sec['flags']&0xe00000e0==0x40000040 and not sec['relocations']
    at=names[anchor['name']]['address']-anchor['value'];assert names[anchor['name']]['owner'].lower()=='menu.obj'
    assert pe.get_data(at-base,sec['size'])==sec['data'] and not pe.get_section_by_rva(at-base).Characteristics&0x80000000
    labels=coff.code_labels(caller_symbol,entry);data={n:names[n]['address'] if n in names else labels[n] for _,n,k in fn[1] if k==6 and (n in names or n in labels)};private={}
    for _,n,k in fn[1]:
        if k!=6 or n in data:continue
        s,=[s for s in coff.symbols.values() if s['name']==n and s['section']>0];assert s['storage']==3 and s['section']==anchor['section'] and 0<=s['value']<sec['size']
        data[n]=at+s['value'];private[n]=dict(offset=s['value'],address=data[n],anchor=anchor['name'])
    body=leaf.bind_body(fn,entry,{n:names[n]['address'] for _,n,k in fn[1] if k==20},data)
    assert pe.get_data(entry-base,len(body))==body
    span=boundary(caller_obj)
    values={"RACING_CAR_SPAN_ENTRY":span['entry'],"RACING_CAR_CALL_OPERAND":span['operand'],"RACING_CAR_CONTINUATION":span['continuation'],"RACING_CAR_CALLER_BYTES":span['caller_bytes']}
    native_controls.RUN_ENV.update({n:str(v) for n,v in values.items()})
    lisa=Coff((image.parent/'lisa3d.obj').read_bytes());providers={n:authenticate_body(lisa,n,pe,names) for n in ['_Lisa_UpdateObjectSpatialGrid','_Lisa_RenderScene']}
    providers['_Menu_ExecuteRasterCommands']=authenticate_body(coff,'_Menu_ExecuteRasterCommands',pe,names)
    assert pe.get_data(names['_g_menuCarCameraCoefficients']['address']-base,24)==struct.pack('<3d',240.,1000.,-460.)
    result.update(caller_body_bytes=len(body),caller_body_sha256=digest(body),caller_private_bindings=private,native_boundary=span,boundary_environment=values,
        readonly_section=dict(anchor=anchor['name'],anchor_offset=anchor['value'],bytes=sec['size'],sha256=digest(sec['data'])),native_providers=providers,
        scope='Full actual menu frame caller/relocations and readonly literal contribution authenticated. Execute measured CALL/24-byte cleanup using guarded six-word argument/return frame. Original reference redirects only that CALL; temporary RET stops continuation. Full original/current parent behavior, earlier argument construction and deeper renderer passes excluded.')
    return result
leaf.check_linked_call=checked
