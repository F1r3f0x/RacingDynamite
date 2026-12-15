"""Compare graphics opening with the original wrapper and Win32/COM boundary."""

from dataclasses import dataclass
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX, UC_X86_REG_EFLAGS, UC_X86_REG_ESP

from table_init.contract import (BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES,
                                 digest, execute, read_word, row, words)
from windows_tracking import load_target

ENTRY, WRAPPER, OPEN_SLOT, SPRITE_SLOT, SPRITE = 0x45B740, 0x456BC0, 0x50EB6C, 0x50EBA0, 0x456F20
ARENA = 0x780000
DRAW, CLIPPER, PALETTE, SURFACE = (ARENA + offset for offset in (0x100, 0x120, 0x140, 0x200))
DRAW_SLOT, CLIPPER_SLOT, PALETTE_SLOT = 0x512C50, 0x4BAC8C, 0x512448
PRIMARY, TYPE1, TYPE2 = 0x50E778, 0x50E688, 0x50E7A8
WINDOW, WINDOW_COPY, MODE, WIDTH, HEIGHT, DEPTH, COUNT = (
    0x4C539C, 0x493738, 0x493728, 0x4BA6E0, 0x4BA6E4, 0x4BA6E8, 0x4BA6EC)
ENTRY_BANK = 0x512048
HANDLE = 0x1ABC0000
FAILURE, LOST = 0x80004005, 0x887601C2
CALLS = {"_Gfx_InitSurfaceRecords": 0x456A40, "_Gfx_SurfaceRestoreNative": 0x45C730,
         "_DirectDrawCreate@12": 0x47879C}
BANKS = ((PRIMARY, 48), (TYPE1, 5 * 48), (TYPE2, 20 * 48), (ENTRY_BANK, 1024))
WORDS = (MODE, WIDTH, HEIGHT, DEPTH, COUNT, 0x4C5398, WINDOW, WINDOW_COPY, 0x4BAC90,
         DRAW_SLOT, CLIPPER_SLOT, PALETTE_SLOT)
DATA = {
    "_g_nativeWindowInstance": 0x4C5398, "_g_nativeWindow": WINDOW, "_g_nativeSurfaceWindow": WINDOW_COPY,
    "_g_nativeWindowClassName": 0x493740, "_g_nativeWindowTitle": 0x493778, "_g_nativeFullscreen": MODE,
    "_g_nativeSurfaceWidth": WIDTH, "_g_nativeSurfaceHeight": HEIGHT, "_g_nativeSurfaceBitDepth": DEPTH,
    "_g_nativeBackbufferCount": COUNT, "_g_nativeSurfaceState": CLIPPER_SLOT, "_g_nativeDirectDraw": DRAW_SLOT,
    "_g_nativePalette": PALETTE_SLOT, "_g_nativePaletteEntries": ENTRY_BANK, "_g_nativePrimarySurface": PRIMARY,
    "_g_nativeType1Surfaces": TYPE1,
}
WIN32 = {
    "GetSystemMetrics": 1, "CreateWindowExA": 12, "UpdateWindow": 1, "SetFocus": 1, "DirectDrawCreate": 3,
    "GetDC": 1, "GetDeviceCaps": 2, "ReleaseDC": 2, "GetWindowLongA": 2, "SetWindowLongA": 3,
    "SetRect": 5, "GetMenu": 1, "AdjustWindowRectEx": 4, "SetWindowPos": 7, "SystemParametersInfoA": 4,
    "GetWindowRect": 2, "MessageBoxA": 4, "ShowWindow": 2,
}
# Slot byte offsets and stdcall argument counts in each SDK interface.
LAYOUTS = {
    DRAW: {0x10: ("CreateClipper", 4), 0x14: ("CreatePalette", 5), 0x18: ("CreateSurface", 4),
           0x50: ("SetCooperativeLevel", 3), 0x54: ("SetDisplayMode", 4)},
    CLIPPER: {0x20: ("SetHWnd", 3)},
    PALETTE: {8: ("Release", 1)},
    SURFACE: {0x30: ("GetAttachedSurface", 3), 0x60: ("IsLost", 1), 0x6C: ("Restore", 1),
              0x70: ("SetClipper", 2), 0x7C: ("SetPalette", 2)},
}
STATUS_CALLS = set(LAYOUTS[DRAW].values()) | set(LAYOUTS[CLIPPER].values()) | set(LAYOUTS[PALETTE].values())
STATUS_CALLS |= set(LAYOUTS[SURFACE].values())


