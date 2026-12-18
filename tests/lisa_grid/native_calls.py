"""Bind the complete C grid, C menu caller, and locked calloc provider."""
import hashlib,struct
import pefile
from matching_core import Coff
from port_leaf_contract import bind_body
import port_leaf_contract as leaf
from lisa_left_clamp import native_binding
from vendor_runtime import game_map
from windows_tracking import load_target
from port_records import ROOT
from oracle import DATA
_check=leaf.check_linked_call

def boundary(caller,symbol):
 code,refs=caller
 off,=[o for o,n,k in refs if (n,k)==(symbol,20)]
 assert code[off-13:off]==bytes.fromhex('6a0b68d007000068d0070000e8')
 assert code[off+4:off+7]==bytes.fromhex('83c40c')
 return off-13,off+7

def checked(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime):
 result=_check(image,map_path,function,caller_obj,caller_symbol,symbol,targets,data_targets,runtime)
 assert symbol=='_Lisa_InitSpatialGrid' and caller_symbol=='_Menu_InitMenuData'
 p=pefile.PE(str(image),fast_load=True);names=game_map(map_path.read_text());base=p.OPTIONAL_HEADER.ImageBase
 _,raw=load_target(ROOT);original=pefile.PE(data=raw)
 caller=Coff(caller_obj).function(caller_symbol);original_code=original.get_data(0x29a0,575)
 assert hashlib.sha256(original_code).hexdigest()=='89f113db063a8b524c100243cdf0fc769983b3d4e57ed5f4e5a4fbcde404369e'
 assert original_code[488]==0xe8 and 0x4029a0+493+struct.unpack_from('<i',original_code,489)[0]==0x446ca0
 calls={n:names[n]['address'] for _,n,k in caller[1] if k==20}
 data={n:names[n]['address'] for _,n,k in caller[1] if k==6}
 full=bind_body(caller,names[caller_symbol]['address'],calls,data)
 assert p.get_data(names[caller_symbol]['address']-base,len(full))==full
 start,end=boundary(caller,symbol)
 assert full[start:start+13]==original_code[476:489]
 assert full[end-3:end]==original_code[493:496]
 # The exact original real CRT body is checked here independently of its name.
 calloc=names['_calloc'];assert calloc['owner'].lower()=='libc:calloc.obj'
 code=p.get_data(calloc['address']-base,148)
 original_calloc=original.get_data(0x692c0,148)
 # Native image addresses differ; the full library's SHA is pinned and all
 # instruction bytes other than its seven relocation words are identical.
 import capstone
 md=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32);md.detail=True
 old=list(md.disasm(original_calloc,0x4692c0));new=list(md.disasm(code,calloc['address']))
 assert len(old)==len(new)
 for a,b in zip(old,new):
  assert a.id==b.id and a.size==b.size and len(a.operands)==len(b.operands)
  aa=bytearray(a.bytes);bb=bytearray(b.bytes)
  if a.mnemonic=='call' and a.operands[0].type==capstone.x86.X86_OP_IMM:
   aa[a.imm_offset:a.imm_offset+a.imm_size]=bytes(a.imm_size);bb[b.imm_offset:b.imm_offset+b.imm_size]=bytes(b.imm_size)
  for operand in a.operands:
   if operand.type==capstone.x86.X86_OP_MEM and operand.mem.base==operand.mem.index==0:
    aa[a.disp_offset:a.disp_offset+a.disp_size]=bytes(a.disp_size);bb[b.disp_offset:b.disp_offset+b.disp_size]=bytes(b.disp_size)
  assert aa==bb
 result.update(caller_body_sha256=hashlib.sha256(full).hexdigest(),original_caller_sha256=hashlib.sha256(original_code).hexdigest(),
  native_caller_boundary=dict(entry_offset=start,continuation_offset=end,original_va=0x402b7c,mode='linked C push/call/cleanup span; continuation byte temporarily RET in owned test image only; full initializer not executed'),
  calloc_provider=dict(owner=calloc['owner'],original_va=0x4692c0,original_body_sha256=hashlib.sha256(original_calloc).hexdigest(),body_sha256=hashlib.sha256(code).hexdigest(),extent=148))
 return result
leaf.check_linked_call=checked
