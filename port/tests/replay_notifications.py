"""Compare race notification insertion, expiry and text draws with Windows."""
import struct
import subprocess
import sys

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from replay_driving import ROOT, BINARY

sys.path.insert(0, str(ROOT / 'tests'))
from race_player_hud.run import HudOracle, HEAP, PLAYERS, STACK, STOP, execute_reusable, words


def reference(oracle, width):
    vm = oracle.engine(None)
    uc = vm.uc
    events = []
    layout = 6 if width == 320 else 7
    height = 200 if width == 320 else width * 3 // 4
    vm.write(HEAP, bytes(600))
    vm.write(0x552f24, words(HEAP))
    vm.write(0x552ffc, words(PLAYERS, width))
    vm.write(0x527f2c, words(layout))
    vm.write(0x552fd0, words(*range(8)))
    vm.write(PLAYERS + 44, words(width // 2 + 1, 0, width, height))
    vm.write(PLAYERS + 76 + 44, words(0, 0, width // 2 - 1, height))

    if width == 641:
        vm.write(PLAYERS + 44, words(351, 12, 610, 429))
        vm.write(PLAYERS + 76 + 44, words(31, 7, 300, 411))

    def intercept(cpu, address, size, data):
        sp = cpu.reg_read(UC_X86_REG_ESP)
        ret, ptr, arg, x, y = struct.unpack('<5I', cpu.mem_read(sp, 20))
        if address == 0x4695c0:  # sprintf(dst, "%s", text)
            cpu.mem_write(ptr, bytes(cpu.mem_read(x, 2)))
        else:
            assert arg == layout
            label = bytes(cpu.mem_read(ptr, 1)).decode()
            events.append(f'{tick} {label} {x} {y}')
        cpu.reg_write(UC_X86_REG_EAX, 1)
        cpu.reg_write(UC_X86_REG_ESP, sp + 4)
        cpu.reg_write(UC_X86_REG_EIP, ret)

    for address in (0x4695c0, 0x456660):
        uc.hook_add(UC_HOOK_CODE, intercept, begin=address, end=address)

    def call(entry, *args):
        vm.write(STACK, words(STOP, *args))
        uc.reg_write(UC_X86_REG_ESP, STACK)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        execute_reusable(uc, entry, STOP)
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4

    def add(label, duration, interval, target):
        vm.write(HEAP + 1024, str(label).encode() + bytes(1))
        call(0x441170, HEAP + 1024, duration, interval, target)
        slot = uc.reg_read(UC_X86_REG_EAX)
        events.append(str(-1 if slot == 0xffffffff else slot))

    for i in range(6):
        add(i, i * 20, 8 if i else 1, i % 3 - 1)
    for tick in range(82):
        if tick == 2:
            add(6, 30, 4, -1)
        call(0x441250)
        call(0x441210)
        events.append(bytes(uc.mem_read(HEAP, 600)).hex())
    return events


if __name__ == '__main__':
    oracle = HudOracle()
    expected = [line for width in (320, 640, 800, 641) for line in reference(oracle, width)]
    actual = subprocess.check_output([BINARY.with_name('rd_timing_tests'), '--notifications'],
                                     text=True).splitlines()
    assert len(actual) == len(expected), (len(actual), len(expected))
    for i, (got, want) in enumerate(zip(actual, expected)):
        assert got == want, (i, got, want)
    print(f'Notifications matched {len(expected)-328} insertion results and text draws plus 328 full slot snapshots')
