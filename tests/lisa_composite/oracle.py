"""Compare the original compositing pipeline and the complete VC4.2 C body."""
from itertools import product
from random import Random
import struct

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_MEM_READ,
                     UC_HOOK_MEM_WRITE, UC_HOOK_MEM_INVALID, UC_PROT_READ)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ECX,
    UC_X86_REG_EDX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP,
    UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EFLAGS, UC_X86_REG_FPCW,
    UC_X86_REG_FPTAG)

from table_init.contract import BASE, STACK, STOP, CANDIDATE, PRESERVED, VALUES, digest, row, words
from windows_tracking import load_target

ENTRY, SIZE = 0x4558c0, 232
SHA = '1d8d0e706be348f30cd308aac6b7c529fb154d3f14359077541e314998423b6f'
RAM, AMOUNT = 0x760000, 0x40000
CURSOR, LEFT, PACKET, FRAME = RAM, RAM+0x1000, RAM+0x2000, RAM+0x5000
TEXTURE, LOOKUP = RAM+0x10000, RAM+0x20000
OUTPUTS = (UC_X86_REG_EAX, UC_X86_REG_ESI, UC_X86_REG_EDI,
           UC_X86_REG_EDX, UC_X86_REG_EBX, UC_X86_REG_ECX)
DATA = {'_g_lisaOpaqueTexturePage':0x4ba5bc, '_g_lisaOpaqueColumnStep':0x4ba5b4,
        '_g_lisaOpaqueFractionStep':0x4ba5b8, '_g_lisaCompositingPage':0x4ba580,
        '_g_lisaRasterizerWidth':0x49ca3c}


