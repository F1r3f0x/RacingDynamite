"""Compare complete original/C handler selection, ordered publications and aliases."""
from itertools import product
from random import Random
import struct,json
import pefile
from unicorn import (Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,
                     UC_HOOK_MEM_INVALID,UC_PROT_READ)
from unicorn.x86_const import (UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EFLAGS,
                              UC_X86_REG_FPCW,UC_X86_REG_FPTAG)
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,row,words
from windows_tracking import load_target
ENTRY,SIZE,SHA=0x44b480,213,'d873db15908346f060b65ee79e51727e7918b2f20e3e330a1edeb7989f86cabe'
CALLER,CALLER_SIZE,CALLER_SHA=0x44c1f0,239,'0b26267f0070d184b76b16662b70832e01263e7dbb759af2ef580b83e948b8b4'
RAM,CAMERA,END=0x760000,0x760100,0x761000
G_CAMERA,TABLE,QUARTER,REMAINDER,EXPANSION,RESET=0x63c5f0,0x49c8e0,0x63b5e4,0x63c5f8,0x49c9b4,0x49c9ac
HANDLERS={'_Lisa_EmitDefaultTexturedBatch':0x44c2e0,'_Lisa_EmitAdaptiveTexturedBatch':0x44dc60,
 '_Lisa_EmitTexturedPolygonBatch':0x44bb90,'_Lisa_EmitAdaptivePerspectiveBatch':0x44e1b0,
 '_Lisa_EmitDefaultExtendedTexturedBatch':0x44d550,'_Lisa_EmitAdaptiveExtendedPerspectiveBatch':0x44e900,'_Lisa_EmitMipTexturedBatch':0x44c610}
class Oracle:
 targets={};runtime={}
 data_targets={**HANDLERS,'_g_lisaCamera':G_CAMERA,'_g_lisaScenePolygonDispatch':TABLE,
  '_g_lisaSceneDepthQuarter':QUARTER,'_g_lisaSceneDepthRemainder':REMAINDER,
  '_g_lisaTextureExpansionMode':EXPANSION,'_g_lisaSceneResetState':RESET}
 def __init__(self,root):
  self.target,raw=load_target(root);p=pefile.PE(data=raw)
  from pathlib import Path
  tracked={r['symbol_name']:r['rva'] for p in sorted((root/'tracking/records/functions').glob('*.jsonl')) for r in map(json.loads,p.read_text().splitlines()) if r}
  assert all(BASE+tracked[name[1:]]==address for name,address in HANDLERS.items())
  assert digest(p.get_data(ENTRY-BASE,SIZE))==SHA
  caller=p.get_data(CALLER-BASE,CALLER_SIZE);assert digest(caller)==CALLER_SHA
  self.calls=[CALLER+i for i in range(len(caller)-4) if caller[i]==0xe8 and CALLER+i+5+struct.unpack_from('<i',caller,i+1)[0]==ENTRY]
  assert self.calls==[CALLER+9]
  assert p.get_data(EXPANSION-BASE,4)==words(0x13131313)
  self.image=p.get_memory_mapped_image();self.size=p.OPTIONAL_HEADER.SizeOfImage
 def capture(self,body,case):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
  e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM))
  camera=case.get('camera',CAMERA)
  for a,v in ((QUARTER,0x12345678),(REMAINDER,0x9abcdef0),(EXPANSION,case.get('expanded',0)),(RESET,case.get('reset',0))):e.mem_write(a,words(v))
  for offset,value in ((0x88,case.get('depth',640)),(0x58,case.get('batch',1)),(0x68,0x11112222),(0x6c,0x33334444)):
   address=(camera+offset)&0xffffffff
   if BASE<=address<=BASE+self.size-4 or RAM<=address<=END-4:e.mem_write(address,words(value))
  e.mem_write(G_CAMERA,words(camera))
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP));e.reg_write(UC_X86_REG_ESP,STACK)
  e.reg_write(UC_X86_REG_EFLAGS,0x202);e.reg_write(UC_X86_REG_FPCW,0x37f);e.reg_write(UC_X86_REG_FPTAG,0xffff)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  for a in case.get('readonly',[]):e.mem_protect(a,4096,UC_PROT_READ)
  accesses=[];faults=[]
  def access(uc,_kind,address,size,value,op):
   if op=='read':value=int.from_bytes(uc.mem_read(address,size),'little')
   accesses.append((op,address,size,value&((1<<(size*8))-1)))
  for a,b in ((BASE,BASE+self.size-1),(RAM,END-1)):
   e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=a,end=b);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=a,end=b)
  def fault(_uc,kind,address,size,_value,_data):faults.append((kind,address,size));return False
  e.hook_add(UC_HOOK_MEM_INVALID,fault)
  try:e.emu_start(ENTRY if body is None else CANDIDATE,STOP,count=10000)
  except UcError:
   if not faults:raise
  returned=e.reg_read(UC_X86_REG_EIP)==STOP
  if returned:
   assert not faults and e.reg_read(UC_X86_REG_ESP)==STACK+4
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES
   assert not e.reg_read(UC_X86_REG_EFLAGS)&0x400
  else:assert faults,'instruction limit'
  assert e.reg_read(UC_X86_REG_FPCW)==0x37f and e.reg_read(UC_X86_REG_FPTAG)==0xffff
  return dict(final=dict(returned=returned,faults=faults,pe=digest(e.mem_read(BASE,self.size)),ram=digest(e.mem_read(RAM,END-RAM)),
      quarter=struct.unpack('<I',e.mem_read(QUARTER,4))[0],remainder=struct.unpack('<I',e.mem_read(REMAINDER,4))[0],
      slot17=struct.unpack('<I',e.mem_read(TABLE+68,4))[0],slot21=struct.unpack('<I',e.mem_read(TABLE+84,4))[0]),accesses=accesses)
 def cases(self):
  cases=[dict(depth=d,expanded=e,batch=b,reset=r) for d,e,b,r in product((0,1,-1,3,4,0x7fffffff,0x80000000),(0,1,-1,0x13131313,0x80000000),(0,1,-1),(0,1,-1))]
  cases.extend(dict(camera=p,expanded=e,reset=r) for p,e,r in product((CAMERA+1,G_CAMERA-0x68,QUARTER-0x88,REMAINDER-0x58,TABLE-0x58,QUARTER-0x68,RESET-0x68,EXPANSION-0x68),(0,1),(0,1)))
  cases.extend((dict(camera=0),dict(camera=0xfffffff0),dict(camera=END-0x88),dict(readonly=[QUARTER&~4095]),dict(readonly=[TABLE&~4095]),dict(readonly=[RAM])))
  rng=Random(ENTRY);cases.extend(dict(depth=rng.getrandbits(32),expanded=rng.getrandbits(32),batch=rng.getrandbits(32),reset=rng.getrandbits(32)) for _ in range(128))
  return cases
 def compare(self,bodies):
  return [row(str(i)+':'+str(case),self.capture(None,case),{name:self.capture(body,case) for name,body in bodies.items()}) for i,case in enumerate(self.cases())]
