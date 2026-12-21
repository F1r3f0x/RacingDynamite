"""Compare local menu callbacks, preview slots and timed notifications with Windows."""
from itertools import product
import struct
import subprocess

from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_FPCW, UC_X86_REG_FPTAG
from replay_menu import (ROOT, STACK, STOP, EDGES, Uc, UC_ARCH_X86, UC_MODE_32,
                         UC_X86_REG_ESP, UC_X86_REG_EIP, UC_HOOK_CODE, load_target,
                         pefile, setup_callback, words)

BINARY = ROOT/'port/build-san/rd_input_tests'


def call(cpu, entry, args=b''):
    cpu.mem_write(STACK, words(STOP)+args)
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.reg_write(UC_X86_REG_FPCW, 0x27f)
    cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
    cpu.emu_start(entry, STOP, count=50000)
    assert cpu.reg_read(UC_X86_REG_EIP) == STOP


def session(cpu):
    def read(addr):
        return struct.unpack('<i', cpu.mem_read(addr, 4))[0]

    ops = {0x459e10: 1, 0x459d40: 2, 0x459e80: 3}
    calls = []

    def record(machine, address, size, data):
        calls.append(ops[address])

    for addr in ops:
        cpu.hook_add(UC_HOOK_CODE, record, begin=addr, end=addr)
    cpu.mem_write(0x4c50e0, words(EDGES))
    controls = (0x50f9e4, 0x4be718, 0x4be634, 0x63a458, 0x63a464, 0x63a3dc, 0x63a45c)
    cases, expected = [], []
    for mode, event in product((0, 2, 3, 4), (-6, -3, -1, 0, 1, 3, 6, 262)):
        setup_callback(cpu, mode)
        cpu.ctl_remove_cache(0x459d40, 0x459d50)
        for selected, peer in product((0, 1, 5, 22), (-1, 0, 1, 5, 9, 22)):
            calls.clear()
            cpu.mem_write(EDGES, bytes(256))
            cpu.mem_write(0x493728, words(1))
            for addr, value in zip(controls, (4, 8, 0, 87, 45, 3, selected), strict=True):
                cpu.mem_write(addr, words(value))
            cpu.mem_write(0x63a470, words(*range(100, 123)))
            call(cpu, 0x40e690, struct.pack('<i', peer))
            filtered = struct.unpack('<i', words(cpu.reg_read(UC_X86_REG_EAX)))[0]
            call(cpu, 0x404610, struct.pack('<ii', 0, event))
            assert read(0x493728) == 1 and read(0x49372c) == 0
            cases.append(f'{event} {mode} {selected} {peer}')
            expected.append([filtered, cpu.mem_read(EDGES+1, 1)[0], int(''.join(map(str, calls))),
                             *map(read, controls), *struct.unpack('<23I', cpu.mem_read(0x63a470, 92))])
    output = subprocess.check_output([BINARY, '--session'], input='\n'.join(cases), text=True)
    for case, ref, line in zip(cases, expected, output.splitlines(), strict=True):
        got = list(map(int, line.split()))
        assert got == ref, (case, ref, got)
    print(f'Matched {len(cases)} callback, preview reset and peer index cases.')


def notices(cpu):
    text, font = 0x902000, 0x456660
    timers, messages = 0x47e8d8, 0x4beb50
    cpu.mem_write(0x552fd0, words(17))
    cpu.mem_write(font, b'\xc3')
    draws = bytearray()

    def record(machine, address, size, data):
        ptr, fid, x, y = struct.unpack('<4i', machine.mem_read(machine.reg_read(UC_X86_REG_ESP)+4, 16))
        label = bytes(machine.mem_read(ptr, 256)).split(b'\0', 1)[0]
        draws.extend(f'{fid},{x},{y},'.encode()+label+b';')

    cpu.hook_add(UC_HOOK_CODE, record, begin=font, end=font)
    operations = [('A'*255, .5), ('B', 1.5), ('', 0), ('C', -2), (None, .5), ('D', 10)]
    operations += [(f'MSG{i}', 1+i*.25) for i in range(13)]
    operations += [(None, d) for d in (0, .25, 1, .125, 3, 10)]
    operations += [('NEW', .1), (None, .3), (None, 1)]
    inputs, expected = [], bytearray()
    for label, time in operations:
        draws.clear()
        if label is None:
            inputs.append(f'-1 {time}')
            cpu.mem_write(0x4beb40, struct.pack('<d', time))
            call(cpu, 0x404380)
        else:
            inputs.append(f'{len(label)} {time} {label}')
            cpu.mem_write(text, label.encode()+b'\0')
            call(cpu, 0x404310, struct.pack('<Id', text, time))
        expected.extend(draws+b'\n'+cpu.mem_read(timers, 80)+cpu.mem_read(messages, 2560))
    got = subprocess.check_output([BINARY, '--notices'], input='\n'.join(inputs).encode())
    if got != expected:
        i = next(i for i, pair in enumerate(zip(got, expected)) if pair[0] != pair[1])
        raise AssertionError((i, got[i:i+32], expected[i:i+32]))
    print(f'Matched {len(operations)} notification queue snapshots and ordered font calls.')


if __name__ == '__main__':
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x11000)
    session(cpu)
    notices(cpu)
