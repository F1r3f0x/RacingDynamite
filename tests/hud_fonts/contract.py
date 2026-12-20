"""Whole HUD font-loader effects with explicit, deterministic API boundaries."""
import hashlib
import json
from pathlib import Path
import struct
import sys
import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EAX,
    UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_EBX,UC_X86_REG_ESI,
    UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_EFLAGS,UC_X86_REG_FPCW,UC_X86_REG_FPTAG)

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tools'))
from matching_core import Coff
from verify_matching import address_correspondences
from windows_tracking import inventory,load_target

sha=lambda b:hashlib.sha256(b).hexdigest()
target,raw=load_target(ROOT);assert sha(raw)==target['sha256'].lower()
pe=pefile.PE(data=raw,fast_load=True);base=pe.OPTIONAL_HEADER.ImageBase
image=pe.get_memory_mapped_image();image_size=(pe.OPTIONAL_HEADER.SizeOfImage+4095)&~4095
assert sha(pe.get_data(0x1ac40,802))=='a59011dd676d333f6ce11e167ee404d11b14ab782c70157220ca29b6152ffa2a'
assert 0x41923a+5+struct.unpack('<i',pe.get_data(0x1923b,4))[0]==base+0x1ac40
mapped=address_correspondences(ROOT,target,inventory(ROOT),json.loads((ROOT/'decomp/matching.json').read_bytes())['global_symbols'])
entry,candidate_entry=base+0x1ac40,0x740000
symbol='_Race_LoadHudFonts'
arena,arena_size,allocated,rescued=0x800000,0x10000,0x802000,0x804000
stack,stop=0x8fe000,0x8ffff0
services={mapped[n]:n for n in ('_sprintf','__open','__filelength','_Mem_Alloc',
    '_Mem_FatalOutOfMemory','__read','__close','_Font_Load','_Log_Printf','_exit')}
directory=mapped['_g_raceAssetDirectories']+32
pointer=mapped['_g_pHudFontData']
account=mapped['_g_raceMemoryBytesAllocated']
handles=mapped['_g_raceHudAssetHandles']
slots=(17,23,26,18,24,27,19,25,28)
names=('yellow_s.lft','pos_s.lft','speed_s.lft','yellow.lft','pos.lft',
       'speed.lft','yellow_h.lft','pos_h.lft','speed_h.lft')

def linked_body(raw):
    obj=Coff(raw);code,refs=obj.function(symbol);out=bytearray(code)
    bound={**mapped,**obj.code_labels(symbol,candidate_entry)}
    for off,name,kind in refs:
        assert kind in (6,20) and name in bound
        val=struct.unpack_from('<I',out,off)[0]+bound[name]
        if kind==20:val-=candidate_entry+off+4
        struct.pack_into('<I',out,off,val&0xffffffff)
    return bytes(out)

def cases():
    yield 'success',{}
    for length in (0,1,31,64):yield f'length-{length}',dict(length=length)
    for value in (0,0xffffffff,0xfffffff0):yield f'account-{value:x}',dict(account=value)
    for fd in (0,127,-1,-7,-2147483648):yield f'open-{fd}',dict(fd=fd)
    for result in (0,3,-1):yield f'short-read-{result}',dict(read_result=result)
    yield 'ignored-close-error',dict(close_result=-1)
    yield 'directory-empty',dict(directory='')
    yield 'directory-long',dict(directory='x'*31)
    yield 'allocator-mutates-counter',dict(allocator_account=0xabcdefe0)
    yield 'allocator-mutates-directory',dict(allocator_directory='OTHER\\')
    yield 'allocation-fatal',dict(alloc_fail=True)
    yield 'fatal-returns-with-null',dict(alloc_fail=True,fatal_returns=True)
    yield 'fatal-returns-with-republished-pointer',dict(alloc_fail=True,fatal_returns=True,rescue=True)
    yield 'open-exit-returns',dict(fd=-1,exit_returns=True)
    yield 'filelength-error-and-allocation-fatal',dict(length=0xffffffff,alloc_fail=True)
    for i in range(9):
        yield f'font-failure-{i}',dict(font_fail=i)
        yield f'font-exit-returns-{i}',dict(font_fail=i,exit_returns=True)
    yield 'zero-font-handles',dict(font_value=0)
    yield 'negative-nonminusone-handles',dict(font_value=0xfffffffe)
    yield 'alternate-cw',dict(cw=0x027f)
    yield 'caller-arithmetic-flags',dict(flags=0x8d5)

