"""Recover complete original setup and every PE relocation independently."""
import struct
from pathlib import Path
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_MEM,CS_OP_IMM,CS_GRP_JUMP
from windows_tracking import load_target
from table_init.contract import digest

def render(root):
 target,raw=load_target(Path(root));pe=pefile.PE(data=raw);entry=0x459d40;body=pe.get_data(0x59d40,205)
 assert digest(body)=='605c37e7aefabf0a4ed43779b7f95562ea58ccede176a92805b6d75387350c00'
 assert digest(pe.get_data(0x4610,290))=='f700152c6fb9fc9e1952464ea062ee0dbeba544a3cea1323b659c706019c04ff'
 op,disp=struct.unpack('<Bi',pe.get_data(0x4673,5));assert op==0xe8 and 0x404678+disp==entry
 exact={0x50f9e4:'g_multiplayerMode',0x4baaf8:'g_networkFlagPrimary',0x4baafc:'g_networkFlagSecondary',0x50f7a8:'g_networkPlayerCount',0x510bec:'g_networkEnumCount',0x4bab00:'g_networkSessionActive',0x4c5398:'g_nativeWindowInstance',0x45a3c0:'Network_DialogProcedure',0x64c3f4:'DIALOG_IAT'}
 ranges=[(0x50f810,200,'g_networkLocalState'),(0x50f7b0,92,'g_networkPlayerIds'),(0x50f988,92,'g_networkEnumActive'),(0x50f8d8,92,'g_networkEnumPlayerIds'),(0x50f9f0,2300,'g_networkEnumRecords'),(0x5102f0,2300,'g_networkPlayerRecords')]
 def resolve(addr):
  if addr in exact:return exact[addr],0
  hits=[(name,addr-base) for base,size,name in ranges if base<=addr<base+size];assert len(hits)==1,(hex(addr),hits);return hits[0]
 md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;instructions=list(md.disasm(body,entry));assert sum(i.size for i in instructions)==len(body)
 locations={r.rva+0x400000-entry for b in pe.DIRECTORY_ENTRY_BASERELOC for r in b.entries if r.type==3 and entry<=r.rva+0x400000<entry+len(body)}
 refs=[]
 for ins in instructions:
  if ins.group(CS_GRP_JUMP):assert ins.operands[0].type==CS_OP_IMM and entry<=ins.operands[0].imm<entry+len(body)
  for oper in ins.operands:
   if oper.type==CS_OP_MEM and ins.disp_size==4:at=ins.address-entry+ins.disp_offset
   elif oper.type==CS_OP_IMM and ins.imm_size==4:at=ins.address-entry+ins.imm_offset
   else:continue
   if at not in locations:continue
   value=struct.unpack_from('<I',body,at)[0];name,add=resolve(value);refs.append((at,value,name,add))
 assert len(refs)==len(locations) and {x[0] for x in refs}==locations
 lines=[]
 for at,value,name,add in refs:
  ptr='0' if name=='DIALOG_IAT' else '(const void *)&'+name
  lines.append('{%du,%s,%du,%du,%du},'%(at,ptr,add,value,1 if name=='DIALOG_IAT' else 0))
 header='static const unsigned char reference_bytes[]={'+','.join('0x%02x'%x for x in body)+'};\nstatic const ReferenceOperand reference_operands[]={\n'+'\n'.join(lines)+'\n};\n'
 return header,dict(original_sha256=digest(body),original=target,caller_sha256='f700152c6fb9fc9e1952464ea062ee0dbeba544a3cea1323b659c706019c04ff',caller_va=0x404610,call_va=0x404673,refs=refs,pe_highlow=sorted(locations),limits='The complete original body and every PE relocation are authenticated; the native fixture runs the actual menu callback CALL span and stops before its continuation. The Win32 dialog is a controlled boundary.')
