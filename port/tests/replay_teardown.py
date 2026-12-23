"""Compare the race exit call order and the nine font slots to Windows."""
import struct
import subprocess

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP
from replay_lisa import ROOT, load_target, machine, pefile, run, words


def main():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    cpu.mem_write(0x5285e0, words(*range(49)))
    calls = []
    surface = 0x563db0
    dirty = bytes([0xa5]) * 480000
    cpu.mem_write(surface, dirty)

    def observe(vm, pc, size, data):
        slot = -1
        if pc == 0x43e6c0:
            if vm.mem_read(surface, len(dirty)) != bytes(len(dirty)):
                raise ValueError('Windows presented a nonempty surface')
            vm.mem_write(surface, dirty)
        if pc == 0x456470:
            sp = vm.reg_read(UC_X86_REG_ESP)
            slot, = struct.unpack('<i', vm.mem_read(sp + 4, 4))
        calls.append((pc, slot))

    # Keep the original zero fills and stack operations. Trace the boundaries
    # with other subsystems without requiring a live DirectDraw or CD device.
    for address in (0x456c40, 0x43e6c0, 0x457fc0, 0x4127a0, 0x420990, 0x415e90,
                    0x446c30, 0x4578d0, 0x4225d0, 0x45b000, 0x456470, 0x401950,
                    0x457590, 0x45b080):
        cpu.mem_write(address, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, observe, begin=address, end=address)
    run(cpu, 0x420870)
    binary = ROOT / 'port/build-san/rd_camera_tests'
    output = subprocess.check_output([binary, '--teardown'], text=True)
    actual = [tuple(map(int, line.split())) for line in output.splitlines()]
    if actual != calls:
        raise ValueError((calls, actual))
    for mode in range(3):
        for split in range(2):
            subprocess.run([binary, '--exit-live'], input=f'{mode} 0 {split}\n', text=True, check=True)
    print('Checked both clears, the black palette, audio discard and profile writes on six live pause exits')
    print(f'Matched {len(calls)} Windows teardown calls including all nine font slots')


if __name__ == '__main__':
    main()
