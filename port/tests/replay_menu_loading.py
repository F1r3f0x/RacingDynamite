"""Compare the localized menu loading frames at the presentation boundary."""
import struct
import subprocess

from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ESP
from replay_lisa import run
from replay_pause_pixels import BINARY, DATA, sprite_machine, styles
from menu_init_data.run import CALLS, ENTRY


def labels():
    cpu, write, _ = sprite_machine(styles(), mini=True)
    palette, frame, table = 0x9c0000, 0x9d0000, 0x9e0000
    art = DATA / 'BALTAZAR/DATA'
    # Supply files and allocation addresses. Leave Windows font measurement,
    # centering, sprite dispatch and actual indexed rasterization intact.
    def service(vm, pc, size, data):
        result = 1
        if pc == CALLS['_Crt_New']:
            result = next(allocations)
        elif pc == CALLS['_File_ReadAt']:
            path, dest, count, offset = struct.unpack('<4I', vm.mem_read(vm.reg_read(UC_X86_REG_ESP)+4, 16))
            if path == 0x47e940:
                write(dest, language if offset else 30)
            else:
                name = {0x47e94c: 'MENU.COL', 0x47e928: 'MENU.TAB'}[path]
                vm.mem_write(dest, (art / name).read_bytes()[offset:offset+count])
        vm.reg_write(UC_X86_REG_EAX, result)

    for name in ('_Crt_New', '_File_ReadAt', '_File_CheckReadable', '_Lisa_InitEngineMemory',
                 '_Menu_InitDisplayMode', '_Gfx_SetPaletteNative'):
        pc = CALLS[name]
        cpu.mem_write(pc, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=pc, end=pc)
    write(0x47dc68, 1)
    for language in range(6):
        allocations = iter((palette, frame, table))
        cpu.mem_write(frame, b'\x81' * 64000)
        run(cpu, ENTRY, stop=CALLS['_Menu_FlipScreen'])
        assert struct.unpack('<I', cpu.mem_read(0x4be60c, 4))[0] == language
        pixels = bytes(cpu.mem_read(frame, 64000))
        assert any(pixels) and not any(pixels[:90*320])
        yield bytes(cpu.mem_read(palette, 768)) + pixels


def main():
    expected = list(labels())
    data = subprocess.check_output([BINARY, '--menu-loading'])
    stride = 64768
    assert len(data) == stride * 30, len(data)
    for language, label in enumerate(expected):
        start = language * stride * 5
        initial, flags, confirmed, clear, intro = [
            data[start + i*stride:start + (i+1)*stride] for i in range(5)]
        assert initial == label, (language, 'entry')
        assert flags[:768] == label[:768] and any(flags[768:])
        assert confirmed == expected[(language + 1) % 6], (language, 'confirmed')
        assert clear == label[:768] + bytes(64000)
        assert intro == bytes(stride)
    print('Matched Windows menu loading pixels and palettes for six languages. Checked 30 presentations.')


if __name__ == '__main__':
    main()
