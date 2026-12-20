"""Unreviewed complete quad oracle, at explicit renderer/log callback boundaries."""
import struct
from itertools import product
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UC_PROT_READ
from unicorn.x86_const import *
from matching_core import Coff
from memory_digest import memory_digest
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,words
from windows_tracking import load_target
RVA,SIZE,SHA=0x31d00,831,'fe17242695d4b2aae45d30eac6b74485d569978ae70137379f851ba7bf761cac'
RAM,END=0x770000,0x7c0000
PARTICLE,FRAMES,DESC,OTHER=0x772000,0x774000,0x776000,0x777000
GEOMETRY,ROOT,ERRORS=0x528800,0x54f994,0x4993b4
CALLS={'_Lisa_SetDynamicObjectMesh':0x447070,'_Lisa_MoveDynamicObject':0x446eb0,'_Lisa_UpdateObjectSpatialGrid':0x446f30,'_Lisa_RemoveObjectFromCell':0x447150,'_Log_Printf':0x45b5c0}
PUBLIC={'_g_sceneryGeometryRecords':GEOMETRY,'_g_pSceneryObjectDescriptors':ROOT,'_g_raceParticleErrors':ERRORS}
class Oracle:
 def __init__(self,root):
  self.root=root;self.target,raw=load_target(root);assert digest(raw)==self.target['sha256'].lower()=='7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
  pe=pefile.PE(data=raw);self.image=pe.get_memory_mapped_image();self.size=pe.OPTIONAL_HEADER.SizeOfImage
  assert digest(pe.get_data(RVA,SIZE))==SHA
  assert digest(pe.get_data(0x34190,496))=='8aeab0935d55d348fbc49352f34a6b9586a6438478cb57de95eae8f35dc29f0e'
  assert self.image[ERRORS-BASE+180:ERRORS-BASE+216]==b'FEL VID LI_MOVEOBJECT WATER SPLASH\n\0'
 def linked_body(self,raw):
  code,refs=Coff(raw).function('_Race_UpdateSnapshotQuadParticleType9');bound=bytearray(code)
  assert {(n,k) for _,n,k in refs}=={(n,20) for n in CALLS}|{(n,6) for n in PUBLIC}
  for off,n,k in refs:
   addend,=struct.unpack_from('<i',code,off)
   if k==20:
    assert off>0 and code[off-1]==0xe8;value=CALLS[n]-(CANDIDATE+off+4)+addend
   else:value=PUBLIC[n]+addend
   struct.pack_into('<I',bound,off,value&0xffffffff)
  return bytes(bound)
 def fp(self,e,c):return [e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW),e.reg_read(UC_X86_REG_FPTAG),[e.reg_read(UC_X86_REG_FP7-i) for i in range(c.get('depth',0))]]
 def capture(self,body,c):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
  e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM));e.mem_map(STACK&~4095,4096);e.mem_write(STACK&~4095,b'\x5a'*4096)
  particle=c.get('particle',PARTICLE);slot=c.get('slot',2)&0xffffffff;geo=(GEOMETRY+slot*800)&0xffffffff
  if c.get('mode')=='particle-geometry':particle=geo
  frames=c.get('frames',FRAMES)
  if c.get('mode')=='frames-geometry':frames=geo+72
  e.mem_write(ROOT,words((c.get('descriptor',DESC)-slot*32)&0xffffffff))
  for at in [DESC,OTHER]:e.mem_write(at,words(0x13579bdf,1,2,3,4,5,6,c.get('state',0)))
  for i in range(8):e.mem_write(FRAMES+i*16,words(i*7+1,i*7+2,i*7+3,i*7+4))
  if c.get('mode')=='frames-geometry':e.mem_write(frames,words(11,22,33,44))
  if frames==END-4:e.mem_write(frames,words(123))
  p=[9,-31,17,53,101,-103,107,-109,113,-127,131,-137,139,frames,0x1234abcd,300*1024+7,-7*1024-23,1024,c.get('frame',0),c.get('step',1024),c.get('age',0),c.get('lifetime',3),0x2468ace0,0x55555555,0x99999999]
  for field,value in c.get('fields',[]):p[field]=value
  if BASE<=particle<BASE+self.size or RAM<=particle<END:
   limit=BASE+self.size if particle<BASE+self.size else END
   e.mem_write(particle,words(*p)[:min(100,limit-particle)])
  e.mem_write(STACK,words(STOP,particle,slot));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0));before=self.fp(e,c)
  if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  mode=c.get('mode','')
  if mode=='readonly-particle':e.mem_protect(particle&~4095,4096,UC_PROT_READ)
  if mode=='readonly-descriptor':e.mem_protect(DESC,4096,UC_PROT_READ)
  if mode=='readonly-geometry':e.mem_protect(geo&~4095,4096,UC_PROT_READ)
  trace=[];faults=[];pending=[];fired=set();call_count=0
  def inject(name,a,data):
   if name not in fired:fired.add(name);pending.append((name,a,data))
  def access(uc,kind,a,size,value,op):
   if not (BASE<=a<BASE+self.size or RAM<=a<END):return
   if op=='r':
    try:value=int.from_bytes(uc.mem_read(a,size),'little')
    except UcError:return
   trace.append((op,a,size,value&((1<<(8*size))-1)))
   if op=='w' and a==DESC+4 and mode=='redirect-x':inject(mode,ROOT,words((OTHER-slot*32)&0xffffffff))
   if op=='w' and a==geo+72 and mode=='frames-after-first':inject(mode,frames+16,words(0x101,0x202,0x303,0x404))
  def code(uc,a,size,user):
   nonlocal call_count
   while pending:
    name,address,data=pending.pop(0);uc.mem_write(address,data);trace.append(('inject',name,address,data.hex()))
   names=[n for n,v in CALLS.items() if v==a]
   if not names:return
   name,=names;sp=uc.reg_read(UC_X86_REG_ESP);argc=7 if name=='_Lisa_SetDynamicObjectMesh' else 1
   args=struct.unpack('<'+'I'*argc,uc.mem_read(sp+4,argc*4));trace.append(('call',name,args,self.fp(uc,c)));call_count+=1
   if (mode=='snapshot-at-render' and name in ('_Lisa_MoveDynamicObject','_Lisa_UpdateObjectSpatialGrid')) or (mode=='snapshot-at-set' and name=='_Lisa_SetDynamicObjectMesh'):
    uc.mem_write(particle+52,words(END,0xabcdef12));uc.mem_write(particle+60,words(-1024,-2048,-3072,0x7fffffff,0x80000000,123,456));trace.append(('child-write','snapshot',particle+60))
    uc.mem_write(ROOT,words((OTHER-slot*32)&0xffffffff));trace.append(('child-write','root',OTHER))
   if mode=='redirect-at-set' and name=='_Lisa_SetDynamicObjectMesh':uc.mem_write(ROOT,words((OTHER-slot*32)&0xffffffff));trace.append(('child-write','root',OTHER))
   if mode=='frames-at-render' and name in ('_Lisa_MoveDynamicObject','_Lisa_UpdateObjectSpatialGrid'):
    uc.mem_write(frames+16,words(0x12345678,0x80000000,0x7fffffff,0xffffffff));trace.append(('child-write','frames',frames+16))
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
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,4)==words(STOP) and e.mem_read(STACK+12,32)==b'\x5a'*32
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   assert self.fp(e,c)==before
  memory=[]
  for low,high,perms in e.mem_regions():
   if BASE<=low<BASE+self.size or RAM<=low<END:memory.append((low,high,perms,memory_digest(e, low, high-low+1)))
  return dict(final=dict(outcome='returned' if returned else 'fault',faults=faults,memory=memory,fp=self.fp(e,c)),accesses=trace)
 def scenarios(self):
  out=[{}]
  out += [dict(age=a,lifetime=n,state=s) for a,n,s in product([0,1,-1,0x7fffffff],[-1,0,2,0x7fffffff],[0,1,2])]
  out += [dict(age=1,state=1,update_result=v) for v in [-0x80000000,-1,1,0x7fffffff]]
  out += [dict(age=1,state=1,update_result=v,child_flags=0x8d5) for v in [0,-1]]
  out += [dict(frame=a,step=b) for a,b in product([-2049,-1024,-1,0,1,1023,1024,0x7fffffff,-0x80000000],[-1,0,1,1024,0x7fffffff,-0x80000000])]
  out += [dict(fields=[(i,v)]) for i,v in product([1,2,3,12,14,15,16,17],[-0x80000000,-1025,-1023,1023,0x7fffffff])]
  out += [dict(slot=v) for v in [-1,0,1,199,200,0x40000001,0x7fffffff,-0x80000000]]
  out += [dict(mode=m,age=a,state=s,frame=0,lifetime=1 if m=='type-at-hide' else 3,step=0 if m=='frames-geometry' else 1024) for m,a,s in product(['redirect-x','redirect-at-set','snapshot-at-set','snapshot-at-render','frames-at-render','frames-after-first','type-at-hide','particle-geometry','frames-geometry','readonly-particle','readonly-descriptor','readonly-geometry'],[0,1],[0,1])]
  out += [dict(mode='snapshot-at-render',age=a,lifetime=1,state=s) for a,s in product([0,1],[0,1])]
  out += [{field:v} for field in ['particle','descriptor','frames'] for v in [0,END,END-4,END-28]]
  return out
 def cases(self):
  controls=[0x7f|p|(r<<10) for p,r in product([0,0x200,0x300],range(4))]
  return [dict(c,cw=cw,depth=d) for c,cw,d in product(self.scenarios(),controls,[0,2])]+[dict(cw=cw,depth=d,sticky=0x21) for cw,d in product(controls,[0,2])]
