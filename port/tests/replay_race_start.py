"""Drive menu confirmations, compare Menu_ApplySettings and check the loaded retail track."""
import argparse
from itertools import product
import json
import os
from pathlib import Path
import struct
import subprocess
import tempfile

from menu_timing import car_route, key_args

from replay_settings import ROOT, SETTINGS, STACK, STOP, load_target, pefile, reference, compare, confirmation_choices
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

ENTER, DOWN, RIGHT, UP = 28, 208, 205, 200
TRACKS = ('CANADA', 'USA', 'CARIB', 'BRAZIL', 'AUSTRIA', 'ICELAND', 'JAPAN')
ROAD_STEPS = (179, 143, 209, 208, 206, 178, 242)
PLACEMENTS = (282, 223, 343, 315, 321, 247, 451)


def apply_machine(pe):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x11000)
    return cpu


def windows_apply(pe, settings, choices, cars, lobby=2, cpu=None):
    if cpu is None:
        cpu = apply_machine(pe)
    cpu.mem_write(SETTINGS, bytes(settings))
    cpu.mem_write(0x4be6e0, struct.pack('<12i', *cars, *([0] * (12 - len(cars)))))
    cpu.mem_write(0x4be710, struct.pack('<i', lobby))
    for i, selection in enumerate(choices):
        page = 0x900000 + 32 * i
        cpu.mem_write(0x4be768 + 4 * i, struct.pack('<I', page))
        cpu.mem_write(page + 20, struct.pack('<i', selection))
    cpu.mem_write(STACK, struct.pack('<I', STOP))
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.emu_start(0x404800, STOP, count=50000)
    if cpu.reg_read(UC_X86_REG_EIP) != STOP:
        raise ValueError('Menu_ApplySettings did not return')
    return cpu.mem_read(SETTINGS, 1431)


