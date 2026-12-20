"""Authenticate complete original updater, gateway and normally returning native inputs."""
import json,struct
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM,CS_OP_MEM
from matching_core import Coff
from table_init.contract import digest
BASE,RVA,SIZE=0x400000,0x2aa00,681
SHA='b57b73486d04d9c344e89e3e3ec94fd73fc08cef43a780cc179c1a6978a4bf6d'
CALLS={'__ftol':0x46950c,'_Audio_ResolveVoiceHandle':0x457aa0}
def boundary(raw):
 code,refs=Coff(raw).function('_Race_UpdateSceneryParticles');off,=[o for o,n,k in refs if (n,k)==('_Race_UpdateDynamicSourceVolumes',20)]
 assert off>0 and code[off-1]==0xe8
 return dict(entry=off-1,operand=off,continuation=off+4,caller_bytes=len(code),executed_bytes=code[off-1:off+4].hex(),scope='Actual gateway no-argument CALL with guarded return frame. Earlier particle dispatch/timer/gates and later optional systems excluded from executed span.')
def render(root):
 from oracle import Oracle,PUBLIC,db
 o=Oracle(root);code=o.image[RVA:RVA+SIZE];assert digest(code)==SHA
 md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;seq=list(md.disasm(code,BASE+RVA));assert sum(i.size for i in seq)==SIZE
 parent=o.image[0x34190:0x34190+496];assert digest(parent)=='8aeab0935d55d348fbc49352f34a6b9586a6438478cb57de95eae8f35dc29f0e'
 pi=list(md.disasm(parent[:449],0x434190));assert sum(i.size for i in pi)==449
 site,=[i.address for i in pi if i.mnemonic=='call' and i.operands[0].type==CS_OP_IMM and i.operands[0].imm==BASE+RVA]
 assert site==0x4342a6
 extents={'_g_TrackFlybyCameras':420,'_g_RaceTimer':8,'_g_raceDopplerNumbers':56};operands=[]
 for i in seq:
  if i.mnemonic=='call':
   assert i.operands[0].type==CS_OP_IMM and i.imm_size==4
   n,=[n for n,a in CALLS.items() if a==i.operands[0].imm];operands.append((i.address-BASE-RVA+i.imm_offset,n,0,20))
  elif i.group(1):assert i.operands[0].type==CS_OP_IMM and BASE+RVA<=i.operands[0].imm<BASE+RVA+SIZE
  for op in i.operands:
   if op.type==CS_OP_MEM:a=op.mem.disp&0xffffffff;off=i.disp_offset;size=i.disp_size
   elif op.type==CS_OP_IMM and not i.group(1) and i.mnemonic!='call':a=op.imm&0xffffffff;off=i.imm_offset;size=i.imm_size
   else:continue
   if not BASE<=a<BASE+o.size:continue
   at=i.address-BASE-RVA+off;assert size==4 and struct.unpack_from('<I',code,at)[0]==a
   n,v=[(n,v) for n,v in PUBLIC.items() if v<=a<v+extents.get(n,4)][0]
   assert sum(v<=a<v+extents.get(n,4) for n,v in PUBLIC.items())==1;operands.append((at,n,a-v,6))
 inputs=[];excluded=[]
 for i,c in enumerate(o.scenarios()):
  bad=c.get('count',1)>4 or any(k in c for k in ['mode','root','source_root','desc_root','pos_root','generation_outside']) or c.get('leader',0) not in [0,1,2] or c.get('track',0) not in range(7) or c.get('camera',0) not in [0,1,2,3]
  bad=bad or any(c.get('descriptor'+str(j),j) not in range(4) for j in range(4))
  bad=bad or any((c.get('handle'+str(j),(j<<16)|(j+1))&0xffffffff)>>16 not in range(4) for j in range(4))
  if bad:excluded.append(i);continue
  assert o.capture(None,c)['final']['outcome']=='returned'
  t=c.get('timer',db(0.));row=[c.get(n,v) for n,v in [('count',1),('setting',1),('disabled',0),('initialized',1),('split',0),('leader',0),('track',0),('camera',0)]]+[t&0xffffffff,t>>32]
  for j in range(4):row += [c.get(n+str(j),v) for n,v in [('descriptor',j),('handle',(j<<16)|(j+1)),('generation',j+1),('position',-1),('x',100+j*20),('z',200+j*30)]]
  for j in range(3):
   x=c.get('world_x'+str(j),db(0.));z=c.get('world_z'+str(j),db(0.));row += [x&0xffffffff,x>>32,z&0xffffffff,z>>32,c.get('finish'+str(j),0)]
  assert len(row)==49;inputs.append(row)
 def nums(v):return ','.join('0x%08xu'%(x&0xffffffff) for x in v)
 lines=['/* Privately generated from authenticated original instructions/data. */',
  'static const unsigned char original_function[] = {'+nums(code)+'};',
  'static const ReferenceOperand operands[] = {'+','.join('{'+str(at)+',(const void *)&'+n[1:]+','+str(add)+','+str(k)+'}' for at,n,add,k in operands)+'};',
  'static const unsigned char original_numbers[] = {'+nums(o.image[0x79f30:0x79f68])+'};',
  'static const unsigned char original_camera[] = {'+nums(o.image[0x98538:0x98538+420])+'};',
  'typedef struct DopplerInput {uint32_t words[49];} DopplerInput;',
  'static const DopplerInput inputs[] = {']
 lines += ['{{'+nums(row)+'}},' for row in inputs];lines += ['};','#define DOPPLER_BASE_CASES '+str(len(inputs)),'#define DOPPLER_TOTAL_CASES (DOPPLER_BASE_CASES*3*4*2)','']
 return '\n'.join(lines),dict(original=o.target['sha256'].lower(),function=dict(rva=RVA,bytes=SIZE,sha256=SHA,operands=operands),original_parent=dict(rva=0x34190,bytes=496,instruction_bytes=449,padding_bytes=3,switch_bytes=44,sha256=digest(parent),call=site,arguments=0),base_cases=len(inputs),total_cases=len(inputs)*24,inputs_sha256=digest(json.dumps(inputs,separators=(',',':')).encode()),excluded_scenarios=excluded,
  limits='Normally returning no-argument gateway CALL, actual locked FTOL and real voice resolver. Original numeric56/camera420,source/descriptor/POS/racer/pool/generation/config and return ABI/definedFP compared. Malformed/guarded roots and scripted changes are separate model coverage. No earlier/later gateway operations,bank/device/mixing/audibility or native fault-recovery claim. Void EAX excluded.')
