"""Execute the original textured parent and observe its real right-clamp visits."""
from itertools import permutations
import json,struct
from pathlib import Path
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESI,UC_X86_REG_ESP,UC_X86_REG_EIP
from windows_tracking import load_target
from table_init.contract import BASE,STACK,STOP,words,digest
PARENT=0x452800
PARENT_SHA='2145370f6c1a5fb664b4fe5c8bd8cec7671f2daaa5e1a477913ef72043360b8d'
LABELS=(0x455a89,0x455a6c,0x455a7e,0x455a72,0,0,0,0,0x455a36,0x455a02,0x455a1e,0x455a11)
TEXTURE,FRAME,PACKET,UV,WORKA,WORKB=0x760000,0x780000,0x790000,0x791000,0x800000,0x810000
CASES=[((512,512),(7680,2048),(2048,6912))]
CASES+=list(permutations(((-2560,-2304),(18944,5632),(2048,20224))))
CASES+=list(permutations(((17920,512),(23040,4096),(2048,12288))))

def render(root,coords):
 pe=pefile.PE(data=load_target(root)[1]);assert digest(pe.get_data(PARENT-BASE,1723))==PARENT_SHA
 e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,pe.OPTIONAL_HEADER.SizeOfImage);e.mem_write(BASE,pe.get_memory_mapped_image())
 e.mem_map(0x760000,0xc0000);e.mem_map(STACK&~4095,4096)
 e.mem_write(TEXTURE,bytes([42])*65536);e.mem_write(FRAME,bytes([9])*4096)
 e.mem_write(PACKET,words(17,*sum(coords,()),UV,TEXTURE));e.mem_write(UV,words(0,0,16000,2000,3000,16000))
 for address,value in ((0x63b51c,WORKA),(0x63b518,WORKB),(0x49c9f0,FRAME),(0x49ca3c,64),
                       (0x49ca0c,0),(0x49ca10,0),(0x49ca18,64),(0x49ca2c,0),(0x49ca30,0),
                       (0x49ca34,64<<8),(0x49ca38,64<<8)):
  e.mem_write(address,words(value))
 e.mem_write(0x63b520,words(*LABELS));visits=[]
 def visit(uc,_address,_size,_data):
  edge=uc.reg_read(UC_X86_REG_ESI);x1=struct.unpack('<I',uc.mem_read(edge+8,4))[0]
  visits.append(x1)
 e.hook_add(UC_HOOK_CODE,visit,begin=0x64e9da,end=0x64e9da)
 e.mem_write(STACK,words(STOP,PACKET));e.reg_write(UC_X86_REG_ESP,STACK)
 e.emu_start(PARENT,STOP,count=2000000);assert e.reg_read(UC_X86_REG_EIP)==STOP
 pixels=bytes(e.mem_read(FRAME,4096));assert set(pixels)<=set((9,42))
 rows=[]
 for y in range(64):
  xs=[x for x in range(64) if pixels[y*64+x]==42]
  assert not xs or xs==list(range(min(xs),max(xs)+1))
  rows.append((min(xs),max(xs)+1) if xs else (0,0))
 return dict(coords=coords,rows=rows,visits=visits,sha256=digest(pixels))

def header(data):
 s='/* Full original textured-parent pixels; every row is [first, past-last) texel 42. */\n'
 s+='static const int triangle_coordinates[%d][6] = {\n'%len(data)
 s+=',\n'.join('    {'+','.join(str(v) for xy in r['coords'] for v in xy)+'}' for r in data)+'\n};\n'
 s+='static const unsigned char triangle_pixels[%d][64][2] = {\n'%len(data)
 s+=',\n'.join('    {\n'+',\n'.join('        '+','.join('{%d,%d}'%tuple(x) for x in r['rows'][i:i+8]) for i in range(0,64,8))+'\n    }' for r in data)+'\n};\n'
 return s

def verify(root):
 data=[render(root,c) for c in CASES]
 assert [len(r['visits']) for r in data]==[0]*7+[1]*6
 assert [r['visits'] for r in data[7:]]==[[2048]]*6
 assert Path(__file__).with_name('expected_pixels.h').read_text()==header(data)
 return data
