"""Exercise the original startup, shutdown and display dispatchers with controlled services."""
from itertools import product
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EAX

from replay_driving import BINARY, ROOT, load_target, pefile
from replay_road import STACK, STOP

ENTRIES = (0x456af0, 0x456bc0, 0x456be0, 0x456bf0, 0x412500, 0x412550, 0x456f20, 0x456f30, 0x456c40)
INITIALIZED = 0x4c5390


def cases():
    # Vary every reachable service, including ignored installation results.
    slots = [(0, 1), (2, 5), (3,), (4, 6), (0, 1, 2, 5, 7), (4, 6, 8), (), (), (9,)]
    for op, active in enumerate(slots):
        for results in product((0, 1, -7), repeat=len(active)):
            values = [1] * 10
            for slot, value in zip(active, results):
                values[slot] = value
            for backend in ([0, 1, -1, 2147483647] if op == 0 else [0]):
                for initial in (0, 17):
                    yield op, backend, initial, *values


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x11000)

    def service(vm, address, size, slot):
        if slot == 9:
            sp = vm.reg_read(UC_X86_REG_ESP)
            assert vm.mem_read(sp + 4, 4) == struct.pack('<I', 0x901000)
        calls.append(chr(ord('A') + slot))
        vm.reg_write(UC_X86_REG_EAX, values[slot] & 0xffffffff)

    # Replace installers and input device calls. Redirect only the six
    # graphics service cells so the actual dispatch logic runs unmodified.
    services = [0x45b690, 0x456e60]
    for index, cell in enumerate((0x50eb6c, 0x50eb70, 0x50eb74, 0x50eba0, 0x50eba4)):
        services.append(0x900100 + index * 16)
        cpu.mem_write(cell, struct.pack('<I', services[-1]))
    services.extend((0x455ac0, 0x455e20))
    services.append(0x900200)
    cpu.mem_write(0x50eb98, struct.pack('<I', services[-1]))
    for slot, address in enumerate(services):
        cpu.mem_write(address, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, slot, begin=address, end=address)

    records = ''.join(' '.join(map(str, case)) + '\n' for case in cases())
    rows = subprocess.check_output([BINARY.with_name('rd_core_tests'), '--subsystems'],
                                   input=records, text=True).splitlines()
    for case, row in zip(cases(), rows, strict=True):
        op, backend, initial, *values = case
        calls = []
        cpu.mem_write(INITIALIZED, struct.pack('<i', initial))
        cpu.mem_write(STACK, struct.pack('<Ii', STOP, 0x901000 if op == 8 else backend))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(ENTRIES[op], STOP, count=200)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP, case
        result = cpu.reg_read(UC_X86_REG_EAX)
        result = result - 2**32 if result >= 2**31 else result
        if op == 5:  # Game_ShutdownSubsystems returns void.
            result = 0
        initialized, = struct.unpack('<i', cpu.mem_read(INITIALIZED, 4))
        expected = f"{result} {initialized} {''.join(calls)}-"
        assert row == expected, (case, row, expected)
    print(f'Matched {len(rows)} Windows lifecycle calls, return values and initialization flags.')


if __name__ == '__main__':
    main()
