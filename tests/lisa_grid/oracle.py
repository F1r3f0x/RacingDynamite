"""Spatial-grid allocation and shared-publication differential controls."""
import hashlib,struct
from itertools import product
from pathlib import Path
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID
from unicorn.x86_const import *
from windows_tracking import load_target
from matching_core import Coff
from port_leaf_contract import bind_body
from memory_digest import memory_digest
from table_init.contract import words,digest,row,PRESERVED,VALUES
ENTRY,CANDIDATE,CALLOC,STACK,STOP=0x446ca0,0x740000,0x4692c0,0x900800,0x920000
ROOT,GRID,SLOTS,OBJECTS,ALT=0x770100,0x780100,0x790100,0x7a0100,0x7b0100
DATA={'_g_lisaWorldWidth':0x63c608,'_g_lisaWorldHeight':0x63c60c,'_g_lisaGridColumns':0x63c5b8,'_g_lisaGridCells':0x63b5ec,'_g_lisaFreeObjectSlots':0x63c5c0,'_g_lisaOwnedAllocationCount':0x63c5d4,'_g_lisaOwnedAllocations':0x63c5d0,'_g_lisaSpatialObjects':0x63c5dc,'_g_lisaNextFreeObjectSlot':0x63c5e8}
SHA='ca772f7e95767b59526b76066e1ad804e0f8a502188f6cf13e0ecbd043e61618'
class GridOracle:
 def __init__(self,root):
  self.root=root;self.target,raw=load_target(root);p=pefile.PE(data=raw);self.image=p.get_memory_mapped_image();self.size=p.OPTIONAL_HEADER.SizeOfImage
  assert p.OPTIONAL_HEADER.ImageBase==0x400000 and digest(p.get_data(ENTRY-0x400000,230))==SHA
  self.bindings=DATA;self.targets={'_calloc':CALLOC}
 def linked_body(self,raw):return bind_body(Coff(raw).function('_Lisa_InitSpatialGrid'),CANDIDATE,self.targets,self.bindings)
 def observe(self,code,width=2000,height=2000,count=11,mode='ordinary'):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(0x400000,self.size);e.mem_write(0x400000,self.image)
  e.mem_map(0x770000,0x50000);e.mem_write(0x770000,b'\xa5'*0x50000)
  e.mem_map(0x900000,0x1000);e.mem_write(STACK,words(STOP,width,height,count));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
  if code is not None:e.mem_map(CANDIDATE,0x1000);e.mem_write(CANDIDATE,code)
  def put(a,v):e.mem_write(a,words(v))
  def get(a):return struct.unpack('<I',e.mem_read(a,4))[0]
  for a in DATA.values():put(a,0x12345678)
  put(DATA['_g_lisaOwnedAllocationCount'],0xfffffffe if mode=='owned-wrap' else 2)
  root=DATA['_g_lisaGridCells']-8 if mode=='alias-owned-grid' else 0x77fff4 if mode=='fault-owned-second' else ROOT
  put(DATA['_g_lisaOwnedAllocations'],root)
  if mode=='fault-slots':e.mem_unmap(0x790000,0x10000)
  trace=[];faults=[];calls=[]
  def access(uc,kind,a,size,value,op):
   if not (0x63b5e0<=a<0x63c620 or 0x770000<=a<0x7c0000):return
   if op=='r':value=int.from_bytes(uc.mem_read(a,size),'little')
   trace.append((op,a,size,value&((1<<(size*8))-1)))
   if mode=='redirect-owned-on-object-publication' and op=='w' and a==DATA['_g_lisaSpatialObjects']:put(DATA['_g_lisaOwnedAllocations'],ALT)
  e.hook_add(UC_HOOK_MEM_READ,access,'r');e.hook_add(UC_HOOK_MEM_WRITE,access,'w')
  def allocate(uc,a,size,unused):
   n=len(calls);esp=uc.reg_read(UC_X86_REG_ESP);args=(get(esp+4),get(esp+8));calls.append(args);trace.append(('calloc',*args))
   if mode=='late-count-first' and n==0:put(STACK+12,7)
   if mode=='late-count-last' and n==2:put(STACK+12,7)
   if mode=='redirect-globals' and n==2:put(DATA['_g_lisaGridCells'],ALT);put(DATA['_g_lisaFreeObjectSlots'],ALT+0x1000)
   if mode=='redirect-owned' and n==2:put(DATA['_g_lisaOwnedAllocations'],ALT);put(DATA['_g_lisaOwnedAllocationCount'],4)
   failed= mode=='fail-all' or mode=='fail-'+str(n+1)
   uc.reg_write(UC_X86_REG_EAX,0 if failed else (GRID,SLOTS,OBJECTS)[n])
  e.mem_write(CALLOC,b'\xc3');e.hook_add(UC_HOOK_CODE,allocate,begin=CALLOC,end=CALLOC)
  def fault(uc,kind,a,size,value,_):faults.append((kind,a,size));return False
  e.hook_add(UC_HOOK_MEM_INVALID,fault)
  # First owned store succeeds at 0x77fffc; second crosses into an unmapped page.
  if mode=='fault-owned-second':e.mem_unmap(0x780000,0x1000)
  try:e.emu_start(ENTRY if code is None else CANDIDATE,STOP,count=200000)
  except UcError:
   if not faults:raise
  if not faults:
   assert e.reg_read(UC_X86_REG_EIP)==STOP and e.reg_read(UC_X86_REG_ESP)==STACK+4
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
  # Only externally visible memory; compiler-private stack/frame is deliberately excluded.
  chunks=[]
  for start,size in ((0x770000,0x10000),(0x780000,0x10000),(0x790000,0x10000),(0x7a0000,0x10000),(0x7b0000,0x10000)):
   if mode=='fault-slots' and start==0x790000:continue
   if mode=='fault-owned-second' and start==0x780000:start+=0x1000;size-=0x1000
   chunks.append(memory_digest(e, start, size))
  final=dict(result=None if faults else e.reg_read(UC_X86_REG_EAX),faults=faults,calls=calls,globals={n:get(a) for n,a in DATA.items()},memory=chunks,shared_region=memory_digest(e, 0x63b5e0, 0x1040),arguments=[get(STACK+i*4) for i in range(4)])
  if code is None:
   assert len(calls)==3
   if mode.startswith('fail-'):assert final['result']==0xffffffff
   if mode=='ordinary':
    assert final['result']==0 and final['globals']['_g_lisaOwnedAllocationCount']==5
    def signed(v):return v if v<0x80000000 else v-0x100000000
    def cells(v):v=signed((v+255)&0xffffffff);return (abs(v)//256)*(-1 if v<0 else 1)
    assert calls==[((cells(width)*cells(height))&0xffffffff,4),((count+5)&0xffffffff,4),(count,42)]
    assert get((SLOTS+count*4)&0xffffffff)==0xffffffff
    if signed(count)>0:assert all(get(SLOTS+4*i)==OBJECTS+42*i for i in range(count))
  return dict(final=final,accesses=trace)
 def compare(self,variants):
  dimensions=[0,1,255,256,257,2000,51200,-1,-255,-256,-511,-512,-513,0x7fffff00,0x7fffffff,0x80000000]
  cases=[(w,h,n,'ordinary') for w,h,n in product(dimensions,dimensions,[0,1,11])]
  cases += [(51200,51200,1500,'ordinary')]
  cases += [(2000,2000,n,m) for n,m in product([0,1,7,11,0xffffffff,0x80000000,0xfffffffb],['fail-1','fail-2','fail-3','fail-all','late-count-first','late-count-last','redirect-globals','redirect-owned','owned-wrap','alias-owned-grid','redirect-owned-on-object-publication','fault-slots','fault-owned-second'])]
  cases += [(2000,2000,n,'ordinary') for n in [0xffffffff,0x80000000,0xfffffffb]]
  return [row(str(args),self.observe(None,*args),{k:self.observe(c,*args) for k,c in variants.items()}) for args in cases]
