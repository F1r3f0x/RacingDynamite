"""Replay the rebuild and observe original records, descriptors and x86 direction."""

from dataclasses import dataclass
import struct

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE,
                     UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE)
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP)

from table_init.contract import (BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES,
                                 digest, read_word, row, words)
from windows_tracking import load_target

ENTRY, CALLER, SLOT = 0x45BD70, 0x456BE0, 0x50EB70
PRIMARY, TYPE1, TYPE2 = 0x50E778, 0x50E688, 0x50E7A8
DRAW_SLOT, PALETTE_SLOT = 0x512C50, 0x512448
WINDOW, MODE, WIDTH, HEIGHT, DEPTH, COUNT = (0x4C539C, 0x493728, 0x4BA6E0, 0x4BA6E4, 0x4BA6E8, 0x4BA6EC)
ENTRIES = 0x512850
ARENA = 0x780000
DRAW, PALETTE, SURFACE = (ARENA + offset for offset in (0x100, 0x140, 0x200))
NEW = SURFACE + 0x100
HANDLE, FAILURE, LOST = 0x1ABC0000, 0x80004005, 0x887601C2
BANKS = ((PRIMARY, 48), (TYPE1, 5 * 48), (TYPE2, 20 * 48), (ENTRIES, 1024))
GLOBALS = (MODE, WIDTH, HEIGHT, DEPTH, COUNT, WINDOW, DRAW_SLOT, PALETTE_SLOT)
CALLS = {"_Gfx_InitSurfaceRecords": 0x456A40, "_Gfx_SurfaceRestoreNative": 0x45C730}
DATA = {
    "_g_nativeWindow": WINDOW, "_g_nativeFullscreen": MODE, "_g_nativeSurfaceWidth": WIDTH,
    "_g_nativeSurfaceHeight": HEIGHT, "_g_nativeSurfaceBitDepth": DEPTH, "_g_nativeBackbufferCount": COUNT,
    "_g_nativeSurfaceState": 0x4BAC8C, "_g_nativeDirectDraw": DRAW_SLOT, "_g_nativePalette": PALETTE_SLOT,
    "_g_nativeRebuildPaletteEntries": ENTRIES, "_g_nativePrimarySurface": PRIMARY,
    "_g_nativeType1Surfaces": TYPE1, "_g_nativeType2Surfaces": TYPE2,
}
WIN32 = {"MessageBoxA": 4, "ShowWindow": 2}
VTABLES = {
    DRAW: {0x14: ("CreatePalette", 5), 0x18: ("CreateSurface", 4), 0x54: ("SetDisplayMode", 4)},
    PALETTE: {8: ("Release", 1)},
    SURFACE: {8: ("Release", 1), 0x30: ("GetAttachedSurface", 3), 0x60: ("IsLost", 1),
              0x6C: ("Restore", 1), 0x7C: ("SetPalette", 2)},
}


@dataclass(frozen=True)
class Rebuild:
    mode: int
    count: int
    fail: str = ""
    occurrence: int = 0
    trigger: str = ""
    changes: tuple = ()
    reply: int = FAILURE


