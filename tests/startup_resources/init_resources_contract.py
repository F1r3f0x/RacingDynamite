"""Probe the entire startup resource sequence through the authentic Game_InitGame caller."""

from dataclasses import dataclass
from hashlib import sha256
import struct

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE,
                     UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EFLAGS,
                               UC_X86_REG_EIP, UC_X86_REG_ESP)

from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, read_word, row, words
from windows_tracking import load_target

ENTRY, CALLER, CALL_SITE, INIT_STATE = 0x417EA0, 0x417270, 0x41729A, 0x4184C0
LOOKUP_BACKING, LOOKUP_SLOT, SPRITE_LOOKUP, POOL = 0x619330, 0x525E64, 0x63F2D8, 0x5530E8
COUNT, WIDTH, HEIGHT, DEPTH = 0x4BA6EC, 0x4BA6E0, 0x4BA6E4, 0x4BA6E8
STARTUP_TEXT, ERROR, GRAPHICS_ERROR = 0x498820, 0x6035F0, 0x54F970
PALETTE, BUFFER, GAME_WIDTH, GAME_HEIGHT = 0x553470, 0x563DB0, 0x553000, 0x563C10
TABLE_SLOT, TABLE, PICTURE_SLOT, COLOR_SLOT = 0x563C58, 0x497BB8, 0x54F998, 0x563BFC
VERSION, ECHO, LOG_FILE = 0x494978, 0x4BAC89, 0x4BAC8A
HANDLES, CURSOR, STARTUP_WORDS = 0x54F960, 0x552D84, 0x54F920
ALT_TABLE, PICTURE, COLOR, INVALID_TABLE = 0x781000, 0x785000, 0x789000, 0x80001000
LOOKUP = (LOOKUP_BACKING + 0x10000) & ~0xFFFF
ERROR_MESSAGE = b"Cannot set graphics mode.\n\x00"
BANNER = b"Ignition version %.2f initiated\n\x00"
CALLS = {
    "_Mem_CreatePool": 0x45AD80, "_Gfx_Rebuild": 0x456BE0, "_sprintf": 0x4695C0, "_exit": 0x4697E0,
    "_Gfx_SetPaletteNative": 0x456C40, "_Gfx_ConfigureDispatch": 0x456CC0, "_Log_Init": 0x45B550,
    "_Log_Printf": 0x45B5C0, "_Game_InitFonts": 0x418130, "_Gfx_HandleOpDispatch": 0x456D40,
    "_Menu_InitBackground": 0x401000, "_Game_InitViewGradientTable": 0x4200E0, "_Game_SetDisplayResolution": 0x418500,
    "_Joystick_InitDevices": 0x4596A0, "_Audio_OpenCD": 0x458040, "_Audio_SetCDAudioEnabled": 0x457CF0,
}
ARG_COUNTS = {
    "_Mem_CreatePool": 1, "_sprintf": 2, "_exit": 1, "_Gfx_SetPaletteNative": 1,
    "_Gfx_ConfigureDispatch": 5, "_Log_Printf": 3, "_Gfx_HandleOpDispatch": 2, "_Audio_SetCDAudioEnabled": 1,
}
DATA = {
    "_g_gameColorLookupBuffer": LOOKUP_BACKING, "_g_pGameColorLookup": LOOKUP_SLOT,
    "_g_spriteRenderLookup": SPRITE_LOOKUP, "_g_gameMainPoolId": POOL,
    "_g_nativeBackbufferCount": COUNT, "_g_nativeSurfaceWidth": WIDTH,
    "_g_nativeSurfaceHeight": HEIGHT, "_g_nativeSurfaceBitDepth": DEPTH,
    "_g_gameStartupText": STARTUP_TEXT, "_g_gameErrorMessage": ERROR, "_g_gameGraphicsInitErrorFlag": GRAPHICS_ERROR,
    "_g_gamePaletteBuffer553470": PALETTE, "_g_gameWidth553000": GAME_WIDTH, "_g_gameHeight563C10": GAME_HEIGHT,
    "_g_gameSurfaceBuffer563DB0": BUFFER, "_g_pSysGfxSpriteTable": TABLE_SLOT, "_g_sysGfxSpriteTableData": TABLE,
    "_g_gameVersionNumber": VERSION, "_g_logEchoToStdout": ECHO, "_g_logWriteToFile": LOG_FILE,
    "_g_pSysGfxPic": PICTURE_SLOT, "_g_gameSysGfxHandles": HANDLES, "_g_gameMouseCursorHandle": CURSOR,
    "_g_gameStateArray54F920": STARTUP_WORDS, "_g_pSysCol": COLOR_SLOT,
}
CALLER_WORDS = (0x639394, 0x563C3C, 0x563D9C, 0x553290, 0x525E5C, 0x563BF4, GRAPHICS_ERROR)
OBSERVED = (
    *((address, 4) for address in (LOOKUP_SLOT, SPRITE_LOOKUP, POOL, COUNT, WIDTH, HEIGHT, DEPTH,
                                   GAME_WIDTH, GAME_HEIGHT, TABLE_SLOT, PICTURE_SLOT, COLOR_SLOT, CURSOR,
                                   *CALLER_WORDS)),
    (ERROR, 256), (PALETTE - 764, 1532), (TABLE, 16), (ALT_TABLE, 16), (VERSION, 8),
    (ECHO, 1), (LOG_FILE, 1), (HANDLES, 16), (STARTUP_WORDS - 36, 76),
)
INITIAL_BYTES = ((PALETTE - 764, 1532), (ERROR, 256), (STARTUP_WORDS - 36, 76), (HANDLES, 16))


