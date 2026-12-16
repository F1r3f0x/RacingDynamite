"""Prepare the authenticated private builder reference, including its two dispatch tables."""
import json,struct
from pathlib import Path
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM,CS_OP_MEM
from table_init.contract import digest
from oracle import Oracle,ENTRY,PUBLIC

def render(root):
 o=Oracle(root);entry=ENTRY;public=PUBLIC;code=o.image[entry-0x400000:entry-0x400000+1241]
 md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;instructions=list(md.disasm(code[:1193],entry));assert sum(i.size for i in instructions)==1193
 operands=[]
 for i in instructions:
  assert i.mnemonic!='call'
  if i.group(1) and i.operands[0].type==CS_OP_IMM:assert entry<=i.operands[0].imm<entry+1193
  for op in i.operands:
   if op.type==CS_OP_MEM:a=op.mem.disp&0xffffffff;off=i.disp_offset;size=i.disp_size
   elif op.type==CS_OP_IMM and not i.group(1):a=op.imm&0xffffffff;off=i.imm_offset;size=i.imm_size
   else:continue
   if not 0x400000<=a<0x400000+o.size:continue
   if entry<=a<entry+1241:name='@self';add=a-entry
   else:
    matches=[(n,v) for n,v in public.items() if v<=a<v+(64 if n=='_g_menuModelSprites' else 4)];assert len(matches)==1,(hex(i.address),hex(a),matches)
    name,v=matches[0];add=a-v
   at=i.address-entry+off;assert size==4 and struct.unpack_from('<I',code,at)[0]==a;operands.append((at,name,add))
 for at in range(1196,1228,4):
  a,=struct.unpack_from('<I',code,at);assert entry<=a<entry+1193;operands.append((at,'@self',a-entry))
 assert len({x[0] for x in operands})==len(operands)
 header='static const unsigned char original_function[] = {'+','.join(map(str,code))+'};\n'
 header+='static const ReferenceOperand operands[] = {'+','.join('{'+str(at)+','+('0' if n=='@self' else '(const void *)&'+n[1:])+','+str(add)+'}' for at,n,add in operands)+'};\n'
 record=dict(rva=0x10440,bytes=1241,sha256=digest(code),instructions=1193,alignment_bytes=code[1193:1196].hex(),jump_table_offset=1196,jump_table_bytes=32,selector_offset=1228,selector_bytes=code[1228:].hex(),operands=operands,caller=dict(rva=0xc740,bytes=207,sha256=digest(o.image[0xc740:0xc740+207]),call=o.call),limits='Original numeric bytes/data retained;absolute global and self-table operands rebased independently. No function acceptance from preparation.')
 inputs=[dict(seq=0,offset=0,length=3,bytes=36,start=4,mode=0,width=320,height=200,opcode=op,count=count,profile=profile) for op in (7,11,13,15,17,18,19) for count in (0,1,2) for profile in (0,1)]
 inputs += [dict(inputs[0],opcode=255,count=0,profile=p) for p in (0,1)]
 fields=list(inputs[0]);header+='typedef struct FrameInput {'+','.join(['uint32_t '+fields[0]]+fields[1:])+';} FrameInput;\nstatic const FrameInput inputs[] = {\n'
 header+=''.join('{'+','.join('0x%08xu'%(c[k]&0xffffffff) for k in fields)+'},\n' for c in inputs)+'};\n#define FRAME_BASE_CASES '+str(len(inputs))+'\n#define FRAME_TOTAL_CASES (FRAME_BASE_CASES*24)\n'
 record.update(base_cases=len(inputs),total_cases=len(inputs)*24,inputs_sha256=digest(json.dumps(inputs,sort_keys=True,separators=(',',':')).encode()),scope='Whole current menu script-frame caller with real initialized raster providers and disabled audio.44 opcode/count/clipping profiles across24 masked FP modes/stacks; original/repeated-original/C. Only builder CALL operand redirected/restored. Full packets,list,points,framebuffer,counters,context,dispatcher state,ABI/guards and defined FP state compared. One interior line must draw pixels. Not a complete original-game or concurrent/MMIO comparison.')
 return header,record
