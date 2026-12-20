"""Authenticate original emitter and construct ordinary native cases."""
import json,struct
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM,CS_OP_MEM
from matching_core import Coff
from table_init.contract import digest
BASE,RVA,SIZE=0x400000,0x44890,898
def boundary(raw):
 code,refs=Coff(raw).function('_Race_UpdateSceneryParticles');off,=[o for o,n,k in refs if (n,k)==('_Race_SpawnEliminationParticles',20)]
 assert off>0 and code[off-1]==0xe8
 return dict(entry=0,operand=off,continuation=off+4,caller_bytes=len(code),executed_call=off-1,scope='One complete native gateway frame. Actual elimination gate,PUSH index,CALL and cleanup. Only reference-phase E8 displacement changes; no continuation patch.')
def render(root):
 from oracle import Oracle,PUBLIC,CALLS
 o=Oracle(root);code=o.image[RVA:RVA+SIZE]
 md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;seq=list(md.disasm(code,BASE+RVA));assert sum(i.size for i in seq)==SIZE
 parent=o.image[0x34190:0x34190+496];pi=list(md.disasm(parent[:449],0x434190));assert sum(i.size for i in pi)==449
 site,=[i.address for i in pi if i.mnemonic=='call' and i.operands[0].type==CS_OP_IMM and i.operands[0].imm==BASE+RVA];assert site==0x43432d
 operands=[];extents={'_g_raceParticleScratch':100}
 for name in PUBLIC:
  if name.startswith('_g_raceElimination'):extents[name]=8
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
   matches=[(n,v) for n,v in PUBLIC.items() if v<=a<v+extents.get(n,4)];assert len(matches)==1,(hex(i.address),hex(a),matches)
   name,value=matches[0];at=i.address-BASE-RVA+offset;assert size==4 and struct.unpack_from('<I',code,at)[0]==a
   operands.append((at,name,a-value,6))
 inputs=[]
 for seed in [0,1,47,48,49,12345,0x7fffffff,0xffffffff]:
  state=seed;draws=[]
  for i in range(9):state=(state*214013+2531011)&0xffffffff;draws.append((state>>16)&0x7fff)
  packets=2+int((draws[8]&0x3fff)<8192);consumed=9+4*(packets-2)
  for i in range(consumed-9):state=(state*214013+2531011)&0xffffffff
  seed_state=state;state=(state*214013+2531011)&0xffffffff;next_random=(state>>16)&0x7fff
  for index in range(3):
   values=[100.5+index,-7.25,200.75-index,1.2345678901234567,-.8765432109876543,.3,-.4,.5]
   words=list(struct.unpack('<16I',struct.pack('<8d',*values)));frame=[-1,3,0x7fffffff][index]
   inputs.append(dict(seed=seed,index=index,frame=frame,words=words,packets=packets,draws=consumed,seed_state=seed_state,next_random=next_random))
 for seed in [25,47]:
  state=seed
  for i in range(9):state=(state*214013+2531011)&0xffffffff
  packets=2+int(((state>>16)&0x3fff)<8192);consumed=9+4*(packets-2)
  for i in range(consumed-9):state=(state*214013+2531011)&0xffffffff
  seed_state=state;state=(state*214013+2531011)&0xffffffff;next_random=(state>>16)&0x7fff
  for field in [3,4]:
   for sign in [-1.,1.]:
    values=[100.5,-7.25,200.75,1.2345678901234567,-.8765432109876543,.3,-.4,.5];values[field]=sign*(2.**54)
    words=list(struct.unpack('<16I',struct.pack('<8d',*values)))
    inputs.append(dict(seed=seed,index=0,frame=3,words=words,packets=packets,draws=consumed,seed_state=seed_state,next_random=next_random))
 assert {c['packets'] for c in inputs}=={2,3}
 def nums(v):return ','.join('0x%08xu'%(x&0xffffffff) for x in v)
 lines=['/* Private original-authenticated reference and independent seeded LCG inputs. */','static const unsigned char original_function[] = {'+nums(code)+'};',
 'static const ReferenceOperand operands[] = {'+','.join('{'+str(at)+',(const void *)&'+name[1:]+','+str(add)+','+str(k)+'}' for at,name,add,k in operands)+'};',
 'static const int32_t original_priorities[] = {0,5,2,90,20,10,10,90,2,50,90,10};',
 'typedef struct EliminationInput {uint32_t seed,index,frame,words[16],packets,draws,seed_state,next_random;} EliminationInput;','static const EliminationInput inputs[] = {']
 for c in inputs:lines.append('{'+nums([c['seed'],c['index'],c['frame']])+',{'+nums(c['words'])+'},'+nums([c['packets'],c['draws'],c['seed_state'],c['next_random']])+'},')
 lines+=['};','#define ELIMINATION_BASE_CASES '+str(len(inputs)),'#define ELIMINATION_GATEWAY_CASES (ELIMINATION_BASE_CASES*3*4*2)','#define ELIMINATION_DIRECT_CASES (ELIMINATION_GATEWAY_CASES*2)','#define ELIMINATION_TOTAL_CASES (ELIMINATION_GATEWAY_CASES*3)','']
 return '\n'.join(lines),dict(original=o.target['sha256'].lower(),function=dict(rva=RVA,bytes=SIZE,sha256=digest(code),operands=operands),original_parent=dict(rva=0x34190,bytes=496,instruction_bytes=449,padding_bytes=3,switch_bytes=44,sha256=digest(parent),call=site,arguments=1),original_crt_rng=o.rng_provider,base_cases=len(inputs),total_cases=len(inputs)*24*3,gateway_cases=len(inputs)*24,direct_cases=len(inputs)*24*2,inputs=inputs,inputs_sha256=digest(json.dumps(inputs,separators=(',',':')).encode()),limits='Unexecuted draft. One full ordinary gateway frame and real normalized RNG,pinned CRT RNG/seed,FTOL and publisher,empty initial pool/valid three-racer state. No full pool/private-work-word,invalid/interleaved native state,subsequent particle updates/rendering/audio or gameplay fidelity.')

