"""Generate complete real-caller controls from the authenticated Windows image."""
from itertools import product
import struct
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EIP,UC_X86_REG_ESP,UC_X86_REG_FPCW,UC_X86_REG_FPTAG
from table_init.contract import BASE,STACK,STOP,words,digest
from oracle import Oracle,RAM,END,VERTICES,OBJECT,CURSOR,PACKET,BUCKETS,DATA
CALLER,SIZE,CALLER_SHA=0x44c1f0,239,'0b26267f0070d184b76b16662b70832e01263e7dbb759af2ef580b83e948b8b4'
MESH,OBJECT_LIST,SUBMESHES,SHEETS,CAMERA,MIPS=0x760100,0x760400,0x760410,0x760420,0x760500,0x767020
GLOBALS={'camera':0x63c5f0,'objects':0x63c5cc,'submeshes':0x63c5fc,'sheets':0x63c5c8,
 'commands':0x63b600,'packets':0x63c600,'buckets':0x63b5e8}
UV=(0x12345678,0x87654321,0xffff0001,0x80000000,0x7fffffff,0x01020304)
LOOKUP,TRANSPARENCY,SHADE=0x776000,0x777000,0x63b5f0
PACKET_WORDS=64

def inputs():
 shapes=((256,256,256,1280,1280,256),(256,256,1280,256,256,1280))
 zs=((200,200,200),(200,200,201),(2560,2560,2560),(2560,2560,2576),
     (3840,3840,3856),(1082809902,2565,3212162525))
 cases=[dict(coords=xy,depths=z,material=m,mask=0,count=n,slot=slot,expanded=x,control=0x37f)
  for xy,z,m,n,slot,x in product(shapes,zs,(-32768,99,100,200,300,303),(1,3),(18,19,22,23),(0,1))]
 cases += [dict(coords=shapes[0],depths=zs[-1],material=0,mask=0,count=3,slot=slot,expanded=1,control=pc|rc)
  for slot,pc,rc in product((18,19,22,23),(0x7f,0x27f,0x37f),(0,0x400,0x800,0xc00))]
 cases += [dict(coords=shapes[0],depths=zs[3],material=m,mask=mask,count=3,slot=slot,expanded=1,control=0x37f)
  for m,mask,slot in product((0,100),(-1,1,0x80000000),(18,19,22,23))]
 return cases

