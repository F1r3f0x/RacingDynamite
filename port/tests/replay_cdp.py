"""Exercise every original CDP dispatch entry, including zero-length run encodings."""
import struct
import subprocess

from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP
from replay_intro import BINARY, ROOT, CdpOracle, FRAME, OPEN, PIXELS, STREAM, STACK, STOP, words


def clip(payload, loop=0):
    return (struct.pack('<4s5H2x', b'CDP\0', 100, 2, loop, 256, 256)
            + bytes(range(256)) * 3 + payload)


def native(data):
    return subprocess.check_output([BINARY.with_name('rd_phase4_tests'), '--cdp-stream'], input=data)


def line(*fields):
    return (' '.join(map(str, fields)) + '\n').encode()


def compare(data):
    vm = CdpOracle(ROOT, None, 0).mapped((STREAM,), None)
    vm.mem_map(STREAM, 4096)
    vm.mem_map(PIXELS, 65536)
    source = STREAM + 257
    vm.mem_write(source, data)
    vm.mem_write(PIXELS, b'\xa5' * 65536)
    vm.mem_write(STREAM, words(source, PIXELS))

    def call(address):
        vm.reg_write(UC_X86_REG_ESP, STACK)
        vm.emu_start(address, STOP, count=2500000)
        assert vm.reg_read(UC_X86_REG_EIP) == STOP
        return struct.unpack('<i', words(vm.reg_read(UC_X86_REG_EAX)))[0]

    opened = call(OPEN)
    expected = bytearray(line(opened, *struct.unpack('<4H', vm.mem_read(STREAM + 8, 8))))
    if opened:
        palette, = struct.unpack('<I', vm.mem_read(STREAM + 16, 4))
        expected.extend(vm.mem_read(palette, 768))
    for _ in range(3):
        result = call(FRAME)
        index, active, _, cursor = struct.unpack('<HIII', vm.mem_read(STREAM + 20, 14))
        expected.extend(line(result, index, cursor - source if cursor else 0, active))
        expected.extend(vm.mem_read(PIXELS, 65536))
    actual = native(data)
    assert actual == expected, (actual[:32], expected[:32])


def main():
    commands = bytes(range(246)) + bytes.fromhex(
        'f6 ff f7 01 f8 02 f9 03 fa 04 fb 55 05 fc 55 01 06 fd 00 07 fe 11 01 08 ff')
    for loop in (0, 1, 2, 65535):
        compare(clip(commands + bytes.fromhex('fe 00 00 87 ff'), loop))
    for index in range(6):
        data = bytearray(clip(commands))
        data[index] ^= 1
        compare(bytes(data))
    # Malformed inputs have no safe Windows reference. Require Linux to close
    # the stream without touching the destination or decoding again.
    for payload in ('', 'f6', 'fb', 'fc', 'fc 01', 'fd', 'fd 01', 'fe', 'fe 01', 'fe 01 02'):
        data = clip(bytes.fromhex(payload))
        actual = native(data)
        cursor = 784 + bool(payload)
        assert actual == (line(1, 2, 0, 256, 256) + data[16:784]
                          + (line(-1, 0, cursor, 0) + b'\xa5' * 65536) * 3)
    print('Matched all 256 CDP commands, looping, rewind, invalid signatures and versions. Checked 10 truncations.')


if __name__ == '__main__':
    main()
