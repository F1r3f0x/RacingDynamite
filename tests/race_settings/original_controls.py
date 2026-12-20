"""Authenticate complete settings persistence and independently check shuffle/file results."""
import json,struct
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM,CS_OP_MEM
from matching_core import Coff
from table_init.contract import digest
BASE,RVA,SIZE=0x400000,0x225d0,172
def boundary(raw):
 code,refs=Coff(raw).function('_Race_SaveGhostAndStandings');off,=[o for o,n,k in refs if (n,k)==('_Race_SaveSettings',20)]
 assert off>0 and code[off-1]==0xe8
 return dict(entry=0,operand=off,continuation=off+4,caller_bytes=len(code),executed_call=off-1,scope='Execute complete ghost/championship completion root on bounded normal fixture branches. Target CALL reference displacement only;normal cleanup/return unchanged.')
def render(root):
 from oracle import Oracle,PUBLIC,CALLS,FILENAME
 o=Oracle(root);code=o.image[RVA:RVA+SIZE];md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;seq=list(md.disasm(code,BASE+RVA));assert sum(i.size for i in seq)==SIZE
 parent=o.image[0x222b0:0x222b0+796];pi=list(md.disasm(parent,0x4222b0));assert sum(i.size for i in pi)==796
 site,=[i.address for i in pi if i.mnemonic=='call' and i.operands[0].type==CS_OP_IMM and i.operands[0].imm==BASE+RVA];assert site==0x4225bf
 operands=[];extents={'_g_gameSavedSettings':1431,'_g_menuSettingsText':136,'_g_raceNetworkState':12}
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
 profiles=[{},dict(game_mode=0),dict(game_mode=1),dict(game_mode=2),dict(game_mode=-1)]
 profiles += [dict(count=n) for n in [-1,0,1,2,6,11]]
 profiles += [dict(network=n) for n in [-1,0,1,3]]
 profiles += [dict(seed=s) for s in [0,17,25,47,0x7fffffff,0x80000000,0xffffffff]]
 profiles += [dict(screen=v,resolution=v) for v in [-0x80000000,-1,0,1,0x7fffffff]]
 profiles += [dict(file_mode=1),dict(file_mode=1,count=1)]
 inputs=[]
 for c in profiles:
  mode=c.get('game_mode',3);count=c.get('count',3);network=c.get('network',2);seed=c.get('seed',1)&0xffffffff;state=seed;calls=2*count if mode!=0 and count>1 and network==2 else 0
  for _ in range(calls):state=(state*214013+2531011)&0xffffffff
  next_state=(state*214013+2531011)&0xffffffff
  inputs.append([mode,count,network,c.get('screen',0x12345678),c.get('resolution',0x23456789),seed,c.get('file_mode',0),calls,state,(next_state>>16)&0x7fff,next_state])
 def nums(v):return ','.join('0x%08xu'%(x&0xffffffff) for x in v)
 lines=['/* Privately generated from authenticated original and explicit bounded inputs. */','static const unsigned char original_function[] = {'+nums(code)+'};','static const ReferenceOperand operands[] = {'+','.join('{'+str(at)+',(const void *)&'+name[1:]+','+str(add)+','+str(k)+'}' for at,name,add,k in operands)+'};','static const unsigned char original_filename[] = {'+nums(o.image[FILENAME-BASE:FILENAME-BASE+12])+'};','typedef struct SettingsInput {uint32_t mode,count,network,screen,resolution,seed,file_mode,draws,seed_state,next_random,next_state;} SettingsInput;','static const SettingsInput inputs[] = {']
 lines+=['{'+nums(v)+'},' for v in inputs]
 lines+=['};','#define SETTINGS_BASE_CASES '+str(len(inputs)),'#define SETTINGS_TOTAL_CASES (SETTINGS_BASE_CASES*3*4*2)','']
 return '\n'.join(lines),dict(original=o.target['sha256'].lower(),function=dict(rva=RVA,bytes=SIZE,sha256=digest(code),operands=operands),original_parent=dict(rva=0x222b0,bytes=796,sha256=digest(parent),call=site,arguments=0),base_cases=len(inputs),total_cases=len(inputs)*24,inputs_sha256=digest(json.dumps(inputs,separators=(',',':')).encode()),limits='Bounded native full-parent branches on valid separate buffers;real RNG/FTOL/File_Write,normal file and existing-directory controls. Mode2 record-wrap flag bypasses ghost allocation/save. Mode0 ordinary championship path requires complete caller state setup. Excludes ghost serialization,teardown release,malformed/interleaved native recovery and game fidelity.')