def check_original(c,o):
 SCRATCH=0x639330
 checked={k:0 for k in ['two_or_three','two','three','rng_count','primary_fields','optional_fields','velocity_order','tail_retention','nonfinite_low32','first_fault']}
 trace=o['accesses'];final=o['final']
 if final['outcome']=='fault':checked['first_fault']+=1;return checked
 pubs=[t for t in trace if t[0]=='publish'];random=[t for t in trace if t[0]=='crt-random']
 assert len(random)>=9;extra=(random[8][-1]&0x3fff)<8192
 assert len(pubs)==2+extra==final['published'];checked['two_or_three']+=1;checked['three' if extra else 'two']+=1
 assert len(random)==9+4*extra==final['random_calls'];checked['rng_count']+=1
 segment=0
 for i,pub in enumerate(pubs):
  words=struct.unpack('<25I',bytes.fromhex(pub[3]));assert words[0]==1 and words[5]==1024 and words[7]==1024 and words[8]==words[10]==words[16]==words[21]==0
  if i<2:
   assert [words[k] for k in [9,11,12,13,14,22]]==[7,512,0x3e800,0xffffe800,0x4982a8,14];checked['primary_fields']+=1
  else:
   assert [words[k] for k in [9,11,12,13,14,22]]==[5,0x133,0x25800,0x1000,0x498118,25];checked['optional_fields']+=1
  end=next(j for j in range(segment,len(trace)) if trace[j][0]=='publish')
  velocities=[t[1] for t in trace[segment:end] if t[0]=='w' and t[1] in [SCRATCH+16,SCRATCH+20,SCRATCH+24]]
  assert velocities==([SCRATCH+20,SCRATCH+16,SCRATCH+24] if i<2 else [SCRATCH+16,SCRATCH+20,SCRATCH+24]);checked['velocity_order']+=1;segment=end+1
  if c.get('mode')!='tail-after-publish':assert words[23:]==(0x6b6b6b6b,0x6b6b6b6b);checked['tail_retention']+=1
 if c.get('x') in (0x7ff0000000000000,0xfff0000000000000,0x7ff8000000000042,0x7ff0000000000043):
  assert struct.unpack('<25I',bytes.fromhex(pubs[0][3]))[1]==0;checked['nonfinite_low32']+=1
 return checked
