"""Complete emitter oracle: real original normalized RNG/FTOL, controlled CRT/publisher boundaries."""
import json,math,struct
from itertools import product
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UC_PROT_ALL,UC_PROT_READ
from unicorn.x86_const import *
from matching_core import Coff
from memory_digest import memory_digest
from port_oracle_vm import CachedOracleVM
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,words
from font_scan.contract import locked_conversion
from windows_tracking import load_target
from build_directplay_imports import archive_records
from matching_build import toolchain
RVA,SIZE,SHA=0x44890,898,'bdc98c468a305c5cd7f319e8fcbc9bdf83ef0332d6cb32c1c7efc1c95f37dff7'
RAM,END=0x770000,0x7c0000
RACERS,ALTERNATE,SEED=0x782000,0x792000,0x7b0000
SCRATCH,ROOT,NUMBERS=0x639330,0x5daffc,0x47abe8
RAND=0x4694e0
CALLS={'_Random_GetUnitFloat':0x446180,'__ftol':0x46950c,'_Race_PublishSceneryParticle':0x434380}
PUBLIC={'_g_pGameRacerStates':ROOT,'_g_raceParticleScratch':SCRATCH,'_g_raceRandomParticleFrames':0x4982a8,'_g_raceEffectFrames498118':0x498118}
for i,name in enumerate(['Fixed','Velocity','FrameJitter','SpinRange','SpinBias','AngleScale','Chance','ExtraSpinRange','ExtraSpinBias']):PUBLIC['_g_raceElimination'+name]=NUMBERS+8*i
def db(v):return struct.unpack('<Q',struct.pack('<d',v))[0]
def locked_crt_rng(root,image):
 relative='lib/LIBC.LIB';archive=(toolchain(root)/relative).read_bytes();lock=json.loads((root/'decomp/toolchain.lock.json').read_bytes())
 assert digest(archive)==lock['files'][relative]
 members=[]
 for offset,name,raw in archive_records(archive):
  if name in (b'/',b'//'):continue
  if not (b'_rand\0' in raw and b'_srand\0' in raw):continue
  obj=Coff(raw);symbols={v['name'] for v in obj.symbols.values() if v['section']>0}
  if {'_rand','_srand'}<=symbols:members.append((offset,raw,obj))
 assert len(members)==1;offset,raw,obj=members[0];homes={};providers={}
 for name,rva,size in [('_srand',0x694d0,10),('_rand',0x694e0,42)]:
  code,refs=obj.function(name);actual=image[rva:rva+size];assert len(code)==size and refs
  bound=bytearray(code)
  for at,target,kind in refs:
   assert kind==6;d,=[d for d in obj.symbols.values() if d['name']==target and d['section']>0]
   assert d['storage']==3;section=obj.sections[d['section']-1];assert section['data'][d['value']:d['value']+4]==struct.pack('<I',1)
   addend,=struct.unpack_from('<I',code,at);address,=struct.unpack_from('<I',actual,at)
   if target in homes:assert homes[target]==address-addend
   else:homes[target]=address-addend
   assert image[address-addend-BASE:address-addend-BASE+4]==struct.pack('<I',1)
   struct.pack_into('<I',bound,at,address)
  assert bytes(bound)==actual
  providers[name]=dict(rva=rva,bytes=size,sha256=digest(actual),relocations=refs)
 assert len(homes)==1
 return dict(library_sha256=digest(archive),member_offset=offset,member_sha256=digest(raw),private_seed_homes=homes,providers=providers)
