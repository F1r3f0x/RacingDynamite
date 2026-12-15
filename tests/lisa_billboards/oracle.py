"""Compare complete billboard producers with authenticated original data and x87 ABI."""
import json,struct
from itertools import product
from random import Random
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_MEM
from unicorn import (Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_READ,
 UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UC_PROT_READ)
from unicorn.x86_const import (UC_X86_REG_EIP,UC_X86_REG_ESP,UC_X86_REG_EFLAGS,
 UC_X86_REG_FPCW,UC_X86_REG_FPSW,UC_X86_REG_FPTAG,UC_X86_REG_FP7)
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,row,words
from font_scan.contract import FTOL,locked_conversion
from windows_tracking import load_target
RAM,END=0x760000,0x780000
VERTICES,POLYGON,OBJECT,CURSOR,PACKET,BUCKETS=0x761000,0x762000,0x763000,0x764000,0x765000,0x768000
CAMERA,MIPS,LOOKUP=0x76e000,0x76f020,0x776000
CALLER,CALLER_SIZE,CALLER_SHA=0x44c1f0,239,'0b26267f0070d184b76b16662b70832e01263e7dbb759af2ef580b83e948b8b4'
SPECS={0x4d0f0:('Lisa_EmitPolygon4D0F0',318,7,'e1e5d0dd509422ac6e0f6a47f812c2fbdebc6508e001ef0be03e0b4cde8dd828'),
 0x4d230:('Lisa_EmitPolygon4D230',355,8,'7cb57d5d7bf2b8ed3d5398de5cd72849b8395d8c2fa34e265dde48a7032703ba')}
COMMON={'_g_lisaScenePolygon':0x50dddc,'_g_lisaSceneVertices':0x50dd8c,
 '_g_lisaSceneCommandCursor':0x4cdc84,'_g_lisaSceneMipBinding':0x4cdc28,
 '_g_lisaSceneActiveObject':0x50dd28,'_g_lisaDepthBuckets':0x63b5e8,'_g_lisaBillboardDepthScale':0x47aea8}
SIZE='?billboardSize@?1??Lisa_EmitPolygon4D0F0@@9@9'
WIDTH='?billboardWidth@?1??Lisa_EmitPolygon4D230@@9@9'
HEIGHT='?billboardHeight@?1??Lisa_EmitPolygon4D230@@9@9'
CONSTANTS={SIZE:(0x47aea4,words(0x40800000)),WIDTH:(0x47aeb0,words(0x3b81848e)),
 HEIGHT:(0x47aeb8,struct.pack('<Q',0x3f73be5a4707089e)),
 '_g_lisaBillboardDepthScale':(0x47aea8,struct.pack('<Q',0x4006666666666666))}

