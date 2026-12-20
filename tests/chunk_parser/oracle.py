"""Private unexecuted parser differential draft v2; no acceptance implied."""
import json,struct
from itertools import product
from pathlib import Path
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UC_PROT_READ
from unicorn.x86_const import *
from matching_core import Coff
from memory_digest import memory_digest
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,words
from windows_tracking import load_target
from font_scan.contract import locked_conversion
RVA,SIZE,SHA=0x68300,2125,'ef8e5205a8ed9f781d5a3a8f15f2146aae732f2ec6733829a1339c5f5b3b4865'
RAM,END,INPUT,HEAP=0x770000,0x800000,0x780000,0x7e0000
TEXTURES,NAMES,ARRAYS,PARAMETERS,POINT_PARAMS=0x790000,0x791000,0x7a0000,0x7b0000,0x7b0100
STORAGE=[0x7b1000+i*0x2000 for i in range(6)]
HEAD,CURSOR,TEXTURE_HEAD,TEXTURE_APPEND=0x525bec,0x52560c,0x4baf14,0x4baf18
LISTS,COUNTS,OMIT,PREFIX,LINKS,APPEND,PRIMITIVE,POINT,SECONDARY,SCALE=0x5204e0,0x5255a0,0x525bf0,0x525694,0x52556c,0x5255c8,0x5256b8,0x525640,0x520450,0x47afdc
CALLS={'_Gfx_CopySecondaryResourceDescriptor':0x45f690,'_Gfx_SecondaryResourceOpNative':0x45f7b0,'_Gfx_PrimitiveResourceOpNative':0x460150,'_Gfx_CopyNamedPrimitiveDescriptor':0x460cf0,'_Gfx_NamedPrimitiveOpNative':0x460de0,'_Gfx_LoadTgaImageResource':0x4633a0,'_Gfx_AppendResourceId':0x4636b0,'_calloc':0x4692c0,'_free':0x4693b0}
REAL={'_ChunkInput_Enter':0x468b50,'_ChunkInput_Leave':0x468bb0,'_ChunkInput_HasRemaining':0x468c00,'_ChunkInput_ReadU32':0x468c50,'_ChunkInput_ReadF32':0x468c60,'__ftol':0x46950c}
PUBLIC={'_g_chunkOmitSecondary':OMIT,'_g_chunkSecondaryScratch':SECONDARY,'_g_chunkResourceLinks':LINKS,'_g_chunkResourceCounts':COUNTS,'_g_chunkResourceLists':LISTS,'_g_chunkInputCursor':CURSOR,'_g_chunkTextureHead':TEXTURE_HEAD,'_g_chunkResourcePrefix':PREFIX,'_g_chunkTextureAppendLink':TEXTURE_APPEND,'_g_chunkPrimitiveScratch':PRIMITIVE,'_g_chunkResourceAppendLink':APPEND,'_g_chunkPointScratch':POINT,'_g_chunkPointChannelScale':SCALE}
def chunk(tag,payload=b'',length=None):return struct.pack('<HI',tag,6+len(payload) if length is None else length)+payload
def u32(*v):return words(*v)
def f32(*v):return struct.pack('<'+'f'*len(v),*v)
def texture(identifier=0x12345678,name=b'x\0',filename=None,extra=b''):
 body=chunk(0x3110,u32(identifier))+chunk(0x8001,name)+extra
 if filename is not None:body+=chunk(0x3130,filename)
 return chunk(0x3100,body)
def primitive(identifier=8,vertices=(),polygons=(),uv=(),extra=b''):
 body=chunk(0x4110,u32(identifier))
 if vertices:body+=chunk(0x4120,u32(len(vertices))+b''.join(f32(*v) for v in vertices))
 if polygons:body+=chunk(0x4140,u32(len(polygons))+b''.join(u32(*v) for v in polygons))
 if uv:body+=chunk(0x4150,b''.join(f32(*v) for v in uv))
 return chunk(0x4100,body+extra)
def point(extra=b''):return chunk(0x4200,extra)
def secondary(identifier=8,coords=(1.25,-2.5,3.75),angles=(1.75,-2.75,3.5),extra=b''):
 return chunk(0x5100,chunk(0x5110,u32(identifier))+chunk(0x5120,f32(*coords))+chunk(0x5130,f32(*angles))+extra)