def one(body,spec):
    u=Uc(UC_ARCH_X86,UC_MODE_32);u.mem_map(base,image_size);u.mem_write(base,image)
    u.mem_map(arena,arena_size);u.mem_write(arena,b'\xa5'*arena_size)
    u.mem_map(0x8f0000,0x10000);u.mem_write(0x8f0000,b'\xa5'*0x10000)
    if body is not None:
        assert len(body)<4096
        u.mem_map(candidate_entry,4096);u.mem_write(candidate_entry,body)
    def put(a,v):u.mem_write(a,struct.pack('<I',v&0xffffffff))
    def get(a):return int.from_bytes(u.mem_read(a,4),'little')
    def string(a):
        out=bytearray()
        for i in range(256):
            b=u.mem_read(a+i,1)[0]
            if not b:return out.decode('ascii')
            out.append(b)
        raise ValueError('Fixture string lacks terminator')
    def visible(a):return base<=a<base+image_size or arena<=a<arena+arena_size
    def set_directory(value):u.mem_write(directory,value.encode()+b'\0'+b'\0'*(31-len(value)))
    set_directory(spec.get('directory','FONTS\\'));put(pointer,0xdeadbeef)
    put(account,spec.get('account',0x1234));put(mapped['_g_raceMemoryPool'],7)
    for i in range(49):put(handles+4*i,0xa5000000+i)
    put(stack,stop);u.reg_write(UC_X86_REG_ESP,stack)
    registers=(UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP)
    for i,r in enumerate(registers):u.reg_write(r,0x11111000+i)
    u.reg_write(UC_X86_REG_EFLAGS,0x202 | spec.get('flags',0))
    cw=spec.get('cw',0x037f);u.reg_write(UC_X86_REG_FPCW,cw);u.reg_write(UC_X86_REG_FPTAG,0xffff)
    writes=[];events=[];font_index=0;terminal=None
    def observe(a,n,v):
        if visible(a):writes.append((a,n,v));events.append(['write',a,n,v])
        elif not 0x8f0000<=a<a+n<=0x900000:raise ValueError(f'Unexpected write {a:#x}')
    def write(a,data):
        u.mem_write(a,data)
        if data and visible(a):observe(a,len(data),int.from_bytes(data,'little'))
    def word(a,v):write(a,struct.pack('<I',v&0xffffffff))
    u.hook_add(UC_HOOK_MEM_WRITE,lambda engine,kind,a,n,v,unused:observe(a,n,v&((1<<(8*n))-1)))
    def code(engine,address,size,unused):
        nonlocal font_index,terminal
        name=services.get(address)
        if name is None:
            start=entry if body is None else candidate_entry
            if not start<=address<start+(802 if body is None else len(body)):
                raise ValueError(f'Unmodeled execution {address:#x}')
            return
        sp=u.reg_read(UC_X86_REG_ESP);arg=lambda i:get(sp+4+4*i);rv=0
        if name=='_sprintf':
            text=string(arg(1))%string(arg(2));events.append(['call',name,arg(0),text]);u.mem_write(arg(0),text.encode()+b'\0');rv=len(text)
        elif name=='__open':events.append(['call',name,arg(0),string(arg(0)),arg(1)]);rv=spec.get('fd',3)
        elif name=='__filelength':events.append(['call',name,arg(0)]);rv=spec.get('length',32)
        elif name=='_Mem_Alloc':
            events.append(['call',name,arg(0),arg(1),get(pointer),get(account)])
            if 'allocator_account'in spec:word(account,spec['allocator_account'])
            if 'allocator_directory'in spec:write(directory,spec['allocator_directory'].encode()+b'\0')
            rv=0 if spec.get('alloc_fail')else allocated
        elif name=='_Mem_FatalOutOfMemory':
            events.append(['call',name,get(pointer),get(account)])
            if spec.get('fatal_returns'):
                if spec.get('rescue'):word(pointer,rescued)
            else:terminal=['fatal',sp-stack];u.emu_stop();return
        elif name=='__read':
            fd,buf,requested=arg(0),arg(1),arg(2);rv=spec.get('read_result',min(requested,32))
            events.append(['call',name,fd,buf,requested,get(pointer),get(account)])
            if buf and rv>0:write(buf,bytes(range(min(rv,requested,64))))
        elif name=='__close':events.append(['call',name,arg(0)]);rv=spec.get('close_result',0)
        elif name=='_Font_Load':
            events.append(['call',name,arg(0),string(arg(0)),arg(1)])
            rv=0xffffffff if spec.get('font_fail')==font_index else spec.get('font_value',0x100+37*font_index)
            font_index+=1
        elif name=='_Log_Printf':
            fmt=string(arg(0));text=fmt%string(arg(1))if '%s'in fmt else fmt
            events.append(['call',name,text]);rv=len(text)
        elif name=='_exit':
            events.append(['call',name,arg(0)])
            if not spec.get('exit_returns'):terminal=['exit',arg(0),sp-stack];u.emu_stop();return
        else:raise AssertionError(name)
        # Arithmetic flags are caller-clobbered under this ordinary cdecl ABI.
        u.reg_write(UC_X86_REG_EFLAGS,0x202 | ((spec.get('flags',0) ^ font_index*0x45)&0x8d5))
        u.reg_write(UC_X86_REG_EAX,rv&0xffffffff)
        u.reg_write(UC_X86_REG_ECX,0x22222000+font_index)
        u.reg_write(UC_X86_REG_EDX,0x33333000+font_index)
        u.reg_write(UC_X86_REG_EIP,get(sp));u.reg_write(UC_X86_REG_ESP,sp+4)
    u.hook_add(UC_HOOK_CODE,code)
    u.emu_start(entry if body is None else candidate_entry,stop,count=25000)
    if terminal is None:
        assert u.reg_read(UC_X86_REG_EIP)==stop and u.reg_read(UC_X86_REG_ESP)==stack+4
        assert [u.reg_read(r)for r in registers]==[0x11111000+i for i in range(4)]
        terminal=['return']
    assert u.reg_read(UC_X86_REG_FPCW)==cw and u.reg_read(UC_X86_REG_FPTAG)==0xffff
    result=dict(image=sha(u.mem_read(base,image_size)),arena=sha(u.mem_read(arena,arena_size)),
        termination=terminal,events=events,font_calls=font_index)
    return result,writes,u

def compare(variants):
    rows=[]
    for label,spec in cases():
        original,ordered,reference=one(None,spec);out={}
        for tag,body in variants.items():
            actual,writes,vm=one(body,spec)
            addresses=sorted({a+i for a,n,v in ordered+writes for i in range(n)})
            first=next((a for a in addresses if reference.mem_read(a,1)!=vm.mem_read(a,1)),None)
            out[tag]=dict(final_equal=actual==original,ordered_writes_equal=writes==ordered,
                first_different_byte=hex(first)if first is not None else None)
        rows.append(dict(case=label,inputs=spec,original=original,comparisons=out))
    return rows
