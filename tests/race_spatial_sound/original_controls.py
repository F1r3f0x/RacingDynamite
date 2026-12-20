"""Authenticated original root, numeric operands and normally returning native inputs."""
import json,struct
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM,CS_OP_MEM
from matching_core import Coff
from table_init.contract import digest
BASE,RVA,SIZE=0x400000,0x3e710,673
SHA='bd0ebb9ee30780cc545b831f80df4a96fb526a4482c8266e07fd9a29cfe4ae23'
CALLS={'__ftol':0x46950c,'_Audio_PlaySoundRequest':0x4579b0}
def boundary(raw):
 code,refs=Coff(raw).function('_Race_SelectAutomaticGear');off,=[o for o,n,k in refs if (n,k)==('_Race_PlaySpatialSound',20)]
 assert code[off-1]==0xe8 and code[off+4:off+7]==bytes.fromhex('83c424')
 return dict(entry=off-1,operand=off,continuation=off+7,caller_bytes=len(code),executed_bytes=code[off-1:off+7].hex(),scope='Actual accepted gear caller CALL and36byte cleanup with guarded nine-word argument/return frame. Earlier gear routing/coordinate conversions and later publication are separate accepted behavior, not executed in this span.')
def render(root):
 from oracle import Oracle
 o=Oracle(root);code=o.image[RVA:RVA+SIZE];assert digest(code)==SHA
 md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;seq=list(md.disasm(code,BASE+RVA));assert sum(i.size for i in seq)==SIZE
 parent=o.image[0x44e20:0x44e20+378];assert digest(parent)=='2dee373a5a28032be942c56e496d14b09f5cd7ee5d4cf30b17f927fd665af414'
 pi=list(md.disasm(parent,0x444e20));assert sum(i.size for i in pi)==378
 site,=[i.address for i in pi if i.mnemonic=='call' and i.operands[0].type==CS_OP_IMM and i.operands[0].imm==BASE+RVA]
 assert parent[site-0x444e20+5:site-0x444e20+8]==bytes.fromhex('83c424')
 from oracle import PUBLIC,db,fb
 extents={'_g_TrackFlybyCameras':420,'_g_raceSpatialSoundRequest':32,'_g_RaceTimer':8};operands=[]
 for i in seq:
  if i.mnemonic=='call':
   assert i.operands[0].type==CS_OP_IMM and i.imm_size==4
   name,=[n for n,a in CALLS.items() if a==i.operands[0].imm];operands.append((i.address-BASE-RVA+i.imm_offset,name,0,20))
  elif i.group(1):assert i.operands[0].type==CS_OP_IMM and BASE+RVA<=i.operands[0].imm<BASE+RVA+SIZE
  for op in i.operands:
   if op.type==CS_OP_MEM:a=op.mem.disp&0xffffffff;off=i.disp_offset;size=i.disp_size
   elif op.type==CS_OP_IMM and not i.group(1) and i.mnemonic!='call':a=op.imm&0xffffffff;off=i.imm_offset;size=i.imm_size
   else:continue
   if not BASE<=a<BASE+o.size:continue
   at=i.address-BASE-RVA+off;assert size==4 and struct.unpack_from('<I',code,at)[0]==a
   if 0x47a860<=a<0x47a888:
    assert (a-0x47a860)%8==0;operands.append((at,None,(a-0x47a860)//8,7))
   else:
    name,value=[(n,v) for n,v in PUBLIC.items() if v<=a<v+extents.get(n,4)][0]
    assert sum(v<=a<v+extents.get(n,4) for n,v in PUBLIC.items())==1;operands.append((at,name,a-value,6))
 inputs=[];excluded=[]
 for i,c in enumerate(o.scenarios()):
  if any(k in c for k in ['mode','root','result']) or c.get('leader',0) not in [0,1,2] or c.get('track',0) not in range(7) or c.get('camera',0) not in [0,1,2]:excluded.append(i);continue
  assert o.capture(None,c)['final']['outcome']=='returned'
  row=[c.get(n,v) for n,v in zip(('bank','group','sample','loops','volume','frequency','priority','x','z'),(0,4,2,0,0xd000,22000,0,fb(10.75),fb(-20.25)))]
  value=c.get('timer',db(0.));row += [value&0xffffffff,value>>32,c.get('split',0),c.get('split_mode',0),c.get('leader',0),c.get('track',0),c.get('camera',0)]
  for field in ['world_x','world_z']:
   for j in range(3):value=c.get(field+str(j),db(0.));row += [value&0xffffffff,value>>32]
  row += [c.get('finish'+str(j),0) for j in range(3)]+[c.get('retention',0x8f8e8d8c)]
  assert len(row)==32;inputs.append(row)
 def nums(v):return ','.join('0x%08xu'%(x&0xffffffff) for x in v)
 lines=['/* Original instructions/data, privately generated from authenticated input. */',
  'static const unsigned char original_function[] = {'+nums(code)+'};',
  'static const ReferenceOperand operands[] = {'+','.join('{'+str(at)+','+('(const void *)&'+n[1:] if n else '0')+','+str(add)+','+str(k)+'}' for at,n,add,k in operands)+'};',
  'static const unsigned char original_coefficients[] = {'+nums(o.image[0x7a860:0x7a888])+'};',
  'static const unsigned char original_camera[] = {'+nums(o.camera_bytes)+'};',
  'typedef struct SpatialInput {uint32_t words[32];} SpatialInput;',
  'static const SpatialInput inputs[] = {']
 lines += ['{{'+nums(row)+'}},' for row in inputs]
 lines += ['};','#define SPATIAL_BASE_CASES '+str(len(inputs)),'#define SPATIAL_TOTAL_CASES (SPATIAL_BASE_CASES*3*4*2)','']
 return '\n'.join(lines),dict(original=o.target['sha256'].lower(),function=dict(rva=RVA,bytes=SIZE,sha256=SHA,operands=operands),original_parent=dict(rva=0x44e20,bytes=378,sha256=digest(parent),call=site,cleanup=36),base_cases=len(inputs),total_cases=len(inputs)*24,inputs_sha256=digest(json.dumps(inputs,separators=(',',':')).encode()),excluded_scenarios=excluded,
  limits='Normally returning gear CALL/36byte cleanup, real locked FTOL and real Audio_PlaySoundRequest with ordinary disabled backend. All request/listener/camera/config and return/ABI/definedFP compared; malformed/guarded roots, scripted changes and arbitrary audio results are separate model coverage. No parent routing, device/bank/mixing/audibility or native fault-recovery verdict. Caller argument copies may be reused by the callee; caller return/guard/cleanup must be preserved.')
