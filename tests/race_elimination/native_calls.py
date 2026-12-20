"""Bind full emitter/gateway/RNG/publisher and locked CRT providers."""
import struct
from pathlib import Path
import pefile
from matching_core import Coff
from table_init.contract import digest
from vendor_runtime import game_map
import port_leaf_contract as leaf
def install(boundary,env):
 def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
  assert symbol=='_Race_SpawnEliminationParticles' and caller_symbol=='_Race_UpdateSceneryParticles'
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
  helper_owners={'_Random_GetUnitFloat':'random.obj','_Race_PublishSceneryParticle':'race.obj'}
  helpers={}
  for n,expected_owner in helper_owners.items():
   assert names[n]['owner'].lower()==expected_owner
   provider_raw=(image.parent/expected_owner).read_bytes();provider_body=bind(Coff(provider_raw),n)
   helpers[n]=dict(owner=expected_owner,bytes=len(provider_body),body_sha256=digest(provider_body),object_sha256=digest(provider_raw))
  from build_directplay_imports import archive_records
  from matching_build import toolchain
  import json
  relative='lib/LIBC.LIB';archive=(toolchain(Path.cwd())/relative).read_bytes();lock=json.loads((Path.cwd()/'decomp/toolchain.lock.json').read_bytes())
  assert digest(archive)==lock['files'][relative]
  members=[]
  for offset,member,raw in archive_records(archive):
   if member in (b'/',b'//'):continue
   if not (b'_rand\0' in raw and b'_srand\0' in raw):continue
   obj=Coff(raw)
   syms={s['name'] for s in obj.symbols.values() if s['section']>0}
   if {'_rand','_srand'}<=syms:members.append((offset,member,raw,obj))
  assert len(members)==1;offset,member,raw,obj=members[0]
  homes={};vendor={}
  for n in ('_srand','_rand'):
   entry=names[n]['address'];assert names[n]['owner'].lower()=='libc:rand.obj'
   code,refs=obj.function(n);assert len(code)==(10 if n=='_srand' else 42)
   bound=bytearray(code);actual=pe.get_data(entry-base,len(code))
   for at,target,k in refs:
    assert k==6;d=definition(obj,target);assert d['storage']==3
    section=obj.sections[d['section']-1];addend,=struct.unpack_from('<I',code,at);address,=struct.unpack_from('<I',actual,at)
    assert section['data'][d['value']:d['value']+4]==struct.pack('<I',1)
    if target in homes:assert homes[target]==address-addend
    else:homes[target]=address-addend
    assert pe.get_data(address-addend-base,4)==struct.pack('<I',1)
    struct.pack_into('<I',bound,at,address)
   assert actual==bytes(bound)
   vendor[n]=dict(owner=names[n]['owner'],bytes=len(code),body_sha256=digest(actual),member_offset=offset,member_sha256=digest(raw),relocations=refs)
  assert len(homes)==1;env['RACING_ELIMINATION_RNG_SEED_HOME']=str(next(iter(homes.values())))
  priority=definition(race,'_g_raceParticlePriorities');section=race.sections[priority['section']-1];priority_data=section['data'][priority['value']:priority['value']+48]
  assert priority['storage']==2 and priority_data==struct.pack('<12i',0,5,2,90,20,10,10,90,2,50,90,10)
  assert pe.get_data(names['_g_raceParticlePriorities']['address']-base,48)==priority_data
  caller=Coff(caller_obj);body=bind(caller,caller_symbol);span=boundary(caller_obj);site=names[caller_symbol]['address']+span['executed_call'];call=pe.get_data(site-base,5)
  assert call[0]==0xe8 and site+5+struct.unpack_from('<i',call,1)[0]==names[symbol]['address']
  for label,key in [('SPAN_ENTRY','entry'),('CALL_OPERAND','operand'),('CONTINUATION','continuation'),('CALLER_BYTES','caller_bytes')]:env['RACING_ELIMINATION_'+label]=str(span[key])
  return dict(leaf_rva=names[symbol]['address']-base,caller_rva=names[caller_symbol]['address']-base,call_rva=site-base,call_rvas=[site-base],call_targets={n:v-base for n,v in calls.items()},data_targets={n:v-base for n,v in data.items()},runtime_providers=providers,native_providers=helpers,vendor_rng=vendor,private_seed_homes=homes,priorities=dict(bytes=48,sha256=digest(priority_data)),
   caller_body_bytes=len(body),caller_body_sha256=digest(body),native_boundary=span,
   scope='Complete actual root/gateway/private switch labels and real normalized RNG/publisher/FTOL/pinned CRT rand/srand authenticated. Gateway cases execute one complete native frame;direct cases call the same whole emitter on valid full rejection/replacement pools. Only reference-phase E8 operand changes for gateway cases. Valid racers/empty initial pool excludes private work-word full-pool behavior. No subsequent particle update/render/audio or gameplay claim.')
 leaf.check_linked_call=checked
