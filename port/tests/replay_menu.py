"""Compare headless navigation with Windows Menu_ProcessControls and Menu_TransitionPage."""
import argparse
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
from windows_tracking import load_target
from menu_timing import key_args, car_route

STATE, EDGES, KEYS = 0x4c4fc8, 0x50e068, 0x47dd70
ROOT_PAGE, TABLE, ROUTES = 0x481868, 0x481880, 0x4909e0
STACK, STOP = 0x90f000, 0x910000
ENTER, DOWN, UP, LEFT, RIGHT, BACK = 28, 208, 200, 203, 205, 1


def words(*values):
    return struct.pack(f'<{len(values)}I', *values)


def setup_callback(cpu, mode=0):
    # Run the real item callback, including both fullscreen flips, queuing
    # Escape on cancel and clearing the preview slots. Only external services
    # are replaced. DestroyWindow is stdcall, the others are cdecl.
    for address in (0x457920, 0x455ea0, 0x456bf0, 0x456bc0, 0x455eb0, 0x457950,
                    0x459e80, 0x403b10, 0x456c40):
        cpu.mem_write(address, b'\xc3')
    cpu.mem_write(0x64c434, words(0x900103))
    cpu.mem_write(0x900103, b'\xc2\x04\x00')
    for address, value in ((0x459e10, 0), (0x459d40, mode)):
        cpu.mem_write(address, b'\xc7\x05' + words(0x50f9e4, value) + b'\xc3')


def controls_machine(pe, tracks):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x11000)

    def read(addr):
        return struct.unpack('<I', cpu.mem_read(addr, 4))[0]

    # Skip the root intro callback, cheat checks, sounds, fades and widget drawing.
    cpu.mem_write(ROOT_PAGE + 4, words(0))
    # The bypassed language callback excludes four cars in a fresh profile.
    for index in (16, 17):
        cpu.mem_write(read(ROOT_PAGE - (24 - index) * 24 + 16) + 8, words(6))
    order = (23, 22, 20, 18, 17, 16, 15, 19, 14, 10, 11, 12, 13, 7, 8, 9, 21, 3, 4, 5, 6, 24, 0, 1, 2)
    cpu.mem_write(0x4be768, words(*(ROOT_PAGE - (24 - index) * 24 for index in order)))
    for address in (0x409ef0, 0x403d40, 0x411630, 0x409fb0, 0x411b40):
        cpu.mem_write(address, b'\x31\xc0\xc3')
    cpu.mem_write(STATE + 0x114, words(0x900000, EDGES))
    cpu.mem_write(STATE + 0x11c, words(0x47de70))
    cpu.mem_write(STATE + 0x120, words(TABLE, ROUTES, 25))
    cpu.mem_write(STATE + 0x13c, words(1))
    cpu.mem_write(STATE + 0x178, words(ROOT_PAGE))
    cpu.mem_write(STATE + 0x2d0, words(ROOT_PAGE, 0))
    cpu.mem_write(0x4c4e54, words(KEYS))
    # Observe forward route callbacks. Item callback 3 handles display mode separately.
    callback = [0]
    # Keep both real reset callbacks. They queue Escape for the next poll.
    callbacks = {0x4045b0: 1, 0x4045e0: 2, 0x404740: 4, 0x404790: 5}
    cpu.mem_write(0x457660, b'\xc3')  # File_Delete

    def record(machine, address, size, data):
        sp = machine.reg_read(UC_X86_REG_ESP)
        if read(sp + 8) == 6:
            callback[0] = callbacks[address]

    for address, slot in callbacks.items():
        cpu.mem_write(0x900000 + 4 * (slot - 1), words(address))
        cpu.hook_add(UC_HOOK_CODE, record, begin=address, end=address)
    cpu.mem_write(0x900008, words(0x404610))
    setup_callback(cpu)
    # Drawing is bypassed here. Apply Menu_DrawPageFrame's fresh tier mask.
    courses = read(ROOT_PAGE - (24 - 15) * 24 + 16)
    for index in (0, 1, 2):
        cpu.mem_write(ROOT_PAGE - (24-index)*24 + 20, words(1))
    for index in (5, 6):
        cpu.mem_write(courses + index * 28 + 26, bytes(2))
    from replay_settings import SETTINGS
    cpu.mem_write(SETTINGS + 383, bytes([203,205,200,208,53,52,54,40,46,48,33,47,43,42,44,31]))
    for offset, value in ((108, b'PL1'), (228, b'PL2')):
        cpu.mem_write(SETTINGS + offset, value + bytes(1))
    # Fresh settings for the numeric items encountered during the paths.
    cpu.mem_write(0x4bf5c8, words(1))
    cpu.mem_write(0x4bf5e8, words(1))
    cpu.mem_write(0x4bf683, words(3))
    cpu.mem_write(0x4bf693, words(1, 1))
    for index, defaults in [(11, [1, 10, 0]), (9, [0, 1, 1])]:
        items = read(ROOT_PAGE - (24 - index) * 24 + 16)
        for i, value in enumerate(defaults):
            cpu.mem_write(read(items + 28 * i), words(value))

    # Menu_DrawPageFrame sets the CD selector limit from the physical TOC.
    # Run its complete track-count branch before polling the first key.
    cpu.mem_write(0x50f070, words(tracks))
    cpu.emu_start(0x40a0c1, 0x40a10f, count=50)
    assert cpu.reg_read(UC_X86_REG_EIP) == 0x40a10f
    return cpu, read, callback