@dataclass(frozen=True)
class Opening:
    mode: int
    count: int
    fail: str = ""
    occurrence: int = 0
    changes: tuple = ()
    trigger: str = ""
    reply: int = FAILURE
    publish_failed_output: bool = True


class OpenOracle:
    def __init__(self, root):
        self.target, original = load_target(root)
        pe = pefile.PE(data=original)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        for start, size, expected in (
            (ENTRY, 1575, "4626e6dbe7c24d021c37141e72e616e63bc43ebdd89cec16ea45012cf98acdc9"),
            (WRAPPER, 19, "52be6802ced83d2ed0f4d075befb6cb8a27c422283385d5948efbf9807fee826"),
            (SPRITE, 6, "2db31f4e09597946e56e859813bfdad7046d457c32332c3a882654d1e3ffdf67"),
            (CALLS["_DirectDrawCreate@12"], 6, "866b2a9690d32bd2f48ce90b11e2517ab4cb29844f6e04d4cafdea045aa74f6b"),
            (CALLS["_Gfx_InitSurfaceRecords"], 172,
             "053404ce23bc0313a565a6807a6bff041db95d72b1231fda8e5fdbe5467f2d65"),
            (CALLS["_Gfx_SurfaceRestoreNative"], 179,
             "b5fbe03e6aab008cadf961db34a86c9d25525993c52b3a60dbe72a09591d6f71"),
        ):
            assert digest(pe.get_data(start - BASE, size)) == expected
        self.imports = {entry.name.decode(): entry.address for lib in pe.DIRECTORY_ENTRY_IMPORT
                        for entry in lib.imports if entry.name and entry.name.decode() in WIN32}
        assert self.imports.keys() == WIN32.keys()
        self.data = dict(DATA)
        self.data.update({f"__imp__{name}@{argc * 4}": self.imports[name] for name, argc in WIN32.items()
                          if name != "DirectDrawCreate"})
        assert pe.get_data(0x4BA6E0 - BASE, 16) == words(640, 480, 8, 1)
        assert pe.get_data(DATA["_g_nativeWindowClassName"] - BASE, 9) == b"Ignition\0"
        assert pe.get_data(DATA["_g_nativeWindowTitle"] - BASE, 9) == b"Ignition\0"
        self.image = pe.get_memory_mapped_image()
        self.size = pe.OPTIONAL_HEADER.SizeOfImage

    def observe(self, code, opening):
        e = Uc(UC_ARCH_X86, UC_MODE_32)
        e.mem_map(BASE, self.size)
        e.mem_write(BASE, self.image)
        e.mem_map(STACK & ~4095, 4096)
        e.mem_map(ARENA, 8192)
        e.mem_write(STACK, words(STOP))
        e.reg_write(UC_X86_REG_ESP, STACK)
        e.reg_write(UC_X86_REG_EFLAGS, 0x202)
        for reg, value in zip(PRESERVED, VALUES):
            e.reg_write(reg, value)
        if code is not None:
            e.mem_map(CANDIDATE, 4096)
            e.mem_write(CANDIDATE, code)
        e.mem_write(OPEN_SLOT, words(ENTRY if code is None else CANDIDATE))
        e.mem_write(SPRITE_SLOT, words(SPRITE))
        for address, value in ((MODE, opening.mode), (COUNT, opening.count), (WIDTH, 640),
                               (HEIGHT, 480), (DEPTH, 8), (0x4C5398, HANDLE + 4),
                               (PALETTE_SLOT, PALETTE)):
            e.mem_write(address, words(value))
        for address, size in BANKS[:3]:
            e.mem_write(address, b"\xA5" * size)
        for index in range(256):
            e.mem_write(ENTRY_BANK + 4 * index, bytes((1, 2, 3, index)))
        events, calls, counts = [], [], {}
        surface_count = 0
        window_style = 0x80080000
        calls_by_address = {ARENA + 0x1000 + i * 16: spec
                            for i, spec in enumerate((*WIN32.items(), *sorted(STATUS_CALLS)))}

        def service(uc, address, size, payload):
            nonlocal surface_count, window_style
            name, count = calls_by_address[address]
            sp = uc.reg_read(UC_X86_REG_ESP)
            args = struct.unpack("<" + "I" * count, uc.mem_read(sp + 4, count * 4))
            ordinal = counts.get(name, 0)
            counts[name] = ordinal + 1
            reply = 0 if (name, count) in STATUS_CALLS or name in ("GetMenu", "DirectDrawCreate") else 1
            values = args
            scripted_reply = name == opening.fail and ordinal == opening.occurrence

            def local(pointer, length):
                assert pointer % 4 == 0 and sp + 4 * (count + 1) <= pointer <= STACK - length
                return bytes(uc.mem_read(pointer, length))

            def publish(address, data):
                if not scripted_reply or opening.publish_failed_output:
                    uc.mem_write(address, data)
            if name == "GetSystemMetrics":
                reply = 1080 if args[0] == 1 else 1920
            elif name == "CreateWindowExA":
                reply = HANDLE
                window_style = args[3]
            elif name == "DirectDrawCreate":
                publish(args[1], words(DRAW))
            elif name == "GetDC":
                reply = HANDLE + 16
            elif name == "GetDeviceCaps":
                reply = 16 if args[1] == 12 else 2
            elif name == "GetWindowLongA":
                reply = window_style if args[1] == 0xFFFFFFF0 else 0x40000
            elif name == "SetWindowLongA":
                window_style = args[2]
            elif name == "SetRect":
                values = args[1:]
                local(args[0], 16)
                publish(args[0], words(*values))
            elif name == "AdjustWindowRectEx":
                values = (local(args[0], 16).hex(), *args[1:])
                publish(args[0], words(-8, -31, 648, 488))
            elif name == "SystemParametersInfoA":
                local(args[2], 16)
                values = (args[0], args[1], "work-area", args[3])
                publish(args[2], words(10, 20, 1290, 1044))
            elif name == "GetWindowRect":
                local(args[1], 16)
                values = (args[0], "window-rect")
                publish(args[1], words(0, 0, 656, 519))
            elif name == "CreateSurface":
                descriptor = local(args[1], 108)
                values = (args[0], descriptor.hex(), args[2], args[3])
                publish(args[2], words(SURFACE + 16 * surface_count))
                surface_count += 1
            elif name == "GetAttachedSurface":
                caps, = struct.unpack("<I", local(args[1], 4))
                values = (args[0], caps, struct.unpack("<I", local(args[2], 4))[0])
                publish(args[2], words(SURFACE + 16 * surface_count))
                surface_count += 1
            elif name == "CreateClipper":
                publish(args[2], words(CLIPPER))
            elif name == "CreatePalette":
                values = (args[0], args[1], digest(uc.mem_read(args[2], 1024)), *args[3:])
                publish(args[3], words(PALETTE))
            if scripted_reply:
                reply = opening.reply
            if name == opening.trigger and ordinal == opening.occurrence:
                for destination, value in opening.changes:
                    uc.mem_write(destination, words(value))
            call = (name, values, reply)
            calls.append(call)
            events.append(("api", *call))
            uc.reg_write(UC_X86_REG_EAX, reply)
            uc.reg_write(UC_X86_REG_ECX, 0x10203040)
            uc.reg_write(UC_X86_REG_EDX, 0x50607080)

        def access(uc, kind, address, size, value, op):
            if op == "read":
                value = int.from_bytes(uc.mem_read(address, size), "little")
            events.append((op, address, size, value))

        addr_by_name = {name: addr for addr, (name, count) in calls_by_address.items()}
        for name, address in self.imports.items():
            e.mem_write(address, words(addr_by_name[name]))
        for i, (obj, methods) in enumerate(LAYOUTS.items()):
            table = ARENA + 0x600 + i * 0x100
            for offset, (name, _) in methods.items():
                e.mem_write(table + offset, words(addr_by_name[name]))
            count = 26 if obj == SURFACE else 2
            for index in range(count):
                e.mem_write(obj + index * 16, words(table))
        for address, (_, argc) in calls_by_address.items():
            e.mem_write(address, b"\xC2" + struct.pack("<H", argc * 4))
            e.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
        for address, size in (*BANKS, *((address, 4) for address in WORDS)):
            for hook, op in ((UC_HOOK_MEM_READ, "read"), (UC_HOOK_MEM_WRITE, "write")):
                e.hook_add(hook, access, op, begin=address, end=address + size - 1)
        faults = execute(e, WRAPPER)
        result = None if faults else e.reg_read(UC_X86_REG_EAX)
        state = [e.mem_read(address, size).hex() for address, size in BANKS]
        state += [read_word(e, address) for address in WORDS]
        if code is None and opening.fail == "SetClipper":
            assert result == 1 and calls[-1][0] == "SetClipper"
        return dict(final=dict(result=result, state=state, faults=faults, calls=calls),
                    accesses=events)

    def compare(self, bodies):
        tests = [Opening(mode, count) for mode in (0, 1, -1) for count in (-1, 0, 1, 4, 5)]
        tests += [Opening(mode, 2, name, reply=0 if name == "CreateWindowExA" else FAILURE)
                  for mode, exits in (
                      (0, ("CreateWindowExA", "DirectDrawCreate", "SetCooperativeLevel", "CreateSurface",
                           "CreateClipper", "SetHWnd", "SetClipper")),
                      (1, ("CreateWindowExA", "DirectDrawCreate", "SetCooperativeLevel", "SetDisplayMode",
                           "CreateSurface", "GetAttachedSurface", "CreatePalette", "SetPalette")),
                  ) for name in exits]
        tests += [
            Opening(0, 4, fail="CreateSurface", occurrence=3),
            Opening(1, 4, fail="GetAttachedSurface", occurrence=2, reply=1),
            Opening(0, 1, trigger="SetFocus", changes=((MODE, 1),)),
            Opening(1, 1, trigger="SetDisplayMode", changes=((MODE, 0),)),
            Opening(1, 1, trigger="CreateSurface", changes=((COUNT, 2), (WIDTH, 800), (HEIGHT, 600))),
            Opening(0, 1, trigger="SetCooperativeLevel", changes=((DRAW_SLOT, 0x80000000),)),
            Opening(1, 0, fail="IsLost", reply=LOST),
            Opening(1, 0, fail="Restore"),
            Opening(1, 0, fail="IsLost", reply=LOST, trigger="IsLost",
                    changes=((PRIMARY + 44, SURFACE + 32),)),
            Opening(0, 1, trigger="SetHWnd", changes=((CLIPPER_SLOT, CLIPPER + 16),
                                                       (PRIMARY + 44, SURFACE + 48))),
            Opening(1, 2, trigger="Release", changes=((MODE, 0),)),
            Opening(0, 1, trigger="CreateClipper", changes=((WINDOW, HANDLE + 12),)),
            Opening(0, 1, fail="DirectDrawCreate", publish_failed_output=False),
            Opening(0, 2, fail="CreateSurface", occurrence=1, publish_failed_output=False),
            Opening(1, 2, fail="GetAttachedSurface", occurrence=1, publish_failed_output=False),
            Opening(0, 1, fail="CreateClipper", publish_failed_output=False),
            Opening(1, 1, fail="CreatePalette", publish_failed_output=False),
            Opening(0, 1, fail="UpdateWindow", reply=0),
            Opening(0, 1, fail="AdjustWindowRectEx", reply=0),
            Opening(1, 1, fail="ShowWindow", reply=0),
        ]
        return [row(str(test), self.observe(None, test),
                    {role: self.observe(body, test) for role, body in bodies.items()}) for test in tests]
