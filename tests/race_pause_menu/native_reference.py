"""Independent reference fixups for complete Windows pause-menu body."""
import struct
from pathlib import Path
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM,CS_GRP_JUMP
from windows_tracking import load_target
from table_init.contract import digest

# Explicit original source ranges, not nearest-symbol inference. The one
# compiler-private literal is resolved from the actual linked map by the driver.
SPANS={'g_logStringFormat':(0x4920e8,3),'g_hudPositionFormat':(0x493c78,3),'g_pauseMenuStrings':(0x494d58,1260),'private_literal_00':(0x499504,3),'g_pGameColorLookup':(0x525e64,4),'g_gameMode527F6C':(0x527f6c,4),'g_pCreditIconSprite':(0x5287e8,4),'g_CurrentCdTrackNumber':(0x552e54,4),'g_raceNetworkState':(0x552f10,12),'g_ChampionshipCredits':(0x552f28,4),'g_SystemFonts':(0x552fd0,32),'g_gameWidth553000':(0x553000,4),'g_PlayerCarChoice':(0x5530a8,4),'g_pauseMenuSelection':(0x563c04,4),'g_gameHeight563C10':(0x563c10,4),'g_pGameSurfaceBuffer563D40':(0x563d40,4),'g_TimeTrialActive':(0x563da0,4),'g_gameSurfaceBuffer563DB0':(0x563db0,480000),'g_IsAttractDemoMode':(0x5daff0,4),'g_pShadeTable5DFE64':(0x5dfe64,4),'g_gameSavedSettings':(0x6393a0,1431),'g_spriteRenderLookup':(0x63f2d8,4),'g_fonts':(0x63f2e0,48000)}
CALLS={'Gfx_ConfigureDispatch':0x456cc0,'Font_GetTextWidth':0x4564d0,'Menu_AddBackgroundNode':0x401140,'Menu_DrawBackground':0x401190,'Menu_ClearBackgroundNodes':0x4010f0,'Font_DrawText':0x456660,'Gfx_DrawDispatch':0x456d20,'Race_ShadeBlit':0x446240,'sprintf':0x4695c0}
def render(root):
 root=Path(root);target,raw=load_target(root);pe=pefile.PE(data=raw);entry=0x4383b0;code=pe.get_data(entry-0x400000,1228);assert digest(code)=='cdd008492d4fd90fb00d1920ded238b59f37e9e07408cdbe5956db87dcbb27e4'
 assert digest(pe.get_data(0x172b0,2664))==next(__import__('json').loads(line)['routine_sha256'] for p in (root/'tracking/records/functions').glob('*.jsonl') for line in p.read_text().splitlines() if __import__('json').loads(line)['rva']==0x172b0)
 for site in (0x417c1b,0x417c6d):
  op,rel=struct.unpack('<Bi',pe.get_data(site-0x400000,5));assert op==0xe8 and site+5+rel==entry
 assert pe.get_data(0x99504,3)==b'00\0' and pe.get_data(0x920e8,3)==b'%s\0' and pe.get_data(0x93c78,3)==b'%d\0'
 md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;instructions=list(md.disasm(code,entry));assert sum(i.size for i in instructions)==len(code);operands=[]
 for i in instructions:
  if i.group(CS_GRP_JUMP):assert i.operands[0].type==CS_OP_IMM and entry<=i.operands[0].imm<entry+len(code)
  if i.mnemonic=='call':
   assert len(i.operands)==1 and i.operands[0].type==CS_OP_IMM and i.imm_size==4
   name,= [n for n,a in CALLS.items() if a==i.operands[0].imm];operands.append((i.address-entry+i.imm_offset,name,0,20))
 relocs={r.rva+0x400000-entry for b in pe.DIRECTORY_ENTRY_BASERELOC for r in b.entries if r.type==3 and entry<=r.rva+0x400000<entry+len(code)}
 for at in sorted(relocs):
  address=struct.unpack_from('<I',code,at)[0];matches=[(name,address-start) for name,(start,size) in SPANS.items() if start<=address<start+size];assert len(matches)==1,(hex(at),hex(address),matches);name,add=matches[0];operands.append((at,name,add,6))
 assert len(relocs)==85 and len(operands)==110 and len({x[0] for x in operands})==110
 header='static const unsigned char reference_bytes[] = {\n'+','.join('0x%02x'%b for b in code)+'\n};\n'
 header+='static const ReferenceOperand reference_operands[] = {\n'+''.join('{%du,%s,%du,%du},\n'%(at,'NULL' if name=='private_literal_00' else '(const void *)&'+name,add,kind) for at,name,add,kind in operands)+'};\n'
 return header,dict(original=target,target_rva=0x383b0,bytes=len(code),sha256=digest(code),caller_rva=0x172b0,caller_bytes=2664,caller_calls=[0x417c1b,0x417c6d],operands=operands,highlow_offsets=sorted(relocs),private_literal=0x499504,limits='Authenticated full original,85 PE HIGHLOW data operands and25 direct calls,all internal branches. C fixture must resolve the private literal from its linked image and authenticate provider bodies/relocations,actual caller operands and patched continuations. Full native scenario/DF/error proof not yet completed.')
