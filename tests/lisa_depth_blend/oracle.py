"""Compare the complete depth-blend helper with the authenticated Windows body."""
import json
import struct
from itertools import product
from random import Random

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32, CS_OP_MEM
from unicorn import (Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,
                     UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UC_PROT_READ)
from unicorn.x86_const import (UC_X86_REG_EIP,UC_X86_REG_ESP,UC_X86_REG_EFLAGS,
    UC_X86_REG_FPCW,UC_X86_REG_FPSW,UC_X86_REG_FPTAG,UC_X86_REG_FP7)
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,row,words
from font_scan.contract import FTOL,locked_conversion
from windows_tracking import load_target

RAM,END=0x760000,0x780000
VERTICES,POLYGON,OBJECT,CURSOR,PACKET,BUCKETS=(0x761000,0x762000,0x763000,0x764000,0x765000,0x768000)
CAMERA,MIPS,LOOKUP=0x76e000,0x76f020,0x776000
RVA,NAME,EXTENT=0x4cb20,'Lisa_EmitDepthBlendTriangle',989
SHA='ea8aaf53b5fdd73799f20fc8f4ac11d9962be2605f7e38c648d8edcfe952ad54'
DATA={'_g_lisaScenePolygon':0x50dddc,'_g_lisaSceneVertices':0x50dd8c,
 '_g_lisaSceneCommandCursor':0x4cdc84,'_g_lisaSceneActiveObject':0x50dd28,
 '_g_lisaDepthBuckets':0x63b5e8,'_g_lisaRasterClipLeftFixed':0x49ca2c,
 '_g_lisaRasterClipRightBound':0x49ca34,'_g_lisaRasterClipTopBound':0x49ca30,
 '_g_lisaRasterClipBottomBound':0x49ca38,'_g_lisaSceneOrientationMask':0x49c9a8,
 '_g_lisaCamera':0x63c5f0,'_g_lisaSceneDepthBlendStep':0x47aea0,
 '_g_lisaSceneMipBinding':0x4cdc28}