def one(o,case):
 e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,o.size);e.mem_write(BASE,o.image)
 assert digest(o.image[CALLER-BASE:CALLER-BASE+SIZE])==CALLER_SHA
 e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM))
 def put(a,v):e.mem_write(a,words(v))
 def get(a):return struct.unpack('<I',e.mem_read(a,4))[0]
 for n,v in (('camera',CAMERA),('objects',OBJECT_LIST),('submeshes',SUBMESHES),('sheets',SHEETS),
             ('commands',CURSOR),('packets',PACKET),('buckets',BUCKETS)):put(GLOBALS[n],v)
 e.mem_write(CAMERA,bytes(168));put(CAMERA+0x60,1);put(CAMERA+0x58,case['expanded'])
 put(0x49c9b4,0);put(0x49c9ac,0);put(OBJECT+8,0)
 e.mem_write(OBJECT+30,struct.pack('<h',case['material']))
 put(OBJECT_LIST,OBJECT);put(SUBMESHES,MESH);put(SUBMESHES+4,VERTICES);put(SHEETS,MIPS)
 put(MIPS-20,0x12340000)
 # Global transparency address is authenticated from matching.json when rendering.
 put(TRANSPARENCY_GLOBAL,TRANSPARENCY);put(SHADE,LOOKUP)
 for name,v in (('_g_lisaRasterClipLeftFixed',0),('_g_lisaRasterClipRightBound',4096),
  ('_g_lisaRasterClipTopBound',0),('_g_lisaRasterClipBottomBound',4096),('_g_lisaSceneOrientationMask',case['mask'])):put(DATA[name],v)
 e.mem_write(BUCKETS,bytes(6000*4));put(MESH,9);put(MESH+4,case['count'])
 for i in range(3):
  for j in range(3):
   x,y=case['coords'][2*j:2*j+2]
   if i==1:x=-2048+j*256
   for k,v in enumerate((x,y,case['depths'][j])):put(VERTICES+(i*3+j)*12+k*4,v)
 for i in range(case['count']):
  e.mem_write(MESH+116+i*44,words(0xa5a50000|case['slot'],i*3,i*3+1,i*3+2,
   *(u+i for u in UV),0x1010+i*0x101))
 e.mem_map(STACK&~4095,4096);put(STACK,STOP);e.reg_write(UC_X86_REG_ESP,STACK)
 e.reg_write(UC_X86_REG_FPCW,case['control']);e.reg_write(UC_X86_REG_FPTAG,0xffff)
 e.emu_start(CALLER,STOP,count=100000)
 assert e.reg_read(UC_X86_REG_EIP)==STOP and e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.reg_read(UC_X86_REG_EAX)==0
 assert e.reg_read(UC_X86_REG_FPCW)==case['control'] and e.reg_read(UC_X86_REG_FPTAG)==0xffff
 n=get(CAMERA+0x68);assert n<=case['count'] and get(0x50dd6c)==0
 assert get(0x4cdc84)==CURSOR+n*8 and get(0x50dddc)==MESH+116+case['count']*44 and get(CURSOR+n*8)==0
 offsets,nexts=[-1]*3,[-1]*3
 for i in range(n):
  p=get(CURSOR+i*8);assert PACKET<=p<PACKET+PACKET_WORDS*4 and (p-PACKET)%4==0
  offsets[i]=(p-PACKET)//4;previous=get(CURSOR+i*8+4)
  assert previous==0 or CURSOR<=previous<CURSOR+i*8 and (previous-CURSOR)%8==0
  nexts[i]=(previous-CURSOR)//8 if previous else -1
 heads=[]
 for i,v in enumerate(struct.unpack('<6000I',e.mem_read(BUCKETS,6000*4))):
  if v:
   assert CURSOR<=v<CURSOR+n*8 and (v-CURSOR)%8==0;heads.append((i,(v-CURSOR)//8))
 values=list(struct.unpack('<64I',e.mem_read(PACKET,PACKET_WORDS*4)))
 pointer_offsets=[v-MESH if MESH<=v<MESH+116+3*44 else -1 for v in values]
 return dict(**case,emitted=n,packet_words=values,pointers=pointer_offsets,offsets=offsets,next=nexts,heads=heads)

def render(root):
 global TRANSPARENCY_GLOBAL
 import json
 TRANSPARENCY_GLOBAL=json.loads((root/'decomp/matching.json').read_bytes())['global_symbols']['_g_pLisaTransparencyLUT']['va']
 o=Oracle(root);rows=[one(o,case) for case in inputs()]
 text=['/* Original whole-caller controls generated for this run. */','#include <stdint.h>',
 'typedef struct BlendCase {',' int32_t coords[6],depths[3],material;',
 ' uint32_t mask,count,slot,expanded,control,emitted,packet_words[64];',
 ' int32_t pointers[64],offsets[3],next[3];',' uint32_t used_buckets;',
 ' int32_t bucket_index[3],bucket_head[3];','} BlendCase;','static const BlendCase blend_cases[] = {']
 array=lambda v:'{'+','.join('0x%08xu'%(n&0xffffffff) for n in v)+'}'
 for r in rows:
  indices=[v[0] for v in r['heads']]+[-1]*(3-len(r['heads']))
  heads=[v[1] for v in r['heads']]+[-1]*(3-len(r['heads']))
  text.append(' {'+','.join((array(r['coords']),array(r['depths']),str(r['material']),
   *(str(r[n]) for n in ('mask','count','slot','expanded','control','emitted')),array(r['packet_words']),
   array(r['pointers']),array(r['offsets']),array(r['next']),str(len(r['heads'])),array(indices),array(heads)))+'},')
 return '\n'.join([*text,'};','']),rows
