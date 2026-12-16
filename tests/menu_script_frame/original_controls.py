"""Authenticated original script-frame reference and native case records."""
import json,struct
from itertools import product
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM,CS_OP_MEM
from matching_core import Coff
from table_init.contract import digest
BASE,RVA,SIZE=0x400000,0xc740,207
SHA='6a7d4791be036b83c5ea37f96059febd069862cecb8012435a9aefe4e972ab6a'
PARENT_RVA,PARENT_SIZE,PARENT_SHA=0x9fb0,6127,'0d09bece523009cde67c9e57367a23a615430b0853e7f2cba72b64715402934f'
CALLS={'_Menu_UpdateAudio':0x403e70,'_Menu_BuildScriptFrameCommands':0x410440,'_Menu_ExecuteRasterCommands':0x40c720}
def boundary(raw):
 code,refs=Coff(raw).function('_Menu_DrawPageFrame')
 offsets=sorted(o for o,n,k in refs if (n,k)==('_Menu_RenderScriptPlayerFrame',20));assert len(offsets)==1
 off,=offsets;assert code[off-1]==0xe8
 return dict(entry=off-1,operand=off,continuation=off+4,caller_bytes=len(code),call_operands=offsets,executed_bytes=code[off-1:off+4].hex(),scope='Actual frame CALL with guarded no-argument return frame; earlier routing and continuation excluded. Parent remains open.')
def native_inputs():
 inputs=[]
 # Native frame indices stay valid even when the next sequence state is outside
 # the nominal table. The old frame is rendered before that next state is used.
 for seq,offset,length,total in product([-1,0,1,2,3],[0,1,2,3],[0,1,3],[0,12,36,-1,-12,0x7fffffff,-0x80000000]):
  inputs.append(dict(seq=seq,offset=offset,length=length,bytes=total,start=4,mode=0,width=320,height=200))
 for mode,w,h in [(0,3,5),(0,-3,5),(0,3,-5),(0,0,0),(1,640,480),(2,800,600),(0,0x7fffffff,-0x80000000)]:
  inputs.append(dict(seq=0,offset=0,length=3,bytes=36,start=4,mode=mode,width=w,height=h))
 return inputs

def render(root):
 from oracle import Oracle
 o=Oracle(root);code=o.image[RVA:RVA+SIZE];assert digest(code)==SHA
 md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;seq=list(md.disasm(code,BASE+RVA));assert sum(i.size for i in seq)==SIZE
 parent=o.image[PARENT_RVA:PARENT_RVA+PARENT_SIZE];assert digest(parent)==PARENT_SHA
 pi=list(md.disasm(parent,BASE+PARENT_RVA));assert sum(i.size for i in pi)==PARENT_SIZE
 calls=[i.address for i in pi if i.mnemonic=='call' and i.operands[0].type==CS_OP_IMM and i.operands[0].imm==BASE+RVA];assert calls==[0x40a474]
 extents={'_g_menuRasterContext':32,'_g_menuStartupTables':64};operands=[]
 for i in seq:
  if i.mnemonic=='call':
   assert i.operands[0].type==CS_OP_IMM and i.imm_size==4
   n,=[n for n,a in CALLS.items() if a==i.operands[0].imm];operands.append((i.address-(BASE+RVA)+i.imm_offset,n,0,20))
  elif i.group(1):assert i.operands[0].type==CS_OP_IMM and BASE+RVA<=i.operands[0].imm<BASE+RVA+SIZE
  for op in i.operands:
   if op.type==CS_OP_MEM:a=op.mem.disp&0xffffffff;off=i.disp_offset;size=i.disp_size
   elif op.type==CS_OP_IMM and not i.group(1) and i.mnemonic!='call':a=op.imm&0xffffffff;off=i.imm_offset;size=i.imm_size
   else:continue
   if not BASE<=a<BASE+o.size:continue
   names=[(n,v) for n,v in o.bindings.items() if v<=a<v+extents.get(n,4)];assert len(names)==1 and size==4
   n,v=names[0];at=i.address-(BASE+RVA)+off;assert struct.unpack_from('<I',code,at)[0]==a;operands.append((at,n,a-v,6))
 assert {n for _,n,_,k in operands if k==6}==set(o.bindings)
 inputs=native_inputs()
 def nums(vals):return ','.join('0x%08xu'%(n&0xffffffff) for n in vals)
 lines=['/* Authenticated original code, private reference only. */',
  'static const unsigned char original_function[] = {'+nums(code)+'};',
  'static const ReferenceOperand operands[] = {'+','.join('{'+str(at)+',(const void *)&'+n[1:]+','+str(add)+','+str(k)+'}' for at,n,add,k in operands)+'};',
  'typedef struct FrameInput {uint32_t seq,offset,length,bytes,start,mode,width,height;} FrameInput;',
  'static const FrameInput inputs[] = {']
 for c in inputs:lines.append('{'+nums([c[k] for k in ['seq','offset','length','bytes','start','mode','width','height']])+'},')
 lines+=['};','#define FRAME_BASE_CASES '+str(len(inputs)),'#define FRAME_TOTAL_CASES (FRAME_BASE_CASES*3*4*2)','']
 return '\n'.join(lines),dict(original=o.target['sha256'].lower(),function=dict(rva=RVA,bytes=SIZE,sha256=SHA,operands=operands),original_parent=dict(rva=PARENT_RVA,bytes=PARENT_SIZE,sha256=PARENT_SHA,calls=calls),base_cases=len(inputs),total_cases=len(inputs)*24,inputs_sha256=digest(json.dumps(inputs,sort_keys=True,separators=(',',':')).encode()),limits='Native valid old frame indices with real audio disabled, real script builder FF-only command streams/one coordinate pair, real empty raster list. Malformed future counter state deliberately retained without invoking another frame. Full routing, next-frame history and populated raster packets excluded; paired/fault/alias coverage separate.')
