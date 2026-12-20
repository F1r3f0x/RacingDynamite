"""Bind complete updater/gateway, private switch labels and actual voice/FTOL providers."""
import struct
import pefile
from matching_core import Coff
from table_init.contract import digest
from vendor_runtime import game_map
import port_leaf_contract as leaf
def install(boundary,env):
 def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
  assert symbol=='_Race_UpdateDynamicSourceVolumes' and caller_symbol=='_Race_UpdateSceneryParticles'
  names=game_map(map_path.read_text());pe=pefile.PE(str(image),fast_load=True);base=pe.OPTIONAL_HEADER.ImageBase
  race=Coff((image.parent/'race.obj').read_bytes());assert race.function(symbol)==function
  def definition(coff,n):
   s,=[s for s in coff.symbols.values() if s['name']==n and s['section']>0];return s
  def bind(coff,n):
   code,refs=coff.function(n);d=definition(coff,n);entry=names[n]['address'];bound=bytearray(code)
   for off,target,k in refs:
    addend,=struct.unpack_from('<i',code,off);assert k in (6,20)
    if k==20:
     assert code[off-1]==0xe8 and target in names;value=names[target]['address']-(entry+off+4)+addend
    elif target in names:value=names[target]['address']+addend
    else:
     s=definition(coff,target);assert s['section']==d['section'] and s['storage']==6 and d['value']<=s['value']<d['value']+len(code)
     value=entry+s['value']-d['value']+addend
    struct.pack_into('<I',bound,off,value&0xffffffff)
   assert pe.get_data(entry-base,len(bound))==bytes(bound)
   return bytes(bound)
  root_body=bind(race,symbol);calls={n:names[n]['address'] for n in targets};data={n:names[n]['address'] for _,n,k in function[1] if k==6};assert set(k for _,_,k in function[1])=={6,20}
  providers={}
  for n,(member,code) in runtime.items():
   assert names[n]['owner'].lower()==('LIBC:'+member).lower() and pe.get_data(calls[n]-base,len(code))==code
   providers[n]=dict(owner=names[n]['owner'],rva=calls[n]-base,body_sha256=digest(code))
  caller=Coff(caller_obj);body=bind(caller,caller_symbol);span=boundary(caller_obj);site=names[caller_symbol]['address']+span['entry'];call=pe.get_data(site-base,5)
  assert call[0]==0xe8 and site+5+struct.unpack_from('<i',call,1)[0]==names[symbol]['address']
  for label,key in [('SPAN_ENTRY','entry'),('CALL_OPERAND','operand'),('CONTINUATION','continuation'),('CALLER_BYTES','caller_bytes')]:env['RACING_DOPPLER_'+label]=str(span[key])
  audio=Coff((image.parent/'audio.obj').read_bytes());resolver=bind(audio,'_Audio_ResolveVoiceHandle')
  anchor=definition(race,'_g_raceDopplerNumbers');sec=race.sections[anchor['section']-1];at=names[anchor['name']]['address']-anchor['value']
  assert anchor['storage']==2 and names[anchor['name']]['owner'].lower()=='race.obj' and sec['flags']&0xe00000e0==0x40000040 and not sec['relocations']
  assert sec['data'][anchor['value']:anchor['value']+56]==struct.pack('<dddd8sdd',120.,1500.,1./1500.,1.,bytes(8),.75,65536.)
  assert pe.get_data(at-base,sec['size'])==sec['data'] and not pe.get_section_by_rva(at-base).Characteristics&0x80000000
  return dict(leaf_rva=names[symbol]['address']-base,caller_rva=names[caller_symbol]['address']-base,call_rva=site-base,call_rvas=[site-base],call_targets={n:v-base for n,v in calls.items()},data_targets={n:v-base for n,v in data.items()},runtime_providers=providers,
   caller_body_bytes=len(body),caller_body_sha256=digest(body),native_boundary=span,native_providers={'_Audio_ResolveVoiceHandle':dict(bytes=len(resolver),sha256=digest(resolver))},readonly_section=dict(anchor=anchor['name'],anchor_offset=anchor['value'],bytes=sec['size'],sha256=digest(sec['data'])),
   scope='Full actual root,complete gateway including actual private switch labels,readonly contribution and real resolver/locked FTOL authenticated. Execute actual no-argument gateway CALL with guarded return frame. Reference CALL and temporary continuationRET only patched; parent entry/routing/other children/bank/device/mixing/audibility/native fault recovery excluded.')
 leaf.check_linked_call=checked
