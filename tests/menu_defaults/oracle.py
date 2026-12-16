"""Compare the complete original/C settings function,strict accesses,DF,FP and faults."""
import itertools,struct
from unicorn import UcError,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UC_PROT_READ
from unicorn.x86_const import *
from matching_core import Coff
from port_leaf_contract import bind_body
from memory_digest import memory_digest
from table_init.contract import OriginalImage,words,digest,CANDIDATE,STACK,STOP,PRESERVED,VALUES
RVA=0xc810;ENTRY=0x40c810;SYMBOL='Menu_InitDefaultSettings'
PUBLIC={'_g_menuPersistentSettings': 4978048}
SETTINGS=0x4bf580;ITEMS=0x4be768;CARS=0x4be6e0;NAMES=0x47e560;DATA=0x710000

class Oracle(OriginalImage):
    def __init__(self,root):
        super().__init__(root,4245520,578,'2cedbb3de92ad520d36636878f14512804b9699f583e21205146a6c41a9c6f64',4212544,4212573,65,'c26e3226208bd1c576b32745044eac7653781f8734419c859223970292f60efe')
        assert digest(self.image[18240:18305])=='c26e3226208bd1c576b32745044eac7653781f8734419c859223970292f60efe'
        op,displacement=struct.unpack("<Bi",self.image[18269:18274]);assert op==0xe8 and 4212578+displacement==ENTRY
        assert digest(self.image[19040:38402])=='c77adad50cc6b1831ff7de000cc83f80f8c033a49637a3280aa7780a6e11763d'
        op,displacement=struct.unpack("<Bi",self.image[37940:37945]);assert op==0xe8 and 4232249+displacement==ENTRY

    def observe(self, body, c):
        e = self.mapped((), body)
        e.mem_map(DATA, 65536)
        e.mem_write(DATA, b'\xa5' * 65536)
        seed = c.get('seed', 55)
        e.mem_write(SETTINGS - 16, bytes((seed + 13 * i & 255 for i in range(1431 + 32))))
        e.reg_write(UC_X86_REG_FPTAG, 65535)
        e.reg_write(UC_X86_REG_FPSW, 0)
        e.reg_write(UC_X86_REG_FPCW, c.get('cw', 895))
        depth = c.get('depth', 0)
        if depth:
            e.reg_write(UC_X86_REG_FP7, (13835058055282163712, 16383))
            e.reg_write(UC_X86_REG_FP6, (13835058055282163712, 16384))
            e.reg_write(UC_X86_REG_FPTAG, 4095)
            e.reg_write(UC_X86_REG_FPSW, 6 << 11)
        e.reg_write(UC_X86_REG_EFLAGS, 1538 if c.get('df') else 514)
        trace = []
        faults = []
        stores = 0
        pending = False
        protected = False

        def access(uc, kind, a, n, v, op):
            nonlocal stores, pending, protected
            if op == 'read':
                v = int.from_bytes(uc.mem_read(a, n), 'little')
            else:
                v &= (1 << 8 * n) - 1
            trace.append([op, a, n, v])
            if op == 'write' and SETTINGS <= a < SETTINGS + 1431:
                stores += 1
                if stores == c.get('stop_after'):
                    pending = True

        def fault(uc, kind, a, n, v, user):
            faults.append([kind, a, n])
            return False
        for start, end in ((4653056, 4194304 + self.size - 1), (DATA, DATA + 65535)):
            e.hook_add(UC_HOOK_MEM_READ, access, 'read', begin=start, end=end)
            e.hook_add(UC_HOOK_MEM_WRITE, access, 'write', begin=start, end=end)

        def dispatch(uc, a, n, user):
            nonlocal pending, protected
            if pending:
                uc.mem_protect(SETTINGS & ~4095, 4096, UC_PROT_READ)
                pending = False
                protected = True
                trace.append(['protection', SETTINGS & ~4095, 4096, UC_PROT_READ])
        if c.get('stop_after') == 0:
            e.mem_protect(SETTINGS & ~4095, 4096, UC_PROT_READ)
            protected = True
            trace.append(['protection', SETTINGS & ~4095, 4096, UC_PROT_READ])
        e.hook_add(UC_HOOK_CODE, dispatch)
        e.hook_add(UC_HOOK_MEM_INVALID, fault)
        try:
            e.emu_start(4194304 + RVA if body is None else CANDIDATE, STOP, count=2000000)
        except UcError:
            if not faults:
                raise
        returned = e.reg_read(UC_X86_REG_EIP) == STOP and (not faults)
        assert returned or faults, ('safety cap', SYMBOL, c)
        if returned:
            assert e.reg_read(UC_X86_REG_ESP) == STACK + 4 and e.mem_read(STACK, 4) == words(STOP) and (tuple((e.reg_read(r) for r in PRESERVED)) == VALUES) and (bool(e.reg_read(UC_X86_REG_EFLAGS) & 1024) == bool(c.get('df')))
        fp = [e.reg_read(r) for r in (UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)] + [e.reg_read(UC_X86_REG_FP7 - i) for i in range(depth)]
        return dict(final=dict(outcome='returned' if returned else 'fault', result=None, faults=faults, image=memory_digest(e, 4194304, self.size), data=memory_digest(e, DATA, 65536), settings=e.mem_read(SETTINGS, 1431).hex(), fp=fp if returned else None, df=bool(e.reg_read(UC_X86_REG_EFLAGS) & 1024) if returned else None), accesses=trace)

    def cases(self):
        values=[dict(seed=seed,df=df,cw=0x7f|pc|(rc<<10),depth=depth) for seed,df,pc,rc,depth in itertools.product((0,0x37,0xc2),(0,1),(0,0x200,0x300),range(4),(0,2))]
        values += [dict(seed=0x37,df=df,stop_after=n) for df,n in itertools.product((0,1),range(100))]
        return values

def linked_body(raw):
    function=Coff(raw).function('_'+SYMBOL)
    assert not [r for r in function[1] if r[2]==20], 'Expected actual compiler string intrinsics without unmodeled calls'
    return bind_body(function,CANDIDATE,{},PUBLIC)
