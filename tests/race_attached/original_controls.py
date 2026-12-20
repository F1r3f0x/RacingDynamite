"""Authenticate the complete original attached sprite and construct bounded native frame cases."""
import json,struct
from collections import Counter
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM,CS_OP_MEM
from matching_core import Coff
from table_init.contract import digest
BASE,RVA,SIZE=0x400000,0x32bb0,880
def error_bytes():
 out=bytearray()
 for text,n in [('FEL VID LI_MOVEOBJECT TRAN SPRITE\n',36),('FEL VID LI_MOVEOBJECT HANDLE PLOT\n',36),('FEL VID LI_MOVEOBJECT SUPER PLOT\n',36),('FEL VID LI_MOVEOBJECT FLYING PARTS\n',36),('FEL VID LI_MOVEOBJECT LIGHTENING\n',36),('FEL VID LI_MOVEOBJECT WATER SPLASH\n',36),('FEL VID LI_MOVEOBJECT WEATHER\n',32)]:
  data=text.encode()+b'\0';assert len(data)<=n;out+=data+bytes(n-len(data))
 assert len(out)==248;return bytes(out)
def boundary(raw):
 code,refs=Coff(raw).function('_Race_UpdateSceneryParticles');off,=[o for o,n,k in refs if (n,k)==('_Race_UpdateAttachedSpriteParticleType11',20)]
 assert off>0 and code[off-1]==0xe8
 return dict(entry=0,operand=off,continuation=off+4,caller_bytes=len(code),executed_call=off-1,scope='Execute full gateway entry. Case11 supplies both arguments and performs actual cleanup; only reference-phase E8 operand changes.')
def render(root):
 from oracle import Oracle,PUBLIC,CALLS,ERRORS
 o=Oracle(root);code=o.image[RVA:RVA+SIZE]
 assert o.image[ERRORS-BASE:ERRORS-BASE+248]==error_bytes()
 md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;seq=list(md.disasm(code,BASE+RVA));assert sum(i.size for i in seq)==SIZE
 parent=o.image[0x34190:0x34190+496];pi=list(md.disasm(parent[:449],0x434190));assert sum(i.size for i in pi)==449
 site,=[i.address for i in pi if i.mnemonic=='call' and i.operands[0].type==CS_OP_IMM and i.operands[0].imm==BASE+RVA];assert site==0x43420d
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
 profiles=[{},dict(ticks=2),dict(ticks=3),dict(ticks=4),dict(ticks=28,lifetime=27),dict(angle_x=367616,angle_y=367617,angle_z=368639),dict(angle_x=-1,angle_y=-368640,angle_z=-368641),dict(angle_x=-0x80000000,angle_y=0x7fffffff,angle_z=0),dict(step_x=0x7fffffff,step_y=-0x80000000,ticks=3),dict(lifetime=0),dict(lifetime=-1),dict(slot=0,ticks=2),dict(slot=199,ticks=3),dict(index=1,ticks=3),dict(index=2,ticks=3),dict(width=640,height=480,ticks=3)]
 inputs=[]
 for c in profiles:
  values=[11,c.get('index',0),c.get('angle_x',-1025),c.get('angle_y',368641),c.get('angle_z',0x7fffffff),c.get('step_x',17),c.get('step_y',-23),c.get('step_z',31),0,c.get('lifetime',3)]+[0x6b6b6b6b]*15
  coords=[]
  for j in range(3):coords.extend(struct.unpack('<6I',struct.pack('<3d',300.5+13*j,-7.25+13*j,1.75+13*j)))
  inputs.append([c.get('slot',2),c.get('ticks',1),c.get('width',320),c.get('height',200),values,coords])
 def nums(v):return ','.join('0x%08xu'%(x&0xffffffff) for x in v)
 lines=['/* Privately generated only from authenticated original and explicit fixture inputs. */',
  'static const unsigned char original_function[] = {'+nums(code)+'};',
  'static const ReferenceOperand operands[] = {'+','.join('{'+str(at)+',(const void *)&'+name[1:]+','+str(add)+','+str(k)+'}' for at,name,add,k in operands)+'};',
  'static const unsigned char original_errors[] = {'+nums(error_bytes())+'};',
  'typedef struct AttachedInput {uint32_t slot,ticks,width,height,words[25],coordinates[18];} AttachedInput;',
  'static const AttachedInput inputs[] = {']
 lines += ['{'+nums([slot,ticks,width,height])+',{'+nums(values)+'},{'+nums(coords)+'}},' for slot,ticks,width,height,values,coords in inputs]
 lines += ['};','#define ATTACHED_BASE_CASES '+str(len(inputs)),'#define ATTACHED_TOTAL_CASES (ATTACHED_BASE_CASES*3*4*2)','']
 return '\n'.join(lines),dict(original=o.target['sha256'].lower(),function=dict(rva=RVA,bytes=SIZE,sha256=digest(code),operands=operands),original_parent=dict(rva=0x34190,bytes=496,instruction_bytes=449,padding_bytes=3,switch_bytes=44,sha256=digest(parent),call=site,arguments=2),base_cases=len(inputs),total_cases=len(inputs)*24,inputs_sha256=digest(json.dumps(inputs,separators=(',',':')).encode()),limits='Sixteen ordinary native type11 scenarios,1..28 complete gateway frames each,with three precisions/four rounding modes/zero or two incoming live x87 values. Full particle/geometry/descriptor/object/grid/notification/racer/projection/config buffers compared after every frame. No malformed/interleaved native recovery,other particle types,raster/audio/device/game fidelity. Void EAX excluded.')

