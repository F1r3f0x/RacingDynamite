"""Independent complete original settings body, data fixups and Frame CALL evidence."""
import itertools,json,struct
from pathlib import Path
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_MEM,CS_OP_IMM,CS_GRP_JUMP
from windows_tracking import load_target
from table_init.contract import digest
SPANS={'g_menuPersistentSettings':(0x4bf580,1431),'g_menuItemPointers':(0x4be768,100),'g_menuCarNetworkState':(0x4be6e0,64),'g_defaultDriverNames':(0x47e560,44)}
def render(root):
 root=Path(root);target,raw=load_target(root);pe=pefile.PE(data=raw);entry=0x404800;body=pe.get_data(0x4800,606);assert digest(body)=='53e856e93425a41ea3c01340187ad5f2a6817836d33deeade96f157ad5abb63a'
 assert digest(pe.get_data(0x9fb0,6127))=='0d09bece523009cde67c9e57367a23a615430b0853e7f2cba72b64715402934f'
 op,disp=struct.unpack('<Bi',pe.get_data(0xaf75,5));assert op==0xe8 and 0x40af7a+disp==entry and pe.get_data(0xaf7a,2)==b'\x33\xc0'
 md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;instructions=list(md.disasm(body,entry));assert sum(i.size for i in instructions)==606;refs=[]
 for ins in instructions:
  assert ins.mnemonic!='call'
  if ins.group(CS_GRP_JUMP):
   assert ins.operands[0].type==CS_OP_IMM and entry<=ins.operands[0].imm<entry+606
   continue  # Internal relative branch remains unchanged,not a HIGHLOW data operand.
  for operand in ins.operands:
   address=None;offset=None
   if operand.type==CS_OP_MEM and 0x400000<=operand.mem.disp<0x400000+pe.OPTIONAL_HEADER.SizeOfImage:address=operand.mem.disp;offset=ins.disp_offset;assert ins.disp_size==4
   if operand.type==CS_OP_IMM and 0x400000<=operand.imm<0x400000+pe.OPTIONAL_HEADER.SizeOfImage:address=operand.imm;offset=ins.imm_offset;assert ins.imm_size==4
   if address is None:continue
   name,start=next((name,start) for name,(start,size) in SPANS.items() if start<=address<start+size);refs.append((ins.address-entry+offset,name,address-start,address))
 assert len(refs)==len({at for at,n,add,address in refs})
 for at,name,add,address in refs:assert struct.unpack_from('<I',body,at)[0]==address
 pe_relocations={r.rva+0x400000-entry for block in pe.DIRECTORY_ENTRY_BASERELOC for r in block.entries if r.type==3 and entry<=r.rva+0x400000<entry+606};assert {at for at,name,add,address in refs}==pe_relocations
 pointers=struct.unpack('<11I',pe.get_data(0x7e560,44));assert pointers==tuple(0x47c680+i*4 for i in reversed(range(11)));tags=pe.get_data(0x7c680,44);assert all(tags[i+3]==0 for i in range(0,44,4))
 cases=[dict(seed=seed,mode=m,split=s,difficulty=d,custom_length=n) for seed,m,s,d,n in itertools.product((0x37,0xc2),(0,1),(0,1,2),(-1,0,1,2,3,4),(0,3,14,15,31))]
 cases += [dict(laps=n,df_hint=0,seed=0x37) for n in (-2147483648,-1,0,4,2147483647)]
 cases += [dict(car_a=a,car_b=b,seed=0xc2) for a,b in itertools.product((0,7,12,15),(0,7,12,15))]
 fields=('seed','mode','split','difficulty','old_difficulty','laps','option','second_active','car_a','car_b','custom_length');defaults=dict(seed=0x37,mode=1,split=0,difficulty=2,old_difficulty=5,laps=3,option=2,second_active=3,car_a=0,car_b=1,custom_length=3)
 normalized=[{name:c.get(name,defaults[name]) for name in fields} for c in cases]
 text='static const unsigned char reference_bytes[] = {\n'+','.join('0x%02x'%b for b in body)+'\n};\n'
 text+='static const ReferenceOperand reference_operands[] = {\n'+''.join('{%du,(const void *)&%s,%du,6u,%du},\n'%(at,name,add,address) for at,name,add,address in refs)+'};\n'
 text+='typedef struct ApplyInput {'+''.join('int32_t '+n+';' for n in fields)+'} ApplyInput;\nstatic const ApplyInput inputs[] = {\n'+''.join('{'+','.join('(int32_t)%du'%(c[n]&0xffffffff) for n in fields)+'},\n' for c in normalized)+'};\n'
 return text,dict(target=target,original_rva=0x4800,original_bytes=606,original_sha256=digest(body),original_parent_rva=0x9fb0,original_parent_bytes=6127,original_parent_sha256='0d09bece523009cde67c9e57367a23a615430b0853e7f2cba72b64715402934f',original_call_va=0x40af75,original_return_discard_va=0x40af7a,operands=refs,pe_highlow_operands=sorted(pe_relocations),base_cases=len(cases),total_cases=len(cases)*48,driver_tags_hex=tags.hex(),original_name_pointers=pointers,inputs_sha256=digest(json.dumps(normalized,sort_keys=True,separators=(',',':')).encode()),limits='Actual Frame CALL and following actualXOREAXdiscard;cutbeforefurtherframerouting/rendering. BothDFs/24maskedFPprofiles with original current eleven driver-tag values/pointers;selectedmappedIDs0..7,nativecustomlengths0/3/14/15/31,carMapindices12/15,lapswrap. No earlierparent/setup/filewrite/fullframeorallaliases/nativefaultclaim.')
