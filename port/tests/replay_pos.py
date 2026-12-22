"""Compare every cyclic track delta and playback step to the Windows POS routines."""
import struct
import subprocess

from replay_lisa import (ASSETS, ROOT, TRACKS, UC_HOOK_CODE, UC_X86_REG_EAX, UC_X86_REG_ESP,
                         load_target, machine, pefile, run, words)

PLC, POS, DESC = 0x980000, 0x990000, 0x9f0000
GRID, LOG = 0x446f30, 0x45b5c0


def streams():
    for name in TRACKS:
        base = ASSETS / name / name
        data = base.with_suffix('.POS').read_bytes()
        count, = struct.unpack_from('<I', base.with_suffix('.PLC').read_bytes())
        for i, offset in enumerate(struct.unpack_from(f'<{count}i', data)):
            if offset == -1:
                continue
            start = 4*(i+offset)
            length, cursor = struct.unpack_from('<ii', data, start)
            frames = list(struct.iter_unpack('<6i', data[start+8:start+8+24*length]))
            yield (name, i), frames, cursor, 0


def main():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    for address, value in ((0x54f9cc, PLC), (0x553064, POS), (0x54f908, DESC), (PLC, 1)):
        cpu.mem_write(address, words(value))
    calls = []

    def service(vm, pc, size, user):
        arg, = struct.unpack('<I', vm.mem_read(vm.reg_read(UC_X86_REG_ESP)+4, 4))
        if pc == GRID:
            assert arg == DESC
            cursor, = struct.unpack('<i', vm.mem_read(POS+8, 4))
            calls.append((cursor, *struct.unpack('<6i', vm.mem_read(DESC+4, 24))))
            vm.reg_write(UC_X86_REG_EAX, failed)
        else:
            calls.append(bytes(vm.mem_read(arg, 32)).split(bytes(1))[0].decode().rstrip())

    for address in (GRID, LOG):
        cpu.mem_write(address, bytes([0xc3]))
        cpu.hook_add(UC_HOOK_CODE, service, begin=address, end=address)

    cases = list(streams())
    total = sum(len(row[1]) for row in cases)
    assert (len(cases), total) == (73, 22447)
    cases += [('single', [(7, -12, 18, -1, 3600, 7201)], 1, 0),
              ('failed moves', [(2147483647, -2147483648, -9, 3599, 3601, -3600),
                                (-2147483648, 2147483647, 8, -1, 7200, 0)], 2, 1)]
    script = []
    for _, frames, cursor, failed in cases:
        script.append(f'{len(frames)} {cursor} {failed}')
        script.extend(' '.join(map(str, frame)) for frame in frames)
    binary = ROOT / 'port/build-san/rd_scene_tests'
    lines = iter(subprocess.check_output([binary, '--pos'], input='\n'.join(script), text=True).splitlines())
    for label, frames, cursor, failed in cases:
        cpu.mem_write(POS, words(1, len(frames), cursor) + b''.join(words(*row) for row in frames))
        cpu.mem_write(DESC, words(0, 25600, -127, 25600, 0, 0, 0, 1))
        run(cpu, 0x4356d0)
        prepared = cpu.mem_read(POS+12, 24*len(frames))
        for i, row in enumerate(struct.iter_unpack('<6i', prepared)):
            assert tuple(map(int, next(lines).split())) == row, (label, 'prepare', i)
        for tick in range(len(frames)+1):
            calls.clear()
            run(cpu, 0x4357a0)
            assert len(calls) == 1 + failed, (label, tick, calls)
            if failed:
                assert next(lines) == calls[1]
            before, *pose = calls[0]
            after, = struct.unpack('<i', cpu.mem_read(POS+8, 4))
            expected = [before, after, *pose]
            actual = list(map(int, next(lines).split()))
            assert actual == expected, (label, tick, expected, actual)
    assert next(lines, None) is None
    print(f'Matched {total} keyframes on 73 streams, loop boundaries, wraparound and failed grid moves')


if __name__ == '__main__':
    main()
