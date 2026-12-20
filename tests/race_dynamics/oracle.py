"""Complete landing/tracking function differential controls."""
import json,struct
from itertools import product
from pathlib import Path
import pefile
from unicorn import (Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UC_PROT_READ)
from unicorn.x86_const import *
from matching_core import Coff
from port_leaf_contract import bind_body
from memory_digest import memory_digest
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,words,row,execute
from windows_tracking import load_target
RAM,END=0x760000,0x790000
RACER,OTHER_RACER,CAMERA,OTHER_CAMERA=0x766000,0x774000,0x781000,0x783000
RACER_ROOT,CAMERA_ROOT=0x5daffc,0x563d54
SPECS={0x23ea0:('Race_HandleVehicleLanding',94,'598d26669a592c9196c8317d4aa4f46b8be43ac8a46ca93d9944b57a391c3179'),0x23f00:('Race_UpdateCameraTracking',101,'3b47ed648413e7581652accf6b3d7e09a59262e631749be347360f45aa445d62')}
CONSTANTS={'_g_raceDynamicsLandingMargin':(0x479ba8,bytes.fromhex('0000000000001440')),'_g_raceDynamicsTrackingStep':(0x479bb0,bytes.fromhex('1cc7711cc7718c3f'))}
CALLER,CALLER_SIZE,CALLER_SHA=0x422680,3989,'8f6a120bb1889e5b124359e01c423522cd7223983c721a90e55a946355b7418d'
def double(v):return struct.unpack('<Q',struct.pack('<d',v))[0]
def signed(v):return v if v<0x80000000 else v-0x100000000

