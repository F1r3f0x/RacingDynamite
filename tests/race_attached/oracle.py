"""Attached-particle differential oracle with real FTOL and explicit renderer boundaries."""
import math,struct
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
RVA,SIZE,SHA=0x32bb0,880,'47a9a33ed94c5cf2ee797dccb820cd167819f383923c8d9ef35af30d1e5dcd32'
RAM,END=0x770000,0x7c0000
PARTICLE,DESC,OTHER,RACERS,ALTERNATE=0x772000,0x776000,0x777000,0x782000,0x792000
GEOMETRY,ROOT,ERRORS,RACER_ROOT,WIDTH,HEIGHT=0x528800,0x54f994,0x4993b4,0x5daffc,0x552d80,0x552f5c
CALLS={'_Lisa_SetDynamicObjectMesh':0x447070,'_Lisa_MoveDynamicObject':0x446eb0,'_Lisa_UpdateObjectSpatialGrid':0x446f30,'_Lisa_RemoveObjectFromCell':0x447150,'_Log_Printf':0x45b5c0,'__ftol':0x46950c}
PUBLIC={'_g_sceneryGeometryRecords':GEOMETRY,'_g_pSceneryObjectDescriptors':ROOT,'_g_raceParticleErrors':ERRORS,'_g_pGameRacerStates':RACER_ROOT,'_g_raceProjectionWidth552D80':WIDTH,'_g_raceProjectionHeight552F5C':HEIGHT}
def db(v):return struct.unpack('<Q',struct.pack('<d',v))[0]
class Oracle:
 def __init__(self,root):
  self.root=root;self.target,raw=load_target(root);assert digest(raw)==self.target['sha256'].lower()=='7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
  pe=pefile.PE(data=raw);self.image=pe.get_memory_mapped_image();self.size=pe.OPTIONAL_HEADER.SizeOfImage
  assert digest(pe.get_data(RVA,SIZE))==SHA
  assert digest(pe.get_data(0x34190,496))=='8aeab0935d55d348fbc49352f34a6b9586a6438478cb57de95eae8f35dc29f0e'
  assert self.image[ERRORS-BASE:ERRORS-BASE+35]==b'FEL VID LI_MOVEOBJECT TRAN SPRITE\n\0'
  self.runtime=locked_conversion(root,self.image)
  self._vms={}
  ram_buf=bytearray(b'\xa5'*(END-RAM))
  for at in [DESC,OTHER]:
   struct.pack_into('<8I',ram_buf,at-RAM,0x13579bdf,1,2,3,4,5,6,0)
  for arena in (RACERS,ALTERNATE):
   for j in range(3):
    values=[db(value) if arena==RACERS and j==0 else db(value+j*13+(30 if arena==ALTERNATE else 0)) for _,value in [('x',300.5),('y',-7.25),('z',1.75)]]
    struct.pack_into('<3Q',ram_buf,arena+18508*j-RAM,*values)
  p=[11,0,-1025,368641,0x7fffffff,17,-23,31,0,3]+[0x6b6b6b6b]*15
  ram_buf[PARTICLE-RAM:PARTICLE-RAM+100]=words(*p)
  self._ram_init=bytes(ram_buf)
  img_buf=bytearray(self.image)
  for a,v in [(ROOT,(DESC-2*32)&0xffffffff),(RACER_ROOT,RACERS),(WIDTH,320),(HEIGHT,200)]:
   struct.pack_into('<I',img_buf,a-BASE,v&0xffffffff)
  self._img_init=bytes(img_buf)
 def _get_vm(self,body):
  vm=self._vms.get(body)
  if vm is None:
   regions=[(BASE,self._img_init,UC_PROT_ALL),(RAM,self._ram_init,UC_PROT_ALL),(STACK&~4095,b'\x5a'*4096,UC_PROT_ALL)]
   if body is not None:regions.append((CANDIDATE,body.ljust(4096,b'\x00'),UC_PROT_ALL))
   vm=CachedOracleVM(regions,
                     read_hook_ranges=((BASE,BASE+self.size-1),(RAM,END-1)),
                     code_hook_addrs=tuple(CALLS.values()),
                     digest_filter=lambda low,_:BASE<=low<BASE+self.size or RAM<=low<END)
   if len(self._vms)<4:self._vms[body]=vm
  return vm
 def linked_body(self,raw):
  code,refs=Coff(raw).function('_Race_UpdateAttachedSpriteParticleType11');bound=bytearray(code)
  assert {(n,k) for _,n,k in refs}=={(n,20) for n in CALLS}|{(n,6) for n in PUBLIC}
  for off,n,k in refs:
   addend,=struct.unpack_from('<i',code,off)
   if k==20:assert off>0 and code[off-1]==0xe8;value=CALLS[n]-(CANDIDATE+off+4)+addend
   else:value=PUBLIC[n]+addend
   struct.pack_into('<I',bound,off,value&0xffffffff)
  return bytes(bound)
 def fp(self,e,c):return [e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x383f,e.reg_read(UC_X86_REG_FPTAG),[e.reg_read(UC_X86_REG_FP7-i) for i in range(c.get('depth',0))]]
 def capture(self,body,c):
  if 'mode' in c or 'particle' in c:return self._capture_fresh(body,c)
  vm=self._get_vm(body);vm.reset();e=vm.uc
  slot=c.get('slot',2)&0xffffffff
  if 'descriptor' in c or 'slot' in c:vm.write(ROOT,words((c.get('descriptor',DESC)-slot*32)&0xffffffff))
  if 'racer_root' in c:vm.write(RACER_ROOT,words(c['racer_root']))
  if 'state' in c:
   for at in [DESC,OTHER]:vm.write(at+28,words(c['state']))
  if 'width' in c:vm.write(WIDTH,words(c['width']))
  if 'height' in c:vm.write(HEIGHT,words(c['height']))
  for idx,name in [(0,'x'),(1,'y'),(2,'z')]:
   if name in c:vm.write(RACERS+idx*8,struct.pack('<Q',c[name]))
  for idx,key in [(1,'index'),(2,'angle_x'),(3,'angle_y'),(4,'angle_z'),(5,'step_x'),(6,'step_y'),(7,'step_z'),(8,'age'),(9,'lifetime')]:
   if key in c:vm.write(PARTICLE+idx*4,words(c[key]))
  for index,value in c.get('fields',[]):vm.write(PARTICLE+index*4,words(value))
  vm.write(STACK,words(STOP,PARTICLE,slot));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0));before=self.fp(e,c)
  trace=[];faults=[];call_count=0;conversions=0
  def access(uc,kind,a,size,value,op):
   if not (BASE<=a<BASE+self.size or RAM<=a<END):return
   if op=='r':
    try:value=int.from_bytes(uc.mem_read(a,size),'little')
    except UcError:return
   trace.append((op,a,size,value&((1<<(8*size))-1)))
  def code(uc,a,size,user):
   nonlocal call_count,conversions
   if a==CALLS['__ftol']:
    conversions+=1;top=(uc.reg_read(UC_X86_REG_FPSW)>>11)&7;trace.append(('convert',conversions,uc.reg_read(UC_X86_REG_FP0+top),uc.reg_read(UC_X86_REG_FPCW),uc.reg_read(UC_X86_REG_FPSW)&0x3f))
    return
   names=[n for n,v in CALLS.items() if v==a]
   if not names:return
   name,=names;sp=uc.reg_read(UC_X86_REG_ESP);argc=7 if name=='_Lisa_SetDynamicObjectMesh' else 1
   args=struct.unpack('<'+'I'*argc,uc.mem_read(sp+4,argc*4));trace.append(('call',name,args,self.fp(uc,c)));call_count+=1
   result=c.get('update_result',0) if name=='_Lisa_UpdateObjectSpatialGrid' else (0x89abcdef^call_count)
   uc.reg_write(UC_X86_REG_EFLAGS,0x202|(c.get('child_flags',0)&0x8d5));uc.reg_write(UC_X86_REG_EAX,result&0xffffffff);uc.reg_write(UC_X86_REG_ECX,0xdead0123);uc.reg_write(UC_X86_REG_EDX,0xbeef4567)
   uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,int.from_bytes(uc.mem_read(sp,4),'little'))
  def invalid(uc,kind,a,size,value,user):faults.append((kind,a,size));return False
  vm.on_mem=access;vm.on_code=code;vm.on_invalid=invalid
  try:
   try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=100000)
   except UcError:
    if not faults:raise
  finally:
   vm.on_mem=vm.on_code=vm.on_invalid=None
  returned=not faults and e.reg_read(UC_X86_REG_EIP)==STOP;assert returned or faults
  fp=self.fp(e,c)
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,4)==words(STOP) and e.mem_read(STACK+12,32)==b'\x5a'*32
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   assert fp[0]==before[0] and not ((fp[1]^before[1])&0x3800) and fp[2:]==before[2:]
  else:fp=[fp[0],fp[1]&0x3f]
  return dict(final=dict(outcome='returned' if returned else 'fault',faults=faults,memory=vm.memory_tuples(),fp=fp,conversions=conversions),accesses=trace)
 def _capture_fresh(self,body,c):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image);e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM))
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK&~4095,b'\x5a'*4096)
  particle=c.get('particle',PARTICLE);slot=c.get('slot',2)&0xffffffff;geo=(GEOMETRY+slot*800)&0xffffffff;mode=c.get('mode','')
  if mode=='particle-geometry':particle=geo
  e.mem_write(ROOT,words((c.get('descriptor',DESC)-slot*32)&0xffffffff));e.mem_write(RACER_ROOT,words(c.get('racer_root',RACERS)))
  for at in [DESC,OTHER]:e.mem_write(at,words(0x13579bdf,1,2,3,4,5,6,c.get('state',0)))
  e.mem_write(WIDTH,words(c.get('width',320)));e.mem_write(HEIGHT,words(c.get('height',200)))
  for arena in (RACERS,ALTERNATE):
   for j in range(3):
    values=[c.get(name,db(value)) if arena==RACERS and j==0 else db(value+j*13+(30 if arena==ALTERNATE else 0)) for name,value in [('x',300.5),('y',-7.25),('z',1.75)]]
    e.mem_write(arena+18508*j,struct.pack('<3Q',*values))
  p=[11,c.get('index',0),c.get('angle_x',-1025),c.get('angle_y',368641),c.get('angle_z',0x7fffffff),c.get('step_x',17),c.get('step_y',-23),c.get('step_z',31),c.get('age',0),c.get('lifetime',3)]+[0x6b6b6b6b]*15
  for index,value in c.get('fields',[]):p[index]=value
  if BASE<=particle<BASE+self.size or RAM<=particle<END:
   limit=BASE+self.size if particle<BASE+self.size else END;e.mem_write(particle,words(*p)[:min(100,limit-particle)])
  e.mem_write(STACK,words(STOP,particle,slot));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0));before=self.fp(e,c)
  if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  if mode=='readonly-particle':e.mem_protect(particle&~4095,4096,UC_PROT_READ)
  if mode=='readonly-descriptor':e.mem_protect(DESC,4096,UC_PROT_READ)
  if mode=='readonly-geometry':e.mem_protect(geo&~4095,4096,UC_PROT_READ)
  trace=[];faults=[];pending=[];fired=set();call_count=0;conversions=0
  def inject(name,a,data):
   if name not in fired:fired.add(name);pending.append((name,a,data))
  def access(uc,kind,a,size,value,op):
   if not (BASE<=a<BASE+self.size or RAM<=a<END):return
   if op=='r':
    try:value=int.from_bytes(uc.mem_read(a,size),'little')
    except UcError:return
   trace.append((op,a,size,value&((1<<(8*size))-1)))
   if op=='r' and a==HEIGHT and mode=='redirect-after-height-read':inject(mode,ROOT,words((OTHER-slot*32)&0xffffffff))
   if op=='w' and a==DESC+4 and mode=='redirect-x':inject(mode,ROOT,words((OTHER-slot*32)&0xffffffff))
   if op=='w' and a==geo+52 and mode=='redirect-height':inject(mode,ROOT,words((OTHER-slot*32)&0xffffffff))
   if op=='w' and a==geo+48 and mode=='height-after-width':inject(mode,HEIGHT,words(-0x80000000))
  def code(uc,a,size,user):
   nonlocal call_count,conversions
   while pending:
    name,address,data=pending.pop(0);uc.mem_write(address,data);trace.append(('inject',name,address,data.hex()))
   if a==CALLS['__ftol']:
    conversions+=1;top=(uc.reg_read(UC_X86_REG_FPSW)>>11)&7;trace.append(('convert',conversions,uc.reg_read(UC_X86_REG_FP0+top),uc.reg_read(UC_X86_REG_FPCW),uc.reg_read(UC_X86_REG_FPSW)&0x3f))
    if conversions==1 and mode=='redirect-at-conversion':inject(mode,ROOT,words((OTHER-slot*32)&0xffffffff));inject(mode+'-racer',RACER_ROOT,words(ALTERNATE))
    return
   names=[n for n,v in CALLS.items() if v==a]
   if not names:return
   name,=names;sp=uc.reg_read(UC_X86_REG_ESP);argc=7 if name=='_Lisa_SetDynamicObjectMesh' else 1
   args=struct.unpack('<'+'I'*argc,uc.mem_read(sp+4,argc*4));trace.append(('call',name,args,self.fp(uc,c)));call_count+=1
   if (mode=='snapshot-at-render' and name in ('_Lisa_MoveDynamicObject','_Lisa_UpdateObjectSpatialGrid')) or (mode=='snapshot-at-set' and name=='_Lisa_SetDynamicObjectMesh'):
    uc.mem_write(particle+4,words(2,123,456,789,111,222,333,0x7fffffff,-1));trace.append(('child-write','snapshot',particle+4));uc.mem_write(RACER_ROOT,words(ALTERNATE));uc.mem_write(ROOT,words((OTHER-slot*32)&0xffffffff));trace.append(('child-write','roots',OTHER))
   if mode=='redirect-at-set' and name=='_Lisa_SetDynamicObjectMesh':uc.mem_write(ROOT,words((OTHER-slot*32)&0xffffffff));trace.append(('child-write','root',OTHER))
   if mode=='type-at-hide' and name=='_Lisa_RemoveObjectFromCell':uc.mem_write(particle,words(12345));trace.append(('child-write','type',12345))
   result=c.get('update_result',0) if name=='_Lisa_UpdateObjectSpatialGrid' else (0x89abcdef^call_count)
   uc.reg_write(UC_X86_REG_EFLAGS,0x202|(c.get('child_flags',0)&0x8d5));uc.reg_write(UC_X86_REG_EAX,result&0xffffffff);uc.reg_write(UC_X86_REG_ECX,0xdead0123);uc.reg_write(UC_X86_REG_EDX,0xbeef4567)
   uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,int.from_bytes(uc.mem_read(sp,4),'little'))
  def invalid(uc,kind,a,size,value,user):faults.append((kind,a,size));return False
  e.hook_add(UC_HOOK_MEM_READ,access,'r');e.hook_add(UC_HOOK_MEM_WRITE,access,'w');e.hook_add(UC_HOOK_CODE,code);e.hook_add(UC_HOOK_MEM_INVALID,invalid)
  try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=100000)
  except UcError:
   if not faults:raise
  returned=not faults and e.reg_read(UC_X86_REG_EIP)==STOP;assert returned or faults
  fp=self.fp(e,c)
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,4)==words(STOP) and e.mem_read(STACK+12,32)==b'\x5a'*32
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   assert fp[0]==before[0] and not ((fp[1]^before[1])&0x3800) and fp[2:]==before[2:]
  else:fp=[fp[0],fp[1]&0x3f]
  memory=[]
  for low,high,perms in e.mem_regions():
   if BASE<=low<BASE+self.size or RAM<=low<END:memory.append((low,high,perms,memory_digest(e, low, high-low+1)))
  return dict(final=dict(outcome='returned' if returned else 'fault',faults=faults,memory=memory,fp=fp,conversions=conversions),accesses=trace)
 def scenarios(self):
  out=[{}]
  out += [dict(age=a,lifetime=n,state=s) for a,n,s in product([0,1,25,26,-1,0x7fffffff],[-1,0,3,0x7fffffff],[0,1])]
  out += [dict(age=1,state=1,update_result=v,child_flags=0x8d5) for v in [-0x80000000,-1,0,1,0x7fffffff]]
  limits=[-0x80000000,-368641,-368640,-1,0,1,367615,367616,367617,368639,368640,368641,0x7fffffff]
  out += [{field:v} for field,v in product(['angle_x','angle_y','angle_z','step_x','step_y','step_z'],limits)]
  out += [{field:v} for field,v in product(['width','height'],[-0x80000000,-1,0,1,0x7fffffff])]
  numbers=[db(v) for v in [0.,-0.,.25,-.25,2.**31,2.**53,2.**63,-2.**63,2.**1000,float('inf'),-float('inf')]]+[0x7ff8000000000042,0x7ff0000000000043,1,0x7fefffffffffffff]
  out += [{field:v} for field,v in product(['x','y','z'],numbers)]
  out += [dict(index=v) for v in [-0x80000000,-1,1,2,3,0x40000000,0x7fffffff]]
  out += [dict(slot=v) for v in [-1,0,1,199,200,0x40000001,0x7fffffff,-0x80000000]]
  out += [dict(mode=m,age=a,state=s,lifetime=1 if m=='type-at-hide' else 3) for m,a,s in product(['redirect-x','redirect-height','height-after-width','redirect-at-set','redirect-at-conversion','snapshot-at-set','snapshot-at-render','type-at-hide','particle-geometry','readonly-particle','readonly-descriptor','readonly-geometry'],[0,1],[0,1])]
  out += [{field:v} for field in ['particle','descriptor','racer_root'] for v in [0,END,END-4,END-24]]
  out += [dict(mode='redirect-after-height-read',age=0,state=s) for s in [0,1]]
  return out
 def cases(self):
  controls=[0x7f|p|(r<<10) for p,r in product([0,0x200,0x300],range(4))]
  return [dict(c,cw=cw,depth=d) for c,cw,d in product(self.scenarios(),controls,[0,2])]+[dict(cw=cw,depth=d,sticky=0x21) for cw,d in product(controls,[0,2])]