def reference(pe, taps, tracks, names=None, bindings=None, redraws=None):
    from replay_settings import SETTINGS, prepare_names
    cpu, read, callback = controls_machine(pe, tracks)
    tick = 0
    for scan in taps:
        for pressed in (1, 0):
            callback[0] = 0
            # Drawing changes Backspace from Back to a text edit while capturing.
            editing = cpu.mem_read(0x4c4e58, 2) != bytes(2)
            cpu.mem_write(KEYS + 14, bytes([0 if editing else 250]))
            if scan is not None:
                cpu.mem_write(EDGES + scan, bytes([pressed]))
            cpu.mem_write(STACK, words(STOP))
            cpu.reg_write(UC_X86_REG_ESP, STACK)
            cpu.mem_write(0x49373c, words(tick*16))
            tick += 1
            cpu.emu_start(0x4109d0, STOP, count=100000)
            if cpu.reg_read(UC_X86_REG_EIP) != STOP:
                raise ValueError('Windows menu poll did not return')
            if names is not None:
                # Menu_DrawPageFrame repairs two empty slots after the input pass.
                prepare_names(cpu)
            if redraws is not None:
                mode, = struct.unpack('<H', cpu.mem_read(0x4c4e58, 2))
                draft = bytes(cpu.mem_read(STATE, read(STATE + 0x174))) if mode == 1 else b''
                redraws.append((read(0x4be58c), mode, draft, read(0x4bf564)))
                # The separate Menu_Tick oracle advances the conflict timer.
                cpu.mem_write(0x4bf564, words(0))
                cpu.mem_write(0x4be58c, words(0))
            page = read(STATE + 0x2d0)
            selection = read(STATE + 0x104)
            value = read(read(page + 16) + selection * 28)
            yield (24 - (ROOT_PAGE - page) // 24, selection, read(STATE + 0x2d4),
                   struct.unpack('<i', cpu.mem_read(value, 4))[0] if value else 0, callback[0], read(0x4c4e5c))


    if bindings is not None:
        bindings.extend(cpu.mem_read(SETTINGS + 383, 16))
    if names is not None:
        names.extend(bytes(cpu.mem_read(SETTINGS + offset, 15)) for offset in (108, 228, 123))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, default=ROOT / 'port/build-san/rd_headless')
    args = parser.parse_args()
    pe = pefile.PE(data=load_target(ROOT)[1])
    settings = [ENTER, DOWN, DOWN, ENTER]
    paths = [
        [ENTER, ENTER, DOWN, ENTER, RIGHT, LEFT, ENTER, UP, DOWN, BACK, BACK, BACK, ENTER],
        [156, UP, ENTER, ENTER, UP, ENTER, RIGHT, DOWN, LEFT, 14],
        settings + [DOWN, ENTER, DOWN, RIGHT, DOWN, DOWN, DOWN, LEFT, DOWN, RIGHT, BACK],
        settings + [DOWN, DOWN, DOWN, ENTER, DOWN, DOWN, RIGHT, BACK, DOWN, ENTER,
                    DOWN, DOWN, RIGHT, LEFT, BACK],
        settings + [ENTER, DOWN, RIGHT, DOWN, LEFT, BACK, UP, ENTER, DOWN, ENTER],
        settings + [DOWN, DOWN, ENTER, RIGHT, LEFT, DOWN, LEFT, LEFT, RIGHT, BACK, ENTER],
        [ENTER, DOWN, ENTER, ENTER, DOWN, ENTER, ENTER, ENTER, DOWN, BACK, BACK, BACK, BACK],
    ]
    # Build a key sequence from each retail route independently of the port's table.
    for row in range(25):
        taps = []
        for criterion, destination in struct.iter_unpack('<hh', pe.get_data(ROUTES - 0x400000 + 64 * row, 64)):
            if criterion < 0:
                break
            # Network mode disables Championship and starts on the second item.
            first = 2 if row in (8, 9, 10) and destination == 48 else 1
            if destination in (-1, -4, -5):
                taps.append(UP)
            taps.extend([DOWN] * max(0, criterion - first))
            taps.append(ENTER)
        paths.append(taps)
    paths.append(car_route(paths[0]))
    for player in range(2):
        edit = settings + [DOWN]*(3+player) + [ENTER] + [DOWN]*4 + [ENTER, ENTER]
        # A conflicting key starts the delay. A quick D tap is ignored,
        # then the same key can be assigned after the full delay.
        paths.append(edit + [RIGHT, 32] + [None]*21 + [32])
    total = 0
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as folder:
        trace = Path(folder) / 'frames.jsonl'
        for player in range(2):
            for scan in (25, 59, 205, 48, 30):
                taps = settings + [DOWN]*(3+player) + [ENTER] + [DOWN]*4 + [ENTER, ENTER, scan, 32] + [None]*22 + [32]
                bindings = bytearray()
                list(reference(pe, taps, 8, bindings=bindings))
                path = Path(folder) / f'keys-{player}-{scan}.btz'
                subprocess.run([args.binary, '--settings-out', path, '--ticks', str(2*len(taps)),
                                *key_args(taps)], check=True)
                actual = path.read_bytes()[383:399]
                assert bindings == actual, (player, scan, bindings, actual)
                assert actual[8*player] == (30 if scan == 30 else 32)
            for case, edit in enumerate((
                    [46, ENTER], [46, BACK], [14, 14, 14, 30, 48, 46, ENTER],
                    [14, 14, ENTER], [14, 14, 14, 14, ENTER],
                    [14, 14, 14, 57, 26, 83, ENTER], [14, 14, 14, 71, 79, 78, ENTER])):
                taps = settings + [DOWN]*(3+player) + [ENTER, ENTER] + edit
                names = []
                list(reference(pe, taps, 8, names))
                path = Path(folder) / f'name-{player}-{case}.btz'
                subprocess.run([args.binary, '--settings-out', path, '--ticks', str(2*len(taps)),
                                *key_args(taps)], check=True)
                image = path.read_bytes()
                actual = [image[108:123], image[228:243], image[123:138]]
                assert names == actual, (player, edit, names, actual)
                expected = (b'PLC', (b'PL1', b'PL2')[player], b'ABC', b'P\0' + bytes([49 + player]),
                            (b' \x001', b'\0L2')[player], b' {.', b'71+')
                assert names[player][:4] == expected[case] + bytes(1)
        for index, taps in enumerate(paths + [paths[5]]):
            no_disc = index == len(paths)
            cmd = [args.binary, '--trace-out', trace]
            if no_disc:
                (Path(folder) / "data").symlink_to(ROOT / "build/port-assets/data", target_is_directory=True)
                cmd.extend(['--assets', folder])
            cmd.extend(['--ticks', str(2*len(taps)), *key_args(taps)])
            subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL)
            for tick, (expected, line) in enumerate(zip(reference(pe, taps, 0 if no_disc else 8), trace.read_text().splitlines(),
                                                        strict=True)):
                menu = json.loads(line)['menu']
                actual = tuple(menu[k] for k in ('page', 'selection', 'depth', 'value', 'callback', 'control_delay'))
                if expected != actual:
                    raise ValueError(f'path {index} tick {tick}, Windows {expected}, C++ {actual}')
                total += 1
    print(f'Matched {total} menu ticks across {len(paths)} paths plus a no-disc run')


if __name__ == '__main__':
    main()
