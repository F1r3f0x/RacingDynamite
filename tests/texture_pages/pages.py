"""Compare both Windows texture passes and their shared offset/address cells."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_MEM_READ
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPTAG)
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, execute_reusable, run_contract_v2
from port_leaf_contract import check_linked_call
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, OriginalImage, read_word, row, words

CALLS = {
    '_Log_Printf': 0x45b5c0,
    '_Mem_Calloc': 0x45afb0,
    '_Mem_FatalOutOfMemory': 0x446560,
    '__close': 0x46a9d0,
    '__filelength': 0x4787c0,
    '__open': 0x470e90,
    '__read': 0x46abd0,
    '_exit': 0x4697e0,
    '_sprintf': 0x4695c0,
}
DATA = {
    '??_C@_04NAJ@?4TEX?$AA@': 0x498bc0,
    '??_C@_0BA@PBMN@LEVELS?2?$CFs?$CFs?4TEX?$AA@': 0x498bd4,
    '??_C@_0BP@GFKK@Error?5while?5trying?5to?5read?5?$CFs?6?$AA@': 0x498a74,
    '??_C@_0L@FGNB@?$CFsCARS?4TEX?$AA@': 0x498bb4,
    '??_C@_0M@HPBO@?$CFs?2CARS?4TEX?$AA@': 0x498bc8,
    '_g_raceAssetDirectories': 0x494a30,
    '_g_raceBoomTexture553108': 0x553108,
    '_g_raceBoomTextureName': 0x497260,
    '_g_raceCarsTexture5530F4': 0x5530f4,
    '_g_raceDarkSmokeTexture553104': 0x553104,
    '_g_raceDarkSmokeTextureName': 0x497250,
    '_g_raceDivSpriteTexture5530F8': 0x5530f8,
    '_g_raceDivSpriteTextureName': 0x497280,
    '_g_raceExSmokeTexture55310C': 0x55310c,
    '_g_raceExhaustTextureName': 0x497270,
    '_g_raceGeneralAssetDirectory': 0x497290,
    '_g_raceLightTexture5530FC': 0x5530fc,
    '_g_raceLightTextureName': 0x497230,
    '_g_raceSmokeTexture553100': 0x553100,
    '_g_raceSmokeTextureName': 0x497240,
    '_g_raceTextureEnd553110': 0x553110,
    '_g_raceTrackTexture5530F0': 0x5530f0,
    '_g_raceTrackTextureBytes54F974': 0x54f974,
    '_g_variable494980': 0x494980,
    '_g_variable552F40': 0x552f40,
    '_g_variable55307C': 0x55307c,
    '_g_variable553790': 0x553790,
}
ENTRY = 0x419d10
ACCOUNT, TRACK_BYTES, POOL, BASE_CELL = 0x494980, 0x54f974, 0x55307c, 0x5530f0
CELLS = (ACCOUNT, TRACK_BYTES, POOL, *range(BASE_CELL, 0x553114, 4))
FILES = ['LEVELS/TEST01', 'CARS/CARS', 'GENERAL/LIGHT', 'GENERAL/SMOKE',
         'GENERAL/DARKSMOK', 'GENERAL/BOOM', 'GENERAL/EXSMOKE', 'GENERAL/DIVSPR']


def linked(image, path, body, owner, *args):
    driver = (image.parent / 'driver.obj').read_bytes()
    result = check_linked_call(image, path, body, driver, *args)
    for i, name in enumerate(FILES, 1):
        file = image.parent / (name + '.TEX')
        file.parent.mkdir(exist_ok=True)
        file.write_bytes(bytes([i])*i)
    return result


class Pages(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 3875,
                         '6dbf6572a5978f28702c51264d59d7e2a1594e032eeff59b6a8faf577466d8e8',
                         0x418dd0, 0x41918e, 1156,
                         '317e8474f65af14343ffea2e34d6fbd86cfb2d84a544237491c768aa7d61922d')

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image.ljust(self.size, b'\0'), candidate_size=8192)
        add_scoped_code_hooks(vm.uc, {address: self.service for address in CALLS.values()})
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.access)
        for cell in CELLS:
            vm.uc.hook_add(UC_HOOK_MEM_READ, self.access, begin=cell, end=cell+3)
        return vm, code

    def access(self, uc, kind, address, size, value, data):
        if STACK-256 <= address <= STACK-size:
            return
        assert address in CELLS and size == 4
        if kind == UC_MEM_READ:
            self.trace.append(['read', address, read_word(uc, address)])
        else:
            self.trace.append(['write', address, value & 0xffffffff])

    def service(self, uc, address, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        name = next(k for k, v in CALLS.items() if v == address)

        def arg(i):
            return read_word(uc, sp+4*i)

        def string(i):
            return bytes(uc.mem_read(arg(i), 64)).split(b'\0', 1)[0].decode('ascii')

        args = [arg(1)]
        result = -1
        if name == '_sprintf':
            fmt = string(2)
            values = tuple(string(i+3) for i in range(fmt.count('%s')))
            path = (fmt % values).encode('ascii')
            assert len(path) < 52
            self.vm.write(arg(1), path+b'\0')
            args = [fmt, *values]
            result = len(path)
        elif name == '__open':
            self.paths.append(string(1))
            args = [string(1), arg(2)]
            result = -7 if len(self.paths) == self.fail else len(self.paths)-1
        elif name == '__filelength':
            result = self.lengths.pop(0)
        elif name == '__read':
            args = [arg(1), arg(2), arg(3)]
            self.reads.append(args)
            result = (-1, 0, 1)[arg(1) % 3]
        elif name == '_Mem_Calloc':
            args = [arg(1), arg(2)]
            self.vm.write(ACCOUNT, words(0xfffffff0))
            if self.mode == 'live':
                self.vm.write(0x552f40, b'02\0')
                self.vm.write(BASE_CELL+4, words(0x12345678))
            result = self.base
        elif name == '_Mem_FatalOutOfMemory':
            args = []
            if self.mode == 'rescue':
                self.vm.write(BASE_CELL, words(0x812345))
            elif self.mode == 'fatal':
                self.terminal = name
        elif name == '_Log_Printf':
            args = [string(1), string(2)]
            assert args == ['Error while trying to read %s\n', self.paths[-1]]
        elif name == '_exit':
            assert arg(1) == 1
            self.terminal = name
        else:
            assert name == '__close'
        self.trace.append([name, args, result])
        if self.terminal:
            uc.emu_stop()
            return
        uc.reg_write(UC_X86_REG_EAX, result & 0xffffffff)
        uc.reg_write(UC_X86_REG_ECX, 0xdeadbeef)
        uc.reg_write(UC_X86_REG_EDX, 0x88776655)
        uc.reg_write(UC_X86_REG_ESP, sp+4)
        uc.reg_write(UC_X86_REG_EIP, arg(0))

    def observe(self, engine, mode, base=0x810001, fail=0):
        vm, code = engine
        vm.reset()
        self.vm, self.mode, self.base, self.fail = vm, mode, base, fail
        self.trace, self.paths, self.reads, self.terminal = [], [], [], None
        self.lengths = [65537, 65536, 34, 1, 2, 0, 4, 65535, 9, 3, 8, 4, 7, 5, 6]
        if mode == 'wrap':
            self.lengths = [0xffff0000, 0x10000, -1, -1, 0, 0x80000000, 1] + [0xffffffff]*8
        if code:
            vm.write(CANDIDATE, code)
        vm.write(STACK, words(STOP, 0x12345678))
        for i, cell in enumerate(CELLS):
            vm.write(cell, words(7 if cell == POOL else 0xaa000000+i))
        vm.write(0x553790, b'TEST\0')
        vm.write(0x552f40, b'01\0')
        uc = vm.uc
        assert not execute_reusable(uc, CANDIDATE if code else ENTRY, STOP, 50000)
        if not self.terminal:
            assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert uc.reg_read(UC_X86_REG_FPCW) == 0x37f and uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
            assert read_word(uc, STACK+4) == 0x12345678
        if not code:
            assert self.terminal == ('_exit' if fail else '_Mem_FatalOutOfMemory' if mode == 'fatal' else None)
            expected = [name.replace('/', '\\')+'.TEX' for name in FILES]*2
            expected[1] = 'CARS\\\\CARS.TEX'
            if mode == 'live':
                expected[8] = 'LEVELS\\TEST02.TEX'
            assert self.paths == expected[:fail or (8 if self.terminal else 16)]
            if not self.terminal and mode != 'wrap':
                assert [r[2] for r in self.reads] == [131072, 34, 2, 4, 9, 8, 7, 6]
        return dict(accesses=self.trace, final=dict(cells=[read_word(uc, a) for a in CELLS],
                                                     terminal=self.terminal, reads=self.reads))

    def compare(self, variants):
        original = self.engine(None)
        engines = {name: self.engine(body) for name, body in variants.items()}
        cases = [('normal',), ('aligned', 0x810000), ('live',), ('wrap', 0xfffffff1),
                 ('fatal', 0), ('rescue', 0), ('null', 0)]
        cases.extend(('open', 0x810001, i) for i in range(1, 17))
        return [row(str(args), self.observe(original, *args),
                    {k: self.observe(v, *args) for k, v in engines.items()}) for args in cases]


if __name__ == '__main__':
    owner = 'decomp/src/race.c'
    mutation = ('bytes = total + 0x1ffffu;', '0x1ffffu', '0x1fffeu')
    run_contract_v2('texture-pages-v1', owner, owner, '_main', Path(__file__).with_name('caller.c'),
                    Pages(), {'negative': mutation}, emulated_entry=CANDIDATE,
                    targets=CALLS, data_targets=DATA, check_linked_hook=linked)
