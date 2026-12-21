"""Compare Linux track commands with the Windows CD routines at the WinMM boundary."""
import struct
import subprocess
import sys

from unicorn import UC_HOOK_CODE
from replay_lisa import (ROOT, UC_X86_REG_EAX, UC_X86_REG_ESP, load_target, machine,
                         pefile, run, words)

MCI = 0xb00000
TEXT = MCI + 256
STARTS, LENGTHS = 0x50f074, 0x50f2cc
TOC = [150, 25690, 48649, 80187, 102946, 123697, 145526, 170732]


def msf(n):
    return f'{n//4500:02}:{n//75%60:02}:{n%75:02}'.encode()


def main():
    cpu = machine(pefile.PE(data=load_target(ROOT)[1]))
    cpu.mem_write(0x64c468, words(MCI))
    cpu.mem_write(MCI, b'\xc2\x10\x00')  # stdcall with four arguments
    failure = 0
    commands = []
    length = 171784

    def mci(cpu, address, size, user):
        cpu.reg_write(UC_X86_REG_EAX, failure)
        stack = cpu.reg_read(UC_X86_REG_ESP)
        ptr, reply = struct.unpack('<II', cpu.mem_read(stack + 4, 8))
        command = bytes(cpu.mem_read(ptr, 64)).split(b'\0')[0]
        commands.append(command)
        if command.startswith(b'status cdaudio position track '):
            value = msf(TOC[int(command.split()[-1]) - 1])
        elif command == b'status cdaudio number of tracks':
            value = b'8'
        elif command == b'status cdaudio length':
            value = msf(length)
        elif command == b'status cdaudio current track':
            value = b'2'
        elif command == b'status cdaudio position':
            value = msf(30000)
        elif command == b'status cdaudio mode':
            value = b'playing'
        elif command == b'status cdaudio media present':
            value = b'true'
        else:
            return
        cpu.mem_write(reply, value + b'\0')

    cpu.hook_add(UC_HOOK_CODE, mci, begin=MCI, end=MCI)
    cpu.mem_write(STARTS, bytes(1200))
    run(cpu, 0x457da0)
    assert cpu.reg_read(UC_X86_REG_EAX) == 1 and len(commands) == 10
    starts = struct.unpack('<10i', cpu.mem_read(STARTS, 40))
    lengths = struct.unpack('<10i', cpu.mem_read(LENGTHS, 40))
    expected = [b' '.join(str(n).encode() for n in starts + lengths) + b' ']
    cpu.mem_write(LENGTHS + 16, words(lengths[4] - 150))
    inputs = []
    for length, previous in [(171784, 0), (171784, 38), (172000, 38), (175500, 38)]:
        cpu.mem_write(0x4ba7b4, words(previous))
        run(cpu, 0x457b50)
        assert cpu.reg_read(UC_X86_REG_EAX) == 1
        inputs.append(f'length {length//4500} {previous}')
        raw, changed = (int.from_bytes(cpu.mem_read(addr, 4), 'little') for addr in (0x4ba7b4, 0x50ef50))
        expected.append(f'{raw} {changed}'.encode())
    for text in [msf(n) for n in TOC + [0, 74, 75, 4499, 4500, 171784, 449999, 571500]] + [
            b'1:2:3', b'255:255:255', b'256:256:256', b'-1:1:2', b'0:0:75', b'12:34:56tail']:
        cpu.mem_write(TEXT, text + b'\0')
        inputs.append('parse 0 0 ' + text.decode())
        parsed = []
        for entry in (0x4580e0, 0x458160):
            run(cpu, entry, TEXT)
            parsed.append(struct.unpack('<i', words(cpu.reg_read(UC_X86_REG_EAX)))[0])
        expected.append(f'{parsed[0]} {parsed[1]}'.encode())
    for n in [-1, 0, 74, 75, 4499, 4500, 449999, 450000, 571500, *TOC]:
        cpu.mem_write(TEXT, b'00/00/00!\0')
        run(cpu, 0x4581b0, n, TEXT)
        inputs.append(f'format {n} 0')
        expected.append(str(cpu.reg_read(UC_X86_REG_EAX)).encode() + b' ' + cpu.mem_read(TEXT, 9))
    for failure in (1, 0):
        for mode in (-1, 0, 1, 25, 254, 255, 256):
            commands.clear()
            run(cpu, 0x457cf0, mode)
            inputs.append(f'enable {mode} {failure}')
            value = int(commands[0].endswith(b' on')) if commands else -1
            expected.append(f'{cpu.reg_read(UC_X86_REG_EAX)} {value}'.encode())
    for op, entry in [('seek', 0x457d30), ('play', 0x457ed0), ('range', 0x457f10), ('whole', 0x457eb0)]:
        for a in ([0] if op == 'whole' else range(-1, 10)):
            for b in (range(-1, 9) if op == 'range' else [0]):
                commands.clear()
                run(cpu, entry, a, b)
                inputs.append(f'{op} {a} {b}')
                ok = cpu.reg_read(UC_X86_REG_EAX)
                assert len(commands) == ok
                first = starts[0 if op == 'whole' else a] if ok else 0
                end = first
                if ok and op != 'seek':
                    end = struct.unpack('<i', cpu.mem_read(0x4ba7b0, 4))[0]
                expected.append(f'{ok} {first} {end} '.encode() + b''.join(commands))
    binary = sys.argv[1] if len(sys.argv) > 1 else ROOT / 'port/build-san/rd_audio_tests'
    output = subprocess.check_output([binary, '--cd-commands'], input=('\n'.join(inputs)+'\n').encode())
    for case, actual, wanted in zip(['toc'] + inputs, output.splitlines(), expected, strict=True):
        assert actual == wanted, (case, actual, wanted)
    print(f'Matched {len(expected)} Windows CD table, time, mute and transport results.')


if __name__ == '__main__':
    main()