class Oracle:
 def __init__(self,root,rva):
  self.rva=rva;self.name,self.extent,self.slot,expected=SPECS[rva]
  self.data_targets=dict(COMMON)
  if self.slot==7:self.data_targets.update({'_g_lisaActiveShadeTable':0x63b5f0,SIZE:0x47aea4})
  else:self.data_targets.update({'_g_pLisaShadeTable63C5F4':0x63c5f4,'_g_lisaCamera':0x63c5f0,WIDTH:0x47aeb0,HEIGHT:0x47aeb8})
  self.target,raw=load_target(root);p=pefile.PE(data=raw);assert p.OPTIONAL_HEADER.ImageBase==BASE
  assert digest(raw)==self.target['sha256'].lower() and digest(p.get_data(rva,self.extent))==expected
  mapping=json.loads((root/'decomp/matching.json').read_bytes())['global_symbols']
  assert all(mapping[n]['va']==a for n,a in self.data_targets.items())
  for n,(a,bits) in CONSTANTS.items():assert p.get_data(a-BASE,len(bits))==bits
  decoder=Cs(CS_ARCH_X86,CS_MODE_32);decoder.detail=True;first=[];calls=[]
  for ins in decoder.disasm(p.get_data(rva,self.extent),BASE+rva):
   for operand in ins.operands:
    if operand.type==CS_OP_MEM and operand.mem.base==operand.mem.index==0:
     a=operand.mem.disp&0xffffffff
     if a not in first:first.append(a)
   if ins.mnemonic=='call':calls.append(ins.op_str)
  roles=('_g_lisaScenePolygon','_g_lisaSceneVertices','_g_lisaSceneCommandCursor',SIZE,
    '_g_lisaActiveShadeTable','_g_lisaBillboardDepthScale','_g_lisaSceneMipBinding',
    '_g_lisaSceneActiveObject','_g_lisaDepthBuckets') if self.slot==7 else (
    '_g_lisaScenePolygon','_g_lisaSceneVertices','_g_lisaSceneCommandCursor','_g_pLisaShadeTable63C5F4',
    WIDTH,'_g_lisaCamera',HEIGHT,'_g_lisaBillboardDepthScale','_g_lisaSceneMipBinding',
    '_g_lisaSceneActiveObject','_g_lisaDepthBuckets')
  assert first==[self.data_targets[n] for n in roles],first
  assert calls==[hex(FTOL)]*3
  assert digest(p.get_data(CALLER-BASE,CALLER_SIZE))==CALLER_SHA
  assert struct.unpack('<I',p.get_data(0x9c8e0+self.slot*4,4))[0]==BASE+rva
  assert p.get_data(0x4c27b,10)==bytes.fromhex('0fbe28ff14ade0c84900')
  self.image=p.get_memory_mapped_image();self.size=p.OPTIONAL_HEADER.SizeOfImage
  self.targets={'__ftol':FTOL};self.runtime=locked_conversion(root,self.image)

 def capture(self,body,case,*,return_engine=False):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
  e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM))
  def put(a,v):e.mem_write(a,words(v))
  values=dict(_g_lisaScenePolygon=case.get('polygon',POLYGON),_g_lisaSceneVertices=case.get('vertices',VERTICES),
   _g_lisaSceneCommandCursor=case.get('cursor',CURSOR),_g_lisaSceneMipBinding=case.get('mips',MIPS),
   _g_lisaSceneActiveObject=case.get('object',OBJECT),_g_lisaDepthBuckets=case.get('buckets',BUCKETS),
   _g_lisaActiveShadeTable=case.get('lookup',LOOKUP),_g_pLisaShadeTable63C5F4=case.get('lookup',LOOKUP+4096),
   _g_lisaCamera=case.get('camera',CAMERA))
  for n,a in self.data_targets.items():
   if n not in CONSTANTS:put(a,values[n])
  e.mem_write(VERTICES,words(case.get('x',54321),case.get('y',87654),case.get('z',2500)))
  poly=(case.get('opcode',0xa5a50000|self.slot),case.get('index',0),case.get('u0',-30),case.get('v0',17),
   case.get('u1',50),case.get('v1',-39),case.get('texture_offset',0x1010),case.get('width',625),case.get('height',1875))
  e.mem_write(POLYGON,words(*poly));e.mem_write(OBJECT+30,struct.pack('<h',case.get('material',0)))
  put(CURSOR,case.get('packet',PACKET));put(CAMERA+0x84,case.get('projection_y',207))
  put(MIPS-20,case.get('texture_base',0x12340000))
  e.mem_write(BUCKETS-4,b''.join(words(0xb0000000+i*4) for i in range(6002)))
  for a,v in case.get('overrides',()):put(a,v)
  e.mem_map(STACK&~4095,4096);put(STACK,STOP);e.reg_write(UC_X86_REG_ESP,STACK)
  e.reg_write(UC_X86_REG_EFLAGS,0x202);control=case.get('control',0x37f);depth=case.get('fp_depth',0)
  e.reg_write(UC_X86_REG_FPCW,control)
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|case.get('sticky',0))
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  if body is not None:
   assert len(body)<4096;e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  for p in case.get('readonly',()):e.mem_protect(p,4096,UC_PROT_READ)
  accesses=[];faults=[];conversions=[]
  def access(uc,kind,address,size,value,op):
   if op=='read':value=int.from_bytes(uc.mem_read(address,size),'little')
   accesses.append((op,address,size,value&((1<<(size*8))-1)))
  def convert(uc,pc,size,data):conversions.append(1);accesses.append(('convert',len(conversions)))
  e.hook_add(UC_HOOK_CODE,convert,begin=FTOL,end=FTOL)
  for start,end in ((BASE,BASE+self.size-1),(RAM,END-1)):
   e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=start,end=end);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=start,end=end)
  def fault(uc,kind,address,size,value,data):faults.append((kind,address,size));return False
  e.hook_add(UC_HOOK_MEM_INVALID,fault)
  try:e.emu_start(BASE+self.rva if body is None else CANDIDATE,STOP,count=40000)
  except UcError:
   if not faults:raise
  returned=e.reg_read(UC_X86_REG_EIP)==STOP
  if returned:
   assert not faults and e.reg_read(UC_X86_REG_ESP)==STACK+4
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   assert e.reg_read(UC_X86_REG_FPCW)==control
   assert e.reg_read(UC_X86_REG_FPTAG)==0xffff>>(2*depth) and (e.reg_read(UC_X86_REG_FPSW)>>11)&7==(8-depth)%8
   for i in range(depth):assert e.reg_read(UC_X86_REG_FP7-i)==(0xc000000000000000,0x3fff+i)
  else:assert faults,'instruction limit'
  fp=(e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x383f,e.reg_read(UC_X86_REG_FPTAG)) if returned else None
  result=dict(final=dict(returned=returned,faults=faults,fp=fp,
   pe=digest(e.mem_read(BASE,self.size)),ram=digest(e.mem_read(RAM,END-RAM))),accesses=accesses)
  return (result,e) if return_engine else result

 def cases(self):
  cases=[dict(z=z,material=m) for z,m in product((0,199,200,201,202,203,204,255,256,400,1000,2500,
   34000,35000,0x7fffffff,0x80000000,0x3fffffff,1533916891),(-32768,-1,0,99,100,210,32767))]
  cases += [dict(z=z,width=w,height=h,control=pc|rc) for z,w,h,pc,rc in product(
   (201,204,1000,2500),(1,625,2500,0x7fffffff),(-1875,0,0x7fffffff),(0x7f,0x27f,0x37f),(0,0x400,0x800,0xc00))]
  if self.slot==8:
   cases += [dict(projection_y=y,width=w,height=h,control=pc|rc) for y,w,h,pc,rc in product(
    (-0x80000000,-32768,-1,0,1,207,32767,0x7fffffff),(1,625,0x7fffffff),(1,-1875),(0x7f,0x27f,0x37f),(0,0x400,0x800,0xc00))]
  cases += [dict(u0=a,u1=b,v0=b,v1=a) for a,b in product((0,1,-1,0x7fffffff,0x80000000),repeat=2)]
  cases += [dict(fp_depth=n,sticky=sticky) for n,sticky in product((0,1,2),(0,1,0x20,0x3f))]
  aliases=(VERTICES,VERTICES+4,VERTICES+8,POLYGON,POLYGON+4,POLYGON+8,POLYGON+16,
   OBJECT+2,OBJECT+10,CURSOR,BUCKETS-4,CAMERA+0x50,MIPS-20,
   COMMON['_g_lisaScenePolygon'],COMMON['_g_lisaSceneCommandCursor'],COMMON['_g_lisaSceneMipBinding'],
   0x63b5f0-48,0x63c5f4-48,0x47aea4-36,0x47aea8-64,0x47aeb0-36,0x47aeb8-52)
  cases += [dict(packet=p) for p in aliases]
  cases += [dict(**{n:v}) for n in ('polygon','vertices','cursor','packet','object','mips','camera') for v in (0,END-4,0xfffffff0)]
  cases += [dict(readonly=[p]) for p in (PACKET,CURSOR,BUCKETS,0x50d000,0x4cd000)]
  cases += [dict(polygon=END-n) for n in (8,12,16,20,24,28,32,36)]
  cases += [dict(index=i) for i in (-1,0x40000000,0x80000000,0xaaaaaaaa)]
  # These integer quotients distinguish an extended ratio from a binary64 spill.
  if self.slot==7:
   boundaries=((201,201),(204,51),(205,205),(206,103),(207,207),(209,209),
               (212,53),(214,107),(216,54),(219,219),(220,165),(222,111))
   cases += [dict(z=z,width=w,height=-w,control=pc|rc) for (z,w),pc,rc in product(
    boundaries,(0x7f,0x27f,0x37f),(0,0x400,0x800,0xc00))]
  cases += [dict(packet=p,readonly=[0x47a000]) for p in (0x47aea4-36,0x47aea8-64,0x47aeb0-36,0x47aeb8-52)]
  rng=Random(self.rva)
  cases += [dict(z=rng.getrandbits(31)+201,width=rng.getrandbits(32),height=rng.getrandbits(32),
   x=rng.getrandbits(32),y=rng.getrandbits(32),u0=rng.getrandbits(32),u1=rng.getrandbits(32),
   v0=rng.getrandbits(32),v1=rng.getrandbits(32),projection_y=rng.getrandbits(32),material=rng.randrange(-32768,32768)) for i in range(128)]
  return cases

 def compare(self,bodies):
  return [row(str(i)+':'+json.dumps(c,sort_keys=True),self.capture(None,c),
   {n:self.capture(body,c) for n,body in bodies.items()}) for i,c in enumerate(self.cases())]
