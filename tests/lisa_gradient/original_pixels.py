"""Execute all three original parents and observe gradient outputs and actual game-parent visits."""
from itertools import permutations
import json,struct
from pathlib import Path
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESI,UC_X86_REG_ESP,UC_X86_REG_EIP
from windows_tracking import load_target
from table_init.contract import BASE,STACK,STOP,words,digest
PARENTS=((0x44ff60,1741,'11132969f9f3d02763f89cbc46531ba739663da5e6268dfc3d6bcf1f59ba28e8',18),
         (0x452050,1815,'0d4ea5fc35d62641bb992d7d99ff430b22a00a60696062cb742e4f2d8890eb3d',22),
         (0x452800,1723,'2145370f6c1a5fb664b4fe5c8bd8cec7671f2daaa5e1a477913ef72043360b8d',17))
LABELS=(0x455a89,0x455a6c,0x455a7e,0x455a72,0,0,0,0,0x455a36,0x455a02,0x455a1e,0x455a11)
TEXTURE,FRAME,PACKET,UV,WORKA,WORKB=0x760000,0x780000,0x790000,0x791000,0x800000,0x810000
CASES=list(permutations(((512,512),(7680,2048),(2048,6912))))
CASES+=list(permutations(((512,512),(2048,2048),(7680,6912))))
CASES+=[((512,512),(7680,512),(2048,6912)),
        ((512,512),(7680,6912),(2048,6912)),
        ((7680,512),(512,3072),(5120,6912)),
        ((543,529),(7789,2279),(2055,6931))]
CASES+=list(permutations(((-2560,-2304),(18944,5632),(2048,20224))))
CASES+=list(permutations(((17920,512),(23040,4096),(2048,12288))))

def render(root,mode,coords):
 parent,size,expected,opcode=PARENTS[mode]
 pe=pefile.PE(data=load_target(root)[1]);assert digest(pe.get_data(parent-BASE,size))==expected
 e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,pe.OPTIONAL_HEADER.SizeOfImage);e.mem_write(BASE,pe.get_memory_mapped_image())
 e.mem_map(0x760000,0xc0000);e.mem_map(STACK&~4095,4096)
 e.mem_write(TEXTURE,bytes([42])*65536);e.mem_write(0x770000,bytes([42])*65536);e.mem_write(FRAME,bytes([9])*4096)
 e.mem_write(PACKET,words(opcode,*sum(coords,()),UV,TEXTURE,0x770000));e.mem_write(UV,words(0,0,16000,2000,3000,16000))
 for address,value in ((0x63b51c,WORKA),(0x63b518,WORKB),(0x49c9f0,FRAME),(0x49ca3c,64),
                       (0x49ca0c,0),(0x49ca10,0),(0x49ca18,64),(0x49ca2c,0),(0x49ca30,0),
                       (0x49ca34,64<<8),(0x49ca38,64<<8)):
  e.mem_write(address,words(value))
 e.mem_write(0x63b520,words(*LABELS));visits=[];calls={'builder':0,'emitter':0,'gradient':0};gradient_sites=[]
 def visit(uc,_address,_size,_data):
  edge=uc.reg_read(UC_X86_REG_ESI);x1=struct.unpack('<I',uc.mem_read(edge+8,4))[0]
  visits.append(x1)
 e.hook_add(UC_HOOK_CODE,visit,begin=0x64e9da,end=0x64e9da)
 def raw_call(uc,_address,_size,name):
  calls[name]+=1
  if name=='gradient':gradient_sites.append(struct.unpack('<I',uc.mem_read(uc.reg_read(UC_X86_REG_ESP),4))[0]-5)
 for name,address in (('builder',0x64e200),('emitter',0x64e4e0),('gradient',0x64e000)):
  e.hook_add(UC_HOOK_CODE,raw_call,name,begin=address,end=address)
 e.mem_write(STACK,words(STOP,PACKET));e.reg_write(UC_X86_REG_ESP,STACK)
 e.emu_start(parent,STOP,count=2000000);assert e.reg_read(UC_X86_REG_EIP)==STOP
 pixels=bytes(e.mem_read(FRAME,4096));assert set(pixels)<=set((9,42))
 rows=[]
 for y in range(64):
  xs=[x for x in range(64) if pixels[y*64+x]==42]
  assert not xs or xs==list(range(min(xs),max(xs)+1))
  rows.append((min(xs),max(xs)+1) if xs else (0,0))
 gradients=list(struct.unpack('<16I',e.mem_read(0x4ba5d4,64)))
 gradients += [struct.unpack('<I',e.mem_read(a,4))[0] for a in (0x4ba5c0,0x4ba5c4,0x4ba5d0)]
 gradients += [e.mem_read(0x4ba5b4,1)[0],struct.unpack('<I',e.mem_read(0x4ba5b8,4))[0]]
 return dict(mode=mode,coords=coords,rows=rows,visits=visits,calls=calls,gradient_sites=gradient_sites,gradients=gradients,sha256=digest(pixels))

def header(data):
 s='/* Full original parent pixels; each row is [first, past-last) texel 42. */\n'
 s+='static const int triangle_coordinates[%d][6] = {\n'%len(CASES)
 s+=',\n'.join('    {'+','.join(str(v) for xy in coords for v in xy)+'}' for coords in CASES)+'\n};\n'
 s+='static const unsigned char triangle_pixels[3][%d][64][2] = {\n'%len(CASES)
 for mode in range(3):
  s+='    {\n'
  s+=',\n'.join('      {\n'+',\n'.join('        '+','.join('{%d,%d}'%tuple(x) for x in r['rows'][i:i+8]) for i in range(0,64,8))+'\n      }' for r in data if r['mode']==mode)+'\n    },\n'
 return s+'};\n'

def gradient_header(data):
 s='/* Authenticated original parent correction tables, U/V gradients, denominator, packed column/fraction steps. */\n'
 s+='static const uint32_t gradient_expected[3][%d][21] = {\n'%len(CASES)
 for mode in range(3):
  s+='    {\n'+',\n'.join('        {'+','.join('0x%08xu'%v for v in r['gradients'])+'}' for r in data if r['mode']==mode)+'\n    },\n'
 return s+'};\n'

def verify(root):
 data=[render(root,mode,c) for mode in range(3) for c in CASES]
 for mode in range(3):
  counts={(r['calls']['builder'],r['calls']['emitter']) for r in data if r['mode']==mode}
  assert counts=={(0,3),(0,4),(1,1),(2,1),(2,2)}
 assert all(r['calls']['gradient']==1 for r in data)
 assert [{site for r in data if r['mode']==m for site in r['gradient_sites']} for m in range(3)]==[{0x450106,0x4503df},{0x45221b,0x452519},{0x45299d,0x452c6d}]
 assert (root/'tests/lisa_left_edges/expected_pixels.h').read_text()==header(data)
 assert Path(__file__).with_name('expected_gradients.h').read_text()==gradient_header(data)
 return data
