"""Compare the low-resolution loading compositor and its dispatch sequence."""
import hashlib
from pathlib import Path
import struct
import sys

from unicorn import UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP,
                               UC_X86_REG_ESP)

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from port_harness_v2 import add_scoped_code_hooks, run_contract_v2
from port_leaf_contract import check_linked_call
from table_init.contract import (CANDIDATE, STACK, STOP, OriginalImage, digest,
                                 read_word, row, words, PRESERVED, VALUES)

ENTRY, FRAME, WORK = 0x418650, 0x563db0, 0x800020
PICTURE, SHADE, TABLE = 0x700000, 0x720000, 0x730000
CALLS = dict(_Race_RestorePalette=0x441360, _Gfx_ConfigureDispatch=0x456cc0,
             _Gfx_DrawDispatch=0x456d20, _sprintf=0x4695c0, _Font_GetTextWidth=0x4564d0,
             _Menu_ClearBackgroundNodes=0x4010f0, _Menu_AddBackgroundNode=0x401140,
             _Menu_DrawBackground=0x401190, _Font_DrawText=0x456660,
             _Race_DrawLoadingProgress=0x418a60, _Race_PresentScreen=0x446410)
ARITY = dict(zip(CALLS, (0, 5, 3, 3, 2, 0, 5, 2, 4, 1, 0)))
DATA = dict(_g_gameWidth553000=0x553000, _g_gameHeight563C10=0x563c10,
            _g_variable525E94=0x525e94, _g_gameSurfaceBuffer563DB0=FRAME,
            _g_pShadeTable5DFE64=0x5dfe64, _g_spriteRenderLookup=0x63f2d8,
            _g_gameSysGfxHandles=0x54f960, _g_pSysGfxSpriteTable=0x563c58,
            _g_pGameSurfaceBuffer563D40=0x563d40, _g_pGameColorLookup=0x525e64,
            _g_gameSavedSettings=0x6393a0, _g_CurrentTrackIndex=0x552fc4,
            _g_raceLocalizedTrackNames494AE0=0x494ae0, _g_logStringFormat=0x4920e8,
            _g_SystemFonts=0x552fd0, _g_variable4953B8=0x4953b8,
            _g_gameMouseCursorHandle=0x552d84)


class Screen(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 1027, 'cabd279c10dcc379b2c3d4af719f21ec8ce7d3367b4b17f6435db3e23fb6bc4e',
                         0x418dd0, 0x418fd7, 600, '2207d235f0e62599f63096e020cf6f4103c3ad848489df36b42f7a3b1edcb892')

    def linked(self, image, path, body, owner, *args):
        return check_linked_call(image, path, body, (image.parent / 'driver.obj').read_bytes(), *args)

    def store(self, uc, kind, address, width, value, data):
        if not STACK-160 <= address < STACK:
            self.writes.update(struct.pack('<III', address, width, value & 0xffffffff))

    def service(self, uc, pc, size, data):
        name = next(n for n, a in CALLS.items() if a == pc)
        sp = uc.reg_read(UC_X86_REG_ESP)
        args = [read_word(uc, sp+4+i*4) for i in range(ARITY[name])]
        result = 0xffffffff
        if name == '_Gfx_DrawDispatch':
            handle, point, transform = args
            assert STACK-100 <= point <= STACK-8
            args = [handle, *struct.unpack('<II', uc.mem_read(point, 8)), transform]
            self.draws += 1
            if self.change and self.draws == 1:
                uc.mem_write(0x563c58, words(TABLE+16))
            uc.mem_write(FRAME+self.draws, bytes([self.draws]))
        elif name == '_sprintf':
            self.text, fmt, source = args
            assert STACK-100 <= self.text <= STACK-52 and bytes(uc.mem_read(fmt, 3)) == b'%s\0'
            label = bytes(uc.mem_read(source, 30)).split(b'\0')[0]
            uc.mem_write(self.text, label+b'\0')
            args = [fmt, source, label.hex()]
            result = len(label)
        elif name in ('_Font_DrawText', '_Font_GetTextWidth'):
            assert args[0] == self.text
            args[0] = bytes(uc.mem_read(self.text, 30)).split(b'\0')[0].hex()
            if name == '_Font_GetTextWidth':
                result = 73 if self.measured else 41
                self.measured += 1
            elif args[-1] == 30:
                uc.mem_write(WORK, bytes(range(256))*250)
                if self.change:
                    uc.mem_write(0x553000, words(9))
        elif name == '_Menu_DrawBackground':
            uc.mem_write(WORK+5, b'\xfe')
        elif name == '_Gfx_ConfigureDispatch' and self.change:
            uc.mem_write(0x63f2d8, words(0))
        self.calls.append((name, args, read_word(uc, 0x63f2d8), self.writes.hexdigest()))
        uc.reg_write(UC_X86_REG_EAX, result)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
        uc.reg_write(UC_X86_REG_ESP, sp+4)

    def observe(self, code, width, height, language, track, change=False):
        self.change, self.calls, self.draws, self.measured = change, [], 0, 0
        self.writes = hashlib.sha256()
        e = self.mapped((), code)
        e.mem_map(PICTURE, 0x31000)
        e.mem_map(WORK-32, 0x76000)
        e.mem_write(WORK-32, b'\xa5'*480064)
        e.mem_write(PICTURE, bytes(range(256))*256)
        e.mem_write(SHADE, bytes((i*17 + (i >> 8)*3) & 255 for i in range(65536)))
        e.mem_write(TABLE, words(0, 0, 16, 12, 0, 0, 25, 7))
        e.mem_write(0x54f960, words(11, 12, 13, 14))
        for a, v in [(0x553000, width), (0x563c10, height), (0x639933, language),
                     (0x552fc4, track), (0x552fd4, 3), (0x552fdc, 7), (0x552d84, 15),
                     (0x525e94, PICTURE), (0x563d40, WORK), (0x563c58, TABLE),
                     (0x525e64, 0x710000), (0x5dfe64, SHADE)]:
            e.mem_write(a, words(v))
        add_scoped_code_hooks(e, {a: self.service for a in CALLS.values()})
        e.hook_add(UC_HOOK_MEM_WRITE, self.store)
        e.emu_start(ENTRY if code is None else CANDIDATE, STOP, count=6000000)
        assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK+4
        assert read_word(e, STACK) == STOP and not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
        assert self.draws == 5 and self.measured == 2
        assert [c[0] for c in self.calls[-2:]] == ['_Race_DrawLoadingProgress', '_Race_PresentScreen']
        return dict(accesses=self.calls, final=dict(frame=digest(e.mem_read(FRAME, 64032)),
                    workspace=digest(e.mem_read(WORK-32, 480064)), lookup=read_word(e, 0x63f2d8),
                    cursor=self.calls[-3][1], stores=self.writes.hexdigest()))

    def compare(self, variants):
        cases = dict(normal=(320, 200, 0, 0), reload=(17, 11, 1, 6, True),
                     empty=(0, 200, 2, 4), signed=(-8, 1, 0, 2))
        return [row(label, self.observe(None, *args),
                    {k: self.observe(code, *args) for k, code in variants.items()})
                for label, args in cases.items()]


if __name__ == '__main__':
    oracle = Screen()
    owner = 'decomp/src/race.c'
    run_contract_v2('loading-screen-v1', owner, owner, '_main', Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('position.x = 0x2c00;', '0x2c00', '0x2d00')},
                    emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA,
                    check_linked_hook=oracle.linked)
