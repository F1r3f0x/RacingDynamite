"""Compare the complete original/C settings function,strict accesses,DF,FP and faults."""
import itertools,struct
from unicorn import UcError,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_INVALID,UC_PROT_READ
from unicorn.x86_const import *
from matching_core import Coff
from port_leaf_contract import bind_body
from memory_digest import memory_digest
from table_init.contract import OriginalImage,words,digest,CANDIDATE,STACK,STOP,PRESERVED,VALUES
RVA=0x4800;ENTRY=0x404800;SYMBOL='Menu_ApplySettings'
PUBLIC={'_g_menuPersistentSettings': 4978048, '_g_menuItemPointers': 4974440, '_g_menuCarNetworkState': 4974304, '_g_defaultDriverNames': 4711776}
SETTINGS=0x4bf580;ITEMS=0x4be768;CARS=0x4be6e0;NAMES=0x47e560;DATA=0x710000

class Oracle(OriginalImage):
    def __init__(self,root):
        super().__init__(root,4212736,606,'53e856e93425a41ea3c01340187ad5f2a6817836d33deeade96f157ad5abb63a',4205568,4206753,3307,'c29db725ca57cfbf02a44801ac7313c6af0b9dec036b8b966a583f0520f9115e')
        assert digest(self.image[11264:14571])=='c29db725ca57cfbf02a44801ac7313c6af0b9dec036b8b966a583f0520f9115e'
        op,displacement=struct.unpack("<Bi",self.image[12449:12454]);assert op==0xe8 and 4206758+displacement==ENTRY
        op,displacement=struct.unpack("<Bi",self.image[12562:12567]);assert op==0xe8 and 4206871+displacement==ENTRY
        assert digest(self.image[40880:47007])=='0d09bece523009cde67c9e57367a23a615430b0853e7f2cba72b64715402934f'
        op,displacement=struct.unpack("<Bi",self.image[44917:44922]);assert op==0xe8 and 4239226+displacement==ENTRY

    def observe(self, body, c):
        e = self.mapped((), body)
        e.mem_map(DATA, 65536)
        e.mem_write(DATA, b'\xa5' * 65536)
        seed = c.get('seed', 55)
        e.mem_write(SETTINGS - 16, bytes((seed + 13 * i & 255 for i in range(1431 + 32))))
        for i in range(25):
            page = DATA + i * 32
            e.mem_write(ITEMS + i * 4, words(page))
            e.mem_write(page, b'\x00' * 24)
            value = {0: c.get('mode', 1), 2: c.get('split', 0), 3: c.get('difficulty', 2), 6: c.get('option', 2)}.get(i, i)
            e.mem_write(page + 20, words(value))
        e.mem_write(SETTINGS + 4, words(0, c.get('old_difficulty', 5)))
        e.mem_write(SETTINGS + 64, words(c.get('car_a', 0), c.get('car_b', 1)))
        e.mem_write(SETTINGS + 259, words(c.get('laps', 3)))
        e.mem_write(SETTINGS + 104, words(c.get('second_active', 3)))
        e.mem_write(CARS, words(*[(i * 3 + seed) % c.get('car_modulus', 8) for i in range(16)]))
        for i in range(0 if c.get('authentic_names') else 8):
            pointer = DATA + 8192 + i * 128
            e.mem_write(NAMES + i * 4, words(pointer))
            e.mem_write(pointer - 32, b'\x10 0\x00' + b'\x80' * 25 + b'\x00\x00\x00')
            e.mem_write(pointer, ('Car' + str(i)).encode() + b'Q' * c.get('name_extra', 0) + b'\x00')
        e.mem_write(SETTINGS + 228, b'Z' * c.get('custom_length', 3) + b'\x00')
        if 'null_item' in c:
            e.mem_write(ITEMS + 4 * c['null_item'], words(0))
        if c.get('map_fault'):
            e.mem_write(SETTINGS + 64, words((10485760 - CARS) // 4))
        if c.get('null_name'):
            e.mem_write(NAMES + 4, words(0))
        if c.get('choice_alias'):
            e.mem_write(ITEMS + 24 * 4, words(SETTINGS + 1287 - 20))
        if 'prefix_word' in c:
            e.mem_write(4703868, words(c['prefix_word']))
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
            if op == 'read' and NAMES <= a < NAMES + 44 and c.get('protect_destination') and (not protected):
                uc.mem_protect(SETTINGS & ~4095, 4096, UC_PROT_READ)
                protected = True
                trace.append(['protection', SETTINGS & ~4095, 4096, UC_PROT_READ])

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
        values = [dict(mode=m, split=s, difficulty=d, df=df, custom_length=n) for m, s, d, df, n in itertools.product((0, 1), (0, 1, 2), (-1, 0, 1, 2, 3, 4), (0, 1), (0, 3, 15, 31))]
        values += [dict(laps=n, df=df, custom_length=14, name_extra=19) for n, df in itertools.product((-2147483648, -1, 0, 4, 2147483647), (0, 1))]
        values += [dict(car_a=a, car_b=b) for a, b in itertools.product((0, 7, 12, 15), (0, 7, 12, 15))]
        values += [dict(cw=127 | pc | rc << 10, depth=depth, df=df) for pc, rc, depth, df in itertools.product((0, 512, 768), range(4), (0, 2), (0, 1))]
        values += [dict(seed=seed, df=df, mode=1, split=0, authentic_names=True, car_modulus=11, prefix_word=prefix) for seed, df, prefix in itertools.product(range(11), (0, 1), (0, 4294967295))]
        values += [dict(df=df, mode=0, **effect) for df, effect in itertools.product((0, 1), (dict(null_item=0), dict(null_item=12), dict(map_fault=True), dict(null_name=True), dict(protect_destination=True), dict(choice_alias=True)))]
        return values

def linked_body(raw):
    function=Coff(raw).function('_'+SYMBOL)
    assert not [r for r in function[1] if r[2]==20], 'Expected actual compiler string intrinsics without unmodeled calls'
    return bind_body(function,CANDIDATE,{},PUBLIC)