def check_original(c,observation):
 from collections import Counter
 from oracle import MODE,COUNT,NETWORK,SCREEN,RESOLUTION,SETTINGS,ORDER,FILENAME
 o=json.loads(json.dumps(observation));checked=Counter();trace=o['accesses'];mode=c.get('mode','')
 if o['final']['outcome']=='fault':checked['first_fault']+=1;return checked
 checked['returned']+=1;MASK=0xffffffff
 expected=bytearray((i*37+11)&255 for i in range(0x597))
 for i in range(11):struct.pack_into('<I',expected,0x133+i*4,0x13570000+i)
 game_mode=c.get('game_mode',3);count=c.get('count',3);network=c.get('network',2);state=c.get('seed',1)&MASK;draws=0
 expected_prefix=[['r',MODE,4,game_mode&MASK]]
 if game_mode:
  expected_prefix.append(['r',COUNT,4,count&MASK])
  if count>1:expected_prefix.append(['r',NETWORK,4,network&MASK])
 assert trace[:len(expected_prefix)]==expected_prefix,(c,trace[:len(expected_prefix)],expected_prefix);checked['gate_read_order']+=1
 def random_word():
  nonlocal state,draws
  state=(214013*state+2531011)&MASK;raw=(state>>16)&0x7fff
  if draws<len(c.get('rng',[])):raw=c['rng'][draws]
  draws+=1;return raw&0x3fff
 def index(raw,n):
  product=raw*n;return product//16384 if product>=0 else-((-product)//16384)
 if game_mode and count>1 and network==2:
  assert count<=11,c
  cached=count;turn=0
  while True:
   turn+=1
   if draws==0 and mode=='count-at-first-random':count=2
   a=index(random_word(),cached)
   if draws==1 and mode=='count-at-second-random':count=1
   if draws==1 and mode=='negative-count-at-second-random':count=-3
   second_raw=random_word();b=index(second_raw,count)
   av,=struct.unpack_from('<I',expected,0x133+a*4);bv,=struct.unpack_from('<I',expected,0x133+b*4)
   struct.pack_into('<I',expected,0x133+a*4,bv)
   if turn==1 and mode=='count-between-swap-stores':count=1
   cached=count;struct.pack_into('<I',expected,0x133+b*4,av)
   if cached<=turn:break
   assert turn<=11,c
  checked['independent_shuffle']+=1
 else:checked['shuffle_disabled']+=1
 assert o['final']['random_calls']==o['final']['unit_calls']==o['final']['conversions']==draws,(c,o['final'],draws)
 checked['draw_conversion_count']+=1
 stored_resolution=0xfedcba98 if mode=='resolution-after-screen-read' else c.get('resolution',0x23456789)&MASK
 struct.pack_into('<I',expected,0x107,c.get('screen',0x12345678)&MASK);struct.pack_into('<I',expected,0x10b,stored_resolution)
 file,=o['final']['files'];args,filename,payload=file;assert args==[FILENAME,SETTINGS,1431] and bytes.fromhex(filename)==b'ign_win.btz\0'
 assert bytes.fromhex(payload)==expected,(c,payload,expected.hex());checked['complete_expected_file_payload']+=1
 writes=[(i,t) for i,t in enumerate(trace) if t[0]=='w' and t[1] in [SETTINGS+0x107,SETTINGS+0x10b]]
 # Shuffle indices are ordinary or bounded negative here,so they do not hit these fields.
 assert len(writes)==2 and [t[1] for i,t in writes]==[SETTINGS+0x107,SETTINGS+0x10b]
 pos=next(i for i,t in enumerate(trace) if t[0]=='file');assert writes[0][0]<writes[1][0]<pos;checked['publication_before_file_order']+=1
 if mode=='count-at-first-random':checked['first_count_cached']+=1
 if mode in ['count-at-second-random','negative-count-at-second-random']:checked['second_count_fresh']+=1
 if mode=='count-between-swap-stores':checked['between_store_count_fresh']+=1
 if mode=='resolution-after-screen-read':checked['resolution_after_screen_read']+=1
 if mode=='resolution-after-screen-store':checked['resolution_cached_before_store']+=1
 return checked
