"""Bind actual private numbers, complete root/caller and real audio/FTOL providers."""
import struct
import pefile
from matching_core import Coff
from table_init.contract import digest
from vendor_runtime import game_map
from font_scan.contract import locked_conversion
import spatial_sound_storage as storage
import port_leaf_contract as leaf
def install(boundary,env):
 def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
  assert symbol=='_Race_PlaySpatialSound' and caller_symbol=='_Race_SelectAutomaticGear'
  names=game_map(map_path.read_text());pe=pefile.PE(str(image),fast_load=True);base=pe.OPTIONAL_HEADER.ImageBase
  race=Coff((image.parent/'race.obj').read_bytes());root_entry=names[symbol]['address'];root_fn=race.function(symbol);assert root_fn==function
  first=storage.definition(race,storage.FIELDS[0][0]);sec=race.sections[first['section']-1]
  assert sec['flags']&0xe00000e0==0x40000040 and not sec['relocations'] and sec['data'][first['value']:first['value']+32]==storage.render()
  anchor=storage.definition(race,'_g_raceGearSpeedScale');assert anchor['storage']==2 and anchor['section']==first['section']
  ro_base=names[anchor['name']]['address']-anchor['value'];assert names[anchor['name']]['owner'].lower()=='race.obj'
  assert pe.get_data(ro_base-base,sec['size'])==sec['data'] and not pe.get_section_by_rva(ro_base-base).Characteristics&0x80000000
  numeric=[None]*5;private={}
  for name,offset in storage.FIELDS:
   s=storage.definition(race,name);assert s['storage']==3 and s['section']==first['section'] and s['value']==first['value']+offset
   private[name]=ro_base+s['value'];numeric[1+offset//8]=private[name]
  for _,name,kind in root_fn[1]:
   if kind==6 and name not in names and name not in private:
    s=storage.definition(race,name);assert name.startswith('$') and s['storage']==3 and s['section']==first['section'] and sec['data'][s['value']:s['value']+8]==struct.pack('<d',120.)
    assert numeric[0] is None or numeric[0]==ro_base+s['value'];numeric[0]=ro_base+s['value'];private[name]=numeric[0]
  assert all(isinstance(v,int) for v in numeric)
  for i,value in enumerate(numeric):env['RACING_SPATIAL_NUMBER_'+str(i)]=str(value)
  calls={n:names[n]['address'] for n in targets};data={n:names[n]['address'] if n in names else private[n] for _,n,k in root_fn[1] if k==6}
  def bind(fn,entry,calls,data,tail=False):
   code,refs=fn;bound=bytearray(code);assert {(n,k) for _,n,k in refs}=={(n,20) for n in calls}|{(n,6) for n in data}
   for off,n,k in refs:
    addend,=struct.unpack_from('<i',code,off)
    if k==20:
     assert off>0 and (code[off-1]==0xe8 or (tail and n=='_Audio_PlaySoundRequest' and code[off-1]==0xe9))
     value=calls[n]-(entry+off+4)+addend
    else:value=data[n]+addend
    struct.pack_into('<I',bound,off,value&0xffffffff)
   return bytes(bound)
  root_body=bind(root_fn,root_entry,calls,data,True);assert pe.get_data(root_entry-base,len(root_body))==root_body
  providers={}
  for n,(member,code) in runtime.items():
   assert names[n]['owner'].lower()==('LIBC:'+member).lower() and pe.get_data(calls[n]-base,len(code))==code
   providers[n]=dict(owner=names[n]['owner'],rva=calls[n]-base,body_sha256=digest(code))
  caller=Coff(caller_obj);fn=caller.function(caller_symbol);caller_entry=names[caller_symbol]['address']
  body=bind(fn,caller_entry,{n:names[n]['address'] for _,n,k in fn[1] if k==20},{n:names[n]['address'] for _,n,k in fn[1] if k==6})
  assert pe.get_data(caller_entry-base,len(body))==body
  span=boundary(caller_obj);site=caller_entry+span['entry'];call=pe.get_data(site-base,5)
  assert call[0]==0xe8 and site+5+struct.unpack_from('<i',call,1)[0]==root_entry
  for label,key in [('SPAN_ENTRY','entry'),('CALL_OPERAND','operand'),('CONTINUATION','continuation'),('CALLER_BYTES','caller_bytes')]:env['RACING_SPATIAL_'+label]=str(span[key])
  audio=Coff((image.parent/'audio.obj').read_bytes());afn=audio.function('_Audio_PlaySoundRequest');ae=names['_Audio_PlaySoundRequest']['address']
  abody=bind(afn,ae,{n:names[n]['address'] for _,n,k in afn[1] if k==20},{n:names[n]['address'] for _,n,k in afn[1] if k==6});assert pe.get_data(ae-base,len(abody))==abody
  return dict(leaf_rva=root_entry-base,caller_rva=caller_entry-base,call_rva=site-base,call_rvas=[site-base],call_targets={n:v-base for n,v in calls.items()},data_targets={n:v-base for n,v in data.items()},runtime_providers=providers,
   caller_body_bytes=len(body),caller_body_sha256=digest(body),native_boundary=span,native_providers={'_Audio_PlaySoundRequest':dict(bytes=len(abody),sha256=digest(abody))},
   readonly_section=dict(anchor=anchor['name'],anchor_offset=anchor['value'],bytes=sec['size'],sha256=digest(sec['data']),private_bindings=private,numbers=numeric),
   scope='Full actual root/private numeric contribution/caller and real Audio_PlaySoundRequest/locked FTOL authenticated against each linked image. Execute actual gear CALL/36byte cleanup with guarded nine-word frame. Actual private numeric addresses supplied to original reference; no substitute coefficient storage. Only reference CALL and temporary continuationRET patched; earlier argument construction/parent routing/later publication/native fault recovery/device output excluded. Root may use a valid Audio tail transfer; incoming caller remains E8.')
 leaf.check_linked_call=checked
