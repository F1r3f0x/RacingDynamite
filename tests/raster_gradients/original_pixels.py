"""Replay full original triangle callers to authenticate native pixel expectations."""
from pathlib import Path
import json
import sys
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32
from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EFLAGS
from windows_tracking import load_target
from table_init.contract import BASE,STACK,STOP,words,digest

def render(root, workspace, shift):
 pe=pefile.PE(data=load_target(root)[1])
 e=Uc(UC_ARCH_X86,UC_MODE_32)
 e.mem_map(BASE,pe.OPTIONAL_HEADER.SizeOfImage);e.mem_write(BASE,pe.get_memory_mapped_image())
 e.mem_map(0x760000,0xd0000);e.mem_map(STACK&~4095,4096)
 def call(entry,args):
  e.mem_write(STACK,words(STOP,*args));e.reg_write(UC_X86_REG_ESP,STACK);e.reg_write(UC_X86_REG_EFLAGS,0x202)
  e.emu_start(entry,STOP,count=1000000)
  assert e.reg_read(UC_X86_REG_EIP)==STOP
 call(0x456f60,(0x780000,64,64,64,8))
 for address in (0x51a9d8,0x51aa5c):e.mem_write(address,words(0x800000,0x810000,0x820000))
 e.mem_write(0x760000,bytes([42])*65536);e.mem_write(0x770000,bytes(i>>8 for i in range(65536)))
 e.mem_write(0x780000,bytes([9])*4096)
 e.mem_write(0x790000,words(0,(8+shift)*256,8*256,(40+shift)*256,20*256,(16+shift)*256,48*256,0,0,65536,0,0,65536,0x760000,0x770000))
 call(0x45d8a0 if workspace else 0x45ca50,(0x790000,))
 pixels=bytes(e.mem_read(0x780000,4096));assert set(pixels)=={9,42}
 rows=[]
 for y in range(64):
  indices=[x for x in range(64) if pixels[y*64+x]==42]
  assert not indices or indices==list(range(min(indices),max(indices)+1))
  rows.append([min(indices),max(indices)+1] if indices else [0,0])
 return dict(workspace=workspace,shift=shift,sha256=digest(pixels),rows=rows)

def expected_header(data):
 lines=['/* Original full-frame expectations: each row has [first, past-last) texel 42. */',
        'static const unsigned char original_triangle_rows[3][64][2] = {']
 for trial in data[:3]:
  lines.append('    {')
  for i in range(0,64,8):
   lines.append('        '+', '.join('{%d,%d}'%tuple(row) for row in trial['rows'][i:i+8])+',')
  lines.append('    },')
 lines.append('};')
 return '\n'.join(lines)+'\n'

def verify(root):
 data=[render(root,w,s) for w in (0,1) for s in (0,-24,40)]
 assert [d['rows'] for d in data[:3]]==[d['rows'] for d in data[3:]]
 assert (root/'tests/raster_gradients/expected_pixels.h').read_text()==expected_header(data)
