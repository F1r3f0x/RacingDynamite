"""Replay stage one through the original track, mesh, texture and HUD loaders."""
from pathlib import PurePosixPath
import struct
import subprocess
import sys

from replay_lisa import (ASSETS, ROOT, STACK, STOP, UC_HOOK_CODE, UC_X86_REG_EAX, UC_X86_REG_EIP,
                         UC_X86_REG_ESP, load_target, machine, pefile, words)
from replay_race_start import TRACKS
from replay_fonts import BUFFER, READY, TABLE, FREE, HANDLE

sys.path.insert(0, str(ROOT / 'tests'))
from track_assets.run import CALLS, ENTRY


def windows(pe, track, failure):
    cpu = machine(pe)
    cpu.mem_write(0x553790, track.encode() + b'\\\0')
    cpu.mem_write(0x552f40, track.encode() + b'\0')
    # The menu occupies eight slots and sets proportional advances on the first ten.
    cpu.mem_write(READY, words(1))
    for slot in range(30):
        cpu.mem_write(TABLE + slot*1600, words(slot < 8, 0, 0, slot < 10, slot >= 10, 1))
    paths, errors = [], []

    def service(vm, address, size, name):
        sp = vm.reg_read(UC_X86_REG_ESP)

        def arg(i):
            return struct.unpack('<I', vm.mem_read(sp + 4*i, 4))[0]

        def text(i):
            return bytes(vm.mem_read(arg(i), 64)).split(b'\0')[0].decode()

        def path(i):
            return str(PurePosixPath(text(i).replace('\\', '/'))).upper()

        result = 0
        if name == '_sprintf':
            fmt = text(2)
            value = (fmt % tuple(text(i+3) for i in range(fmt.count('%s')))).encode()
            vm.mem_write(arg(1), value + b'\0')
            result = len(value)
        elif name in ('__open', '_File_LoadToMemory'):
            paths.append(path(1))
            if name == '__open':
                result = -1 if failure == len(paths) else len(paths)
            else:
                result = 0 if failure == len(paths) else 0x2100000
                if result and paths[-1].endswith('.LFT'):
                    vm.mem_write(BUFFER, (ASSETS.parent / paths[-1]).read_bytes())
                    result = BUFFER
        elif name == '_Mem_Free':
            assert arg(1) == 0 and arg(2) == BUFFER
        elif name == '_Gfx_HandleOpDispatch':
            assert arg(1) and arg(2) == 0
            result = 1
        elif name == '__filelength':
            result = (ASSETS.parent / paths[arg(1)-1]).stat().st_size
        elif name == '__read':
            filename = paths[arg(1)-1]
            result = (ASSETS.parent / filename).stat().st_size
            requested = (result + 65535) & ~65535 if filename.startswith('LEVELS/') and filename.endswith('.TEX') else result
            assert arg(3) == requested
        elif name in ('_Mem_Alloc', '_Mem_Calloc'):
            result = 0x1000000 + len(paths)*0x200000
        elif name == '_Gfx_Rebuild':
            result = 1
        elif name == '_Log_Printf':
            if paths[-1].endswith('.LFT'):
                assert text(1) == 'Cannot get a font handle\n'
            elif len(paths) > 36:
                assert paths[-1] in text(1)
            else:
                assert path(2) == paths[-1]
            errors.append('failed ' + paths[-1])
        elif name == '_exit':
            assert arg(1) == (0xffffffff if paths[-1].endswith('.LFT') else 1) and errors == ['failed ' + paths[-1]]
            vm.emu_stop()
        else:
            assert name in ('__close', '_Game_SetDisplayLowRes', '_Race_DrawLoadingScreen',
                            '_Race_DrawLoadingProgress')
        vm.reg_write(UC_X86_REG_EAX, result & 0xffffffff)

    for name, address in {**CALLS, '_Mem_Calloc': 0x45afb0, '_Mem_Free': FREE, '_Gfx_HandleOpDispatch': HANDLE}.items():
        if name.startswith('_Race_Load'):
            continue
        cpu.mem_write(address, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, name, begin=address, end=address)
    cpu.mem_write(STACK, words(STOP))
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.emu_start(ENTRY, STOP, count=500000)
    assert cpu.reg_read(UC_X86_REG_EIP) == (CALLS['_exit'] if failure else STOP)
    assert len(paths) == (failure or 44)
    if not failure:
        for layout in range(3):
            for base in (17, 23, 26):
                handle, = struct.unpack('<I', cpu.mem_read(0x5285e0 + 4*(base+layout), 4))
                assert 8 <= handle < 17
                record = cpu.mem_read(TABLE + handle*1600, 1600)
                metrics = (*struct.unpack_from('<6I3H224B', record), *struct.unpack_from('<224H', record, 1152))
                paths.append(f'font {handle} ' + ' '.join(map(str, metrics)))
    return paths + errors + ['end']


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cases = [(i, 0) for i in range(7)] + [(0, fail) for fail in range(1, 45)]
    command = [ROOT / 'port/build-san/rd_scene_tests', '--asset-order']
    data = ''.join(f'{i} {fail}\n' for i, fail in cases)
    lines = iter(subprocess.check_output(command, input=data, text=True).splitlines())
    for index, failure in cases:
        expected = windows(pe, TRACKS[index], failure)
        actual = [next(lines) for _ in expected]
        assert expected == actual, (index, failure, expected, actual)
    assert next(lines, None) is None
    print('Matched Windows stage-one file order for seven courses and all 44 file and font failures.')


if __name__ == '__main__':
    main()
