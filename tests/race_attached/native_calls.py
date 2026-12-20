"""Bind complete attached sprite and full native gateway with unchanged real providers."""
import struct
import pefile
from matching_core import Coff
from table_init.contract import digest
from vendor_runtime import game_map
import port_leaf_contract as leaf
def install(boundary,env):
 def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
  assert symbol=='_Race_UpdateAttachedSpriteParticleType11' and caller_symbol=='_Race_UpdateSceneryParticles'
  names=game_map(map_path.read_text());pe=pefile.PE(str(image),fast_load=True);base=pe.OPTIONAL_HEADER.ImageBase
  race=Coff((image.parent/'race.obj').read_bytes());assert race.function(symbol)==function
  def definition(coff,n):
   s,=[s for s in coff.symbols.values() if s['name']==n and s['section']>0];return s
  def bind(coff,n):
   code,refs=coff.function(n);d=definition(coff,n);entry=names[n]['address'];bound=bytearray(code)
   for off,target,k in refs:
    addend,=struct.unpack_from('<i',code,off);assert k in (6,20)
    if k==20:
     assert code[off-1] in (0xe8,0xe9) and target in names;value=names[target]['address']-(entry+off+4)+addend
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
  helper_owners={'_Lisa_SetDynamicObjectMesh':'lisa3d.obj','_Lisa_MoveDynamicObject':'lisa3d.obj','_Lisa_UpdateObjectSpatialGrid':'lisa3d.obj','_Lisa_RemoveObjectFromCell':'lisa_object_visibility.obj','_Log_Printf':'log.obj'}
  helpers={}
  for n,expected_owner in helper_owners.items():
   assert names[n]['owner'].lower()==expected_owner
   provider_raw=(image.parent/expected_owner).read_bytes();provider_body=bind(Coff(provider_raw),n)
   helpers[n]=dict(owner=expected_owner,bytes=len(provider_body),body_sha256=digest(provider_body),object_sha256=digest(provider_raw))
  caller=Coff(caller_obj);body=bind(caller,caller_symbol);span=boundary(caller_obj);site=names[caller_symbol]['address']+span['executed_call'];call=pe.get_data(site-base,5)
  assert call[0]==0xe8 and site+5+struct.unpack_from('<i',call,1)[0]==names[symbol]['address']
  for label,key in [('SPAN_ENTRY','entry'),('CALL_OPERAND','operand'),('CONTINUATION','continuation'),('CALLER_BYTES','caller_bytes')]:env['RACING_ATTACHED_'+label]=str(span[key])
  errors=definition(race,'_g_raceParticleErrors');sec=race.sections[errors['section']-1];error_data=sec['data'][errors['value']:errors['value']+248]
  assert errors['storage']==2 and len(error_data)==248 and pe.get_data(names['_g_raceParticleErrors']['address']-base,248)==error_data
  from original_controls import error_bytes
  assert error_data==error_bytes()
  return dict(leaf_rva=names[symbol]['address']-base,caller_rva=names[caller_symbol]['address']-base,call_rva=site-base,call_rvas=[site-base],call_targets={n:v-base for n,v in calls.items()},data_targets={n:v-base for n,v in data.items()},runtime_providers=providers,native_providers=helpers,
   caller_body_bytes=len(body),caller_body_sha256=digest(body),native_boundary=span,error_data=dict(bytes=248,sha256=digest(error_data),owner=names['_g_raceParticleErrors']['owner']),
   scope='Full actual root and complete gateway including private switch labels authenticated;248-byte original diagnostic data retained. Execute full native gateway entry, real type11 dispatch/cleanup and real renderer providers, through frame expiry. Only reference-phase target CALL displacement patched/restored; no continuation patch. Mode0,other particle types/count-driven systems disabled in fixture; arbitrary malformed/interleaved recovery,raster/audio/device and game fidelity excluded.')
 leaf.check_linked_call=checked
