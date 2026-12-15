"""Generate exact original clipped-builder payloads for native caller controls."""
from pathlib import Path
import json,struct
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
from unicorn.x86_const import UC_X86_REG_ESI,UC_X86_REG_EBX,UC_X86_REG_ESP,UC_X86_REG_EIP
from table_init.contract import BASE,STACK,STOP,words,digest
from windows_tracking import load_target
INPUTS=((8192,0,24576,4096,123,456,3333,7777),(24576,-256,8192,8192,123,456,3333,7777),(20000,0,24000,4096,123,456,3333,7777))
GRADIENTS=((0x18001,0xfffe8001),(0x12345,0xfedcba98),(0x80000000,0x7fffffff))
EDGE,OUTPUT,AREA=0x760100,0x761000,0x760000

def original(root,values,gradients):
 pe=pefile.PE(data=load_target(root)[1])
 assert digest(pe.get_data(0x24e270,268))=='e601d80290c02cc3969ab5f8a70ef1c08402fd65ec7124f5197c3114114abd49'
 assert digest(pe.get_data(0x24e530,539))=='e7d117deb6e49921e196eb44f1675d080c2989d48c048297030fcf484ee0f287'
 assert digest(pe.get_data(0x24e790,267))=='2188247843aba6edef5dd162bfa36ed6df2f7c61a3c6545b577c321ac74df407'
 assert digest(pe.get_data(0x24e4e0,76))=='1562fc87ffaf8d392ec3b5fc8aceed1f644444f08b260e7639f46acc4cc83df5'
 e=Uc(UC_ARCH_X86,UC_MODE_32);e.mem_map(BASE,pe.OPTIONAL_HEADER.SizeOfImage);e.mem_write(BASE,pe.get_memory_mapped_image())
 e.mem_map(AREA,0x4000);e.mem_write(AREA,b'\xa5'*0x4000)
 e.mem_write(0x4ba584,bytes(176));e.mem_write(0x4ba634,bytes(24));e.mem_write(0x4ba5c0,words(*gradients))
 e.mem_write(0x49ca30,words(0,16384,16384));e.mem_write(EDGE,words(*values))
 e.mem_map(STACK&~4095,4096);e.mem_write(STACK,words(STOP));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_ESI,EDGE);e.reg_write(UC_X86_REG_EBX,OUTPUT)
 e.emu_start(0x64e270,STOP,count=1000000);assert e.reg_read(UC_X86_REG_EIP)==STOP and e.reg_read(UC_X86_REG_ESP)==STACK+4
 state=list(struct.unpack('<24I',e.mem_read(0x4ba5d4,96)));state[21]=(state[21]-OUTPUT)&0xffffffff
 result=dict(values=[v&0xffffffff for v in values],gradients=list(gradients),edge=list(struct.unpack('<8I',e.mem_read(EDGE,32))),output=list(struct.unpack('<128I',e.mem_read(OUTPUT,512))),state=state,continuation=list(struct.unpack('<6I',e.mem_read(0x4ba634,24))))
 assert result['output'][0]==0xa5a5a5a5 and result['output'][1]<42
 return result

def header(data):
 s='/* Original full clipped-builder results; state cursor word21 is an output byte offset. */\n'
 for key,n in (('values',8),('gradients',2),('edge',8),('output',128),('state',24),('continuation',6)):
  s+='static const uint32_t direct_%s[%d][%d] = {\n'%('output_expected' if key=='output' else key,len(data),n)
  s+=',\n'.join('    {'+','.join('0x%08xu'%v for v in r[key])+'}' for r in data)+'\n};\n'
 return s

def verify(root):
 data=[original(root,v,g) for v,g in zip(INPUTS,GRADIENTS)]
 assert Path(__file__).with_name('expected_direct.h').read_text()==header(data)
 return data
