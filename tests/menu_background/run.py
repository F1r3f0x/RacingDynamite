"""Replay the page background compositor at the drawing and audio boundaries."""
from pathlib import Path
import struct
import sys

from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_READ, UC_PROT_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_FPCW

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from font_scan.contract import FTOL, locked_conversion
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, run_contract_v2
from table_init.contract import BASE, CANDIDATE, STACK, STOP, OriginalImage, digest, execute, read_word, row, words

ENTRY, FRAME = 0x40b820, 0x409fb0
PAGE, ITEMS, VISUAL, EDITOR, VALUE, TEXT = range(0x710000, 0x710c00, 512)
BUFFER, LOOKUP = 0x720010, 0x63f2d8
DATA = dict(_g_menuPageRuntime=0x4c4fc8, _g_menuStartupTables=0x47dc30, _g_menuKeyNames=0x493320,
            _g_menuResolutionMode=0x4be730, _g_menuFrameTimers=0x479270, _g_menuTimer598=0x4be598,
            _g_menuTimer850=0x4be850, _g_menuFrameBuffer=0x4be840, _g_menuPageBackgroundBuffer=0x4be8b8,
            _g_menuLanguageIndex=0x4be60c, _g_menuItemPointers=0x4be768, _g_menuTextResources=0x47dfe8,
            _g_menuCaptionEditorText=0x4920ec, _g_menuKeyConflictTimer=0x4bf564, _g_SystemFonts=0x552fd0,
            _g_menuShadeTablePtr=0x4be610, _g_spriteRenderLookup=LOOKUP, _g_pGameColorLookup=0x525e64)
CALLS = dict(_Menu_UpdateAudio=0x403e70, _Gfx_ConfigureDispatch=0x456cc0, _Menu_ClearBackgroundNodes=0x4010f0,
             _Menu_AddBackgroundNode=0x401140, _Menu_DrawBackground=0x401190, _Menu_DrawPageWidgets=0x410af0,
             _Font_GetTextWidth=0x4564d0, _Font_DrawText=0x456660)
ARITY = dict(zip(CALLS.values(), (0, 5, 0, 5, 2, 0, 2, 4)))


