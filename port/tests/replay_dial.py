"""Compare the compact speedometer and clock conversions with IGN_WIN.EXE."""
import math
import random
import struct
import subprocess
import sys

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_FPTAG, UC_X86_REG_FPCW, UC_X86_REG_EIP
from replay_road import ROOT, STACK, STOP, load_target, pefile

sys.path.insert(0, str(ROOT / 'tests'))
from race_results_helpers.run_speed import SpeedoOracle, HUD


def main():
    speedometer = SpeedoOracle()
    vm = speedometer.engine(None)
    write = vm.write

    def compact(address, data):
        if address == HUD:
            vm.uc.reg_write(UC_X86_REG_FPCW, 0x37f)
            data = struct.pack('<16i', 24, 4, -27, -13, -37, -41, -32, -27,
                               -19, -24, -16, 1, 12, -12, -70, -12)
        write(address, data)

    vm.write = compact
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x40000)
    inputs, expected = [], []
    rng = random.Random(441)
    for i in range(300):
        rpm, angle = rng.random()*140, rng.random()*270
        if i >= 288:
            rpm, angle = 100.0, 270.0 - 10.0**(286-i)
        speed = rng.choice([0, -25, 60, 30.5, rng.uniform(-80, 80)])
        if i < 32:
            speed = (i-16) / 3.6
        seconds = rng.choice([0, .29, 59.99, 60, 120, 179.125, 6000, rng.random()*600])
        inputs.append(f'{rpm} {angle} {speed} {seconds}')
        result = speedometer.observe(vm, True, raw_speed=rpm, cur_angle=angle, cam_speed=speed)
        dial, = struct.unpack('<d', bytes.fromhex(result['final']['angle']))
        packet = struct.unpack('<12i', bytes.fromhex(result['final']['pkt']))
        points = [packet[k] for k in (1, 2, 4, 5, 7, 8)]
        label, = [e[1] for e in result['accesses'] if e[0] == 'text']
        # Stop at the formatter's sprintf call and inspect its integer arguments.
        cpu.mem_write(STACK, struct.pack('<Id', STOP, seconds))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.reg_write(UC_X86_REG_FPCW, 0x37f)
        cpu.emu_start(0x4407c0, 0x44081f, count=1000)
        assert cpu.reg_read(UC_X86_REG_EIP) == 0x44081f
        args = struct.unpack('<3i', cpu.mem_read(cpu.reg_read(UC_X86_REG_ESP)+8, 12))
        expected.append((dial, points, label, '%02d:%02d:%02d' % args))
    proc = subprocess.run([ROOT / 'port/build-san/rd_camera_tests', '--dial'], check=True, text=True,
                          input='\n'.join(inputs), capture_output=True)
    for case, ref, line in zip(inputs, expected, proc.stdout.splitlines(), strict=True):
        fields = line.split()
        assert math.isclose(float(fields[0]), ref[0], abs_tol=1e-10)
        assert list(map(int, fields[1:7])) == ref[1] and fields[7:] == list(ref[2:]), (case, ref, line)
    raw = subprocess.check_output([ROOT / 'port/build-san/rd_camera_tests', '--frame'])
    header = b'P6\n320 200\n255\n'
    assert raw.startswith(header) and len(raw) == len(header) + 320*200*3
    print(f'Matched {len(expected)} Windows needles, speed readouts and clock conversions.')


if __name__ == '__main__':
    main()
