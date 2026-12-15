"""Whole-original scene-caller numeric controls for both billboard handlers."""
from itertools import product
import struct
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EIP,UC_X86_REG_ESP,UC_X86_REG_FPCW,UC_X86_REG_FPTAG
from table_init.contract import BASE,STACK,STOP,words
from oracle import Oracle,SPECS,RAM,END,VERTICES,OBJECT,CURSOR,PACKET,BUCKETS,CALLER
MESH,OBJECT_LIST,SUBMESHES,SHEETS,CAMERA,MIPS=0x760100,0x760400,0x760410,0x760420,0x760500,0x767020
GLOBALS={'camera':0x63c5f0,'objects':0x63c5cc,'submeshes':0x63c5fc,'sheets':0x63c5c8,
 'commands':0x63b600,'packets':0x63c600,'buckets':0x63b5e8}
PREFIX,SUFFIX=32,32

def inputs(slot):
 zs=(199,200,201,204,2500,35000,0x7fffffff,1533916891)
 dims=((201,-201),(625,1875),(0x7fffffff,0x7fffffff))
 projection=(207,) if slot==7 else (-32768,207,0x7fffffff)
 cases=[dict(z=z,width=w,height=h,material=m,count=n,projection_y=y,control=0x37f,
   x=54321,y=-87654,u0=-30,v0=17,u1=50,v1=-39)
  for z,(w,h),m,n,y in product(zs,dims,(-32768,99,100,210),(1,3),projection)]
 cases += [dict(z=z,width=w,height=-w,material=m,count=3,projection_y=207,control=pc|rc,
   x=54321,y=-87654,u0=-30,v0=17,u1=50,v1=-39)
  for (z,w),m,pc,rc in product(((201,201),(204,51),(1533916891,625)),(0,100),
   (0x7f,0x27f,0x37f),(0,0x400,0x800,0xc00))]
 cases += [dict(z=201,width=201,height=-201,material=0,count=3,projection_y=y,control=0x37f,
   x=-0x80000000,y=0x7fffffff,u0=a,v0=b,u1=b,v1=a)
  for a,b,y in product((0,-1,0x7fffffff,0x80000000),(1,-0x80000000),(207,0))]
 return cases