class Background(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 2481, '62c71f202c6c2c83b2848e02c6ffb4eb8d280484d8b3de2ad439217392fd4233',
                         FRAME, 0x40a3a8, 6127, '0d09bece523009cde67c9e57367a23a615430b0853e7f2cba72b64715402934f')
        self.runtime = locked_conversion(ROOT, self.image)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(PAGE, bytes(4096), UC_PROT_READ | UC_PROT_WRITE),
                                                 (BUFFER-16, b'\xa5'*65536, UC_PROT_READ | UC_PROT_WRITE)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, dict.fromkeys(ARITY, self.child))
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        return vm

    def store(self, uc, kind, address, width, value, data):
        if STACK-256 <= address <= STACK-width:
            return
        if BUFFER <= address < BUFFER+64000:
            assert address == BUFFER+self.cleared and width == 4 and value == 0
            self.cleared += width
        else:
            self.trace.append(('store', self.cleared, address, width, value & 0xffffffff))

    def child(self, uc, pc, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        args = struct.unpack('<'+'i'*ARITY[pc], uc.mem_read(sp+4, 4*ARITY[pc]))
        self.trace.append(('call', self.cleared, pc, *args))
        result = 1
        if pc == CALLS['_Font_GetTextWidth']:
            result = 11 + (args[0] % 73)
            if self.mode == 'shorten':
                self.vm.write(PAGE+12, words(1))
            if self.mode == 'language':
                self.vm.write(0x4be60c, words(2))
        uc.reg_write(UC_X86_REG_EAX, result)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
        uc.reg_write(UC_X86_REG_ESP, sp+4)

    def observe(self, vm, entry, mode, page=0, timer=0., preview=0.):
        self.vm, self.mode, self.cleared, self.trace = vm, mode, 0, []
        vm.reset()
        put, e = vm.write, vm.uc
        put(STACK, words(STOP))
        put(0x4be8b8, words(BUFFER))
        put(0x4be840, words(0x730000))
        put(0x4be850, struct.pack('<d', preview))
        put(0x4be598, struct.pack('<d', timer))
        put(0x4be730, words(0))
        put(0x47dc30, words(321, 201))
        put(0x525e64, words(0x711111))
        put(0x4be610, words(0x712222))
        put(LOOKUP, words(0x713333))
        put(0x552fd0, words(*range(100, 108)))
        put(0x4be60c, words(1))
        put(0x4bf564, words(mode == 'modal'))
        put(0x4c5320, words(PAGE))
        put(0x4c5334, struct.pack('<H', mode == 'editing'))
        put(0x4be768+page*4, words(PAGE))
        put(PAGE+12, words({'empty': 0, 'negative': -1}.get(mode, 3), ITEMS))
        put(ITEMS, words(VALUE, -3, 3, VISUAL) + bytes(12))
        put(ITEMS+56, words(0, 0, 0, VISUAL+192) + bytes(6) + words(EDITOR))
        put(VALUE, words(-2))
        put(VISUAL+14, struct.pack('<Ihhh', TEXT, -14, -127, 2))
        put(VISUAL+96+14, struct.pack('<Ihhh', TEXT+8, 91, 23, 4))
        put(EDITOR+4, struct.pack('<IhhhhBBhh', TEXT, -9, -10, 5, 3, 8, 2, 1,
                                  3 if mode in ('key', 'editing') else 2))
        put(TEXT, b'\xc1\0')
        if mode == 'full':
            put(0x47e4e0, struct.pack('<hhhh', 4, 1, 2, 3))
        if mode == 'sparse':
            put(0x47e4e0, struct.pack('<hhhh', -2, 1, -1, 3))
        faults = execute(e, entry)
        assert not faults and e.reg_read(UC_X86_REG_FPTAG) == 0xffff
        if entry == ENTRY:
            assert self.cleared == 64000 and self.trace[0] == ('call', 0, 0x403e70)
            assert len(self.trace) == 1 if preview else self.trace[-1][2] == 0x456cc0
        return dict(final=dict(pixels=digest(e.mem_read(BUFFER-16, 65536)), lookup=read_word(e, LOOKUP),
                               control=e.reg_read(UC_X86_REG_FPCW)), accesses=self.trace)

    def compare(self, variants):
        engines = {k: self.engine(code) for k, code in variants.items()}
        original = self.engine(None)
        cases = [(m,) for m in ('empty', 'negative', 'widgets', 'shorten', 'key', 'editing')]
        cases += [('preview', 0, 0., v) for v in (-0., 5e-324, 1., -1., float('nan'))]
        cases += [(m, p, 1079.99) for p in (17, 18, 19, 20, 22, 23, 24) for m in ('modal', 'language')]
        cases += [('credits', 0, t) for t in (1080., 1247.99, 1248., 1416., 3600.)]
        cases += [('sparse', 0, 1080.), ('full', 0, 1080.)]
        return [row('-'.join(map(str, args)), self.observe(original, ENTRY, *args),
                    {k: self.observe(vm, CANDIDATE, *args) for k, vm in engines.items()}) for args in cases]


if __name__ == '__main__':
    oracle = Background()
    owner = 'decomp/src/menu.c'
    run_contract_v2('menu-background-v1', owner, owner, '_Menu_DrawPageFrame', Path(__file__).with_name('caller.c'),
                    oracle, {'negative': ('for (index = 0; index < 16000; index++) pixels[index] = 0;',
                                          '16000', '15999')}, emulated_entry=CANDIDATE, data_targets=DATA,
                    targets=dict(CALLS, __ftol=FTOL), runtime=oracle.runtime)
