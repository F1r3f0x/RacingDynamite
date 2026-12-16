"""Recover complete original initializer and every HIGHLOW data operand independently."""
import itertools,json,struct
from pathlib import Path
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_MEM,CS_OP_IMM,CS_GRP_JUMP
from windows_tracking import load_target
from table_init.contract import digest

def render(root):
 root=Path(root);target,raw=load_target(root);pe=pefile.PE(data=raw);entry=0x40c810;body=pe.get_data(0xc810,578);assert digest(body)=='2cedbb3de92ad520d36636878f14512804b9699f583e21205146a6c41a9c6f64'
 assert digest(pe.get_data(0x4740,65))=='c26e3226208bd1c576b32745044eac7653781f8734419c859223970292f60efe'
 op,disp=struct.unpack('<Bi',pe.get_data(0x475d,5));assert op==0xe8 and 0x404762+disp==entry
 md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;instructions=list(md.disasm(body,entry));assert sum(i.size for i in instructions)==578
 refs=[]
 for ins in instructions:
  assert ins.mnemonic!='call'
  if ins.group(CS_GRP_JUMP):assert ins.operands[0].type==CS_OP_IMM and entry<=ins.operands[0].imm<entry+578
  for operand in ins.operands:
   if operand.type==CS_OP_MEM and 0x4bf580<=operand.mem.disp<0x4bf580+1431:
    assert ins.disp_size==4;refs.append((ins.address-entry+ins.disp_offset,operand.mem.disp-0x4bf580))
   if operand.type==CS_OP_IMM and 0x4bf580<=operand.imm<0x4bf580+1431:
    assert ins.imm_size==4;refs.append((ins.address-entry+ins.imm_offset,operand.imm-0x4bf580))
 assert len(refs)==len(set(at for at,add in refs))
 for at,add in refs:assert struct.unpack_from('<I',body,at)[0]==0x4bf580+add
 pe_relocations={r.rva+0x400000-entry for block in pe.DIRECTORY_ENTRY_BASERELOC for r in block.entries if r.type==3 and entry<=r.rva+0x400000<entry+578}
 assert {at for at,add in refs}==pe_relocations,(len(refs),len(pe_relocations))
 cases=[dict(seed=s,event=e,alias=a) for s,e,a in itertools.product((0x37,0xc2,0),(6,0,0xfa,0xa541e006,0x80000006),range(7))]
 text='static const unsigned char reference_bytes[] = {\n'+','.join('0x%02x'%b for b in body)+'\n};\n'
 text+='static const ReferenceOperand reference_operands[] = {\n'+''.join('{%du,(const void *)&g_menuPersistentSettings,%du,6u},\n'%(at,add) for at,add in refs)+'};\n'
 text+='typedef struct DefaultsInput {uint32_t seed,event,alias;} DefaultsInput;\nstatic const DefaultsInput inputs[] = {\n'+''.join('{%du,%du,%du},\n'%(c['seed'],c['event'],c['alias']) for c in cases)+'};\n'
 record=dict(target=target,original_rva=0xc810,original_bytes=578,original_sha256=digest(body),original_parent_rva=0x4740,original_parent_bytes=65,original_parent_sha256='c26e3226208bd1c576b32745044eac7653781f8734419c859223970292f60efe',original_call_va=0x40475d,operands=refs,pe_highlow_operands=sorted(pe_relocations),base_cases=len(cases),total_cases=len(cases)*48,inputs_sha256=digest(json.dumps(cases,sort_keys=True,separators=(',',':')).encode()),limits='Complete actual current RestoreSettingsCallback invokes independently relocated complete original initializer or C;bothDFs and24maskedFP profiles. Void incidentalEAX/flags excluded apartfromDF;preservedregisters/stack/settings/control/runtime/definedFP compared. No nativeexceptions orfullmenu claim.')
 return text,record
