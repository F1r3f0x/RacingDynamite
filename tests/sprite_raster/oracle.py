"""Compare sprite pixels, original grouped prefetches, clipping and first faults."""
from itertools import product
from random import Random
import struct
import pefile
from unicorn import (Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_INVALID,
                     UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_PROT_READ,UC_PROT_WRITE,UC_PROT_EXEC)
from unicorn.x86_const import UC_X86_REG_ESI,UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EFLAGS
from table_init.contract import BASE,STACK,STOP,CANDIDATE,PRESERVED,VALUES,digest,row,words
from windows_tracking import load_target
ENTRY,PREPARE=0x465bb5,0x468c70
STATE,VIEWPORT,FRAME_WORD=0x4bad28,0x63f2b0,0x63f2d4
AREA,END,PREPARED,POSITION=0x760000,0x764000,0x760100,0x760200
TEXTURE,LOOKUP,FRAME=0x780000,0x790000,0x7a0000
TEXELS=bytes((i^(i>>8)*3^17)&255 for i in range(65536))
LOOKUPS=bytes(((i>>8)*3+(i&255)*5)&255 for i in range(65536))
class Oracle:
 runtime={}
 targets={'_Gfx_PrepareTransformedSprite':0x741000}
 data_targets={'_g_spriteBlitSource':STATE,'_g_spriteBlitWidth':STATE+4,'_g_spriteBlitHeight':STATE+8,
               '_g_transformedSpriteInput':STATE+12,'_g_triangleViewportState':VIEWPORT,'_g_triangleViewportFramebuffer':FRAME_WORD}
 def __init__(self,root):
  self.target,raw=load_target(root);pe=pefile.PE(data=raw)
  assert digest(pe.get_data(ENTRY-BASE,474))=='2cdb543878a2ce01c034f50d8f679a881f1491d088a64746b18ce6273d464fbb'
  sites=[]
  for section in pe.sections:
   code=section.get_data()
   for i in range(len(code)-4):
    if code[i] in (0xe8,0xe9):
     address=BASE+section.VirtualAddress+i
     if address+5+struct.unpack_from('<i',code,i+1)[0]==ENTRY:sites.append(address)
  assert sites==[0x45740d]
  assert all(struct.unpack('<I',pe.get_data(r.rva,4))[0]!=ENTRY for b in pe.DIRECTORY_ENTRY_BASERELOC for r in b.entries if r.type==3)
  self.image=pe.get_memory_mapped_image();self.image_size=pe.OPTIONAL_HEADER.SizeOfImage
  assert self.image[STATE-BASE:STATE-BASE+32]==bytes(32)
  self.writable=[(BASE+s.VirtualAddress&~4095,((s.Misc_VirtualSize+4095)//4096)*4096) for s in pe.sections if s.Characteristics&0x80000000]
 def capture(self,body,case):
  e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,self.image_size);e.mem_write(BASE,self.image)
  e.mem_map(AREA,END-AREA);e.mem_write(AREA,b'\x9a'*(END-AREA))
  for addr,data in ((TEXTURE,TEXELS),(LOOKUP,LOOKUPS),(FRAME,bytes(range(256))*64)):
   e.mem_map(addr,len(data));e.mem_write(addr,data)
  e.mem_write(STATE,b'\xaf'*32)
  left,top,right,bottom=case.get('clip',(0,0,64,64))
  e.mem_write(VIEWPORT,words(top<<8,bottom,top,right,left,bottom<<8,case.get('stride',64),left<<8,right<<8))
  frame=case.get('frame',FRAME);e.mem_write(FRAME_WORD,words(frame))
  pointer=case.get('packet',AREA);prepared=case.get('prepared',PREPARED);position=case.get('position',POSITION)
  if AREA<=pointer<=END-16 or pointer in (STATE,STATE+12):e.mem_write(pointer,words(4,position,prepared,case.get('coefficients',0)))
  values=case.get('values',(0,0,0,0,case.get('width',4)*256,case.get('height',3)*256,case.get('texture',TEXTURE),case.get('lookup',LOOKUP)))
  if AREA<=prepared<=END-32 or prepared in (STATE,VIEWPORT):e.mem_write(prepared,words(*values))
  if AREA<=position<=END-8 or position in (STATE,VIEWPORT):e.mem_write(position,words(case.get('x',8)*256,case.get('y',8)*256))
  e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP,pointer));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,case.get('flags',0x202))
  for reg,value in zip(PRESERVED,VALUES):e.reg_write(reg,value)
  e.mem_write(PREPARE,b'\xc3')
  if body is None:e.reg_write(UC_X86_REG_ESI,pointer)
  else:
   e.mem_map(CANDIDATE,4096);e.mem_write(CANDIDATE,body);e.mem_map(self.targets['_Gfx_PrepareTransformedSprite'],4096);e.mem_write(self.targets['_Gfx_PrepareTransformedSprite'],b'\xc3')
  e.mem_protect(BASE,self.image_size,UC_PROT_READ|UC_PROT_EXEC)
  for addr,size in self.writable:e.mem_protect(addr,size,UC_PROT_READ|UC_PROT_WRITE|UC_PROT_EXEC)
  if case.get('readonly'):e.mem_protect(FRAME,16384,UC_PROT_READ)
  accesses,faults=[],[];prefix=False;width_reads=0
  def access(uc,_kind,address,size,value,op):
   nonlocal prefix,width_reads
   if op=='read':value=int.from_bytes(uc.mem_read(address,size),'little')
   accesses.append((op,address,size,value&((1<<(size*8))-1)))
   if op=='read' and address==STATE+4:
    width_reads+=1
    if width_reads>=case.get('limit',64):prefix=True;uc.emu_stop()
  def fault(uc,kind,address,size,_value,_data):faults.append((kind,address,size));return False
  def prepare(uc,_pc,_size,_data):
   ptr=uc.reg_read(UC_X86_REG_ESI) if body is None else struct.unpack('<I',uc.mem_read(uc.reg_read(UC_X86_REG_ESP)+4,4))[0]
   accesses.append(('prepare',ptr,bytes(uc.mem_read(STATE+12,20)).hex()))
   if case.get('child_change'):uc.mem_write(STATE,words(1,2,3))
  addr=PREPARE if body is None else self.targets['_Gfx_PrepareTransformedSprite']
  e.hook_add(UC_HOOK_CODE,prepare,begin=addr,end=addr)
  regions=((BASE,self.image_size),(AREA,END-AREA),(TEXTURE,65536),(LOOKUP,65536),(FRAME,16384))
  for start,size in regions:
   e.hook_add(UC_HOOK_MEM_READ,access,'read',begin=start,end=start+size-1);e.hook_add(UC_HOOK_MEM_WRITE,access,'write',begin=start,end=start+size-1)
  e.hook_add(UC_HOOK_MEM_INVALID,fault)
  try:e.emu_start(ENTRY if body is None else CANDIDATE,STOP,count=1000000)
  except UcError:
   if not faults:raise
  returned=e.reg_read(UC_X86_REG_EIP)==STOP
  if returned:
   assert e.reg_read(UC_X86_REG_ESP)==STACK+4
   for reg,value in zip(PRESERVED,VALUES):
    if body is None and reg==UC_X86_REG_ESI:value=pointer
    assert e.reg_read(reg)==value
   assert e.reg_read(UC_X86_REG_EFLAGS)&0x400==case.get('flags',0x202)&0x400
  else:assert faults or prefix
  return dict(final=dict(returned=returned,prefix=prefix,faults=faults,
                         contents=[digest(e.mem_read(a,s)) for a,s in regions]),accesses=accesses)
 def compare(self,bodies):
  cases=[{}, {'packet':0},{'prepared':0},{'position':0},{'packet':END-12},{'prepared':END-28},{'position':END-4},{'readonly':True},
         {'packet':STATE},{'packet':STATE+12},{'prepared':STATE},{'prepared':VIEWPORT},{'position':STATE},{'position':VIEWPORT},
         {'coefficients':AREA+0x300},{'coefficients':AREA+0x300,'child_change':True},{'flags':0x602}]
  for width,x,y in product((0,1,2,3,4,5,6,7,8,9,16,31),(-2,8,63),(-2,8,63)):
   cases.append(dict(width=width,height=3,x=x,y=y))
  for width,height in product((0,1,6,-1),(-1,0,1,2)):
   cases.append(dict(width=width,height=height))
  for offset in (0,1,3,5,7):
   cases.append(dict(width=9,height=2,frame=TEXTURE+offset))
  cases.extend((dict(width=7,height=2,frame=STATE),dict(width=7,height=2,frame=VIEWPORT),
                dict(width=7,height=2,lookup=TEXTURE),dict(width=7,height=2,texture=FRAME)))
  cases.extend(dict(width=9,height=2,x=0,y=0,frame=TEXTURE+offset) for offset in (0,1,3,5,7))
  cases.extend((dict(width=9,height=2,x=0,y=0,frame=STATE),
                dict(width=31,height=2,x=0,y=0,frame=VIEWPORT),
                dict(width=9,height=2,x=0,y=0,prepared=FRAME),
                dict(width=9,height=2,stride=0),
                dict(width=9,height=2,stride=-64,frame=FRAME+4096),
                dict(width=0,height=3,x=-1,clip=(0x7fffffff,0,0x7fffffff,64)),
                dict(width=4,height=3,x=-1,clip=(0x7fffffff,0,0x7fffffff,64)),
                dict(packet=AREA+1,prepared=PREPARED+1,position=POSITION+1)))
  rng=Random(ENTRY)
  cases.extend(dict(values=tuple(rng.getrandbits(32) for _ in range(6))+(TEXTURE,LOOKUP),
                    x=rng.randrange(-256,256),y=rng.randrange(-256,256),clip=tuple(rng.getrandbits(32) for _ in range(4))) for _ in range(64))
  return [row(str(c),self.capture(None,c),{n:self.capture(b,c) for n,b in bodies.items()}) for c in cases]
