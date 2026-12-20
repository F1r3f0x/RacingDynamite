"""Authenticate original instructions, original callers and native gear inputs."""
import json, struct
from capstone import Cs, CS_ARCH_X86, CS_MODE_32, CS_OP_IMM, CS_OP_MEM
from matching_core import Coff
from table_init.contract import digest
BASE,RVA,SIZE=0x400000,0x44e20,378
SHA='2dee373a5a28032be942c56e496d14b09f5cd7ee5d4cf30b17f927fd665af414'
PARENTS=[(0x21bc0,1766,'e158b645d90ac33ff6126f7f64e450be0dc4f171b9f2a69778d7ccf235a2e762',0x42226d),(0x22680,3989,'8f6a120bb1889e5b124359e01c423522cd7223983c721a90e55a946355b7418d',0x423513),(0x41390,3229,'22786e2e5a1de0e55f1309ee29de95039e276833364f04fd2959281c6227eb44',0x441a64)]
CALLS={'__ftol':0x46950c,'_Race_PlaySpatialSound':0x43e710}
def boundary(raw):
 code,refs=Coff(raw).function('_Input_ApplyKeyboardVehicleControls')
 off,=[o for o,n,k in refs if (n,k)==('_Race_SelectAutomaticGear',20)]
 assert code[off-1]==0xe8 and code[off+4:off+7]==bytes.fromhex('83c404')
 return dict(entry=off-1,operand=off,continuation=off+7,caller_bytes=len(code),executed_bytes=code[off-1:off+7].hex(),scope='Actual keyboard caller CALL and four-byte cleanup with guarded raw argument and return frame. Earlier keyboard routing/argument construction and later continuation excluded; parent stays open.')
def render(root):
 from oracle import Oracle
 o=Oracle(root); code=o.image[RVA:RVA+SIZE]; assert digest(code)==SHA
 md=Cs(CS_ARCH_X86,CS_MODE_32); md.detail=True
 seq=list(md.disasm(code,BASE+RVA)); assert sum(i.size for i in seq)==SIZE
 parents=[]
 for rva,size,sha,call in PARENTS:
  raw=o.image[rva:rva+size]; assert digest(raw)==sha
  assert raw[call-BASE-rva]==0xe8 and call+5+struct.unpack_from('<i',raw,call-BASE-rva+1)[0]==BASE+RVA
  parents.append(dict(rva=rva,bytes=size,sha256=sha,call=call))
 extents={'_g_raceTorqueCurves':13200,'_g_raceGearSpeedScale':8,'_g_raceGearAngleLow':8,'_g_raceGearAngleMiddle':8,'_g_raceGearAngleHigh':8}; operands=[]
 for i in seq:
  if i.mnemonic=='call':
   assert i.operands[0].type==CS_OP_IMM and i.imm_size==4
   n,=[n for n,a in CALLS.items() if a==i.operands[0].imm]
   operands.append((i.address-BASE-RVA+i.imm_offset,n,0,20))
  elif i.group(1): assert i.operands[0].type==CS_OP_IMM and BASE+RVA<=i.operands[0].imm<BASE+RVA+SIZE
  for op in i.operands:
   if op.type==CS_OP_MEM: a=op.mem.disp&0xffffffff; off=i.disp_offset; size=i.disp_size
   elif op.type==CS_OP_IMM and not i.group(1) and i.mnemonic!='call': a=op.imm&0xffffffff; off=i.imm_offset; size=i.imm_size
   else: continue
   if not BASE<=a<BASE+o.size: continue
   names=[(n,v) for n,v in o.bindings.items() if v<=a<v+extents.get(n,4)]
   assert len(names)==1 and size==4
   n,v=names[0]; at=i.address-BASE-RVA+off; assert struct.unpack_from('<I',code,at)[0]==a
   operands.append((at,n,a-v,6))
 assert {n for _,n,_,k in operands if k==6}==set(o.bindings)
 inputs=[]; excluded=[]
 from struct import pack,unpack
 def bits(v):return unpack('<Q',pack('<d',v))[0]
 for i,c in enumerate(o.scenarios()):
  if c.get('index',0) not in [0,1,2] or any(k in c for k in ['mode','camera','players','racers','curve_one','curve_two']):excluded.append(i);continue
  assert o.capture(None,c)['final']['outcome']=='returned'
  row=[c.get('index',0)]
  for field,default in [('speed',55.25),('angle',0.),('x',10.75),('z',-20.25)]:
   v=c.get(field,bits(default));row += [v&0xffffffff,v>>32]
  row += [c.get('counter',4),c.get('limit',3),c.get('old',1),c.get('ai',0),c.get('first',5),c.get('second',7)]
  inputs.append(row)
 def nums(values):return ','.join('0x%08xu'%(v&0xffffffff) for v in values)
 lines=['/* Authenticated original; generated privately, never a replacement child. */',
  'static const unsigned char original_function[] = {'+nums(code)+'};',
  'static const ReferenceOperand operands[] = {'+','.join('{'+str(at)+',(const void *)&'+n[1:]+','+str(add)+','+str(k)+'}' for at,n,add,k in operands)+'};',
  'static const unsigned char original_coefficients[] = {'+nums(o.image[0x7ac68:0x7ac88])+'};',
  'typedef struct GearInput {uint32_t index,speed[2],angle[2],x[2],z[2],counter,limit,old,ai,first,second;} GearInput;',
  'static const GearInput inputs[] = {']
 for row in inputs:
  lines.append('{'+nums(row[:1])+','+','.join('{'+nums(row[j:j+2])+'}' for j in [1,3,5,7])+','+nums(row[9:])+'},')
 lines += ['};','#define GEAR_BASE_CASES '+str(len(inputs)),'#define GEAR_TOTAL_CASES (GEAR_BASE_CASES*3*4*2)','']
 return '\n'.join(lines),dict(original=o.target['sha256'].lower(),function=dict(rva=RVA,bytes=SIZE,sha256=SHA,operands=operands),original_parents=parents,base_cases=len(inputs),total_cases=len(inputs)*24,inputs_sha256=digest(json.dumps(inputs,separators=(',',':')).encode()),excluded_scenarios=excluded,
  limits='Normally returning actual keyboard CALL/cleanup, locked FTOL and real spatial-sound/Audio_PlaySoundRequest with soundDisabled=1. No device/bank access or audible verdict. Full state, complete32byte request, ABI and FP compared; faults, aliases, scripted reload changes and nonuniform curve profiles are separate model coverage. Parent routing remains open.')
