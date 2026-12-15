"""Follow the dispatcher CD prompt branch through rendering, key input and loading."""
from dataclasses import dataclass
import struct

from font_scan.contract import locked_conversion
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, VALUES, OriginalImage, digest, read_word, row, words
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UcError
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EFLAGS,
                               UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW,
                               UC_X86_REG_FPTAG)

ENTRY, CALLER, CALL_SITE = 0x4182D0, 0x4172B0, 0x4172C2
LOOKUP, SPRITE_LOOKUP = 0x525E64, 0x63F2D8
FONTS, FONT_ARRAY, FONT_SLOT, FONT_SIZE = 0x63F2E0, 0x552FD0, 0x552FE8, 1600
SETTINGS, LANGUAGE, LINES = 0x6393A0, 0x639933, 0x495990
SCALE, WIDTH, HEIGHT, FRAME = 0x479800, 0x553000, 0x563C10, 0x563DB0
STAGE, STATE, LOADING, TEXT_BASE = 0x493734, 0x639394, 0x5530DC, 0x47C680
SPRINTF, FTOL, DRAW = 0x4695C0, 0x46950C, 0x456660
PRESENT, POLL, HELD, RECHECK = 0x446410, 0x455EF0, 0x456070, 0x4184C0
CALLS = dict(_sprintf=SPRINTF, __ftol=FTOL, _Font_DrawText=DRAW, _Race_PresentScreen=PRESENT,
             _Input_PollNative=POLL, _Input_ReadHeldNative=HELD, _Game_InitState=RECHECK)
DATA = dict(_g_pGameColorLookup=LOOKUP, _g_spriteRenderLookup=SPRITE_LOOKUP,
            _g_SystemFonts=FONT_ARRAY, _g_fonts=FONTS, _g_gameSavedSettings=SETTINGS,
            _g_cdPromptStrings=LINES, _g_cdPromptScale=SCALE, _g_gameWidth553000=WIDTH,
            _g_gameHeight563C10=HEIGHT, _g_gameSurfaceBuffer563DB0=FRAME, _g_nativeStage=STAGE,
            _g_gameMainState=STATE, _g_gameStateFlag5530DC=LOADING, _g_menuExtraTextStorage=TEXT_BASE)
STAGES = (LOOKUP, SPRITE_LOOKUP, FONT_SLOT, LANGUAGE, WIDTH, HEIGHT, STAGE, STATE, LOADING)
ALIGNMENTS = tuple(FONTS + FONT_SIZE * i + 4 for i in range(4))
PATCH_LIMIT = 96
FRAME_WINDOW = (FRAME - PATCH_LIMIT, FRAME + PATCH_LIMIT)


@dataclass(frozen=True)
class Scenario:
    locale: int = 0
    width: int = 11
    height: int = 5
    pressed: int = 0
    escape: int = 0
    loading: int = 0
    refresh: bool = False
    bad_font: bool = False
    change_font_on_publication: bool = False
    control: int = 0x037F
    flag: int = 0


class PromptOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, ENTRY, 496, "cd2480c7806d2e4690462a0728210267791d06a8d01446acb90a737d3300e389",
                         CALLER, CALL_SITE, 2664, "cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614987f2")
        self.runtime = locked_conversion(root, self.image)
        assert self.image[SCALE - BASE:SCALE - BASE + 24] == struct.pack("<ddd", 0.45, 0.5, 0.55)
        assert self.image[0x7D814:0x7D81C] == b"LOADING\0"

    def observe(self, code, case):
        e = self.mapped((), code, caller=True)
        e.reg_write(UC_X86_REG_EFLAGS, 0x202 | (case.flag << 10))
        e.reg_write(UC_X86_REG_FPCW, case.control)
        e.reg_write(UC_X86_REG_FPTAG, 0xFFFF)
        for address, value in ((STATE, 2), (STAGE, 1), (LOADING, case.loading), (LANGUAGE, case.locale),
                               (WIDTH, case.width), (HEIGHT, case.height), (LOOKUP, 0x782000),
                               (SPRITE_LOOKUP, 0x784000), (FONT_SLOT, 0x1000000 if case.bad_font else 0)):
            e.mem_write(address, words(value))
        for i, address in enumerate(ALIGNMENTS):
            e.mem_write(address, words(0x1111 + i))
        e.mem_write(FRAME_WINDOW[0], b"\xA5" * (PATCH_LIMIT * 2))

        events, faults, draws, presentations = [], [], 0, 0

        def string(uc, addr):
            return bytes(uc.mem_read(addr, 52)).split(b"\0", 1)[0]

        def service(uc, address, size, data):
            nonlocal draws, presentations
            sp = uc.reg_read(UC_X86_REG_ESP)
            argc = {SPRINTF: 2, DRAW: 4, HELD: 1}.get(address, 0)
            arguments = [read_word(uc, sp + 4 + i * 4) for i in range(argc)]
            result = 0xAABBCCDD
            if address == SPRINTF:
                out, fmt = arguments
                assert STACK - 248 < out < STACK - 128
                value = string(uc, fmt)
                assert b"%" not in value and len(value) < 52
                uc.mem_write(out, value + b"\0")
                arguments = [fmt, value.hex()]
                result = len(value)
                if case.refresh:
                    uc.mem_write(HEIGHT, words(9))
            elif address == DRAW:
                text, font, x, y = arguments
                assert STACK - 248 < text < STACK - 128
                arguments[0] = string(uc, text).hex()
                arguments.extend(read_word(uc, slot) for slot in ALIGNMENTS)
                draws += 1
                if case.refresh:
                    uc.mem_write(LANGUAGE, words(5))
                    uc.mem_write(FONT_SLOT, words(draws if draws < 4 else 3))
            elif address == PRESENT:
                presentations += 1
                arguments = [digest(uc.mem_read(FRAME_WINDOW[0], PATCH_LIMIT * 2))]
            elif address == POLL and case.refresh:
                uc.mem_write(LOADING, words(1))
            elif address == HELD:
                assert arguments[0] in (0x1C, 1)
                result = case.pressed if arguments[0] == 0x1C else case.escape
            elif address == RECHECK:
                uc.mem_write(STATE, words(1))
                uc.mem_write(LOADING, words(1))
                result = 1
            events.append(("call", address, arguments, result))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0x98765432)
            uc.reg_write(UC_X86_REG_EDX, 0x44332211)

        def fpu(uc, address, size, data):
            events.append(("ftol", uc.reg_read(UC_X86_REG_FPCW)))

        def access(uc, kind, addr, size, value, op):
            if op == "write" and addr == SPRITE_LOOKUP and case.change_font_on_publication:
                uc.mem_write(FONT_SLOT, words(3))
            if addr in (*STAGES, *ALIGNMENTS) or SCALE <= addr < SCALE + 24 or FRAME_WINDOW[0] <= addr < FRAME_WINDOW[1]:
                if op == "read" and addr == LOOKUP and case.refresh:
                    uc.mem_write(FONT_SLOT, words(3))
                if op == "read":
                    value = int.from_bytes(uc.mem_read(addr, size), "little")
                events.append((op, addr, size, value))

        def fault(_, kind, addr, size, value, data):
            faults.append((kind, addr, size))
            return False

        for address in CALLS.values():
            if address != FTOL:
                e.mem_write(address, b"\xc3")
                e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        e.hook_add(UC_HOOK_CODE, fpu, begin=FTOL, end=FTOL)
        e.hook_add(UC_HOOK_MEM_READ, access, "read")
        e.hook_add(UC_HOOK_MEM_WRITE, access, "write")
        e.hook_add(UC_HOOK_MEM_INVALID, fault)

        try:
            e.emu_start(CALLER, CALL_SITE + 5, count=300000)
        except UcError:
            if not faults:
                raise
        returned = None
        if not faults:
            assert e.reg_read(UC_X86_REG_EIP) == CALL_SITE + 5
            assert e.reg_read(UC_X86_REG_ESP) == STACK - 0x80
            returned = [*(e.reg_read(reg) for reg in PRESERVED),
                        (e.reg_read(UC_X86_REG_EFLAGS) >> 10) & 1,
                        e.reg_read(UC_X86_REG_FPCW), e.reg_read(UC_X86_REG_FPTAG)]
        if code is None:
            if case.bad_font:
                assert len(faults) == 1 and faults[0][1:] == (FONTS + 0x40000004, 4)
            elif case.escape == 1:
                assert draws == 2 and presentations == 1
                assert [read_word(e, addr) for addr in (STATE, STAGE, LOADING)] == [0, 2, 0]
            else:
                expected_loading = case.loading == 1 or case.refresh or case.pressed == 1
                assert (draws, presentations) == ((3, 2) if expected_loading else (2, 1)), (case, draws, presentations)
                assert returned == [*VALUES, case.flag, case.control, 0xFFFF]

        return dict(final=dict(faults=faults, returned=returned,
                              words=[read_word(e, addr) for addr in (*STAGES, *ALIGNMENTS)],
                              frame=bytes(e.mem_read(FRAME_WINDOW[0], PATCH_LIMIT * 2)).hex(),
                              calls=[event for event in events if event[0] == "call"]),
                    accesses=events)

    def compare(self, bodies):
        inputs = [
            *({"locale": i} for i in range(6)),
            {"pressed": 1}, {"escape": 1, "loading": 1}, {"pressed": 1, "escape": 1},
            {"pressed": 2, "escape": -1, "loading": 2},
            {"loading": 1, "height": 1}, {"loading": 1, "width": 1, "height": 3},
            {"loading": 1, "width": 13, "height": 5},
            {"loading": 1, "width": -33, "height": 7},
            {"loading": 1, "width": 1073741826, "height": 4},
            {"loading": 1, "width": 0, "height": 9},
            {"refresh": True}, {"bad_font": True}, {"change_font_on_publication": True},
            {"control": 0x0A7F, "height": 19, "width": -23},
            {"control": 0x047F, "height": 140, "width": 331},
        ]
        cases = (Scenario(**data, flag=flag) for flag in (0, 1) for data in inputs)
        return [row(str(case), self.observe(None, case),
                    {name: self.observe(code, case) for name, code in bodies.items()}) for case in cases]
