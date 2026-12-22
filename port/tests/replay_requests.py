"""Compare request defaults, spatial submission, voice fields and handles with Windows."""
import itertools
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import (UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_EIP,
                              UC_X86_REG_EAX, UC_X86_REG_FPCW)
from replay_road import ROOT, STACK, STOP, pefile, load_target


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    vm = Uc(UC_ARCH_X86, UC_MODE_32)
    vm.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    vm.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    vm.mem_map(0x900000, 0x40000)
    sample, request, pool, ids = 0x920000, 0x922000, 0x63caa4, 0x50ed48

    def put(addr, fmt, *values):
        vm.mem_write(addr, struct.pack('<' + fmt, *values))

    def read(addr, fmt='i'):
        return struct.unpack('<' + fmt, vm.mem_read(addr, struct.calcsize('<' + fmt)))

    def call(addr, fmt='', *args):
        put(STACK, 'I' + fmt, STOP, *args)
        vm.reg_write(UC_X86_REG_ESP, STACK)
        vm.reg_write(UC_X86_REG_FPCW, 0x27f)
        vm.reg_write(UC_X86_REG_FPTAG, 0xffff)
        vm.emu_start(addr, STOP, count=5000)
        assert vm.reg_read(UC_X86_REG_EIP) == STOP
        return vm.reg_read(UC_X86_REG_EAX)

    # Intercept only the DirectSound device operations.
    actions = []
    for address in (0x4678b0, 0x467920):
        vm.mem_write(address, b'\xc3')
        vm.hook_add(UC_HOOK_CODE, lambda cpu, pc, size, data: actions.append(pc),
                    begin=address, end=address)
    cases = list(itertools.product((0, 1), (-1, 0, 1, 2), (-1, 0, 1, 2)))
    result = subprocess.check_output([ROOT/'port/build-san/rd_audio_tests', '--device'], text=True,
                                     input=''.join(f'{r} {i} {d}\n' for r, i, d in cases))
    for case, line in zip(cases, result.splitlines(), strict=True):
        resume, initialized, disabled = case
        put(0x50ed40, 'i', disabled)
        put(0x4ba7a4, 'i', initialized)
        actions.clear()
        status = call(0x457950 if resume else 0x457920)
        assert actions in ([], [0x467920 if resume else 0x4678b0])
        expected = status, *read(0x4ba7a4), len(actions)
        assert tuple(map(int, line.split())) == expected, (case, line, expected)
    print(f'Matched {len(cases)} Windows audio suspend and resume cases.')

    def lookup(cpu, address, size, data):
        assert read(cpu.reg_read(UC_X86_REG_ESP) + 4, '3i') == fields[:3]
        cpu.reg_write(UC_X86_REG_EAX, sample)

    vm.hook_add(UC_HOOK_CODE, lookup, begin=0x459330, end=0x459330)
    vm.mem_write(0x459330, b'\xc3')
    put(0x5daffc, 'i', 0x930000)
    put(0x5285c0, 'i', 0)
    put(0x4ba7a4, 'i', 1)
    vm.mem_write(request, b'\xff' * 32)
    expected = [(call(0x457980, 'I', request), *read(request, '8i'))]
    rows = []
    cases = itertools.product((1, 17, 255), (0, 5, 32767, -2, -1), (0, 1),
                              (-1, 0, 34567, 65536, 65537), (0, 22000, 160000, 160001))
    for n, (slot, old, disabled, volume, frequency) in enumerate(cases):
        rate = (11025, 44100, 48000)[n % 3]
        fields = (n % 3, n % 5, n % 13, n % 4 - 1, volume, frequency, n % 19 - 9, n % 2)
        rows.append((slot, old, rate, disabled, *fields))
        put(0x63f2a8, 'i', 123)
        put(0x50ed40, 'i', disabled)
        master = (call(0x457ae0, 'i', volume), *read(0x63f2a8))
        put(0x50ed40, 'i', 0)
        # Capture the spatial caller independently from the pool allocation.
        original = bytes(vm.mem_read(0x4579b0, 6))
        vm.mem_write(0x4579b0, b'\xb8' + struct.pack('<I', 98765) + b'\xc3')
        vm.ctl_remove_cache(0x4579b0, 0x457aa0)
        spatial = (call(0x43e710, '7i2f', *fields[:7], 0, 0), *read(0x5532d0, '8i'))
        vm.mem_write(0x4579b0, original)
        vm.ctl_remove_cache(0x4579b0, 0x457aa0)
        voice = pool + slot * 36
        put(sample + 0x54, 'i', rate)
        put(0x63f2a4, 'i', 1)
        put(0x63eea4, 'I', voice)
        put(0x63caa0, 'I', 0)
        vm.mem_write(ids, bytes(512))
        put(ids + slot * 2, 'h', old)
        put(request, '8i', *fields)
        handle = call(0x4579b0, 'I', request)
        put(0x50ed40, 'i', disabled)
        slots = []
        for h in (handle, handle ^ 1, 0):
            ptr = call(0x457aa0, 'I', h)
            slots.append((ptr - pool) // 36 if ptr else -1)
        expected.append((*master, *spatial, handle, *read(ids + slot * 2, 'h'),
                         *read(voice + 12, '5i'), *slots))
    output = subprocess.check_output([ROOT/'port/build-san/rd_audio_tests', '--requests'], text=True,
                                     input=''.join(' '.join(map(str, row)) + '\n' for row in rows))
    for i, (line, wanted) in enumerate(zip(output.splitlines(), expected, strict=True)):
        assert tuple(map(int, line.split())) == wanted, (i, line, wanted)
    print(f'Matched request initialization and {len(rows)} Windows audio request cases.')


if __name__ == '__main__':
    main()