class Oracle:
    targets = {}
    data_targets = DATA
    runtime = {}

    def __init__(self, root):
        self.target, raw = load_target(root)
        pe = pefile.PE(data=raw)
        assert digest(pe.get_data(ENTRY-BASE, SIZE)) == SHA
        for address, width in ((0x49ca3c,4),(0x4ba5b4,1),(0x4ba5b8,4),(0x4ba5bc,4),(0x4ba580,4)):
            assert pe.get_data(address-BASE,width) == bytes(width)
        self.image = pe.get_memory_mapped_image()
        self.size = pe.OPTIONAL_HEADER.SizeOfImage
        self.seed = bytes((i*37^(i>>5)^0xa7)&255 for i in range(AMOUNT))
        self.calls = []
        # Eight original sites share this parent and private register interface.
        for parent, size, fingerprint in (
            (0x44ff60,1741,'11132969f9f3d02763f89cbc46531ba739663da5e6268dfc3d6bcf1f59ba28e8'),):
            code = pe.get_data(parent-BASE, size)
            assert digest(code) == fingerprint
            self.calls += [parent+i for i in range(len(code)-4)
                if code[i] == 0xe8 and parent+i+5+struct.unpack_from('<i',code,i+1)[0] == ENTRY]
        assert self.calls == [0x4501c0,0x4501ff,0x4502b3,0x45030a,0x4504a9,0x4504ef,0x4505b3,0x45061b]
        all_calls = []
        for section in pe.sections:
            code = section.get_data()
            all_calls += [BASE+section.VirtualAddress+i for i in range(len(code)-4)
                if code[i] in (0xe8,0xe9) and BASE+section.VirtualAddress+i+5+struct.unpack_from('<i',code,i+1)[0] == ENTRY]
        assert all_calls == self.calls
        assert all(struct.unpack('<I',pe.get_data(r.rva,4))[0] != ENTRY
            for block in pe.DIRECTORY_ENTRY_BASERELOC for r in block.entries if r.type == 3)

    def capture(self, body, case, *, raw=False):
        e = Uc(UC_ARCH_X86,UC_MODE_32)
        e.mem_map(BASE,self.size); e.mem_write(BASE,self.image)
        e.mem_map(RAM,AMOUNT)
        seed = bytearray(self.seed)
        left, packet, frame = (case.get(k,v) for k,v in (('left',LEFT),('packet',PACKET),('frame',FRAME)))
        left_x = case.get('left_x',3)
        widths = case.get('widths',[13])
        for j, width in enumerate(widths):
            if RAM <= left+j*4 < RAM+AMOUNT-3:
                struct.pack_into('<I',seed,left-RAM+j*4,left_x&0xffffffff)
            if RAM <= packet+j*12 < RAM+AMOUNT-11:
                struct.pack_into('<4BII',seed,packet-RAM+j*12,17+j,39+j,211-j,0,
                                 0x005a1234+j,(left_x+width)&0xffffffff)
        e.mem_write(RAM,bytes(seed))
        step, column, stride, page, lookup = (case.get(k,v) for k,v in
            (('step',0x7fff8123),('column',93),('stride',128),('page',TEXTURE),('lookup',LOOKUP)))
        for address,value in ((0x49ca3c,stride),(0x4ba5b8,step),(0x4ba5bc,page),(0x4ba580,lookup)):
            e.mem_write(address,words(value))
        e.mem_write(0x4ba5b4,bytes([column]))
        count = case.get('count',len(widths)) & 0xffffffff
        cursor = (left,packet,frame,count,0x12345678,0xfedcba98)
        e.mem_write(CURSOR,words(*cursor))
        initial = bytes(e.mem_read(RAM+24,AMOUNT-24)) if raw else None
        e.mem_map(STACK&~4095,4096)
        e.mem_write(STACK,words(STOP,CURSOR))
        e.reg_write(UC_X86_REG_ESP,STACK)
        for reg,value in zip(PRESERVED,VALUES): e.reg_write(reg,value)
        e.reg_write(UC_X86_REG_FPCW,0x37f); e.reg_write(UC_X86_REG_FPTAG,0xffff)
        e.reg_write(UC_X86_REG_EFLAGS,0x202)
        if body is None:
            for reg,value in zip(OUTPUTS,cursor): e.reg_write(reg,value)
        else:
            e.mem_map(CANDIDATE,(len(body)+4095)&~4095); e.mem_write(CANDIDATE,body)
        for address in case.get('readonly',[]): e.mem_protect(address,4096,UC_PROT_READ)
        for address in case.get('protected',[]): e.mem_protect(address,4096,0)
        accesses, faults = [], []
        def memory(uc,_kind,address,size,value,op):
            if op == 'read': value = int.from_bytes(uc.mem_read(address,size),'little')
            accesses.append((op,address,size,value&((1<<(8*size))-1)))
        for begin,end in ((RAM+24,RAM+AMOUNT-1),(0x49ca00,0x49caff),(0x4ba500,0x4ba5ff)):
            for hook,op in ((UC_HOOK_MEM_READ,'read'),(UC_HOOK_MEM_WRITE,'write')):
                e.hook_add(hook,memory,op,begin=begin,end=end)
        def fault(_uc,kind,address,size,_value,_data):
            faults.append((kind,address,size)); return False
        e.hook_add(UC_HOOK_MEM_INVALID,fault)
        try: e.emu_start(ENTRY if body is None else CANDIDATE,STOP,count=2000000)
        except UcError:
            if not faults: raise
        returned = e.reg_read(UC_X86_REG_EIP) == STOP
        if returned:
            assert not faults and e.reg_read(UC_X86_REG_ESP) == STACK+4
            if body is None: assert e.reg_read(UC_X86_REG_EBP) == VALUES[3]
            else: assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
            assert e.reg_read(UC_X86_REG_FPCW) == 0x37f
            assert e.reg_read(UC_X86_REG_FPTAG) == 0xffff
            assert not e.reg_read(UC_X86_REG_EFLAGS)&0x400
            output = tuple(e.reg_read(r) for r in OUTPUTS) if body is None else struct.unpack('<6I',e.mem_read(CURSOR,24))
        else:
            assert faults, 'instruction limit'
            output = None
        result = dict(final=dict(returned=returned,outputs=output,faults=faults,
                    memory=digest(e.mem_read(RAM+24,AMOUNT-24)),
                    globals=[digest(e.mem_read(a,256)) for a in (0x49ca00,0x4ba500)]),accesses=accesses)
        if raw:
            result.update(initial=initial,memory=bytes(e.mem_read(RAM+24,AMOUNT-24)))
        return result

    def cases(self):
        cases = [dict(widths=[w],frame=FRAME+a) for w,a in product(range(-2,81),range(4))]
        rng = Random(ENTRY)
        cases.extend(dict(widths=[rng.randrange(-3,66) for _ in range(rng.randrange(1,7))],
                          step=rng.getrandbits(32),column=rng.randrange(256),
                          stride=rng.choice([0,17,128,512,-128])) for _ in range(128))
        cases.extend(dict(count=n) for n in (0,0xffffffff,0x80000000,0x80000001,65537))
        cases.extend(dict(widths=[w],frame=f) for w,f in product((1,2,3,4,5,7,8,11,12,13,16,31),
            (TEXTURE+0x1220,TEXTURE+0x1250,PACKET+24,LEFT,LOOKUP+0x1220,LOOKUP+0x1250)))
        cases.extend((dict(widths=[4],frame=RAM+0x5ffc,readonly=[RAM+0x6000]),
                      dict(widths=[8],packet=RAM+0x2ff8,protected=[RAM+0x3000]),
                      dict(widths=[1],lookup=0),dict(left=0),dict(packet=0)))
        cases.extend(dict(widths=[w],left_x=x) for w,x in product((0,1,3,4,13,31),(-1,-17)))
        cases.extend(dict(widths=[w],page=p) for w,p in product((-1,13),(TEXTURE+0x1234,TEXTURE+65535,TEXTURE+65536)))
        cases.extend(dict(lookup=l) for l in (LOOKUP+0x1234,LOOKUP+65535,TEXTURE+0x4321))
        cases.extend(dict(widths=[w]) for w in (-2147483648,2147483647))
        cases.extend(dict(widths=[0,1,4,13],stride=s) for s in (0,128,-128))
        cases.extend(dict(widths=[w,1],frame=f) for w,f in product((1,4,13),
            (0x49ca3c-3,0x4ba580-3,0x4ba5b4-3,0x4ba5b8-3,0x4ba5bc-3)))
        cases.append(dict(widths=[4],frame=0x4ba580-3,readonly=[0x4ba000]))
        return cases

    def compare(self, bodies):
        return [row(str(i)+':'+str(case),self.capture(None,case),
                    {name:self.capture(body,case) for name,body in bodies.items()})
                for i,case in enumerate(self.cases())]