@dataclass(frozen=True)
class Scenario:
    fail: int = 0
    shift_table: bool = False
    refresh_sprites: bool = False
    swap_on_height: bool = False
    bad_dimensions: bool = False
    bad_position: bool = False
    flag: int = 0
    pool_result: int = 7
    rebuild_result: int = 1
    refresh_colors: bool = False
    bad_handles: bool = False


class StartupOracle:
    def __init__(self, root):
        self.target, raw = load_target(root)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        assert digest(pe.get_data(ENTRY - BASE, 655)) == (
            "6c13b716b211dc0cbbccf308ac2028daf82012e7edd6b47223654eab7cb04b52")
        assert digest(pe.get_data(CALLER - BASE, 58)) == (
            "ca67f09b7bb19c2a7e24331ea64f2e29e8d81019fc94ef8e71f3831d27a3348a")
        assert pe.get_data(STARTUP_TEXT - BASE, len(BANNER)) == BANNER
        assert pe.get_data(STARTUP_TEXT + 36 - BASE, len(ERROR_MESSAGE)) == ERROR_MESSAGE
        assert pe.get_data(TABLE - BASE, 16) == words(236, 0, 20, 20)
        assert pe.get_data(VERSION - BASE, 8) == struct.pack("<d", 6.53)
        self.image = pe.get_memory_mapped_image()
        self.size = pe.OPTIONAL_HEADER.SizeOfImage

    def observe(self, code, case):
        e = Uc(UC_ARCH_X86, UC_MODE_32)
        e.mem_map(BASE, self.size)
        e.mem_write(BASE, self.image)
        e.mem_map(STACK & ~4095, 4096)
        e.mem_map(ALT_TABLE, 0x1000)
        e.mem_write(STACK, words(STOP))
        e.reg_write(UC_X86_REG_ESP, STACK)
        e.reg_write(UC_X86_REG_EFLAGS, 0x202 | (case.flag << 10))
        for reg, value in zip(PRESERVED, VALUES):
            e.reg_write(reg, value)
        for address, length in INITIAL_BYTES:
            e.mem_write(address, b"\xA7" * length)
        for address in CALLER_WORDS:
            e.mem_write(address, words(0xA1B2C3D4))
        e.mem_write(TABLE, words(236, 4, 20, 20))
        e.mem_write(ALT_TABLE, words(-236, 0x7FFFFFFF, -3, -6))
        e.mem_write(PICTURE_SLOT, words(PICTURE))
        e.mem_write(COLOR_SLOT, words(COLOR))
        if code is not None:
            e.mem_map(CANDIDATE, 4096)
            e.mem_write(CANDIDATE, code)
            e.mem_write(CALL_SITE + 1, words(CANDIDATE - (CALL_SITE + 5)))
        events, counts, faults = [], {}, []
        lookup_writes = height_reads = 0
        terminated = False
        lookup_digest = sha256()
        names = {address: name for name, address in CALLS.items()} | {INIT_STATE: "_Game_InitState"}

        def service(uc, address, size, payload):
            nonlocal terminated
            name = names[address]
            argc = ARG_COUNTS.get(name, 0)
            sp = uc.reg_read(UC_X86_REG_ESP)
            arguments = struct.unpack("<" + "I" * argc, uc.mem_read(sp + 4, argc * 4))
            ordinal = counts.get(name, 0) + 1
            counts[name] = ordinal
            result = 0
            data = None
            if name == "_Mem_CreatePool":
                data = (lookup_writes, lookup_digest.hexdigest(),
                        digest(bytes(uc.mem_read(LOOKUP_BACKING, 131072))))
                result = case.pool_result
            elif name == "_Gfx_Rebuild":
                data = tuple(read_word(uc, value) for value in (WIDTH, HEIGHT, DEPTH, COUNT))
                result = 0 if ordinal == case.fail else case.rebuild_result
            elif name == "_sprintf":
                assert arguments == (ERROR, STARTUP_TEXT + 36)
                uc.mem_write(ERROR, ERROR_MESSAGE)
                result = len(ERROR_MESSAGE) - 1
            elif name == "_exit":
                terminated = True
            elif name == "_Gfx_SetPaletteNative":
                if arguments == (PALETTE,):
                    data = digest(bytes(uc.mem_read(PALETTE - 764, 1532)))
            elif name == "_Gfx_HandleOpDispatch":
                assert STACK - 160 < arguments[0] < STACK and arguments[1] == 0
                fields = struct.unpack("<8I", uc.mem_read(arguments[0], 32))
                arguments = (arguments[1],)
                data = tuple(fields[i] for i in (1, 2, 4, 5, 6, 7))
                result = 0xABC000 + ordinal
                if case.bad_handles and ordinal in (2, 5):
                    result = 0 if ordinal == 2 else 0xFFFFFFFF
                if case.refresh_sprites and ordinal <= 4:
                    uc.mem_write(TABLE_SLOT, words(ALT_TABLE if ordinal % 2 else TABLE))
                    uc.mem_write(PICTURE_SLOT, words(PICTURE + 0x100 * ordinal))
            elif name == "_Game_InitFonts" and case.bad_dimensions:
                uc.mem_write(TABLE_SLOT, words(INVALID_TABLE))
            elif name == "_Audio_SetCDAudioEnabled" and case.refresh_colors:
                uc.mem_write(COLOR_SLOT, words(COLOR + 0x100))
            events.append(("call", name, arguments, data, result))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0x92345678)
            uc.reg_write(UC_X86_REG_EDX, 0xABCDEF01)
            if terminated:
                uc.emu_stop()

        def initializer_return(uc, address, size, data):
            events.append(("init-result", uc.reg_read(UC_X86_REG_EAX)))

        def mem_read(uc, kind, address, count, value, data):
            nonlocal height_reads
            if address == LOOKUP_SLOT and lookup_writes < 65536:
                lookup_digest.update(bytes(uc.mem_read(address, 4)))
                return
            if address == TABLE + 12:
                height_reads += 1
                if height_reads == 2 and (case.swap_on_height or case.bad_position):
                    uc.mem_write(TABLE_SLOT, words(INVALID_TABLE if case.bad_position else ALT_TABLE))
            events.append(("read", address, count, int.from_bytes(uc.mem_read(address, count), "little")))

        def mem_write(uc, kind, address, count, value, data):
            events.append(("write", address, count, value))

        def table_write(uc, kind, address, count, value, data):
            nonlocal lookup_writes
            lookup_digest.update(struct.pack("<III", address, count, value))
            lookup_writes += 1
            if lookup_writes == 103 and case.shift_table:
                uc.mem_write(LOOKUP_SLOT, words(LOOKUP + 0x180))

        def fault(_, kind, address, count, value, data):
            faults.append((kind, address, count))
            return False

        e.hook_add(UC_HOOK_CODE, initializer_return, begin=CALL_SITE + 5, end=CALL_SITE + 5)
        for address in names:
            e.mem_write(address, b"\xc3")
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        for address, count in OBSERVED:
            e.hook_add(UC_HOOK_MEM_READ, mem_read, begin=address, end=address + count - 1)
            e.hook_add(UC_HOOK_MEM_WRITE, mem_write, begin=address, end=address + count - 1)
        e.hook_add(UC_HOOK_MEM_WRITE, table_write, begin=LOOKUP_BACKING, end=LOOKUP_BACKING + 131071)
        e.hook_add(UC_HOOK_MEM_INVALID, fault)
        try:
            e.emu_start(CALLER, STOP, count=4000000)
        except UcError:
            if not faults:
                raise
        returned = None
        if not faults and not terminated:
            assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK + 4
            assert e.mem_read(STACK, 4) == words(STOP)
            returned = (e.reg_read(UC_X86_REG_EAX), *(e.reg_read(reg) for reg in PRESERVED),
                        (e.reg_read(UC_X86_REG_EFLAGS) >> 10) & 1)
        if code is None:
            assert lookup_writes == 65536
            if case.fail:
                assert terminated and events[-1][:3] == ("call", "_exit", (0,))
            elif case.bad_dimensions:
                assert len(faults) == 1 and faults[0][1:] == (INVALID_TABLE + 8, 4)
            elif case.bad_position:
                assert len(faults) == 1 and faults[0][1:] == (INVALID_TABLE + 4, 4)
            else:
                assert not faults and not terminated and returned == (1, *VALUES, case.flag)
                assert ("init-result", 1) in events
        values = [bytes(e.mem_read(address, count)).hex() for address, count in OBSERVED]
        return dict(final=dict(returned=returned, terminated=terminated, faults=faults, state=values,
                               calls=[event for event in events if event[0] in ("call", "init-result")]),
                    accesses=events)

    def compare(self, bodies):
        cases = tuple(Scenario(**parameters, flag=flag) for flag in (0, 1) for parameters in (
            {}, {"fail": 1}, {"fail": 2}, {"shift_table": True}, {"refresh_sprites": True},
            {"swap_on_height": True}, {"bad_dimensions": True}, {"bad_position": True},
            {"pool_result": 0xFFFFFFFF, "rebuild_result": 0xFFFFFFFF},
            {"refresh_colors": True}, {"bad_handles": True},
        ))
        return [row(str(case), self.observe(None, case),
                    {role: self.observe(body, case) for role, body in bodies.items()}) for case in cases]
