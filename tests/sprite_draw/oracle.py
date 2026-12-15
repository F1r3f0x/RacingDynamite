"""Compare sprite coefficients, conversion ordering and the dispatch ABI."""
from itertools import product
from random import Random
import json
import struct
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_INVALID,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX,UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EFLAGS,
                               UC_X86_REG_FPCW,UC_X86_REG_FPSW,UC_X86_REG_FPTAG,UC_X86_REG_FP7)
from build_directplay_imports import archive_records
from matching_build import toolchain
from matching_core import Coff
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,row,words
from windows_tracking import load_target
ENTRY,FTOL,SUBMIT=0x4571b0,0x46950c,0x457370
REQUEST,COEFFICIENTS,ACTIVE,SCALE=0x4ba708,0x50ec10,0x50ebfc,0x47aed8
AREA,END,TRANSFORM=0x760000,0x761000,0x760100
class Oracle:
 targets={'__ftol':FTOL,'_Gfx_SubmitSpriteRequest':0x741000}
 data_targets={'_g_nativeSpriteRequest':REQUEST,'_g_nativeSpriteCoefficients':COEFFICIENTS,
               '_g_activeSpriteRequest':ACTIVE,'_g_nativeSpriteFixedScale':SCALE}
 def __init__(self,root):
  self.target,raw=load_target(root);pe=pefile.PE(data=raw)
  assert digest(pe.get_data(ENTRY-BASE,145))=='f2fe1b07e3a37fe080d3cfcaeadad8e3bae3d2ca326e16c4a99e6ac563e01dac'
  assert pe.get_data(SCALE-BASE,4)==struct.pack('<f',65536)
  assert pe.get_data(REQUEST-BASE,12)==bytes(12)
  assert pe.get_memory_mapped_image()[COEFFICIENTS-BASE:COEFFICIENTS-BASE+16]==bytes(16)
  assert pe.get_memory_mapped_image()[ACTIVE-BASE:ACTIVE-BASE+4]==bytes(4)
  pointers=[r.rva+BASE for b in pe.DIRECTORY_ENTRY_BASERELOC for r in b.entries if r.type==3 and struct.unpack('<I',pe.get_data(r.rva,4))[0]==ENTRY]
  assert pointers==[0x456eac]
  assert pe.get_data(0x56ea6,10)==b'\xc7\x05'+words(0x50ebbc,ENTRY)
  self.image=pe.get_memory_mapped_image();self.image_size=pe.OPTIONAL_HEADER.SizeOfImage
  relative='lib/LIBC.LIB';archive=(toolchain(root)/relative).read_bytes()
  assert digest(archive)==json.loads((root/'decomp/toolchain.lock.json').read_bytes())['files'][relative]
  member={offset:raw for offset,name,raw in archive_records(archive)}[848432]
  assert digest(member)=='5e43e666d1768c3996c9d8464bbf217819a8f34fc9e47e3d100da2192b65ad06'
  text,empty=Coff(member).sections
  assert not text['relocations'] and not empty['size']
  assert text['data']==self.image[FTOL-BASE:FTOL-BASE+39]
  self.runtime={'__ftol':('ftol.obj',text['data'])}
 def capture(self,body,case):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.image_size);e.mem_write(BASE,self.image)
  e.mem_map(AREA,END-AREA);e.mem_write(AREA,b'\x9a'*(END-AREA))
  e.mem_write(REQUEST,b'\xaf'*12);e.mem_write(COEFFICIENTS,b'\x8e'*16);e.mem_write(ACTIVE,words(0x12345678))
  ptr=case.get('transform',TRANSFORM)
  if AREA<=ptr<=END-8 or ptr in (REQUEST,COEFFICIENTS):e.mem_write(ptr,words(case.get('scale',0x3f800000),case.get('angle',0x3f800000)))
  args=(AREA+0x200,AREA+0x300,ptr)
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP,*args));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
  cw=case.get('cw',0x37f);depth=case.get('depth',0)
  e.reg_write(UC_X86_REG_FPCW,cw)
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  top,tags=(8-depth)%8,0xffff>>(2*depth)
  e.reg_write(UC_X86_REG_FPTAG,tags);e.reg_write(UC_X86_REG_FPSW,top<<11)
  if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  accesses,faults=[],[];conversions=0
  def access(uc,_kind,addr,size,value,op):
   if op=='read':value=int.from_bytes(uc.mem_read(addr,size),'little')
   accesses.append((op,addr,size,value&((1<<(size*8))-1)))
  def fault(uc,kind,addr,size,_value,_data):faults.append((kind,addr,size));return False
  def conversion(uc,_pc,_size,_data):
   nonlocal conversions
   conversions+=1;accesses.append(('convert',conversions))
   if case.get('change_angle') and conversions==1:uc.mem_write(TRANSFORM+4,words(0x40490fdb))
   if case.get('change_cosine') and conversions==3:uc.mem_write(COEFFICIENTS,words(0x11223344))
  def submit(uc,_pc,_size,_data):
   accesses.append(('submit',bytes(uc.mem_read(REQUEST,12)).hex(),bytes(uc.mem_read(COEFFICIENTS,16)).hex(),bytes(uc.mem_read(ACTIVE,4)).hex()))
   if case.get('child_change'):uc.mem_write(COEFFICIENTS,words(0x55667788))
  address=SUBMIT if body is None else self.targets['_Gfx_SubmitSpriteRequest']
  if body is not None:e.mem_map(address,4096)
  e.mem_write(address,b'\xc3');e.hook_add(UC_HOOK_CODE,submit,begin=address,end=address)
  e.hook_add(UC_HOOK_CODE,conversion,begin=FTOL,end=FTOL)
  regions=((REQUEST,12),(COEFFICIENTS,16),(ACTIVE,4),(SCALE,4),(AREA,END-AREA))
  for start,size in regions:
   e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=start,end=start+size-1);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=start,end=start+size-1)
  e.hook_add(UC_HOOK_MEM_INVALID,fault)
  try:e.emu_start(ENTRY if body is None else CANDIDATE,STOP,count=100000)
  except UcError:
   if not faults:raise
  returned=e.reg_read(UC_X86_REG_EIP)==STOP;state=None
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4
   assert tuple(e.reg_read(reg) for reg in PRESERVED)==VALUES
   assert e.reg_read(UC_X86_REG_FPCW)==cw
   assert e.reg_read(UC_X86_REG_FPSW)>>11&7==top
   assert e.reg_read(UC_X86_REG_FPTAG)==tags
   for i in range(depth):assert e.reg_read(UC_X86_REG_FP7-i)==(0xc000000000000000,0x3fff+i)
   state=(e.reg_read(UC_X86_REG_FPSW)&0x3f,top,tags)
  else:assert faults
  return dict(final=dict(returned=returned,faults=faults,eax=e.reg_read(UC_X86_REG_EAX) if returned else None,
                         state=state,conversions=conversions,contents=[digest(e.mem_read(a,s)) for a,s in regions]),accesses=accesses)
 def compare(self,bodies):
  cases=[{}, {'transform':0},{'transform':END-4},{'transform':END-8},{'transform':REQUEST},{'transform':COEFFICIENTS},
         {'change_angle':True},{'change_cosine':True},{'child_change':True}]
  scales=(0,0x80000000,0x3f800000,0xbf800000,0x3f000000,0x40000000,1,0x7f7fffff,0xff7fffff,
          0x7f800000,0xff800000,0x7fc01234,0x7f800001,0x4f000001,0x37800000,0x37c00000)
  angles=(0,0x80000000,0x3fc90fdb,0x40490fdb,0x40c90fdb,0x3f800000,0xbf800000,
          0x5f000000,0x5effffff,0x7f7fffff,0x7f800000,0xff800000,0x7fc01234,0x7f800001)
  cases.extend(dict(scale=s,angle=a) for s,a in product(scales,angles))
  for precision,rounding,angle in product((0x7f,0x27f,0x37f),(0,0x400,0x800,0xc00),angles[:7]):
   cases.append(dict(scale=0x3f8ccccd,angle=angle,cw=precision|rounding))
  for depth in (1,2,3,4,5):cases.append(dict(depth=depth,angle=0x40490fdb))
  rng=Random(ENTRY)
  cases.extend(dict(scale=rng.getrandbits(32),angle=rng.getrandbits(32),cw=(0x7f,0x27f,0x37f)[i%3]|((i%4)<<10)) for i in range(128))
  return [row(str(c),self.capture(None,c),{n:self.capture(b,c) for n,b in bodies.items()}) for c in cases]
