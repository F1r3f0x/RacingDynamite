"""Compare dialog dispatch, scratch traversal and shared UI state."""
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP)
from port_harness_v2 import (ReusableEmulator, add_scoped_code_hooks, execute_reusable,
                             run_contract_v2)
from port_leaf_contract import check_linked_call
from table_init.contract import (BASE, CANDIDATE, STACK, STOP, PRESERVED, VALUES,
                                 OriginalImage, digest, read_word, row, words)

ENTRY, SCRATCH = 0x438880, 0x718000
CONFIG, MEASURE, ADD, BACK, CLEAR, TEXT, BLIT = (
    0x456cc0, 0x4564d0, 0x401140, 0x401190, 0x4010f0, 0x456660, 0x446240)
ARGS = {CONFIG: 5, MEASURE: 2, ADD: 5, BACK: 2, CLEAR: 0, TEXT: 4, BLIT: 11}
CALLS = dict(_Gfx_ConfigureDispatch=CONFIG, _Font_GetTextWidth=MEASURE,
             _Menu_AddBackgroundNode=ADD, _Menu_DrawBackground=BACK,
             _Menu_ClearBackgroundNodes=CLEAR, _Font_DrawText=TEXT, _Race_ShadeBlit=BLIT)
SURFACE, COLOR, LOOKUP, PROMPT = 0x563d40, 0x525e64, 0x63f2d8, 0x601674
FONT, LANG, FONTS, SHADE, W, H = 0x552fd4, 0x639933, 0x63f2e0, 0x5dfe64, 0x553000, 0x563c10
DATA = dict(_g_pGameSurfaceBuffer563D40=SURFACE, _g_pGameColorLookup=COLOR,
            _g_spriteRenderLookup=LOOKUP, _g_ConfirmationPromptType=PROMPT,
            _g_SystemFonts=FONT-4, _g_gameSavedSettings=LANG-0x593, _g_fonts=FONTS,
            _g_restartConfirmStrings=0x495300, _g_quitConfirmStrings=0x495248,
            _g_pShadeTable5DFE64=SHADE, _g_gameWidth553000=W, _g_gameHeight563C10=H,
            _g_gameSurfaceBuffer563DB0=0x563db0)


class Dialog(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 466,
                         '10eeb71287da0e39d931295ac64fb0984ac1f1552e74db42b1029bb7c68230ac',
                         0x417c22, 0x417c22, 108,
                         'c554fd1fa00d1bc1df1707539e313295e8e6317d70d78ad8f9b53d911f5f540b')
        for pc in (0x417c74, 0x417c88):
            op, rel = struct.unpack_from('<Bi', self.image, pc-BASE)
            assert op == 0xe8 and pc+5+rel == ENTRY

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(SCRATCH-32768, b'\x55'*65536, UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {pc: self.boundary for pc in ARGS})
        for hook, op in ((UC_HOOK_MEM_READ, 'read'), (UC_HOOK_MEM_WRITE, 'write')):
            vm.uc.hook_add(hook, self.access, op, begin=BASE, end=CANDIDATE-1)
        return vm

    def access(self, uc, kind, addr, size, val, op):
        if SCRATCH-32768 <= addr < SCRATCH+32768:
            assert op == 'write' and size == 4 and val == 0
            assert addr == self.start + self.step*self.count
            self.count += 1
            return
        if op == 'read':
            val = int.from_bytes(uc.mem_read(addr, size), 'little')
        self.trace.append((op, addr, size, val))

    def boundary(self, uc, pc, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        args = [read_word(uc, sp+4+4*i) for i in range(ARGS[pc])]
        self.calls.append((pc, args))
        self.trace.append(('call', pc, args, self.count))
        if self.live:
            for addr, val in {
                CONFIG: [(COLOR, 99), (SURFACE, 0), (SHADE, len(self.calls))],
                CLEAR: [(FONT, 2), (PROMPT, 3-self.prompt), (LANG, 4)],
                TEXT: [(FONT, 3), (W, -321), (H, 201)],
                BLIT: [(W, 640), (H, 480), (SHADE, 123)]
            }.get(pc, []):
                self.vm.write(addr, words(val))
        uc.reg_write(UC_X86_REG_EAX, self.width & 0xffffffff if pc == MEASURE else 0xffffffff)
        uc.reg_write(UC_X86_REG_ECX, 0xbeef)
        uc.reg_write(UC_X86_REG_EDX, 0xaffe)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
        uc.reg_write(UC_X86_REG_ESP, sp+4)

    def observe(self, vm, entry, prompt, lang, width, live=False, reverse=False, guard=False):
        vm.reset()
        uc = vm.uc
        self.start = SCRATCH+32752 if guard else SCRATCH
        self.vm, self.live, self.width, self.prompt = vm, live, width, prompt
        self.trace, self.calls, self.count, self.step = [], [], 0, -4 if reverse else 4
        uc.reg_write(UC_X86_REG_EFLAGS, 0x602 if reverse else 0x202)
        vm.write(STACK-4, words(width, STOP))
        for addr, val in ((SURFACE, self.start-0x25800),
                          (COLOR, 51), (SHADE, 76), (FONT, 1), (PROMPT, prompt),
                          (LANG, lang), (W, 321), (H, -201)):
            vm.write(addr, words(val))
        faults = execute_reusable(uc, entry)
        if guard:
            assert faults and faults[0][1:] == (SCRATCH+32768, 4) and self.count == 4
        else:
            assert not faults and self.count == 8000
            assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert bool(uc.reg_read(UC_X86_REG_EFLAGS) & 0x400) == reverse
        return dict(final=dict(calls=self.calls, faults=faults, lookup=read_word(uc, LOOKUP),
                               fonts=digest(uc.mem_read(FONTS, 6400)),
                               scratch=digest(uc.mem_read(SCRATCH-32768, 65536))),
                    accesses=self.trace)

    def compare(self, variants):
        original = self.engine(None)
        engines = {k: self.engine(v) for k, v in variants.items()}
        cases = []
        for args in fixtures():
            expected = self.observe(original, ENTRY, *args)
            observed = {k: self.observe(vm, CANDIDATE, *args) for k, vm in engines.items()}
            cases.append(row(str(args), expected, observed))
        return cases


def fixtures():
    for prompt in (1, 2):
        for lang, width in enumerate((0, -1, 101, -99, 2**31-1, -2**31)):
            yield prompt, lang, width
        yield prompt, -1, -75, True
        yield prompt, 3, 33, False, True
    for prompt in (0, 3, -1):
        yield prompt, 1, -123
        yield prompt, 2, 0x12345678
    yield 1, 0, 88, False, False, True


def linked(image, path, body, owner, *args):
    return check_linked_call(image, path, body, (image.parent / 'driver.obj').read_bytes(), *args)


if __name__ == '__main__':
    owner = 'decomp/src/race.c'
    run_contract_v2('confirm-dialog-v1', owner, owner, '_main',
                    Path(__file__).with_name('caller.c'), Dialog(),
                    {'negative': ('Gfx_ConfigureDispatch(scratch, 320, 320, 480, 8)', '480', '481')},
                    emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA,
                    check_linked_hook=linked)