def packed_settings(pe, binary):
    cpu = apply_machine(pe)
    payload = bytearray()
    expected = []
    for lobby, mode, main, size, car in product((0, 2, 3, 4), range(4), range(3), range(4), range(11)):
        # Nonzero padding exposes writes past name terminators and changed
        # bytes outside the fields owned by Menu_ApplySettings.
        image = bytearray((i*31+car) & 255 for i in range(1431))
        struct.pack_into('<2i', image, 64, car, 10-car)
        struct.pack_into('<i', image, 104, car % 2)
        struct.pack_into('<i', image, 0x103, size)
        name = b'PLAYER TWO ABC'[:(car+size+mode) % 15] + bytes(1)
        image[228:228+len(name)] = name
        choices = [(car+i) % 2 for i in range(25)]
        choices[0], choices[2], choices[3], choices[6] = min(main, 1), int(main == 2), mode, car % 7
        cars = [(i+size) % 11 for i in range(11)]
        payload.extend((' '.join(map(str, [lobby, *choices, *cars])) + '\n').encode())
        payload.extend(image)
        expected.append(windows_apply(pe, image, choices, cars, lobby, cpu))
    output = subprocess.check_output([binary.with_name('rd_input_tests'), '--menu-apply'], input=payload)
    assert len(output) == len(expected)*1431
    for i, image in enumerate(expected):
        compare(image, output[i*1431:(i+1)*1431])
    print(f'Matched every byte of {len(expected)} Windows Menu_ApplySettings images.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, default=ROOT / 'port/build-san/rd_headless')
    args = parser.parse_args()
    pe = pefile.PE(data=load_target(ROOT)[1])
    packed_settings(pe, args.binary)
    defaults = reference(pe)
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as temp:
        folder = Path(temp)
        source, trace = folder / 'input.btz', folder / 'ticks.jsonl'
        for index in range(12):
            split = index in (2, 4, 6, 8)
            mode = (1, 2, 2, 3, 1, 3, 3, 0, 0, 0, 0, 0)[index]
            tier = max(0, index - 7) if index < 11 else 0
            track = index if mode else 0
            start = defaults.copy()
            start[12] = tier
            start[0x587] = max(tier, track - 4)
            source.write_bytes(start)
            taps = [ENTER] + ([DOWN, ENTER] if split else []) + [ENTER]
            taps += [DOWN] * mode + [ENTER, RIGHT, ENTER]
            if split:
                taps += [RIGHT, RIGHT, ENTER]
            if mode:
                taps += [DOWN] * track + [ENTER]
            if index == 11:
                taps = [ENTER, UP, ENTER, UP, ENTER]
            taps = car_route(taps)
            output = folder / f'{index}.btz'
            command = [args.binary, '--settings-in', source, '--settings-out', output, '--trace-out', trace,
                       '--ticks', str(len(taps) * 2 + 410)]
            command.extend(key_args(taps))
            subprocess.run(command, check=True, stdout=subprocess.DEVNULL)
            rows = [json.loads(line) for line in trace.read_text().splitlines()]
            choices = list(struct.unpack_from('<25i', start, 0x507))
            choices[0], choices[3], choices[6] = int(split), mode, track
            choices[22:] = confirmation_choices(apply_machine(pe), choices[22:])
            start[64], start[68] = 1, 2 if split else 0
            if index == 11:
                choices[0] = 4
                choices[22] = 0  # Yes remains selected on the active quit confirmation.
                start[64] = 0
            cars = [car for car in range(11) if car not in (10, 9, 6, 1)[:4-start[0x587]]]
            expected = windows_apply(pe, start, choices, cars)
            compare(expected, output.read_bytes())
            transition = len(taps) * 2 - 2 + 50
            if index == 11:
                if len(rows) != transition:
                    raise ValueError('unexpected quit tick')
                continue
            selected = track if mode else (0, 3, 4, 5)[tier]
            if 'race_setup' in rows[transition - 1] or 'race_setup' not in rows[transition]:
                raise ValueError('unexpected race load tick')
            # Check loaded settings before AI setup changes the opponent models.
            race = rows[transition]['race_setup']
            stages = [r['scalars']['g_gameRaceLoadStage'] for r in rows[transition:transition+3]]
            if stages != [2, 3, 0]:
                raise ValueError(f'wrong Windows load stage sequence {stages}')
            if len(rows[transition+1]['racers']) != expected[0x153]:
                raise ValueError('vehicle setup did not finish')
            stage2 = rows[transition+1]['race_setup']
            ready = rows[transition+2]['race_setup']
            if race['road_steps'] or stage2['road_steps'] != ROAD_STEPS[selected]:
                raise ValueError('road sequence must be built in stage two')
            for phase in (race, stage2):
                if any(phase[key] for key in ('spline_sections', 'road_chunks', 'surface_cells')):
                    raise ValueError('collision or spline data loaded before stage three')
            if ready['spline_sections'] != ROAD_STEPS[selected]:
                raise ValueError('missing spline sections')
            if race['scene_objects'] or rows[transition+1]['race_setup']['scene_objects'] <= 900 + 6 * expected[0x153]:
                raise ValueError('unexpected scene construction stage or missing world objects')
            countdown = rows[transition+2:]
            if len(countdown) != 360 or any(r['scalars']['g_gameInRace'] != 1 for r in countdown):
                raise ValueError('unexpected entry into countdown')
            for tick, row in enumerate(countdown):
                clock = row['race_clock']
                if clock['updates'] != tick//2 or clock['start_signal'] != (10 if tick >= 348 else 0):
                    raise ValueError((selected, tick, clock))
                if (clock['countdown'] == -1) != (tick >= 348):
                    raise ValueError(f'unexpected countdown transition at {tick}')
            hashes = [r['view_hashes'] for r in countdown[2:]]
            if any(len(h) != 1+int(split) for h in hashes):
                raise ValueError('wrong number of race views')
            for view in zip(*hashes):
                if len(set(view)) < 5 or not view[-1]:
                    raise ValueError(f'blank or static grid on track {selected}')
            if split and all(a == b for a, b in hashes):
                raise ValueError('duplicate split-screen view')
            players = race['players']
            if (race['track'], race['name'], race['placements'], ready['surface_cells']) != (
                    selected, TRACKS[selected], PLACEMENTS[selected], 10201):
                raise ValueError(race)
            if len(players) != expected[0x153] or ready['road_steps'] != ROAD_STEPS[selected] or not ready['road_chunks']:
                raise ValueError(race)
            for i, player in enumerate(players):
                if player['car'] != expected[28 + 4*i] or player['controller'] != expected[0x15f + 4*i]:
                    raise ValueError(player)
                keys = expected[0x17f + 8*i:0x181 + 8*i] if i <= int(split) else bytes(2)
                if [player['left'], player['right']] != list(keys[::-1] if tier == 3 else keys):
                    raise ValueError(player)
        missing = subprocess.run([args.binary, '--assets', folder, '--ticks', '60'] + ['--tap', '28'] * 4,
                                 capture_output=True)
        (folder / 'data').mkdir()
        for name in ('N_SYSGFX.PIC', 'N_SYSG_2.PIC', 'SYS.COL', 'BALTAZAR/DATA/RED_DARK.LFT'):
            assert missing.returncode == 1 and name.encode() in missing.stderr, (name, missing.stderr)
            if name.startswith('BALTAZAR'):
                break
            (folder / 'data' / name).symlink_to(ROOT / 'build/port-assets/data' / name)
            missing = subprocess.run(missing.args, capture_output=True)
        # Supply only the menu resources so loading reaches the absent track.
        for name in ('BALTAZAR', 'FONTS'):
            (folder / 'data' / name).symlink_to(ROOT / 'build/port-assets/data' / name, target_is_directory=True)
        missing = subprocess.run(missing.args, capture_output=True)
        if missing.returncode != 1 or b'MENUBKG.DAT' not in missing.stderr:
            raise ValueError('missing menu tiles not reported')
        (folder / 'data/MENUBKG.DAT').symlink_to(ROOT / 'build/port-assets/data/MENUBKG.DAT')
        missing = subprocess.run(missing.args, capture_output=True)
        assert missing.returncode == 1 and b'menu backdrop' in missing.stderr, missing.stderr
        shade = Path('LEVELS/CANADA/CANADA.SHD')
        (folder / 'data' / shade.parent).mkdir(parents=True)
        (folder / 'data' / shade).symlink_to(ROOT / 'build/port-assets/data' / shade)
        for suffix in ('COL', 'PAN', 'PIC', 'TAB', 'PLC'):
            path = shade.with_suffix('.' + suffix)
            missing = subprocess.run(missing.args, capture_output=True)
            if missing.returncode != 1 or path.name.encode() not in missing.stderr:
                raise ValueError((path, missing.stderr))
            (folder / 'data' / path).symlink_to(ROOT / 'build/port-assets/data' / path)
    print('Matched 12 Windows settings images and checked seven tracks, four modes and quit')


if __name__ == '__main__':
    main()