class Oracle:
 def __init__(self,root):
  self.root=root;self.target,raw=load_target(root);assert digest(raw)==self.target['sha256'].lower()=='7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
  pe=pefile.PE(data=raw);self.image=pe.get_memory_mapped_image();self.size=pe.OPTIONAL_HEADER.SizeOfImage
  assert digest(pe.get_data(RVA,SIZE))==SHA
  assert digest(pe.get_data(0x46180,76))=='c9d0177e83f8ba3b70155b6074d61227eb8417834e0bebc57e3c415a2c86c7cd'
  assert self.image[NUMBERS-BASE:NUMBERS-BASE+72]==struct.pack('<9d',1024.,512.,10.,30.,15.,572.957795130822,2.,50.,25.)
  assert self.image[0x7ad50:0x7ad5c]==struct.pack('<df',1./16384.,0.)
  assert self.image[0x986e0:0x98710]==struct.pack('<12i',0,5,2,90,20,10,10,90,2,50,90,10)
  self.runtime=locked_conversion(root,self.image)
  self.rng_provider=locked_crt_rng(root,self.image)
  self._vms={}
  ram_buf=bytearray(b'\xa5'*(END-RAM))
  for base in (RACERS,ALTERNATE):
   for j in range(3):
    for _,offset,value in [('x',0,100.5),('y',8,-7.25),('z',16,200.75),('vx',0x18,1.2345678901234567),('vz',0x28,-.8765432109876543),('yaw',0x108,.3),('pitch',0xf8,-.4),('roll',0x110,.5)]:
     raw=db(value) if base==RACERS and j==0 else db(value+(j+1)*(3. if base==RACERS else 33.))
     struct.pack_into('<Q',ram_buf,(base-RAM)+18508*j+offset,raw)
    struct.pack_into('<I',ram_buf,(base-RAM)+18508*j+0x5b8,3 if base==RACERS else 123)
  struct.pack_into('<I',ram_buf,SEED-RAM,1)
  self._ram_init=bytes(ram_buf)
  img_buf=bytearray(self.image)
  struct.pack_into('<I',img_buf,ROOT-BASE,RACERS)
  img_buf[SCRATCH-BASE:SCRATCH-BASE+100]=b'\x6b'*100
  self._img_init=bytes(img_buf)
  self._r0_offs=[('x',0),('y',8),('z',16),('vx',0x18),('vz',0x28),('yaw',0x108),('pitch',0xf8),('roll',0x110)]
 def _get_vm(self,body):
  vm=self._vms.get(body)
  if vm is None:
   regions=[(BASE,self._img_init,UC_PROT_ALL),(RAM,self._ram_init,UC_PROT_ALL),(STACK&~4095,b'\x5a'*4096,UC_PROT_ALL)]
   if body is not None:regions.append((CANDIDATE,body.ljust(4096,b'\x00'),UC_PROT_ALL))
   vm=CachedOracleVM(regions,readonly_pages=(NUMBERS&~4095,),
                     read_hook_ranges=((BASE,BASE+self.size-1),(RAM,END-1)),
                     code_hook_addrs=(*CALLS.values(),RAND),
                     digest_filter=lambda low,_:BASE<=low<BASE+self.size or RAM<=low<END)
   if len(self._vms)<4:self._vms[body]=vm
  return vm
 def linked_body(self,raw):
  coff=Coff(raw);code,refs=coff.function('_Race_SpawnEliminationParticles');bound=bytearray(code)
  assert {(n,k) for _,n,k in refs}=={(n,20) for n in CALLS}|{(n,6) for n in PUBLIC}
  for n,a in PUBLIC.items():
   if not n.startswith('_g_raceElimination'):continue
   d,=[d for d in coff.symbols.values() if d['name']==n and d['section']>0];sec=coff.sections[d['section']-1]
   assert d['storage']==2 and sec['flags']&0xe00000e0==0x40000040 and sec['data'][d['value']:d['value']+8]==self.image[a-BASE:a-BASE+8]
  for off,n,k in refs:
   addend,=struct.unpack_from('<i',code,off)
   if k==20:
    assert off>0 and code[off-1]==0xe8;value=CALLS[n]-(CANDIDATE+off+4)+addend
   else:value=PUBLIC[n]+addend
   struct.pack_into('<I',bound,off,value&0xffffffff)
  return bytes(bound)
 def fp(self,e,c):return [e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x383f,e.reg_read(UC_X86_REG_FPTAG),[e.reg_read(UC_X86_REG_FP7-i) for i in range(c.get('depth',0))]]
 def capture(self,body,c):
  if c.get('mode'):return self._capture_fresh(body,c)
  vm=self._get_vm(body);vm.reset();e=vm.uc
  vm.write(STACK,words(STOP,c.get('index',0)));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0));before=self.fp(e,c)
  for name,offset in self._r0_offs:
   if name in c:vm.write(RACERS+offset,struct.pack('<Q',c[name]))
  if 'frame' in c:
   for j in range(3):vm.write(RACERS+18508*j+0x5b8,words(c['frame']))
  if 'root' in c:vm.write(ROOT,words(c['root']))
  if 'seed' in c:vm.write(SEED,words(c['seed']))
  trace=[];faults=[];conversions=[];random_calls=0;published=0;unit_calls=0
  def access(uc,kind,a,size,value,op):
   if not (BASE<=a<BASE+self.size or RAM<=a<END):return
   if op=='r':
    try:value=int.from_bytes(uc.mem_read(a,size),'little')
    except UcError:return
   trace.append((op,a,size,value&((1<<(8*size))-1)))
  def ret(uc,value):
   sp=uc.reg_read(UC_X86_REG_ESP);uc.reg_write(UC_X86_REG_EAX,value&0xffffffff);uc.reg_write(UC_X86_REG_ECX,0xdead1234);uc.reg_write(UC_X86_REG_EDX,0xbeef5678);uc.reg_write(UC_X86_REG_EFLAGS,0xad7)
   uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,int.from_bytes(uc.mem_read(sp,4),'little'))
  def code(uc,a,size,user):
   nonlocal random_calls,published,unit_calls
   if a==CALLS['__ftol']:
    top=(uc.reg_read(UC_X86_REG_FPSW)>>11)&7;v=dict(value=uc.reg_read(UC_X86_REG_FP0+top),cw=uc.reg_read(UC_X86_REG_FPCW),flags=uc.reg_read(UC_X86_REG_FPSW)&0x3f);conversions.append(v);trace.append(('convert',v['value'],v['cw'],v['flags']))
    return
   if a==CALLS['_Random_GetUnitFloat']:
    unit_calls+=1;trace.append(('unit',unit_calls,uc.reg_read(UC_X86_REG_FPCW),uc.reg_read(UC_X86_REG_FPSW)&0x3f))
    return
   if a==RAND:
    old=int.from_bytes(uc.mem_read(SEED,4),'little');new=(214013*old+2531011)&0xffffffff;vm.write(SEED,words(new));value=(new>>16)&0x7fff
    values=c.get('rng',[])
    if random_calls<len(values):value=values[random_calls]
    random_calls+=1;trace.append(('crt-random',random_calls,old,new,value&0xffffffff));ret(uc,value);return
   if a!=CALLS['_Race_PublishSceneryParticle']:return
   sp=uc.reg_read(UC_X86_REG_ESP);argument=int.from_bytes(uc.mem_read(sp+4,4),'little');assert argument==SCRATCH
   published+=1;trace.append(('publish',published,argument,bytes(uc.mem_read(argument,100)).hex(),uc.reg_read(UC_X86_REG_FPCW),uc.reg_read(UC_X86_REG_FPSW)&0x3f))
   ret(uc,c.get('publish_result',published-1))
  def invalid(uc,kind,a,size,value,user):faults.append((kind,a,size));return False
  vm.on_mem=access;vm.on_code=code;vm.on_invalid=invalid
  try:
   try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=100000)
   except UcError:
    if not faults:raise
  finally:
   vm.on_mem=vm.on_code=vm.on_invalid=None
  returned=not faults and e.reg_read(UC_X86_REG_EIP)==STOP;assert returned or faults
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,4)==words(STOP) and e.mem_read(STACK+8,32)==b'\x5a'*32
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   fp=self.fp(e,c);assert fp[0]==before[0] and not((fp[1]^before[1])&0x3800) and fp[2:]==before[2:]
  else:fp=[e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x3f]
  return dict(final=dict(outcome='returned' if returned else 'fault',faults=faults,memory=vm.memory_tuples(),fp=fp,published=published,random_calls=random_calls),accesses=trace,conversions=conversions)
 def _capture_fresh(self,body,c):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image);e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM))
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK&~4095,b'\x5a'*4096);e.mem_write(STACK,words(STOP,c.get('index',0)));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0));before=self.fp(e,c)
  if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  for base in (RACERS,ALTERNATE):
   for j in range(3):
    for name,offset,value in [('x',0,100.5),('y',8,-7.25),('z',16,200.75),('vx',0x18,1.2345678901234567),('vz',0x28,-.8765432109876543),('yaw',0x108,.3),('pitch',0xf8,-.4),('roll',0x110,.5)]:
     raw=c.get(name,db(value)) if base==RACERS and j==0 else db(value+(j+1)*(3. if base==RACERS else 33.))
     e.mem_write(base+18508*j+offset,struct.pack('<Q',raw))
    e.mem_write(base+18508*j+0x5b8,words(c.get('frame',3) if base==RACERS else 123))
  e.mem_write(ROOT,words(c.get('root',RACERS)));e.mem_write(SCRATCH,b'\x6b'*100);e.mem_write(SEED,words(c.get('seed',1)))
  e.mem_protect(NUMBERS&~4095,4096,UC_PROT_READ)
  mode=c.get('mode','')
  if mode=='readonly-scratch':e.mem_protect(SCRATCH&~4095,4096,UC_PROT_READ)
  trace=[];faults=[];conversions=[];pending=[];fired=set();random_calls=0;published=0;unit_calls=0
  def inject(name,a,data):
   if name not in fired:fired.add(name);pending.append((name,a,data))
  def access(uc,kind,a,size,value,op):
   if not (BASE<=a<BASE+self.size or RAM<=a<END):return
   if op=='r':
    try:value=int.from_bytes(uc.mem_read(a,size),'little')
    except UcError:return
   trace.append((op,a,size,value&((1<<(8*size))-1)))
   if op=='w' and a==SCRATCH+0x44 and mode=='root-after-spin':inject(mode,ROOT,words(ALTERNATE))
  def ret(uc,value):
   sp=uc.reg_read(UC_X86_REG_ESP);uc.reg_write(UC_X86_REG_EAX,value&0xffffffff);uc.reg_write(UC_X86_REG_ECX,0xdead1234);uc.reg_write(UC_X86_REG_EDX,0xbeef5678);uc.reg_write(UC_X86_REG_EFLAGS,0xad7)
   uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,int.from_bytes(uc.mem_read(sp,4),'little'))
  def code(uc,a,size,user):
   nonlocal random_calls,published,unit_calls
   while pending:
    name,address,data=pending.pop(0);uc.mem_write(address,data);trace.append(('inject',name,address,data.hex()))
   if a==CALLS['__ftol']:
    top=(uc.reg_read(UC_X86_REG_FPSW)>>11)&7;v=dict(value=uc.reg_read(UC_X86_REG_FP0+top),cw=uc.reg_read(UC_X86_REG_FPCW),flags=uc.reg_read(UC_X86_REG_FPSW)&0x3f);conversions.append(v);trace.append(('convert',v['value'],v['cw'],v['flags']))
    if len(conversions)==1 and mode=='root-after-first-conversion':inject(mode,ROOT,words(ALTERNATE))
    return
   if a==CALLS['_Random_GetUnitFloat']:
    unit_calls+=1;trace.append(('unit',unit_calls,uc.reg_read(UC_X86_REG_FPCW),uc.reg_read(UC_X86_REG_FPSW)&0x3f))
    if unit_calls==1 and mode=='root-at-first-random':inject(mode,ROOT,words(ALTERNATE))
    return
   if a==RAND:
    old=int.from_bytes(uc.mem_read(SEED,4),'little');new=(214013*old+2531011)&0xffffffff;uc.mem_write(SEED,words(new));value=(new>>16)&0x7fff
    values=c.get('rng',[])
    if random_calls<len(values):value=values[random_calls]
    random_calls+=1;trace.append(('crt-random',random_calls,old,new,value&0xffffffff));ret(uc,value);return
   if a!=CALLS['_Race_PublishSceneryParticle']:return
   sp=uc.reg_read(UC_X86_REG_ESP);argument=int.from_bytes(uc.mem_read(sp+4,4),'little');assert argument==SCRATCH
   published+=1;trace.append(('publish',published,argument,bytes(uc.mem_read(argument,100)).hex(),uc.reg_read(UC_X86_REG_FPCW),uc.reg_read(UC_X86_REG_FPSW)&0x3f))
   if published==1 and mode=='root-after-publish':uc.mem_write(ROOT,words(ALTERNATE));trace.append(('child-write','root',ALTERNATE))
   if mode=='tail-after-publish':uc.mem_write(SCRATCH+92,words(0x11223344^published,0x55667788^published));trace.append(('child-write','tail',published))
   if published==1 and mode=='positions-after-publish':uc.mem_write(RACERS,struct.pack('<ddd',321.5,-654.25,987.75));trace.append(('child-write','positions',1))
   ret(uc,c.get('publish_result',published-1))
  def invalid(uc,kind,a,size,value,user):faults.append((kind,a,size));return False
  e.hook_add(UC_HOOK_MEM_READ,access,'r');e.hook_add(UC_HOOK_MEM_WRITE,access,'w');e.hook_add(UC_HOOK_CODE,code);e.hook_add(UC_HOOK_MEM_INVALID,invalid)
  try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=100000)
  except UcError:
   if not faults:raise
  returned=not faults and e.reg_read(UC_X86_REG_EIP)==STOP;assert returned or faults
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,4)==words(STOP) and e.mem_read(STACK+8,32)==b'\x5a'*32
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   fp=self.fp(e,c);assert fp[0]==before[0] and not((fp[1]^before[1])&0x3800) and fp[2:]==before[2:]
  else:fp=[e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x3f]
  memory=[]
  for low,high,perms in e.mem_regions():
   if BASE<=low<BASE+self.size or RAM<=low<END:memory.append((low,high,perms,memory_digest(e, low, high-low+1)))
  return dict(final=dict(outcome='returned' if returned else 'fault',faults=faults,memory=memory,fp=fp,published=published,random_calls=random_calls),accesses=trace,conversions=conversions)
 def scenarios(self):
  out=[{}]+[dict(seed=v) for v in [0,2,17,12345,0x7fffffff,0x80000000,0xffffffff]]
  out += [dict(rng=[0]*8+[v]+[0]*4) for v in [-0x80000000,-1,0,1,8191,8192,16383,16384,32767,0x7fffffff]]
  out += [dict(index=v) for v in [-0x80000000,-1,1,2,3,0x40000000,0x7fffffff]]
  values=[db(v) for v in [0.,-0.,.25,-.25,1.,-1.,2.**53,2.**63,2.**1000,float('inf'),-float('inf')]]+[0x7ff8000000000042,0x7ff0000000000043,1,0x7fefffffffffffff]
  out += [{field:v} for field,v in product(['x','y','z','vx','vz','yaw','pitch','roll'],values)]
  out += [dict(frame=v) for v in [-0x80000000,-1,0,1,0x7fffffff]]
  out += [dict(publish_result=v) for v in [-0x80000000,-1,0,0x7fffffff]]
  out += [dict(root=v) for v in [0,END,END-4,END-8,SCRATCH]]
  out += [dict(mode=v) for v in ['root-after-spin','root-after-first-conversion','root-at-first-random','root-after-publish','tail-after-publish','positions-after-publish','readonly-scratch']]
  # Exercise the optional particle arithmetic/state paths for each nonscripted scenario.
  # Seed47 has a ninth masked LCG sample below8192;seed1 remains the default two-particle path.
  out += [dict(c,seed=47) for c in list(out) if not ({'seed','rng'}&c.keys())]
  # Historical rejected C reassociation changed seed25,V=2**54 low FTOL bits.
  # Include both velocity axes and signs,plus adjacent binary64 values,on both count paths.
  edge=2.**54;limits=[edge,-edge,math.nextafter(edge,0.),math.nextafter(edge,float('inf'))]
  out += [dict({field:db(v)},seed=seed) for field,v,seed in product(['vx','vz'],limits,[1,25,47])]
  return out
 def cases(self):
  controls=[0x7f|p|(r<<10) for p,r in product([0,0x200,0x300],range(4))]
  return [dict(c,cw=cw,depth=d) for c,cw,d in product(self.scenarios(),controls,[0,2])]+[dict(seed=seed,cw=cw,depth=d,sticky=0x21) for seed,cw,d in product([1,47],controls,[0,2])]