class Oracle:
 def __init__(self,root):
  self.rva=RVA;self.name=NAME;self.extent=EXTENT;self.data_targets=dict(DATA)
  target,raw=load_target(root);self.target=target;p=pefile.PE(data=raw)
  assert digest(raw)==target['sha256'].lower() and p.OPTIONAL_HEADER.ImageBase==BASE
  assert digest(p.get_data(RVA,EXTENT))==SHA
  assert p.get_data(DATA['_g_lisaSceneDepthBlendStep']-BASE,4)==words(0x3b888889)
  mapping=json.loads((root/'decomp/matching.json').read_bytes())['global_symbols']
  assert all(mapping[name]['va']==address for name,address in DATA.items())
  decoder=Cs(CS_ARCH_X86,CS_MODE_32);decoder.detail=True
  first=[];calls=[]
  for ins in decoder.disasm(p.get_data(RVA,EXTENT),BASE+RVA):
   for operand in ins.operands:
    if operand.type==CS_OP_MEM and operand.mem.base==operand.mem.index==0:
     address=operand.mem.disp&0xffffffff
     if address not in first:first.append(address)
   if ins.mnemonic=='call':calls.append(ins.op_str)
  roles=('_g_lisaScenePolygon','_g_lisaSceneVertices','_g_lisaRasterClipLeftFixed',
   '_g_lisaRasterClipRightBound','_g_lisaRasterClipTopBound','_g_lisaRasterClipBottomBound',
   '_g_lisaSceneOrientationMask','_g_lisaSceneCommandCursor','_g_lisaSceneActiveObject',
   '_g_lisaCamera','_g_lisaSceneDepthBlendStep','_g_lisaSceneMipBinding','_g_lisaDepthBuckets')
  assert first==[DATA[n] for n in roles],first
  assert calls==[hex(FTOL)]*3,calls
  self.image=p.get_memory_mapped_image();self.size=p.OPTIONAL_HEADER.SizeOfImage
  self.targets={'__ftol':FTOL};self.runtime=locked_conversion(root,self.image)

 def capture(self,body,case,*,return_engine=False):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image)
  e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM))
  def put(a,v):e.mem_write(a,words(v))
  values=dict(_g_lisaScenePolygon=case.get('polygon',POLYGON),_g_lisaSceneVertices=case.get('vertices',VERTICES),
   _g_lisaSceneCommandCursor=case.get('cursor',CURSOR),_g_lisaSceneActiveObject=case.get('object',OBJECT),
   _g_lisaDepthBuckets=case.get('buckets',BUCKETS),_g_lisaRasterClipLeftFixed=case.get('left',0),
   _g_lisaRasterClipRightBound=case.get('right',4096),_g_lisaRasterClipTopBound=case.get('top',0),
   _g_lisaRasterClipBottomBound=case.get('bottom',4096),_g_lisaSceneOrientationMask=case.get('mask',0),
   _g_lisaCamera=case.get('camera',CAMERA),_g_lisaSceneDepthBlendStep=0x3b888889,
   _g_lisaSceneMipBinding=case.get('mips',MIPS))
  for n,a in DATA.items():put(a,values[n])
  coords=case.get('coords',(256,256,256,1280,1280,256))
  depths=(case.get('z0',2501),case.get('z1',2600),case.get('z2',2611))
  for i in range(3):
   for j,v in enumerate((coords[2*i],coords[2*i+1],depths[i])):put(VERTICES+i*12+j*4,v)
  poly=(case.get('opcode',0xa5a50012),case.get('index0',0),case.get('index1',1),case.get('index2',2),
        *case.get('uv',(0x12345678,0x87654321,0xffff0001,0x80000000,0x7fffffff,0x01020304)),
        case.get('texture_offset',0x1010))
  e.mem_write(POLYGON,words(*poly));e.mem_write(OBJECT+30,struct.pack('<h',case.get('material',0)))
  put(CURSOR,case.get('packet',PACKET));put(CAMERA+0x58,case.get('expanded',1))
  put(MIPS-20,case.get('texture_base',0x12340000))
  e.mem_write(BUCKETS,b''.join(words(0xb0000000+i*4) for i in range(6000)))
  for a,v in case.get('overrides',()):put(a,v)
  args=(case.get('lookup',LOOKUP),case.get('bias',0))
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP,*args));e.reg_write(UC_X86_REG_ESP,STACK)
  e.reg_write(UC_X86_REG_EFLAGS,0x202);control=case.get('control',0x37f);fp_depth=case.get('fp_depth',0)
  e.reg_write(UC_X86_REG_FPCW,control)
  for i in range(fp_depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*fp_depth));e.reg_write(UC_X86_REG_FPSW,((8-fp_depth)%8)<<11)
  for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
  if body is not None:
   assert len(body)<4096;e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  for page in case.get('readonly',()):e.mem_protect(page,4096,UC_PROT_READ)
  accesses=[];faults=[];conversions=[]
  def access(uc,kind,address,size,value,op):
   if op=='read':value=int.from_bytes(uc.mem_read(address,size),'little')
   accesses.append((op,address,size,value&((1<<(size*8))-1)))
  def conversion(uc,pc,size,data):
   conversions.append(1);accesses.append(('convert',len(conversions)))
  e.hook_add(UC_HOOK_CODE,conversion,begin=FTOL,end=FTOL)
  for start,end in ((BASE,BASE+self.size-1),(RAM,END-1)):
   e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=start,end=end)
   e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=start,end=end)
  def fault(uc,kind,address,size,value,data):faults.append((kind,address,size));return False
  e.hook_add(UC_HOOK_MEM_INVALID,fault)
  try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=40000)
  except UcError:
   if not faults:raise
  returned=e.reg_read(UC_X86_REG_EIP)==STOP
  if returned:
   assert not faults and e.reg_read(UC_X86_REG_ESP)==STACK+4
   assert tuple(e.reg_read(reg) for reg in PRESERVED)==VALUES
   assert not e.reg_read(UC_X86_REG_EFLAGS)&0x400
   assert e.reg_read(UC_X86_REG_FPCW)==control
   assert e.reg_read(UC_X86_REG_FPTAG)==0xffff>>(2*fp_depth)
   assert (e.reg_read(UC_X86_REG_FPSW)>>11)&7==(8-fp_depth)%8
   for i in range(fp_depth):assert e.reg_read(UC_X86_REG_FP7-i)==(0xc000000000000000,0x3fff+i)
  else:assert faults,'instruction limit'
  # At a memory fault the compiler may have different private live x87
  # temporaries. Compare the first fault and shared-memory prefix there;
  # control/status/stack preservation is a returning caller ABI contract.
  fp=(e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x383f,e.reg_read(UC_X86_REG_FPTAG)) if returned else None
  result=dict(final=dict(returned=returned,faults=faults,fp=fp,
   pe=digest(e.mem_read(BASE,self.size)),ram=digest(e.mem_read(RAM,END-RAM))),accesses=accesses)
  return (result,e) if return_engine else result

 def cases(self):
  shapes=((256,256,256,1280,1280,256),(256,256,1280,256,256,1280),
   (256,256,512,512,1280,1280),(256,256,256,256,256,256),
   (-1024,256,-1024,1280,-256,256),(4352,256,4352,1280,5120,256),
   (256,-1024,256,-256,1280,-1024),(256,4352,256,5120,1280,4352),
   (-256,256,256,1280,1280,256),(0,0,0,4096,4096,0),
   (0x80000000,0,0,0x7fffffff,0x7fffffff,0x80000000))
  cases=[dict(coords=xy,mask=mask,material=m) for xy,mask,m in product(shapes,(0,-1,1,0x80000000),(0,100))]
  # Exact branch thresholds, material classes, opcode exclusion and camera gate.
  zs=((200,200,200),(200,200,201),(199,199,199),(-1,301,301),
   (2559,2560,2560),(2560,2560,2560),(2560,2560,2576),(3840,3840,3840),
   (3840,3840,3856),(31999,32000,32001),(0x7fffffff,0x7fffffff,603),
   (0x80000000,0x80000000,601),(0x60000000,0x10000000,0x10000000),
   (1082809902,2565,3212162525))
  cases += [dict(z0=a,z1=b,z2=c,material=m,opcode=op,expanded=x,bias=bias)
   for (a,b,c),m,op,x,bias in product(zs,(-32768,-1,0,99,100,199,200,201,299,300,301,302,303,32767),
    (0x004c0012,0x004d0012),(0,1),(0,80))]
  for precision,rounding in product((0x7f,0x27f,0x37f),(0,0x400,0x800,0xc00)):
   for a,b,c in ((2501,2600,2611),(1082809902,2565,3212162525),(2560,2560,2576),(3840,3840,3840)):
    cases.append(dict(z0=a,z1=b,z2=c,control=precision|rounding))
  cases += [dict(fp_depth=n) for n in (1,2,3,4)]
  cases += [dict(bias=bias,z0=z,z1=z,z2=z,material=m) for bias,z,m in product(
   (-0x80000000,-0x7fffffff,-100000,0,80,100000,0x7fffffff),(201,2500,40000),(0,100))]
  aliases=(VERTICES,VERTICES+4,VERTICES+8,VERTICES+12,VERTICES+24,POLYGON,POLYGON+4,
   POLYGON+8,OBJECT+2,OBJECT+10,OBJECT+14,CURSOR,BUCKETS+4,CAMERA+0x48,MIPS-20,
   DATA['_g_lisaScenePolygon']-4,DATA['_g_lisaScenePolygon'],DATA['_g_lisaSceneCommandCursor'],
   DATA['_g_lisaDepthBuckets'],DATA['_g_lisaRasterClipLeftFixed'],DATA['_g_lisaSceneMipBinding'])
  cases += [dict(packet=p,z0=z,z1=z+1,z2=z+2) for p,z in product(aliases,(2000,2600,4000))]
  cases += [dict(cursor=DATA['_g_lisaSceneCommandCursor']-8,
   overrides=[(DATA['_g_lisaSceneCommandCursor']-8,PACKET)])]
  cases += [dict(index0=a,index1=b,index2=c) for a,b,c in
   ((2,1,0),(1,1,1),(0xffffffff,0,1),(0x40000000,0x40000001,0x40000002),
    (0x80000000,0x80000001,0x80000002),(0xaaaaaaaa,0xaaaaaaab,0xaaaaaaac))]
  cases += [dict(**{name:value}) for name in ('polygon','vertices','cursor','packet','object','buckets','camera','mips')
   for value in (0,0xfffffff0,END-4)]
  cases += [dict(readonly=[p]) for p in (PACKET,CURSOR,BUCKETS,DATA['_g_lisaScenePolygon']&~4095,
   DATA['_g_lisaSceneCommandCursor']&~4095)]
  cases += [dict(left=0x7fffffff),dict(right=0x80000000),dict(top=0x7fffffff),dict(bottom=0x80000000),
   dict(left=256,right=256,top=256,bottom=256)]
  rng=Random(RVA)
  cases += [dict(z0=rng.getrandbits(32),z1=rng.getrandbits(32),z2=rng.getrandbits(32),
   coords=[rng.getrandbits(32) for _ in range(6)],mask=rng.getrandbits(32),opcode=rng.getrandbits(32),
   left=0x80000000,right=0x7fffffff,top=0x80000000,bottom=0x7fffffff,
   material=rng.randrange(-32768,32768)) for _ in range(128)]
  return cases

 def compare(self,bodies):
  return [row(str(i)+':'+json.dumps(case,sort_keys=True),self.capture(None,case),
   {n:self.capture(body,case) for n,body in bodies.items()}) for i,case in enumerate(self.cases())]
