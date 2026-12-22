"""Replay stage one with the original placement, mesh and texture loaders enabled."""
from pathlib import PurePosixPath
import struct
import subprocess
import sys

from replay_lisa import (ASSETS, ROOT, STACK, STOP, UC_HOOK_CODE, UC_X86_REG_EAX, UC_X86_REG_EIP,
                         UC_X86_REG_ESP, load_target, machine, pefile, words)
from replay_race_start import TRACKS

sys.path.insert(0, str(ROOT / 'tests'))
from track_assets.run import CALLS, ENTRY


def windows(pe, track, failure):
    cpu = machine(pe)
    cpu.mem_write(0x553790, track.encode() + b'\\\0')
    cpu.mem_write(0x552f40, track.encode() + b'\0')
    paths, errors = [], []

    def service(vm, address, size, name):
        sp = vm.reg_read(UC_X86_REG_ESP)

        def arg(i):
            return struct.unpack('<I', vm.mem_read(sp + 4*i, 4))[0]

        def text(i):
            return bytes(vm.mem_read(arg(i), 64)).split(b'\0')[0].decode()

        def path(i):
            return str(PurePosixPath(text(i).replace('\\', '/')))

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
            errors.append('failed ' + path(2))
        elif name == '_exit':
            assert arg(1) == 1 and errors == ['failed ' + paths[-1]]
            vm.emu_stop()
        else:
            assert name in ('__close', '_Game_SetDisplayLowRes', '_Race_DrawLoadingScreen',
                            '_Race_DrawLoadingProgress', '_Race_LoadHudFonts', '_Race_LoadHudOverlays')
        vm.reg_write(UC_X86_REG_EAX, result & 0xffffffff)

    for name, address in {**CALLS, '_Mem_Calloc': 0x45afb0}.items():
        if name in ('_Race_LoadTrackPlacements', '_Race_LoadMeshFiles', '_Race_LoadTexturePages'):
            continue
        cpu.mem_write(address, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, name, begin=address, end=address)
    cpu.mem_write(STACK, words(STOP))
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.emu_start(ENTRY, STOP, count=50000)
    assert cpu.reg_read(UC_X86_REG_EIP) == (CALLS['_exit'] if failure else STOP)
    assert len(paths) == (failure or 26)
    return paths + errors + ['end']


def main():
    pe = pefile.PE(data=load_target(ROOT)[1])
    cases = [(i, 0) for i in range(7)] + [(0, fail) for fail in range(1, 27)]
    command = [ROOT / 'port/build-san/rd_scene_tests', '--asset-order']
    data = ''.join(f'{i} {fail}\n' for i, fail in cases)
    lines = iter(subprocess.check_output(command, input=data, text=True).splitlines())
    for index, failure in cases:
        expected = windows(pe, TRACKS[index], failure)
        actual = [next(lines) for _ in expected]
        assert expected == actual, (index, failure, expected, actual)
    assert next(lines, None) is None
    print('Matched Windows stage-one file order for seven courses and all 26 open failures.')


if __name__ == '__main__':
    main()
