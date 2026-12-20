"""Authenticate the complete original quad and construct bounded native frame cases."""
import json,struct
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM,CS_OP_MEM
from matching_core import Coff
from table_init.contract import digest
BASE,RVA,SIZE=0x400000,0x31d00,831
def error_bytes():
 out=bytearray()
 for text,n in [('FEL VID LI_MOVEOBJECT TRAN SPRITE\n',36),('FEL VID LI_MOVEOBJECT HANDLE PLOT\n',36),('FEL VID LI_MOVEOBJECT SUPER PLOT\n',36),('FEL VID LI_MOVEOBJECT FLYING PARTS\n',36),('FEL VID LI_MOVEOBJECT LIGHTENING\n',36),('FEL VID LI_MOVEOBJECT WATER SPLASH\n',36),('FEL VID LI_MOVEOBJECT WEATHER\n',32)]:
  data=text.encode()+b'\0';assert len(data)<=n;out+=data+bytes(n-len(data))
 assert len(out)==248;return bytes(out)
def boundary(raw):
 code,refs=Coff(raw).function('_Race_UpdateSceneryParticles');off,=[o for o,n,k in refs if (n,k)==('_Race_UpdateSnapshotQuadParticleType9',20)]
 assert off>0 and code[off-1]==0xe8
 return dict(entry=0,operand=off,continuation=off+4,caller_bytes=len(code),executed_call=off-1,scope='Execute full gateway entry. Case9 supplies both arguments and performs actual cleanup; only reference-phase E8 operand changes.')
def render(root):
 from oracle import Oracle,PUBLIC,CALLS,ERRORS
 o=Oracle(root);code=o.image[RVA:RVA+SIZE]
 assert o.image[ERRORS-BASE:ERRORS-BASE+248]==error_bytes()
 md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;seq=list(md.disasm(code,BASE+RVA));assert sum(i.size for i in seq)==SIZE
 parent=o.image[0x34190:0x34190+496];pi=list(md.disasm(parent[:449],0x434190));assert sum(i.size for i in pi)==449
 site,=[i.address for i in pi if i.mnemonic=='call' and i.operands[0].type==CS_OP_IMM and i.operands[0].imm==BASE+RVA];assert site==0x4341fb
 operands=[];extents={'_g_sceneryGeometryRecords':160000,'_g_raceParticleErrors':248}
 for i in seq:
  if i.mnemonic=='call':
   assert i.operands[0].type==CS_OP_IMM and i.imm_size==4
   name,=[n for n,v in CALLS.items() if v==i.operands[0].imm];operands.append((i.address-BASE-RVA+i.imm_offset,name,0,20))
  elif i.group(1):assert i.operands[0].type==CS_OP_IMM and BASE+RVA<=i.operands[0].imm<BASE+RVA+SIZE
  for op in i.operands:
   if op.type==CS_OP_MEM:a=op.mem.disp&0xffffffff;offset=i.disp_offset;size=i.disp_size
   elif op.type==CS_OP_IMM and not i.group(1) and i.mnemonic!='call':a=op.imm&0xffffffff;offset=i.imm_offset;size=i.imm_size
   else:continue
   if not BASE<=a<BASE+o.size:continue
   matches=[(n,v) for n,v in PUBLIC.items() if v<=a<v+extents.get(n,4)];assert len(matches)==1
   name,value=matches[0];at=i.address-BASE-RVA+offset;assert size==4 and struct.unpack_from('<I',code,at)[0]==a
   operands.append((at,name,a-value,6))
 profiles=[{},dict(ticks=2),dict(ticks=3),dict(ticks=4),dict(step=0,ticks=2),dict(frame=1023,step=1,ticks=3),dict(step=-1024,ticks=2),dict(frame=-1024,ticks=2),dict(lifetime=0),dict(lifetime=-1,ticks=2),dict(slot=0),dict(slot=199,ticks=3),dict(anchor_y=-0x80000000),dict(anchor_x=511*1024+1023,anchor_z=254*1024+1023),dict(frame=-3072,step=0),dict(frame=-1023,step=0)]
 rectangles=[(i*7+1)&0xffffffff for i in range(32)];rectangles[0:4]=[0x80000000,0x7fffffff,0xffffffff,0x12345678]
 inputs=[]
 for c in profiles:
  values=[9,-31,17,53,101,-103,107,-109,113,-127,131,-137,139,0,0x1234abcd,c.get('anchor_x',300*1024+7),c.get('anchor_y',-7*1024-23),c.get('anchor_z',1024),c.get('frame',0),c.get('step',1024),0,c.get('lifetime',3),0x2468ace0,0x55555555,0x99999999]
  inputs.append([c.get('slot',2),c.get('ticks',1),values,rectangles])
 def nums(v):return ','.join('0x%08xu'%(x&0xffffffff) for x in v)
 lines=['/* Privately generated only from authenticated original and explicit fixture inputs. */',
  'static const unsigned char original_function[] = {'+nums(code)+'};',
  'static const ReferenceOperand operands[] = {'+','.join('{'+str(at)+',(const void *)&'+name[1:]+','+str(add)+','+str(k)+'}' for at,name,add,k in operands)+'};',
  'static const unsigned char original_errors[] = {'+nums(error_bytes())+'};',
  'typedef struct QuadInput {uint32_t slot,ticks,words[25],rectangles[32];} QuadInput;',
  'static const QuadInput inputs[] = {']
 lines += ['{'+str(slot)+','+str(ticks)+',{'+nums(values)+'},{'+nums(rects)+'}},' for slot,ticks,values,rects in inputs]
 lines += ['};','#define QUAD_BASE_CASES '+str(len(inputs)),'#define QUAD_TOTAL_CASES (QUAD_BASE_CASES*3*4*2)','']
 return '\n'.join(lines),dict(original=o.target['sha256'].lower(),function=dict(rva=RVA,bytes=SIZE,sha256=digest(code),operands=operands),original_parent=dict(rva=0x34190,bytes=496,instruction_bytes=449,padding_bytes=3,switch_bytes=44,sha256=digest(parent),call=site,arguments=2),base_cases=len(inputs),total_cases=len(inputs)*24,inputs_sha256=digest(json.dumps(inputs,separators=(',',':')).encode()),limits='Sixteen ordinary native type9 scenarios,1..4 complete gateway frames each,with three precisions/four rounding modes/zero or two incoming live x87 values. Full particle/geometry/descriptor/object/grid/notification/frame/config buffers compared after every frame. No malformed/interleaved native recovery,other particle types,raster/audio/device/game fidelity. Void EAX excluded.')
