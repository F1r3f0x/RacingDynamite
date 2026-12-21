"""Run Screenshot_SaveTGA in the original executable with Linux framebuffers."""
import struct
import subprocess

from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from replay_road import ROOT, STACK, STOP, pefile, load_target

COL, OUTPUT = 0x920000, 0x930000


def compare(images):
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    base = pe.OPTIONAL_HEADER.ImageBase
    cpu.mem_map(base, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(base, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x110000)
    cpu.mem_write(COL, (ROOT / 'build/port-assets/data/LEVELS/CANADA/CANADA.COL').read_bytes())
    cpu.mem_write(0x54f900, struct.pack('<I', COL))
    cpu.mem_write(0x4949c8, bytes(4))
    writes = []

    def service(uc, pc, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        ret, a, b, c = struct.unpack('<4I', uc.mem_read(sp, 16))
        result = 0
        if pc == 0x45ad80:  # Mem_CreatePool
            result = 17
        elif pc == 0x45afb0:  # Mem_Calloc
            assert (a, b) == (17, len(image))
            uc.mem_write(OUTPUT, bytes(b))
            result = OUTPUT
        elif pc == 0x4695c0:  # sprintf
            pattern = bytes(uc.mem_read(b, 16)).split(b'\0')[0]
            name = pattern % c
            uc.mem_write(a, name + b'\0')
            result = len(name)
        elif pc == 0x457590:  # File_Write
            assert (b, c) == (OUTPUT, len(image))
            name = bytes(uc.mem_read(a, 16)).split(b'\0')[0]
            assert name == f'IGN{len(writes)}.TGA'.encode()
            writes.append(bytes(uc.mem_read(b, c)))
        else:  # Mem_DestroyPool
            assert a == 17
        uc.reg_write(UC_X86_REG_EAX, result)
        uc.reg_write(UC_X86_REG_ESP, sp + 4)
        uc.reg_write(UC_X86_REG_EIP, ret)

    for pc in (0x45ad80, 0x45afb0, 0x4695c0, 0x457590, 0x45b080):
        cpu.hook_add(UC_HOOK_CODE, service, begin=pc, end=pc)
    for i, (width, height, image) in enumerate(images):
        assert len(image) == 786 + width * height and any(image[786:])
        cpu.mem_write(0x553000, struct.pack('<I', width))
        cpu.mem_write(0x563c10, struct.pack('<I', height))
        cpu.mem_write(0x563db0, image[786:])
        cpu.mem_write(STACK, struct.pack('<I', STOP))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(0x446040, STOP, count=12_000_000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP
        assert len(writes) == i + 1 and writes[i] == image, (width, height)
    print(f'Matched {len(writes)} complete TGA files with Windows including the original track palette')


def main(binary=ROOT / 'port/build-san/rd_input_tests'):
    frames = subprocess.check_output([binary, '--captures'])
    images = []
    for width, height in ((320, 200), (640, 480), (800, 600)):
        length = 786 + width * height
        images.append((width, height, frames[:length]))
        frames = frames[length:]
    assert not frames
    compare(images)


if __name__ == '__main__':
    main()