class RebuildOracle:
    def __init__(self, root):
        self.target, raw = load_target(root)
        image = pefile.PE(data=raw)
        assert image.OPTIONAL_HEADER.ImageBase == BASE
        for start, length, expected in (
            (ENTRY, 745, "9f9272e9f5f76e0318c38fc925e2bc4d03b304c169f0daf740b995b6ec055745"),
            (CALLER, 6, "38113c56bd5b8bad3c416585d5886f408e4c6e8aa5712adc29541c69099eaac4"),
            (CALLS["_Gfx_InitSurfaceRecords"], 172,
             "053404ce23bc0313a565a6807a6bff041db95d72b1231fda8e5fdbe5467f2d65"),
            (CALLS["_Gfx_SurfaceRestoreNative"], 179,
             "b5fbe03e6aab008cadf961db34a86c9d25525993c52b3a60dbe72a09591d6f71"),
        ):
            assert digest(image.get_data(start - BASE, length)) == expected
        self.imports = {entry.name.decode(): entry.address for lib in image.DIRECTORY_ENTRY_IMPORT
                        for entry in lib.imports if entry.name and entry.name.decode() in WIN32}
        assert self.imports.keys() == WIN32.keys()
        self.data = DATA | {f"__imp__{name}@{argc * 4}": self.imports[name] for name, argc in WIN32.items()}
        self.image = image.get_memory_mapped_image()
        self.size = image.OPTIONAL_HEADER.SizeOfImage

    def observe(self, code, flag, request):
        e = Uc(UC_ARCH_X86, UC_MODE_32)
        e.mem_map(BASE, self.size)
        e.mem_write(BASE, self.image)
        stack_bottom = STACK & ~4095
        e.mem_map(stack_bottom, 4096)
        # Seed the uninitialised descriptor bytes. The original can clear
        # downwards into its saved registers when called with DF set.
        e.mem_write(stack_bottom, bytes((i * 17 + (i // 4) * 3 + 0xA5) & 0xFF for i in range(4096)))
        e.mem_map(ARENA, 8192)
        for reg, value in zip(PRESERVED, VALUES):
            e.reg_write(reg, value)
        e.mem_write(STACK, words(STOP))
        e.reg_write(UC_X86_REG_ESP, STACK)
        e.reg_write(UC_X86_REG_EFLAGS, 0x202 | (flag << 10))
        if code is not None:
            e.mem_map(CANDIDATE, 4096)
            e.mem_write(CANDIDATE, code)
        e.mem_write(SLOT, words(ENTRY if code is None else CANDIDATE))
        for address, value in ((MODE, request.mode), (COUNT, request.count), (WIDTH, 640), (HEIGHT, 480),
                               (DEPTH, 8), (WINDOW, HANDLE), (DRAW_SLOT, DRAW), (PALETTE_SLOT, PALETTE)):
            e.mem_write(address, words(value))
        for index in range(256):
            e.mem_write(ENTRIES + 4 * index, bytes((1, 2, 3, index)))
        for addr, obj in ((PRIMARY, SURFACE), (TYPE1 + 48, SURFACE + 16),
                          (TYPE2, SURFACE + 32), (TYPE2 + 48 * 19, SURFACE + 48)):
            e.mem_write(addr, words(1))
            e.mem_write(addr + 44, words(obj))
        events, calls, faults, counts = [], [], [], {}
        addresses = {ARENA + 0x1000 + i * 16: item for i, item in enumerate(
            sorted(set(WIN32.items()) | set(item for layout in VTABLES.values() for item in layout.values())))}
        by_name = {name: address for address, (name, _) in addresses.items()}
        chain_no = 0

        def service(uc, address, size, payload):
            nonlocal chain_no
            name, count = addresses[address]
            esp = uc.reg_read(UC_X86_REG_ESP)
            args = struct.unpack("<" + "I" * count, uc.mem_read(esp + 4, count * 4))
            ordinal = counts.get(name, 0)
            counts[name] = ordinal + 1
            result = 0
            visible = args
            if name == "CreateSurface":
                assert esp + 4 * (count + 1) <= args[1] <= STACK - 108
                raw = bytes(uc.mem_read(args[1], 108))
                assert raw[:4] == words(108)
                visible = (args[0], raw.hex(), args[2], args[3])
                uc.mem_write(args[2], words(NEW))
            elif name == "GetAttachedSurface":
                visible = (args[0], read_word(uc, args[1]), read_word(uc, args[2]))
                chain_no += 1
                uc.mem_write(args[2], words(NEW + chain_no * 16))
            elif name == "CreatePalette":
                visible = (args[0], args[1], digest(uc.mem_read(args[2], 1024)), *args[3:])
                uc.mem_write(args[3], words(PALETTE))
            if name == request.fail and ordinal == request.occurrence:
                result = request.reply
            if name == request.trigger and ordinal == request.occurrence:
                for pointer, value in request.changes:
                    uc.mem_write(pointer, words(value))
            call = (name, visible, result)
            calls.append(call)
            events.append(("api", *call))
            uc.reg_write(UC_X86_REG_EAX, result)
            uc.reg_write(UC_X86_REG_ECX, 0x10203040)
            uc.reg_write(UC_X86_REG_EDX, 0x50607080)

        def access(uc, kind, address, count, value, mode):
            events.append((mode, address, count, value if mode == "write" else
                           int.from_bytes(uc.mem_read(address, count), "little")))

        def fault(_, kind, address, count, value, data):
            faults.append((kind, address, count))
            return False

        for i, (obj, methods) in enumerate(VTABLES.items()):
            table = ARENA + 0x600 + i * 0x100
            for slot, (name, _) in methods.items():
                e.mem_write(table + slot, words(by_name[name]))
            for index in range(26 if obj == SURFACE else 2):
                e.mem_write(obj + index * 16, words(table))
        for name, address in self.imports.items():
            e.mem_write(address, words(by_name[name]))
        for address, (_, argc) in addresses.items():
            e.mem_write(address, b"\xC2" + struct.pack("<H", argc * 4))
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        for address, length in (*BANKS, *((address, 4) for address in GLOBALS)):
            for event, label in ((UC_HOOK_MEM_READ, "read"), (UC_HOOK_MEM_WRITE, "write")):
                e.hook_add(event, access, label, begin=address, end=address + length - 1)
        e.hook_add(UC_HOOK_MEM_INVALID, fault)
        try:
            e.emu_start(CALLER, STOP, count=100000)
        except UcError:
            if not faults:
                raise
        returned = None
        if not faults:
            assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK + 4
            assert e.mem_read(STACK, 4) == words(STOP)
            returned = (e.reg_read(UC_X86_REG_EAX), *(e.reg_read(reg) for reg in PRESERVED),
                        (e.reg_read(UC_X86_REG_EFLAGS) >> 10) & 1)
            if code is None:
                early_exit = any(name == "SetDisplayMode" and status != 0 for name, _, status in calls)
                expected_registers = (0, 0, 0, 0) if flag and not early_exit else VALUES
                assert returned[1:-1] == expected_registers and returned[-1] == flag
        state = [bytes(e.mem_read(address, length)).hex() for address, length in BANKS]
        state += [read_word(e, address) for address in GLOBALS]
        return dict(final=dict(returned=returned, faults=faults, state=state, calls=calls), accesses=events)

    def compare(self, bodies):
        cases = [Rebuild(mode, n) for mode in (0, 1, -1) for n in (-1, 0, 1, 4, 5)]
        cases += [Rebuild(1, 2, fail=call) for call in
                  ("SetDisplayMode", "CreateSurface", "GetAttachedSurface", "CreatePalette", "SetPalette")]
        cases += [
            Rebuild(1, 4, fail="GetAttachedSurface", occurrence=2),
            Rebuild(0, 1, trigger="Release", changes=((MODE, 1),)),
            Rebuild(1, 1, trigger="SetDisplayMode", changes=((MODE, 0),)),
            Rebuild(1, 1, trigger="GetAttachedSurface", changes=((COUNT, 7), (WIDTH, 800), (HEIGHT, 600))),
            Rebuild(1, 1, trigger="CreateSurface", changes=((PALETTE_SLOT, PALETTE + 16),)),
            Rebuild(1, 1, trigger="SetDisplayMode", changes=((DRAW_SLOT, 0x80000000),)),
            Rebuild(1, 1, fail="IsLost", reply=LOST, trigger="IsLost", changes=((PRIMARY + 44, NEW + 32),)),
        ]
        return [row(f"{case}, DF={flag}", self.observe(None, flag, case),
                    {role: self.observe(body, flag, case) for role, body in bodies.items()})
                for flag in (0, 1) for case in cases]