class Oracle:
 def __init__(self,root,rva):
  self.root=root;self.rva=rva;self.name,self.size,body_sha=SPECS[rva];self.target,raw=load_target(root);p=pefile.PE(data=raw)
  assert p.OPTIONAL_HEADER.ImageBase==BASE and digest(raw)==self.target['sha256'].lower()
  assert digest(p.get_data(rva,self.size))==body_sha and digest(p.get_data(CALLER-BASE,CALLER_SIZE))==CALLER_SHA
  for name,(a,code) in CONSTANTS.items():assert p.get_data(a-BASE,8)==code and not p.get_section_by_rva(a-BASE).Characteristics&0x80000000
  self.image=p.get_memory_mapped_image();self.image_size=p.OPTIONAL_HEADER.SizeOfImage
  self.bindings={'_g_pGameRacerStates':RACER_ROOT}
  if rva==0x23ea0:self.bindings['_g_raceDynamicsLandingMargin']=0x479ba8
  else:self.bindings.update({'_g_pVehicleCameraStates':CAMERA_ROOT,'_g_raceDynamicsTrackingStep':0x479bb0})
  self.targets={}
 def linked_body(self,raw):return bind_body(Coff(raw).function('_'+self.name),CANDIDATE,{},self.bindings)
 def capture(self,body,case):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.image_size);e.mem_write(BASE,self.image);e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM))
  index=case.get('index',0)&0xffffffff;ro=(index*0x484c)&0xffffffff;co=(index*0x1d0)&0xffffffff
  def put(a,v):e.mem_write(a,words(v))
  def put64(a,v):e.mem_write(a,struct.pack('<Q',v))
  def allowed(a,n):return BASE<=a and a+n<=BASE+self.image_size or RAM<=a and a+n<=END
  r0=CAMERA_ROOT-0x270 if case.get('mode')=='alias-racer-flag-camera-root' else RACER
  for base in [r0,OTHER_RACER]:
   r=(base+ro)&0xffffffff
   for o,v in [(8,case.get('y',double(0))),(0x120,case.get('ground',double(0)))]:
    if allowed(r+o,8):put64(r+o,v)
   for o,v in [(0x270,case.get('airborne',1)),(0x278,case.get('impact',0x12345678)),(0x4848,case.get('gate',0))]:
    if allowed(r+o,4):put(r+o,v)
  for base in [CAMERA,OTHER_CAMERA]:
   c=(base+co)&0xffffffff
   for o,key,default in [(0x68,'x',1),(0x70,'z',-1),(0x78,'vx',72),(0x80,'vz',-72)]:
    if allowed(c+o,8):put64(c+o,case.get(key,double(default)))
  put(RACER_ROOT,r0);put(CAMERA_ROOT,1 if case.get('mode')=='alias-racer-flag-camera-root' else CAMERA)
  mode=case.get('mode','ordinary')
  if mode=='bad-racer':put(RACER_ROOT,0x7b0000)
  if mode=='bad-camera':put(CAMERA_ROOT,0x7b0000)
  if mode=='bad-y':
   put(RACER_ROOT,RAM-16);put64(RAM-16+0x120,case.get('ground',double(0)))
  if mode=='bad-ground':
   put(RACER_ROOT,END-0x120);put64(END-0x120+8,case.get('y',double(0)))
  if mode=='readonly-racer':e.mem_protect(((r0+ro+0x270)&0xffffffff)&~4095,4096,UC_PROT_READ)
  if mode=='readonly-camera':e.mem_protect(((CAMERA+co+0x68)&0xffffffff)&~4095,4096,UC_PROT_READ)
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP,index));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  cw=case.get('control',0x37f);depth=case.get('fp_depth',0);e.reg_write(UC_X86_REG_FPCW,cw)
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|case.get('sticky',0))
  for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
  if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  trace=[]
  def access(uc,kind,a,size,value,op):
   if not (a in (RACER_ROOT,CAMERA_ROOT) or RAM<=a<END or mode=='alias-racer-flag-camera-root' and BASE<=a<BASE+self.image_size):return
   if op=='r':value=int.from_bytes(uc.mem_read(a,size),'little')
   trace.append((op,a,size,value&((1<<(8*size))-1)))
   if op=='w' and a==((r0+ro+0x270)&0xffffffff) and mode in ['redirect-racer','redirect-racer-unmapped']:put(RACER_ROOT,OTHER_RACER if mode=='redirect-racer' else 0x7b0000)
   if op=='w' and a==((CAMERA+co+0x68)&0xffffffff) and mode in ['redirect-camera','redirect-camera-unmapped']:put(CAMERA_ROOT,OTHER_CAMERA if mode=='redirect-camera' else 0x7b0000)
  e.hook_add(UC_HOOK_MEM_READ,access,'r');e.hook_add(UC_HOOK_MEM_WRITE,access,'w')
  faults=execute(e,BASE+self.rva if body is None else CANDIDATE,(index,))
  fp=[e.reg_read(UC_X86_REG_FPCW)]
  if not faults:fp += [e.reg_read(UC_X86_REG_FPSW)&~0x4700,e.reg_read(UC_X86_REG_FPTAG),[e.reg_read(UC_X86_REG_FP7-i) for i in range(depth)]]
  return dict(final=dict(faults=faults,memory=memory_digest(e, RAM, END-RAM),shared_image=memory_digest(e, BASE, self.image_size),fp=fp),accesses=trace)
 def cases(self):
  cases=[];controls=[0x7f|pc|(rc<<10) for pc,rc in product([0,0x200,0x300],range(4))]
  special=[double(0),double(-0.),double(1),double(-1),double(float('inf')),double(-float('inf')),0x7ff8000000000042,0x7ff0000000000042,1,0x8000000000000001,0x7fefffffffffffff]
  if self.rva==0x23ea0:
   pairs=[(double(0),double(y)) for y in [-6,-5,-1,0,4,5,6]]+[(double(2**53),double(2**53+4))]+[(v,double(0)) for v in special[4:]]+[(double(0),v) for v in special[4:]]
   pairs += [(a,b) for a,b in [(0x7ff8000000000042,0x7ff8000000000011),(0x7ff0000000000042,0xfff8000000000011),(double(float('inf')),double(float('inf'))),(double(-float('inf')),double(-float('inf')))]]
   for (g,y),a,cw,depth in product(pairs,[-1,0,1,2],controls,[0,2]):cases.append(dict(ground=g,y=y,airborne=a,control=cw,fp_depth=depth))
   modes=['redirect-racer','redirect-racer-unmapped','bad-racer','bad-y','bad-ground','readonly-racer','alias-racer-flag-camera-root']
  else:
   pairs=[(double(x),double(v)) for x,v in [(0,0),(1,72),(-1,72),(1,-72),(-1,-72),(100,1),(1,0),(-0.,0)]]+[(v,double(1)) for v in special[4:]]+[(double(1),v) for v in special[4:]]
   pairs += [(0x7ff8000000000042,0x7ff8000000000011),(0x7ff0000000000042,0xfff8000000000011),(double(-float('inf')),double(float('inf'))),(double(float('inf')),double(-float('inf')))]
   for (x,v),gate,cw,depth in product(pairs,[0,1,-1],controls,[0,2]):cases.append(dict(x=x,z=x,vx=v,vz=v,gate=gate,control=cw,fp_depth=depth))
   modes=['redirect-camera','redirect-camera-unmapped','bad-racer','bad-camera','readonly-camera']
  for index,mode,cw in product([-1,0,1,0x40000000,0x80000000],modes,controls):cases.append(dict(index=index,mode=mode,control=cw))
  for index,cw in product([-1,1,0x40000000,0x80000000,0x10000000],controls):cases.append(dict(index=index,control=cw))
  for sticky in [1,4,0x20,0x3f]:cases.append(dict(sticky=sticky))
  return cases
 def compare(self,variants):return [row(str(i)+':'+json.dumps(c,sort_keys=True),self.capture(None,c),{n:self.capture(body,c) for n,body in variants.items()}) for i,c in enumerate(self.cases())]
