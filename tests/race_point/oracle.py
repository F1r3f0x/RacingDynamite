"""Complete four-point transform controls and shared-access prefixes."""
import json,struct
from itertools import product
from pathlib import Path
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_PROT_READ
from unicorn.x86_const import *
from matching_core import Coff
from port_leaf_contract import bind_body
from memory_digest import memory_digest
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,words,row,execute
from windows_tracking import load_target
RAM,END,CAMERA=0x770000,0x774000,0x771100
ENTRY,SIZE,SHA=0x40fee0,177,'44d81e7bcec93c9781c4faed0b95421eecef85071e5ea599a40e6a1c88445e26'
def bits(v):return struct.unpack('<Q',struct.pack('<d',v))[0]
class Oracle:
 def __init__(self,root):
  self.root=root;self.target,raw=load_target(root);p=pefile.PE(data=raw);assert p.OPTIONAL_HEADER.ImageBase==BASE and digest(raw)==self.target['sha256'].lower() and digest(p.get_data(ENTRY-BASE,SIZE))==SHA
  self.image=p.get_memory_mapped_image();self.image_size=p.OPTIONAL_HEADER.SizeOfImage;self.targets={};self.bindings={}
 def linked_body(self,raw):return bind_body(Coff(raw).function('_Race_TransformFourPoints'),CANDIDATE,{}, {})
 def capture(self,body,case):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.image_size);e.mem_write(BASE,self.image);e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM));e.mem_map(STACK&~4095,4096)
  mode=case.get('mode','ordinary');camera=case.get('camera',CAMERA)
  def allowed(a,n):return RAM<=a and a+n<=END
  def put64(a,v):
   if allowed(a,8):e.mem_write(a,struct.pack('<Q',v))
  put64(camera+0x28,case.get('angle',bits(0)));put64(camera+0x68,case.get('x',bits(20.5)));put64(camera+0x70,case.get('z',bits(-7.25)))
  for i in range(4):put64(camera+0xf0+8*i,case.get('local_x',[bits(v) for v in [2.,-3.,4.,8.]])[i]);put64(camera+0x110+8*i,case.get('local_z',[bits(v) for v in [-5.,7.,-9.,11.]])[i])
  if mode=='readonly':e.mem_protect((camera+0x138)&~4095,4096,UC_PROT_READ)
  scale=case.get('scale',bits(2));scale_words=(scale&0xffffffff,scale>>32);e.mem_write(STACK,words(STOP,camera,*scale_words));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  control=case.get('control',0x37f);depth=case.get('depth',0);e.reg_write(UC_X86_REG_FPCW,control)
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|case.get('sticky',0))
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  trace=[]
  def access(uc,kind,a,size,value,op):
   if not RAM<=a<END:return
   if op=='r':value=int.from_bytes(uc.mem_read(a,size),'little')
   trace.append((op,a,size,value&((1<<(8*size))-1)))
   if mode=='mutate-old-x' and op=='r' and a==camera+0x6c:e.mem_write(camera+0x68,struct.pack('<I',0x12345678))
   if mode=='change-later-point' and op=='w' and a==camera+0x138:e.mem_write(camera+0xf0+8,struct.pack('<d',123.25))
   if mode=='change-old-position' and op=='w' and a==camera+0x138:e.mem_write(camera+0x68,struct.pack('<dd',400.,800.))
  e.hook_add(UC_HOOK_MEM_READ,access,'r');e.hook_add(UC_HOOK_MEM_WRITE,access,'w')
  faults=execute(e,ENTRY if body is None else CANDIDATE,(camera,*scale_words))
  fp=[e.reg_read(UC_X86_REG_FPCW)]
  if not faults:fp += [e.reg_read(UC_X86_REG_FPSW)&0x383f,e.reg_read(UC_X86_REG_FPTAG),[e.reg_read(UC_X86_REG_FP7-i) for i in range(depth)]]
  return dict(final=dict(faults=faults,memory=memory_digest(e, RAM, END-RAM),shared_image=memory_digest(e, BASE, self.image_size),fp=fp),accesses=trace)
 def cases(self):
  controls=[0x7f|pc|rc<<10 for pc,rc in product([0,0x200,0x300],range(4))]
  angles=[bits(a) for a in [0.,-0.,0.5,1.,-1.,3.141592653589793,2**63-1024.,2**63,1.e100,float('inf'),-float('inf')]]+[0x7ff8000000000042,0x7ff0000000000042,1]
  cases=[dict(angle=a,scale=bits(s),control=cw,depth=d) for a,s,cw,d in product(angles,[0.,1.,2.,-1.,0.5],controls,[0,2])]
  raw=[bits(0),bits(-0.),bits(1),bits(-1),bits(float('inf')),bits(-float('inf')),0x7ff8000000000042,0x7ff0000000000042,1,0x8000000000000001,0x7fefffffffffffff]
  for v,cw in product(raw,controls):
   cases += [dict(x=v,z=v,angle=bits(1),control=cw),dict(scale=v,angle=bits(0.5),control=cw),dict(local_x=[v]*4,local_z=[v]*4,angle=bits(1),control=cw)]
  # Different NaN payloads/signs exercise operand selection as well as flags.
  nans=[0x7ff8000000000042,0xfff8000000000042,0x7ff0000000000042,0xfff0000000000042]
  for a,b,cw,d in product(nans,nans,controls,[0,2]):
   cases += [dict(angle=bits(1),x=a,z=b,scale=b,local_x=[a,b,a,b],local_z=[b,a,b,a],control=cw,depth=d),dict(angle=a,scale=b,local_x=[a,b,a,b],local_z=[b,a,b,a],control=cw,depth=d)]
  cases += [dict(camera=CAMERA+n,angle=bits(1),control=cw,depth=d) for n,cw,d in product([1,3,4,7],controls,[0,2])]
  # Original-derived cancellation: binary64 rounding of the rotated value loses the residual.
  boundary={'x': 13840532992124757854, 'z': 0, 'angle': 4607182418800017408, 'local_x': [4621256167635550208, 4621256167635550208, 4621256167635550208, 4621256167635550208], 'local_z': [0, 0, 0, 0], 'scale': 4611686018427387904}
  cases += [dict(boundary,control=cw,depth=d) for cw,d in product(controls,[0,2])]
  # Deterministic varied finite inputs, independent of any candidate result.
  state=0xfee0
  def finite(lo,hi):
   nonlocal state
   state=(1664525*state+1013904223)&0xffffffff;low=state
   state=(1664525*state+1013904223)&0xffffffff;high=state
   exponent=lo+(high%(hi-lo+1))
   return ((high&0x80000000)<<32)|(exponent<<52)|((high&0xfffff)<<32)|low
  for unused in range(48):
   c=dict(angle=finite(0x3f0,0x402),x=finite(0x3e0,0x420),z=finite(0x3e0,0x420),scale=finite(0x3e0,0x410),local_x=[finite(0x3c0,0x450) for i in range(4)],local_z=[finite(0x3c0,0x450) for i in range(4)])
   cases += [dict(c,control=cw,depth=d) for cw,d in product(controls,[0,2])]
  cases += [dict(mode=m,control=cw) for m,cw in product(['readonly','mutate-old-x','change-later-point','change-old-position'],controls)]
  cases += [dict(camera=p,control=cw) for p,cw in product([0,RAM-0x68,END-0x78,END-0x138,END-0x180,END-0x1a0,END-4,0xfffffff0],controls)]
  cases += [dict(sticky=s,depth=d,angle=bits(1)) for s,d in product([1,4,0x20,0x3f],[0,1,2])]
  return cases
 def compare(self,variants):return [row(str(i)+':'+json.dumps(c,sort_keys=True),self.capture(None,c),{n:self.capture(body,c) for n,body in variants.items()}) for i,c in enumerate(self.cases())]