def one(o,case):
 e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,o.size);e.mem_write(BASE,o.image)
 e.mem_map(RAM,END-RAM);e.mem_write(RAM,b'\xa5'*(END-RAM))
 def put(a,v):e.mem_write(a,words(v))
 def get(a):return struct.unpack('<I',e.mem_read(a,4))[0]
 for n,v in (('camera',CAMERA),('objects',OBJECT_LIST),('submeshes',SUBMESHES),('sheets',SHEETS),
  ('commands',CURSOR),('packets',PACKET),('buckets',BUCKETS)):put(GLOBALS[n],v)
 e.mem_write(CAMERA,bytes(168));put(CAMERA+0x60,1);put(CAMERA+0x84,case['projection_y'])
 put(0x49c9b4,0);put(0x49c9ac,0);put(OBJECT+8,0)
 e.mem_write(OBJECT+30,struct.pack('<h',case['material']))
 put(OBJECT_LIST,OBJECT);put(SUBMESHES,MESH);put(SUBMESHES+4,VERTICES);put(SHEETS,MIPS)
 put(MIPS-20,0x12340000);put(0x63b5f0,0x776000);put(0x63c5f4,0x777000)
 e.mem_write(BUCKETS-PREFIX*4,bytes((6000+PREFIX+SUFFIX)*4))
 put(MESH,3);put(MESH+4,case['count'])
 for i in range(3):e.mem_write(VERTICES+i*12,words(case['x'],case['y'],200 if i==1 else case['z']))
 for i in range(case['count']):
  e.mem_write(MESH+44+i*36,words(0xa5a50000|o.slot,i,case['u0']+i,case['v0']-i,
   case['u1']+i,case['v1']-i,0x1010+i*0x101,case['width'],case['height']))
 e.mem_map(STACK&~4095,4096);put(STACK,STOP);e.reg_write(UC_X86_REG_ESP,STACK)
 e.reg_write(UC_X86_REG_FPCW,case['control']);e.reg_write(UC_X86_REG_FPTAG,0xffff)
 e.emu_start(CALLER,STOP,count=100000)
 assert e.reg_read(UC_X86_REG_EIP)==STOP and e.reg_read(UC_X86_REG_ESP)==STACK+4 and e.reg_read(UC_X86_REG_EAX)==0
 assert e.reg_read(UC_X86_REG_FPCW)==case['control'] and e.reg_read(UC_X86_REG_FPTAG)==0xffff
 n=get(CAMERA+0x68);assert n<=case['count'] and get(0x50dd6c)==0
 assert get(0x4cdc84)==CURSOR+n*8 and get(0x50dddc)==MESH+44+case['count']*36 and get(CURSOR+n*8)==0
 offsets,nexts=[-1]*3,[-1]*3;pointer_offsets=[-1]*64
 for i in range(n):
  p=get(CURSOR+i*8);assert p==PACKET+i*68
  offsets[i]=(p-PACKET)//4;previous=get(CURSOR+i*8+4)
  assert previous==0 or CURSOR<=previous<CURSOR+i*8 and (previous-CURSOR)%8==0
  nexts[i]=(previous-CURSOR)//8 if previous else -1
  for field,expected in ((4,p+20),(8,p+52)):
   assert get(p+field)==expected;pointer_offsets[(p-PACKET+field)//4]=expected-PACKET
 heads=[]
 for i,v in enumerate(struct.unpack('<'+str(6000+PREFIX+SUFFIX)+'I',e.mem_read(BUCKETS-PREFIX*4,(6000+PREFIX+SUFFIX)*4))):
  if v:
   assert CURSOR<=v<CURSOR+n*8 and (v-CURSOR)%8==0;heads.append((i-PREFIX,(v-CURSOR)//8))
 assert len(heads)<=3
 return dict(**case,emitted=n,packet_words=list(struct.unpack('<64I',e.mem_read(PACKET,256))),
  pointers=pointer_offsets,offsets=offsets,next=nexts,heads=heads)

def render(root,rva):
 o=Oracle(root,rva);rows=[one(o,c) for c in inputs(o.slot)]
 text=['/* Authenticated whole-original scene caller, generated per run. */','#include <stdint.h>',
  '#define BILLBOARD_SLOT '+str(o.slot),'#define BUCKET_PREFIX 32','#define BUCKET_SUFFIX 32',
  'typedef struct BillboardCase {',' int32_t z,width,height,material,projection_y,x,y,u0,v0,u1,v1;',
  ' uint32_t count,control,emitted,packet_words[64];',' int32_t pointers[64],offsets[3],next[3];',
  ' uint32_t used_buckets;',' int32_t bucket_index[3],bucket_head[3];','} BillboardCase;',
  'static const BillboardCase billboard_cases[] = {']
 array=lambda vs:'{'+','.join('0x%08xu'%(v&0xffffffff) for v in vs)+'}'
 for r in rows:
  indices=[h[0] for h in r['heads']]+[-1]*(3-len(r['heads']));heads=[h[1] for h in r['heads']]+[-1]*(3-len(r['heads']))
  text.append(' {'+','.join((*(str(r[n]) if r[n]<0x80000000 else '0x%08xu'%r[n] for n in ('z','width','height','material','projection_y','x','y','u0','v0','u1','v1')),
   *(str(r[n]) for n in ('count','control','emitted')),array(r['packet_words']),array(r['pointers']),array(r['offsets']),array(r['next']),str(len(r['heads'])),array(indices),array(heads)))+'},')
 return '\n'.join([*text,'};','']),rows
