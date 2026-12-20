"""Authenticate complete keyboard caller and actual sound providers in each image."""
import struct
import pefile
from matching_core import Coff
from vendor_runtime import game_map
from table_init.contract import digest
import port_leaf_contract as leaf
def install(boundary,env):
 check=leaf.check_linked_call
 def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,crt):
  result=check(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,crt)
  assert caller_symbol=='_Input_ApplyKeyboardVehicleControls' and symbol=='_Race_SelectAutomaticGear'
  names=game_map(map_path.read_text());pe=pefile.PE(str(image),fast_load=True);base=pe.OPTIONAL_HEADER.ImageBase
  caller=Coff(caller_obj);fn=caller.function(caller_symbol);entry=names[caller_symbol]['address']
  assert all(k in (6,20) and n in names for _,n,k in fn[1])
  bound=leaf.bind_body(fn,entry,{n:names[n]['address'] for _,n,k in fn[1] if k==20},{n:names[n]['address'] for _,n,k in fn[1] if k==6})
  assert pe.get_data(entry-base,len(bound))==bound
  span=boundary(caller_obj)
  values={'RACING_GEAR_SPAN_ENTRY':span['entry'],'RACING_GEAR_CALL_OPERAND':span['operand'],'RACING_GEAR_CONTINUATION':span['continuation'],'RACING_GEAR_CALLER_BYTES':span['caller_bytes']}
  env.update({n:str(v) for n,v in values.items()})
  race=Coff((image.parent/'race.obj').read_bytes());audio=Coff((image.parent/'audio.obj').read_bytes())
  anchor,=[s for s in race.symbols.values() if s['name']=='_g_raceGearSpeedScale' and s['section']>0 and s['storage']==2]
  sec=race.sections[anchor['section']-1];assert sec['flags']&0xe00000e0==0x40000040 and not sec['relocations']
  at=names[anchor['name']]['address']-anchor['value'];assert names[anchor['name']]['owner'].lower()=='race.obj'
  assert pe.get_data(at-base,sec['size'])==sec['data'] and not pe.get_section_by_rva(at-base).Characteristics&0x80000000
  providers={}
  for coff,n in [(race,'_Race_PlaySpatialSound'),(audio,'_Audio_PlaySoundRequest')]:
   code,refs=coff.function(n);entry=names[n]['address'];bound=bytearray(code);transfers=[];private={}
   for off,target,kind in refs:
    addend,=struct.unpack_from('<i',code,off);assert kind in (6,20)
    if kind==20:
     assert off>0 and bound[off-1] in (0xe8,0xe9) and target in names
     value=names[target]['address']-(entry+off+4)+addend;transfers.append(dict(operand=off,opcode=bound[off-1],target=target))
    else:
     if target in names:address=names[target]['address']
     else:
      s,=[s for s in coff.symbols.values() if s['name']==target and s['section']>0]
      assert coff is race and s['storage']==3 and s['section']==anchor['section'] and 0<=s['value']<sec['size']
      address=at+s['value'];private[target]=dict(offset=s['value'],address=address,anchor=anchor['name'])
     value=address+addend
    struct.pack_into('<I',bound,off,value&0xffffffff)
   assert pe.get_data(entry-base,len(bound))==bytes(bound)
   providers[n]=dict(bytes=len(bound),sha256=digest(bound),transfers=transfers,private_bindings=private)
  result.update(caller_body_bytes=len(fn[0]),caller_body_sha256=digest(pe.get_data(names[caller_symbol]['address']-base,len(fn[0]))),native_boundary=span,boundary_environment=values,native_providers=providers,
   readonly_section=dict(anchor=anchor['name'],anchor_offset=anchor['value'],bytes=sec['size'],sha256=digest(sec['data'])),
   scope='Complete caller and both providers authenticated against actual link. Execute actual keyboard CALL and four-byte cleanup with raw argument/return guard. Actual FTOL, real spatial sound, real disabled-backend Audio_PlaySoundRequest. Only reference CALL redirect and temporary RET at continuation are patched. Parent routing, earlier argument construction, device/bank/audio output and parent acceptance excluded.')
  return result
 leaf.check_linked_call=checked