def root(*groups):return chunk(0x1000,b''.join(groups))
class Oracle:
 def __init__(self,root):
  self.root=root;self.target,raw=load_target(root);pe=pefile.PE(data=raw);self.image=pe.get_memory_mapped_image();self.size=pe.OPTIONAL_HEADER.SizeOfImage
  assert digest(pe.get_data(RVA,SIZE))==SHA and pe.get_data(SCALE-BASE,4)==f32(255)
  self.runtime=locked_conversion(root,self.image)
  self.helper_hashes={};authenticated_helpers={**REAL,'_ChunkInput_ReadU16':0x468c40}
  for p in (root/'tracking/records/functions').glob('*.jsonl'):
   for line in p.read_text().splitlines():
    f=json.loads(line)
    if BASE+f['rva'] in authenticated_helpers.values():
     assert digest(pe.get_data(f['rva'],f['byte_size']))==f['routine_sha256'];self.helper_hashes[BASE+f['rva']]=dict(bytes=f['byte_size'],sha256=f['routine_sha256'])
  assert set(authenticated_helpers.values())<=self.helper_hashes.keys()
 def linked_body(self,raw):
  obj=Coff(raw);code,refs=obj.function('_ChunkInput_ParseResourceEntries');bound=bytearray(code);mapped={**CALLS,**REAL,**PUBLIC,**obj.code_labels('_ChunkInput_ParseResourceEntries',CANDIDATE)}
  assert {n for _,n,k in refs if k==20}==set(CALLS)|set(REAL)
  for off,n,k in refs:
   assert n in mapped and k in (6,20);add,=struct.unpack_from('<i',code,off);value=mapped[n]+add
   if k==20:assert code[off-1]==0xe8;value-=CANDIDATE+off+4
   struct.pack_into('<I',bound,off,value&0xffffffff)
  return bytes(bound)
 def fp(self,e,c):return [e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x383f,e.reg_read(UC_X86_REG_FPTAG),[e.reg_read(UC_X86_REG_FP7-i) for i in range(c.get('depth',0))]]
 def capture(self,body,c):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image);e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM));e.mem_map(STACK&~4095,4096);e.mem_write(STACK&~4095,b'\x5a'*4096);e.mem_write(STACK,words(STOP));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0));before=self.fp(e,c)
  if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  packet=bytes.fromhex(c['input']);filename_address=INPUT+packet.find(b'new.bmp\0');
  if c.get('mode')=='cursor-after-filename-capture':e.mem_write(INPUT+0x800,b'\0.\0\0\0\0\0\0')
  assert len(packet)<4096;e.mem_write(INPUT,packet);e.mem_write(HEAD,words(0));e.mem_write(CURSOR,words(INPUT));e.mem_write(OMIT,words(c.get('omit',0)));e.mem_write(PREFIX,words(NAMES+128));e.mem_write(NAMES+128,b'assets/\0')
  names=c.get('names',['x','y','z']);stride=32 if 'names' in c else 8
  for i in range(3):
   name=names[i].encode('ascii')+b'\0';assert len(name)<=stride;e.mem_write(TEXTURES+i*36,words(NAMES+i*stride,0x12345678+i,403+i,0x3f800000,0,0,0,0,TEXTURES+(i+1)*36 if i<2 else 0));e.mem_write(NAMES+i*stride,name)
  e.mem_write(TEXTURE_HEAD,words(TEXTURES if c.get('textures',True) else 0));e.mem_write(TEXTURE_APPEND,words(TEXTURES+2*36+32 if c.get('textures',True) else TEXTURE_HEAD));e.mem_write(LINKS,words(0));e.mem_write(APPEND,words(LINKS))
  e.mem_write(LISTS,words(0,*[ARRAYS+128*i for i in range(4)]));e.mem_write(COUNTS,words(0,0,0,0,0));e.mem_write(ARRAYS,bytes(512));e.mem_write(SECONDARY,words(*(0x13570000+i for i in range(11))))
  e.mem_write(PARAMETERS,words(5,STORAGE[0],STORAGE[1],5,STORAGE[2],STORAGE[3],STORAGE[4],STORAGE[5],0));e.mem_write(POINT_PARAMS,words(*(0x3f000000+i for i in range(9))))
  for at,kind,params in [(PRIMITIVE,1,PARAMETERS),(POINT,3,POINT_PARAMS)]:e.mem_write(at,words(0,0x3f800000,0,0,0,0,0,0,0,0,0,0x13572468,0x24681357,kind,params))
  for at in STORAGE:e.mem_write(at,bytes(0x1000))
  if c.get('readonly_input'):e.mem_protect(INPUT,4096,UC_PROT_READ)
  trace=[];faults=[];live={};used=0;allocations=0;gfx=0;appends=0;conversions=0;prefix_stop=False;fired=False;executed=set();pending=[]
  def access(uc,kind,a,size,value,op):
   nonlocal prefix_stop,fired
   if BASE+RVA<=a<BASE+RVA+SIZE:return  # Private compiler dispatch data,not shared state.
   if not (BASE<=a<BASE+self.size or RAM<=a<END):return
   if op=='r':
    try:value=int.from_bytes(uc.mem_read(a,size),'little')
    except UcError:return
   trace.append((op,a,size,value&((1<<(8*size))-1)))
   if op=='r' and size==4 and c.get('mode')=='input-after-name-pointer' and not fired and live.get(a)==36 and HEAP<=value<END:
    fired=True;at=int.from_bytes(uc.mem_read(CURSOR,4),'little');uc.mem_write(at,b'q');trace.append(('inject','input-after-name-pointer',at,'71'))
   if op=='r' and a==CURSOR and c.get('mode')=='cursor-after-filename-capture' and value==filename_address and not fired:
    fired=True;pending.append(('cursor-after-filename-capture',CURSOR,words(INPUT+0x800)))
   if c.get('prefix_accesses') and len(trace)>=c['prefix_accesses']:prefix_stop=True;uc.emu_stop()
  def write(uc,kind,a,data):uc.mem_write(a,data);trace.append(('child-write',kind,'named-local' if STACK-4096<=a<STACK else a,data.hex()))
  def ret(uc,value):
   sp=uc.reg_read(UC_X86_REG_ESP);uc.reg_write(UC_X86_REG_EAX,value&0xffffffff);uc.reg_write(UC_X86_REG_ECX,0xdead1234);uc.reg_write(UC_X86_REG_EDX,0xbeef5678);uc.reg_write(UC_X86_REG_EFLAGS,0xad7);uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,int.from_bytes(uc.mem_read(sp,4),'little'))
  def code(uc,a,size,user):
   nonlocal used,allocations,gfx,appends,conversions
   while pending:
    label,address,data=pending.pop(0);uc.mem_write(address,data);trace.append(('inject',label,address,data.hex()))
   if BASE+RVA<=a<BASE+RVA+2038 or CANDIDATE<=a<CANDIDATE+4096:executed.add(a)
   if a==REAL['__ftol']:
    conversions+=1;top=(uc.reg_read(UC_X86_REG_FPSW)>>11)&7;trace.append(('convert',conversions,uc.reg_read(UC_X86_REG_FP0+top),uc.reg_read(UC_X86_REG_FPCW),uc.reg_read(UC_X86_REG_FPSW)&0x3f));return
   names=[n for n,v in CALLS.items() if v==a]
   if not names:return
   name,=names;sp=uc.reg_read(UC_X86_REG_ESP);argc=3 if name in ('_Gfx_AppendResourceId',) else 4 if name=='_Gfx_LoadTgaImageResource' else 1 if name=='_free' else 2;args=struct.unpack('<'+'I'*argc,uc.mem_read(sp+4,argc*4));shown=tuple('named-local' if STACK-4096<=v<STACK and i==0 and name in ('_Gfx_CopyNamedPrimitiveDescriptor','_Gfx_NamedPrimitiveOpNative') else v for i,v in enumerate(args));trace.append(('call',name,shown,self.fp(uc,c)));result=0x89abcdef
   if name=='_calloc':
    allocations+=1;n=args[0]*args[1]
    if allocations==c.get('fail_allocation'):result=0
    else:
     assert 0<=n<0x10000 and used+max(n,1)+32<END-HEAP;result=HEAP+used;used+=(max(n,1)+31)&~15;live[result]=n;write(uc,'calloc',result,bytes(n))
   elif name=='_free':
    if args[0]:assert args[0] in live;write(uc,'free-poison',args[0],b'\xdd'*live.pop(args[0]))
   elif name=='_Gfx_CopySecondaryResourceDescriptor':write(uc,'secondary',args[0],words(*(0x22440000+i for i in range(11))))
   elif name=='_Gfx_CopyNamedPrimitiveDescriptor':write(uc,'named',args[0],bytes((i*13+7)&255 for i in range(77)))
   elif name in ('_Gfx_PrimitiveResourceOpNative','_Gfx_SecondaryResourceOpNative','_Gfx_NamedPrimitiveOpNative'):
    gfx+=1;count=60 if name=='_Gfx_PrimitiveResourceOpNative' else 44 if name=='_Gfx_SecondaryResourceOpNative' else 77;payload=bytes(uc.mem_read(args[0],count));trace.append(('resource-payload',name,payload.hex()))
    result=0 if c.get('fail_resource') else 7+gfx
    if name=='_Gfx_PrimitiveResourceOpNative':
     params=int.from_bytes(payload[56:60],'little');trace.append(('parameters',params,bytes(uc.mem_read(params,36)).hex()))
   elif name=='_Gfx_LoadTgaImageResource':
    gfx+=1;result=0 if c.get('fail_resource') else 7+gfx
    trace.append(('filename',bytes(uc.mem_read(args[0],32)).hex(),bytes(uc.mem_read(args[1],16)).hex()))
   elif name=='_Gfx_AppendResourceId':
    appends+=1;array=int.from_bytes(uc.mem_read(args[0],4),'little');count=int.from_bytes(uc.mem_read(args[1],4),'little');assert count<32;write(uc,'append',array+count*4,words(args[2]));write(uc,'count',args[1],words(count+1))
   else:raise AssertionError(name)
   ret(uc,result)
  def invalid(uc,kind,a,size,value,user):faults.append((kind,a,size));return False
  e.hook_add(UC_HOOK_MEM_READ,access,'r');e.hook_add(UC_HOOK_MEM_WRITE,access,'w');e.hook_add(UC_HOOK_CODE,code);e.hook_add(UC_HOOK_MEM_INVALID,invalid)
  try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=500000)
  except UcError:
   if not faults:raise
  returned=not faults and not prefix_stop and e.reg_read(UC_X86_REG_EIP)==STOP;assert returned or faults or prefix_stop
  fp=self.fp(e,c)
  if returned:assert e.reg_read(UC_X86_REG_ESP)==STACK+4 and tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400 and fp[0]==before[0] and fp[1]&0x3800==before[1]&0x3800 and fp[2:]==before[2:]
  elif faults:fp=[fp[0],fp[1]&0x3f]
  memory=[(low,high,perms,memory_digest(e, low, high-low+1)) for low,high,perms in e.mem_regions() if BASE<=low<BASE+self.size or RAM<=low<END]
  return dict(executed=sorted(executed),observed=dict(point=bytes(e.mem_read(POINT_PARAMS,36)).hex(),secondary=bytes(e.mem_read(SECONDARY,44)).hex(),primitive=bytes(e.mem_read(PARAMETERS,36)).hex(),polygon_resources=bytes(e.mem_read(STORAGE[5],32)).hex(),texture_ids=[int.from_bytes(e.mem_read(TEXTURES+36*i+4,4),'little') for i in range(3)]),final=dict(outcome='returned' if returned else 'fault' if faults else 'bounded-prefix',faults=faults,memory=memory,fp=fp,live=sorted(live.items()),allocations=allocations,resources=gfx,appends=appends,conversions=conversions,cursor=int.from_bytes(e.mem_read(CURSOR,4),'little'),head=int.from_bytes(e.mem_read(HEAD,4),'little')),accesses=trace)
 def scenarios(self):
  packets=[root(),chunk(0xffff),root(chunk(0xffff)),root(chunk(0x3000)),root(chunk(0x4000)),root(chunk(0x5000)),root(chunk(0x3000,texture())),root(chunk(0x3000,texture(name=b'y\0')+texture())),root(chunk(0x3000,texture(name=b'new\0',filename=b'new.bmp\0'))),root(chunk(0x3000,texture(extra=chunk(0x3140,f32(.5))+chunk(0x3150,f32(1,2,3,4))))),root(chunk(0x4000,primitive())),root(chunk(0x4000,primitive()+primitive(identifier=9))),root(chunk(0x4000,point())),root(chunk(0x4000,point(chunk(0x4210,u32(9))+chunk(0x4220,f32(.25))+chunk(0x4230,f32(-1,2))+chunk(0x8002,f32(0,1,.5))))),root(chunk(0x5000,secondary())),root(chunk(0x4000,primitive())+chunk(0x5000,secondary())),root(chunk(0x4000,primitive(vertices=[(1,2,3),(-1,.5,0)],polygons=[(0x12345678,0,1,1),(0,1,0,1),(99,1,1,0)],uv=[(0,0,1,0,1,1)]*3)))]
  out=[dict(input=p.hex()) for p in packets]
  out += [dict(input=root(chunk(0x5000,secondary())).hex(),omit=v) for v in [-1,1,2,0x80000000]]
  out += [dict(input=p.hex(),fail_resource=1) for p in packets[6:]]
  out += [dict(input=packets[8].hex(),fail_allocation=n) for n in range(1,8)]
  out += [dict(input=packets[8].hex(),readonly_input=True),dict(input=packets[6].hex(),textures=False)]
  out += [dict(input=root(chunk(0x4000,point(chunk(0x8002,struct.pack('<3I',*values))))).hex()) for values in [(0xbf800000,0x3fc00000,0x4b800000),(0x7fc00000,0x7f800000,0xff800000),(1,0x80000000,0x007fffff)]]
  out += [dict(input=root(chunk(0x4000,primitive(extra=chunk(0x4120,u32(n))+chunk(0x4140,u32(n))))).hex()) for n in [0,0xffffffff,0x80000000]]
  out += [dict(input=root(chunk(group,chunk(0xffff))).hex()) for group in [0x3000,0x4000,0x5000]]
  out += [dict(input=chunk(0x1000,b'',length=n).hex()) for n in [0,1,5]]
  out += [dict(input=root(chunk(0x3000,texture(identifier=0x76543210))).hex(),mode='input-after-name-pointer')]
  out += [dict(input=root(chunk(0x4000,primitive())+chunk(0x5000,secondary(extra=chunk(0x5110,u32(99))))).hex())]
  out += [dict(input=root(chunk(0x3000,texture(name=name,filename=filename))).hex()) for name,filename in [(b'x\0',b'x.bmp\0'),(b'fresh\0',b'abc\0'),(b'fresh\0',b'.bmp\0'),(b'fresh\0',b'a.b.c\0')]]
  out += [dict(input=packets[8].hex(),mode='cursor-after-filename-capture')]
  out += [dict(input=root(chunk(0x3000,texture(name=name,extra=chunk(0x31ff)))).hex()) for name in [b'\0',b'fresh\0']]
  out += [dict(input=root(chunk(0x3000,texture(name=b'fresh\0',filename=b'\0'))).hex())]
  out += [dict(input=root(chunk(0x4000,point(chunk(0xffff)))).hex()),dict(input=root(chunk(0x5000,secondary(extra=chunk(0xffff)))).hex())]
  out += [dict(input=packets[8].hex(),textures=False)]
  out += [dict(input=root(chunk(0x3000,texture(identifier=31,name=b'fresh\0',filename=b'a.bmp\0')+texture(identifier=32,name=b'fresh\0'))).hex())]
  out += [dict(input=root(chunk(0x4000,primitive()+point(chunk(0x4210,u32(9))))+chunk(0x5000,secondary(identifier=9))).hex())]
  out += [dict(input=root(chunk(0x3000,texture(name=name))).hex(),names=['abcd','abce','zz']) for name in [b'abcd\0',b'abce\0',b'abc\0',b'abcdef\0',b'zz\0',b'\0']]
  return out
 def cases(self):
  controls=[0x7f|p|(r<<10) for p,r in product([0,0x200,0x300],range(4))]
  return [dict(c,cw=cw,depth=d) for c,cw,d in product(self.scenarios(),controls,[0,2])]+[dict(input=self.scenarios()[i]['input'],cw=cw,depth=d,sticky=0x21) for i,cw,d in product([8,13],controls,[0,2])]
