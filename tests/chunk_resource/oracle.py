"""Private complete chunk-loader model with cdecl structure-return and explicit children."""
import struct
from itertools import product
import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UC_PROT_READ
from unicorn.x86_const import *
from matching_core import Coff
from memory_digest import memory_digest
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,words
from windows_tracking import load_target
RVA,SIZE,SHA=0x68170,337,'d035acd0f62a98d5642e578d13c560bc2209b27ee7ff4de551c4ecec97e7f48d'
RAM,END=0x770000,0x7c0000
OUTPUT,TEXTURES,OTHER_TEXTURES,LINKS,OTHER_LINKS,ARRAYS=0x772000,0x774000,0x775000,0x776000,0x777000,0x778000
LISTS,COUNTS,OMIT,CURSOR,PREFIX,HEAD,APPEND,PRIMITIVE,POINT,TEXTURE_HEAD=0x5204e0,0x5255a0,0x525bf0,0x52560c,0x525694,0x52556c,0x5255c8,0x5256b8,0x525640,0x4baf14
CALLS={'_Gfx_CopyPrimitiveDescriptor':0x45fe30,'_ChunkInput_ParseResourceEntries':0x468300,'_Gfx_FreePrimitiveOwnedFields':0x460000,'_Gfx_AppendResourceId':0x4636b0,'_free':0x4693b0}
PUBLIC={'_g_chunkOmitSecondary':OMIT,'_g_chunkResourceLists':LISTS,'_g_chunkResourceCounts':COUNTS,'_g_chunkInputCursor':CURSOR,'_g_chunkResourcePrefix':PREFIX,'_g_chunkTextureHead':TEXTURE_HEAD,'_g_chunkResourceLinks':HEAD,'_g_chunkResourceAppendLink':APPEND,'_g_chunkPrimitiveScratch':PRIMITIVE,'_g_chunkPointScratch':POINT}
class Oracle:
 def __init__(self,root):
  self.root=root;self.target,raw=load_target(root);assert digest(raw)==self.target['sha256'].lower()=='7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782'
  pe=pefile.PE(data=raw);self.image=pe.get_memory_mapped_image();self.size=pe.OPTIONAL_HEADER.SizeOfImage;assert digest(pe.get_data(RVA,SIZE))==SHA
  assert digest(pe.get_data(0x61ba0,448))=='b259d73e975a4599d92e6416373a57ea1c0f548dfece856c744468bd0b87904c'
 def linked_body(self,raw):
  code,refs=Coff(raw).function('_ChunkInput_LoadResources');bound=bytearray(code);assert {(n,k) for _,n,k in refs}=={(n,20) for n in CALLS}|{(n,6) for n in PUBLIC}
  for off,n,k in refs:
   addend,=struct.unpack_from('<i',code,off)
   if k==20:assert off>0 and code[off-1]==0xe8;value=CALLS[n]-(CANDIDATE+off+4)+addend
   else:value=PUBLIC[n]+addend
   struct.pack_into('<I',bound,off,value&0xffffffff)
  return bytes(bound)
 def fp(self,e,c):return [e.reg_read(UC_X86_REG_FPCW),e.reg_read(UC_X86_REG_FPSW)&0x383f,e.reg_read(UC_X86_REG_FPTAG),[e.reg_read(UC_X86_REG_FP7-i) for i in range(c.get('depth',0))]]
 def capture(self,body,c):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.size);e.mem_write(BASE,self.image);e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM));e.mem_map(STACK&~4095,4096);e.mem_write(STACK&~4095,b'\x5a'*4096)
  output=c.get('output',OUTPUT);mode=c.get('mode','');textures=c.get('textures',3);links=c.get('links',3)
  for at,n,stride in [(TEXTURES,textures,36),(OTHER_TEXTURES,2,36)]:
   for i in range(n):e.mem_write(at+i*stride,words(0x13570000+i,90+i,70+i,0x3f800000,0,0,0,0,at+(i+1)*stride if i+1<n else (at if mode=='texture-cycle' else 0)))
  for at,n in [(LINKS,links),(OTHER_LINKS,2)]:
   for i in range(n):e.mem_write(at+i*12,words(100+i,200+i,at+(i+1)*12 if i+1<n else (at if mode=='link-cycle' else 0)))
  texture=c.get('texture_head',TEXTURES if textures else 0);e.mem_write(TEXTURE_HEAD,words(texture));e.mem_write(HEAD,words(OTHER_LINKS));e.mem_write(APPEND,words(OTHER_LINKS+20))
  for at,n in [(LISTS,5),(COUNTS,5),(PRIMITIVE,15),(POINT,15)]:e.mem_write(at,words(*(0x11220000+i for i in range(n))))
  e.mem_write(OMIT,words(0x13579bdf));e.mem_write(CURSOR,words(0x2468ace0));e.mem_write(PREFIX,words(0x10203040));e.mem_write(STACK,words(STOP,output,c.get('cursor',0x12345678),c.get('prefix',0x23456789),c.get('option_a',1),c.get('option_b',1)))
  e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  for r,v in zip(PRESERVED,VALUES):e.reg_write(r,v)
  depth=c.get('depth',0);e.reg_write(UC_X86_REG_FPCW,c.get('cw',0x37f))
  for i in range(depth):e.reg_write(UC_X86_REG_FP7-i,(0xc000000000000000,0x3fff+i))
  e.reg_write(UC_X86_REG_FPTAG,0xffff>>(2*depth));e.reg_write(UC_X86_REG_FPSW,((8-depth)%8)<<11|c.get('sticky',0));before=self.fp(e,c)
  if body is not None:e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body)
  if mode=='readonly-output' and RAM<=output<END:e.mem_protect(output&~4095,4096,UC_PROT_READ)
  if mode=='readonly-texture':e.mem_protect(TEXTURES,4096,UC_PROT_READ)
  trace=[];faults=[];pending=[];fired=set();copies=0;releases=0;appends=0;frees=0;prefix_stop=False
  def inject(name,a,data):
   if name not in fired:fired.add(name);pending.append((name,a,data))
  def access(uc,kind,a,size,value,op):
   nonlocal prefix_stop
   if not (BASE<=a<BASE+self.size or RAM<=a<END):return
   if op=='r':
    try:value=int.from_bytes(uc.mem_read(a,size),'little')
    except UcError:return
   trace.append((op,a,size,value&((1<<(8*size))-1)))
   if op=='w' and a==HEAD and mode=='texture-head-after-link-reset':inject(mode,TEXTURE_HEAD,words(OTHER_TEXTURES))
   if op=='w' and a==APPEND and mode=='texture-head-after-append-root':inject(mode,TEXTURE_HEAD,words(OTHER_TEXTURES))
   if c.get('prefix_accesses') and len(trace)>=c['prefix_accesses']:prefix_stop=True;uc.emu_stop()
  def write(uc,kind,a,data):uc.mem_write(a,data);trace.append(('child-write',kind,a,data.hex()))
  def code(uc,a,size,user):
   nonlocal copies,releases,appends,frees
   while pending:
    name,address,data=pending.pop(0);uc.mem_write(address,data);trace.append(('inject',name,address,data.hex()))
   names=[n for n,v in CALLS.items() if v==a]
   if not names:return
   name,=names;sp=uc.reg_read(UC_X86_REG_ESP);argc={'_Gfx_CopyPrimitiveDescriptor':2,'_ChunkInput_ParseResourceEntries':0,'_Gfx_FreePrimitiveOwnedFields':1,'_Gfx_AppendResourceId':3,'_free':1}[name];args=struct.unpack('<'+'I'*argc,uc.mem_read(sp+4,argc*4)) if argc else ()
   trace.append(('call',name,args,self.fp(uc,c)))
   if name=='_Gfx_CopyPrimitiveDescriptor':
    copies+=1;write(uc,'copy',args[0],words(*(args[1]*100+i for i in range(15))))
    if copies==1 and mode=='lists-at-first-copy':write(uc,'lists',LISTS,words(7,8,9,10,11))
   elif name=='_ChunkInput_ParseResourceEntries':
    write(uc,'parsed-lists',LISTS,words(0x13579bdf,0x11223344,0x22334455,0x33445566,0x44556677));write(uc,'parsed-counts',COUNTS,words(9,10,11,12,13));write(uc,'parsed-links',HEAD,words(c.get('resource_head',LINKS if links else 0)))
   elif name=='_Gfx_FreePrimitiveOwnedFields':
    releases+=1;write(uc,'release',args[0]+12,bytes(48))
    if releases==1 and mode=='lists-at-first-release':write(uc,'lists',LISTS,words(17,18,19,20,21))
   elif name=='_Gfx_AppendResourceId':
    appends+=1;array=ARRAYS+(appends-1)*64;old_count=int.from_bytes(uc.mem_read(args[1],4),'little');write(uc,'appended-array',array,words(appends,0));write(uc,'appended-slot',args[0],words(array));write(uc,'appended-count',args[1],words(old_count+1))
    if appends==1 and mode=='links-at-first-append':write(uc,'links',HEAD,words(OTHER_LINKS))
   else:
    frees+=1;write(uc,'free-poison',args[0],b'\xdd'*12)
    if frees==1 and mode=='lists-at-first-free':write(uc,'lists',LISTS,words(27,28,29,30,31))
    if frees==1 and mode=='head-at-first-free':write(uc,'head',HEAD,words(OTHER_LINKS))
   uc.reg_write(UC_X86_REG_EAX,(0x89abcdef^len(trace))&0xffffffff);uc.reg_write(UC_X86_REG_ECX,0xdead1234);uc.reg_write(UC_X86_REG_EDX,0xbeef5678);uc.reg_write(UC_X86_REG_EFLAGS,0xad7)
   uc.reg_write(UC_X86_REG_ESP,sp+4);uc.reg_write(UC_X86_REG_EIP,int.from_bytes(uc.mem_read(sp,4),'little'))
  def invalid(uc,kind,a,size,value,user):faults.append((kind,a,size));return False
  e.hook_add(UC_HOOK_MEM_READ,access,'r');e.hook_add(UC_HOOK_MEM_WRITE,access,'w');e.hook_add(UC_HOOK_CODE,code);e.hook_add(UC_HOOK_MEM_INVALID,invalid)
  try:e.emu_start(BASE+RVA if body is None else CANDIDATE,STOP,count=100000)
  except UcError:
   if not faults:raise
  returned=not faults and not prefix_stop and e.reg_read(UC_X86_REG_EIP)==STOP;assert returned or faults or prefix_stop
  fp=self.fp(e,c);result=e.reg_read(UC_X86_REG_EAX) if returned else None
  if returned:
   assert result==output and e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.mem_read(STACK,4)==words(STOP) and e.mem_read(STACK+24,32)==b'\x5a'*32
   assert tuple(e.reg_read(r) for r in PRESERVED)==VALUES and not e.reg_read(UC_X86_REG_EFLAGS)&0x400 and fp==before
  elif faults:fp=[fp[0],fp[1]&0x3f]
  memory=[]
  for low,high,perms in e.mem_regions():
   if BASE<=low<BASE+self.size or RAM<=low<END:memory.append((low,high,perms,memory_digest(e, low, high-low+1)))
  return dict(final=dict(outcome='returned' if returned else ('fault' if faults else 'bounded-prefix'),result=result,faults=faults,memory=memory,fp=fp,copies=copies,releases=releases,appends=appends,frees=frees),accesses=trace)
 def scenarios(self):
  out=[{}]+[dict(option_a=a,option_b=b) for a,b in product([-0x80000000,-1,0,1,0x7fffffff],repeat=2)]
  out += [dict(textures=t,links=l) for t,l in product([0,1,3],[0,1,3])]
  out += [{k:v} for k,v in product(['cursor','prefix'],[0,-1,1,0x7fffffff,-0x80000000])]
  out += [dict(output=v) for v in [0,END,END-4,END-20,OUTPUT+1,LISTS-4,LISTS,LISTS+4,LISTS+8,COUNTS,COUNTS+4,PRIMITIVE,POINT]]
  out += [dict(texture_head=v) for v in [0,END,END-4,END-36,LISTS-4,HEAD-32]]
  out += [dict(resource_head=v) for v in [0,END,END-4,END-12]]
  out += [dict(mode=m) for m in ['texture-head-after-link-reset','texture-head-after-append-root','lists-at-first-copy','lists-at-first-release','links-at-first-append','lists-at-first-free','head-at-first-free','readonly-output','readonly-texture']]
  out += [dict(mode='texture-cycle',prefix_accesses=70),dict(mode='link-cycle',prefix_accesses=90)]
  return out
 def cases(self):
  controls=[0x7f|p|(r<<10) for p,r in product([0,0x200,0x300],range(4))]
  return [dict(c,cw=cw,depth=d) for c,cw,d in product(self.scenarios(),controls,[0,2])]+[dict(cw=cw,depth=d,sticky=0x21) for cw,d in product(controls,[0,2])]
