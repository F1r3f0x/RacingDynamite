"""Compare the original surface transfer, its lock transitions and both x86 directions."""

from dataclasses import dataclass
import json
import struct

import pefile
from unicorn import (Uc, UcError, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE,
                     UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE)
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP

from build_directplay_imports import archive_records
from matching_build import toolchain
from matching_core import Coff
from port_leaf_contract import bind_body
from table_init.contract import (BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES,
                                 digest, read_word, row, words)
from windows_tracking import load_target

ENTRY, WRAPPER, SLOT = 0x45C1D0, 0x456B70, 0x50EB80
TARGETS = {"_Gfx_SurfaceLockNative": 0x45C530, "_Gfx_SurfaceUnlockNative": 0x45C680,
           "_memmove": 0x471DF0}
ARENA, END, RECORD, SOURCE, DESTINATION = 0x700000, 0x708000, 0x700030, 0x702000, 0x705000
OBJECT, TABLE = ARENA + 0x300, ARENA + 0x400
METHODS = {
    ARENA + 0x100: ("lost", 0x60, 1), ARENA + 0x110: ("lock", 0x64, 5),
    ARENA + 0x120: ("restore", 0x6C, 1), ARENA + 0x130: ("unlock", 0x80, 2),
}
PATTERN = bytes(((i // 61) ^ (i * 29)) & 0xFF for i in range(END - ARENA))
DESTINATIONS = {"overlap": SOURCE + 4, "partial": END - 8, "alias-pitch": RECORD + 24,
                "alias-mode": RECORD + 12}
FAILURE = 0x80004005
LOST = 0x887601C2


def locked_memmove(root):
    relative = "lib/LIBC.LIB"
    archive = (toolchain(root) / relative).read_bytes()
    lock = json.loads((root / "decomp/toolchain.lock.json").read_bytes())
    assert digest(archive) == lock["files"][relative]
    member, = (data for offset, _, data in archive_records(archive) if offset == 714614)
    assert digest(member) == "465bdbae9c7f23bd880801bc981e27e04475d1b9953757e351cbcff7c9c787d0"
    return Coff(member)


def bound_memmove(member, address):
    text, empty = member.sections
    assert not empty["size"] and text["size"] == 334
    symbols = {s["name"]: s["value"] for s in member.symbols.values()
               if s["section"] == 1 and s["storage"] == 3}
    targets = {name: address + symbols[name] for _, name, _ in text["relocations"]}
    return bind_body((text["data"], text["relocations"]), address, {}, targets)


@dataclass(frozen=True)
class Transfer:
    width: int
    height: int
    source_x: int
    destination_x: int
    stride: int
    pitch: int
    layout: str = "ordinary"
    mode: int = 3
    reply: str = "success"
    source_y: int = 0
    destination_y: int = 0


class CopyOracle:
    def __init__(self, root):
        self.target, original = load_target(root)
        pe = pefile.PE(data=original)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        for start, size, sha in (
            (ENTRY, 497, "ab0e1a366b4876c8807819b388b91435c556b4546a92764e400e2eee3ecd3c39"),
            (WRAPPER, 55, "8bfc4e41d08ca864cab508cc3db8631f6f1dacef871033cbdfc54d9c23e8996a"),
            (TARGETS["_Gfx_SurfaceLockNative"], 326,
             "35592a3ed0bfaa7af2ea2a5d0ca5116f8f7f3f225a78705c31cc9ddfa8b3b512"),
            (TARGETS["_Gfx_SurfaceUnlockNative"], 71,
             "0e6fdf8dbb9b1279859342662207e6693a69b37cf823335fd050d2c6aae1c7af"),
        ):
            assert digest(pe.get_data(start - BASE, size)) == sha
        self.memmove = locked_memmove(root)
        address = TARGETS["_memmove"]
        runtime = bound_memmove(self.memmove, address)
        assert pe.get_data(address - BASE, len(runtime)) == runtime
        self.image = pe.get_memory_mapped_image()
        self.size = pe.OPTIONAL_HEADER.SizeOfImage

    def observe(self, code, flag, transfer):
        engine = Uc(UC_ARCH_X86, UC_MODE_32)
        engine.mem_map(BASE, self.size)
        engine.mem_write(BASE, self.image)
        engine.mem_map(STACK & ~4095, 4096)
        engine.mem_map(ARENA, END - ARENA)
        engine.mem_write(ARENA, PATTERN)
        if code is not None:
            engine.mem_map(CANDIDATE, 4096)
            engine.mem_write(CANDIDATE, code)
        engine.mem_write(SLOT, words(ENTRY if code is None else CANDIDATE))
        dest = DESTINATIONS.get(transfer.layout, DESTINATION)
        mode = transfer.mode
        engine.mem_write(RECORD, words(transfer.layout != "inactive", 0, mode != 0, mode, 0,
                                       dest, transfer.pitch, 20, 10, 8, 0, OBJECT))
        engine.mem_write(OBJECT, words(TABLE))
        for address, (_, slot, count) in METHODS.items():
            engine.mem_write(TABLE + slot, words(address))
            engine.mem_write(address, b"\xC2" + struct.pack("<H", count * 4))
        frame = words(STOP, SOURCE, transfer.stride, transfer.source_x, transfer.source_y,
                      transfer.width, transfer.height, RECORD, transfer.destination_x,
                      transfer.destination_y)
        engine.mem_write(STACK, frame)
        engine.reg_write(UC_X86_REG_ESP, STACK)
        engine.reg_write(UC_X86_REG_EFLAGS, 0x202 | (flag << 10))
        for register, value in zip(PRESERVED, VALUES):
            engine.reg_write(register, value)
        events, faults = [], []
        lock_count = unlock_count = 0

        def method(uc, address, size, data):
            nonlocal lock_count, unlock_count
            name, _, count = METHODS[address]
            sp = uc.reg_read(UC_X86_REG_ESP)
            interface, *args = struct.unpack("<" + "I" * count, uc.mem_read(sp + 4, count * 4))
            assert interface == OBJECT
            status = 0
            if name == "lock":
                rect, descriptor, flags, event = args
                # The caller frame may move. Verify the descriptor layout and
                # supply the same pixel and pitch words in both runs.
                assert STACK - 512 <= descriptor <= STACK - 108 and descriptor % 4 == 0
                assert read_word(uc, descriptor) == 108 and rect == event == 0
                lock_count += 1
                events.append((name, flags, dest, transfer.pitch))
                uc.mem_write(descriptor + 36, words(dest))
                uc.mem_write(descriptor + 16, words(transfer.pitch))
                if transfer.reply == "no-write-lock" or (transfer.reply == "no-read-relock" and lock_count == 2):
                    status = FAILURE
            elif name == "unlock":
                assert args == [RECORD + 44]
                unlock_count += 1
                events.append((name, *args))
                if transfer.reply == "no-first-unlock" or (transfer.reply == "no-final-unlock" and unlock_count == 2):
                    status = 1
            else:
                events.append((name, interface))
                if transfer.reply == "lost-device":
                    status = LOST if name == "lost" else FAILURE
            uc.reg_write(UC_X86_REG_EAX, status)

        def access(uc, kind, address, size, value, op):
            if op == "read":
                value = int.from_bytes(uc.mem_read(address, min(size, END - address)), "little")
            events.append((op, address, size, value & ((1 << (size * 8)) - 1)))

        def fault(_, kind, address, size, value, data):
            faults.append((kind, address, size))
            return False

        for hook, op in ((UC_HOOK_MEM_READ, "read"), (UC_HOOK_MEM_WRITE, "write")):
            engine.hook_add(hook, access, op, begin=ARENA, end=END - 1)
        for address in METHODS:
            engine.hook_add(UC_HOOK_CODE, method, begin=address, end=address)
        engine.hook_add(UC_HOOK_MEM_INVALID, fault)
        try:
            engine.emu_start(WRAPPER, STOP, count=800000)
        except UcError:
            if not faults:
                raise
        result = None
        if not faults:
            assert engine.reg_read(UC_X86_REG_EIP) == STOP
            assert engine.reg_read(UC_X86_REG_ESP) == STACK + 4
            assert tuple(engine.reg_read(reg) for reg in PRESERVED) == VALUES
            assert engine.mem_read(STACK, len(frame)) == frame
            result = engine.reg_read(UC_X86_REG_EAX)
        direction = (engine.reg_read(UC_X86_REG_EFLAGS) >> 10) & 1
        return dict(final=dict(result=result, direction=direction, faults=faults,
                               buffer=digest(engine.mem_read(ARENA, END - ARENA))),
                    accesses=events)

    def compare(self, bodies):
        burst = Transfer(160, 1, 0, 0, 160, 160)
        cases = [
            burst, Transfer(160, 2, 0, 0, 192, 256), Transfer(320, 2, 0, 3, 352, 384),
            Transfer(160, 2, 0, 0, -192, -240), Transfer(160, 1, 0, 0, 160, 160, "overlap"),
            Transfer(16, 2, 1, 1, 23, 41), Transfer(15, 3, 1, 2, 23, 41),
            Transfer(19, 1, 0, 3, 23, 41), Transfer(2, 1, 1, 1, 17, 41),
            Transfer(1, 1, 1, 2, 17, 41), Transfer(0, 1, 1, 1, 17, 41),
            Transfer(-7, 1, 1, 1, 17, 41), Transfer(5, 0, 1, 1, 17, 41),
            Transfer(160, 1, 0, 0, 160, 160, "partial"),
            Transfer(160, 1, 0, 3, 160, 160, "partial"), Transfer(0, 1, 0, 0, 160, 160),
            Transfer(160, 0, 0, 0, 160, 160), Transfer(9, 2, 0, 0, 21, 41, "inactive"),
            Transfer(6, 2, 1, 0, 21, 41, "alias-pitch"), Transfer(5, 1, 1, 0, 21, 41, "alias-mode"),
            Transfer(160, 1, END - SOURCE - 128, 0, 160, 192),
            Transfer(160, 1, END - SOURCE - 64, 0, 160, 192),
            Transfer(0, 0, 0, 0, 0, 0, "partial"), Transfer(-160, 1, 0, 0, 160, 160),
            Transfer(15, 2, 0, 2, 16, 32, source_y=0x40000001, destination_y=-0x40000001),
        ]
        cases += [
            Transfer(width, 3, offset, 3, stride, pitch, mode=mode, reply=reply,
                     source_y=1, destination_y=2)
            for width, offset, stride, pitch in ((160, 0, 192, 244), (17, 1, 33, 37), (23, 1, -40, -48))
            for mode, reply in ((0, "success"), (1, "success"), (2, "success"), (-1, "success"),
                                (0, "no-write-lock"), (1, "no-first-unlock"), (1, "no-write-lock"),
                                (1, "no-final-unlock"), (1, "no-read-relock"), (1, "lost-device"))
        ]
        results = []
        for transfer in cases:
            for flag in (0, 1):
                original = self.observe(None, flag, transfer)
                if transfer == burst:
                    step = -4 if flag else 4
                    reads = [access[1] for access in original["accesses"]
                             if access[0] == "read" and SOURCE - 156 <= access[1] < SOURCE + 160
                             and access[2] == 4]
                    assert reads == [SOURCE + i for i in range(0, 160, 32)] + [
                        SOURCE + step * i for i in range(40)]
                    assert original["final"]["direction"] == flag
                if transfer.reply.startswith("no-"):
                    assert original["final"]["result"] == 0
                results.append(row(f"{transfer}, DF={flag}", original,
                                   {role: self.observe(body, flag, transfer) for role, body in bodies.items()}))
        return results
