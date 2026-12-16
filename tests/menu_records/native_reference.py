"""Derive the complete record-display reference and actual CALL fixtures."""
import itertools,json,struct
from pathlib import Path
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM,CS_OP_MEM
from oracle import Oracle,ENTRY,PUBLIC,CALLS
from table_init.contract import digest

def render(root):
 o=Oracle(root);code=o.image[0xc1e0:0xc1e0+819];entry=ENTRY;public=PUBLIC;calls=CALLS;extents={'_g_fonts':48000,'_g_menuPersistentSettings':1431,'_g_menuStartupTables':64,'_g_SystemFonts':32,'_g_menuKeyOptionLabels':44}
 md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;seq=list(md.disasm(code,entry));assert sum(i.size for i in seq)==819
 operands=[]
 for i in seq:
  if i.mnemonic=='call':
   assert i.operands[0].type==CS_OP_IMM and i.imm_size==4;name,=[n for n,v in calls.items() if v==i.operands[0].imm];operands.append((i.address-entry+i.imm_offset,name,0,20))
  elif i.group(1):assert i.operands[0].type==CS_OP_IMM and entry<=i.operands[0].imm<entry+819
  for op in i.operands:
   if op.type==CS_OP_MEM:a=op.mem.disp&0xffffffff;off=i.disp_offset;size=i.disp_size
   elif op.type==CS_OP_IMM and not i.group(1) and i.mnemonic!='call':a=op.imm&0xffffffff;off=i.imm_offset;size=i.imm_size
   else:continue
   if not 0x400000<=a<0x400000+o.size:continue
   matches=[(n,v) for n,v in public.items() if v<=a<v+extents.get(n,4)];assert len(matches)==1,(hex(i.address),hex(a),matches);n,v=matches[0];at=i.address-entry+off;assert size==4 and struct.unpack_from('<I',code,at)[0]==a;operands.append((at,n,a-v,6))
 assert len(operands)==len({p[0] for p in operands})
 header='static const unsigned char original_function[] = {'+','.join(map(str,code))+'};\nstatic const ReferenceOperand operands[] = {'+','.join('{'+str(at)+',(const void *)&'+n[1:]+','+str(add)+','+str(kind)+'}' for at,n,add,kind in operands)+'};\n'
 inputs=[dict(track=t,mode=m,font=f,span=s) for t,m,f,s in itertools.product((0,6),(0,1,-1),(0,2,29),(0,1))]
 header+='typedef struct FrameInput {uint32_t track,mode,font,span;} FrameInput;\nstatic const FrameInput inputs[] = {\n'+''.join('{'+','.join('0x%08xu'%(c[k]&0xffffffff) for k in ('track','mode','font','span'))+'},\n' for c in inputs)+'};\n#define FRAME_BASE_CASES '+str(len(inputs))+'\n#define FRAME_TOTAL_CASES (FRAME_BASE_CASES*24)\n'
 record=dict(original=o.target['sha256'].lower(),rva=0xc1e0,bytes=len(code),sha256=digest(code),operands=operands,caller=dict(rva=0x9fb0,bytes=6127,sha256=digest(o.image[0x9fb0:0x9fb0+6127]),calls=[0x40a3cf,0x40a56e]),base_cases=len(inputs),total_cases=len(inputs)*24,inputs_sha256=digest(json.dumps(inputs,sort_keys=True,separators=(',',':')).encode()),scope='864 original/repeated-original/C scenarios across36 bounded track/kind/font/actualCALL combinations and24 masked FP modes/stacks. Two measured no-argument CALLs in complete authenticated current Menu_DrawPageFrame;earlier routing/continuation excluded. Real background/CRT/font/formatter/Gfx dispatch/rendering. Generated tiles/glyph data,full scratch/main buffers/settings/fonts/time/state,nodepayload/topology,ABI/guards/FP compared;heap node/code addresses normalized.')
 return header,record