def check_original(c,observation):
 checked=Counter();MASK=0xffffffff;PERIOD=368640
 o=json.loads(json.dumps(observation));trace=o['accesses']
 if o['final']['outcome']=='fault':checked['first_fault']+=1;return checked
 checked['returned']+=1;slot=c.get('slot',2)&MASK;geo=(0x528800+slot*800)&MASK;particle=c.get('particle',0x772000)
 if c.get('mode')=='particle-geometry':particle=geo
 angles=[c.get(k,v) for k,v in [('angle_x',-1025),('angle_y',368641),('angle_z',0x7fffffff)]];steps=[c.get(k,v) for k,v in [('step_x',17),('step_y',-23),('step_z',31)]]
 def signed(v):v&=MASK;return v-0x100000000 if v&0x80000000 else v
 age=signed(c.get('age',0)+1);life=c.get('lifetime',3)
 for offset,value in [(8,(angles[0]%PERIOD+steps[0])&MASK),(12,(angles[1]%PERIOD+steps[1])&MASK),(16,(angles[2]%PERIOD+steps[2])&MASK),(32,age&MASK)]:
  writes=[t[3] for t in trace if t[0]=='w' and t[1:3]==[particle+offset,4]];assert writes and writes[-1]==value,(c,offset,writes,value);checked['cached_publications']+=1
 calls=[t for t in trace if t[0]=='call'];render=[t for t in calls if t[1] in ['_Lisa_MoveDynamicObject','_Lisa_UpdateObjectSpatialGrid']];assert len(render)==1
 assert render[0][1]==('_Lisa_MoveDynamicObject' if c.get('state',0)==0 else '_Lisa_UpdateObjectSpatialGrid');checked['renderer_choice']+=1
 logs=[t for t in calls if t[1]=='_Log_Printf'];assert len(logs)==int(c.get('state',0)!=0 and c.get('update_result',0)!=0)
 if logs:assert logs[0][2]==[0x4993b4];checked['original_sprite_log']+=1
 hide=[t for t in calls if t[1]=='_Lisa_RemoveObjectFromCell'];assert len(hide)==int(age>=life)
 if hide:
  h=next(i for i,t in enumerate(trace) if t[0:2]==['call','_Lisa_RemoveObjectFromCell']);z=[i for i,t in enumerate(trace) if t[0]=='w' and t[1:4]==[particle,4,0]];assert z and h<z[-1];checked['hide_before_type_clear']+=1
 expected=(250-((c.get('age',0)&MASK)<<3))&MASK;first_conversion=next(i for i,t in enumerate(trace) if t[0]=='convert');clamps=[t[3] for t in trace[:first_conversion] if t[0]=='w' and t[1:3]==[geo+8,4]]
 # Age0 initialization also writes this word;inspect the final1/2-update sequence.
 if signed(expected)<50:assert clamps[-2:]==[expected,50];checked['separate_clamp_write']+=1
 else:assert clamps[-1]==expected;checked['unclamped_write']+=1
 assert o['final']['conversions']==3;checked['three_real_conversions']+=1
 if c.get('mode')=='redirect-height' and c.get('age',0)==0:
  setter,=[t for t in calls if t[1]=='_Lisa_SetDynamicObjectMesh'];assert setter[2][0]==0x776000;checked['setter_root_before_height']+=1
 if c.get('mode')=='redirect-after-height-read' and c.get('age',0)==0:
  setter,=[t for t in calls if t[1]=='_Lisa_SetDynamicObjectMesh'];assert setter[2][0]==0x777000;checked['setter_root_after_height_read']+=1
 return checked
