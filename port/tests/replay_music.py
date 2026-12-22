"""Verify automatic CD playback with the original disc table and actual FLAC files."""
import json
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import wave

from replay_lisa import UC_X86_REG_EAX, init_scene, run as win_call, words
from replay_driving import BINARY, ROOT, ENTER, load_target, pefile


def main(folder):
    pe = pefile.PE(data=load_target(ROOT)[1])
    table = struct.unpack('<7i', pe.get_data(0x497eb8 - pe.OPTIONAL_HEADER.ImageBase, 28))
    ghost = folder / 'trial.gst'
    settings = folder / 'settings.btz'
    trace = folder / 'trace.jsonl'

    def run(ticks, *args):
        subprocess.run([BINARY, '--ticks', str(ticks), '--trace-out', trace, *args], check=True)
        rows = [json.loads(line) for line in trace.read_text().splitlines()]
        assert len(rows) == ticks
        return [row['scalars'] for row in rows]

    keys = ['--tap', str(ENTER)] * 4
    rows = run(70, *keys, '--settings-out', settings)
    assert rows[5]['g_cdCurrentTrack'] == 7 and rows[5]['g_cdIsPlaying']
    assert rows[-1]['g_cdCurrentTrack'] == 2 and rows[-1]['g_cdIsPlaying']
    race_start = next(i for i, row in enumerate(rows) if row['g_cdCurrentTrack'] == 2)
    assert rows[-1]['g_cdCurrentFrame'] > rows[-2]['g_cdCurrentFrame']
    trial = ['--race-ghost', ghost]
    for course, expected in enumerate(table):
        ghost.write_bytes(struct.pack('<hh', 0, course) + bytes(302408))
        row = run(5, *trial)[-1]
        assert row['g_cdIsPlaying'] and row['g_cdCurrentTrack'] == expected, (course, expected, row)

    image = bytearray(settings.read_bytes())

    def configure(track, enabled):
        struct.pack_into('<ii', image, 0xf7, track, enabled)
        settings.write_bytes(image)

    trial.extend(['--settings-in', settings])
    configure(-1, 1)
    # Seed 1 produces CRT values 41 and 18467. The first menu draw selects
    # data, so the next poll must draw again. Race selection masks to 14 bits.
    random_menu = run(80, '--tap', str(ENTER), '--settings-in', settings)
    assert not random_menu[73]['g_cdIsPlaying']
    assert random_menu[74]['g_cdCurrentTrack'] == 5 and random_menu[74]['g_cdIsPlaying']
    random_race = run(70, *keys, '--settings-in', settings)
    # Each menu model invokes Lisa_RenderScene. Run its sampling tail with
    # the actual Windows CRT between the menu and race music draws.
    previews = sum(len(json.loads(line).get('menu_cars', []))
                   for line in trace.read_text().splitlines())
    assert previews >= 99  # the full sampler schedule runs before race setup
    cpu, camera = init_scene()
    cpu.mem_write(camera + 0x38, bytes(36))
    cpu.mem_write(0x4bb08c, words(1))
    win_call(cpu, 0x4694e0)
    assert cpu.reg_read(UC_X86_REG_EAX) == 41
    for _ in range(previews):
        win_call(cpu, 0x4466d0)
    win_call(cpu, 0x4694e0)
    value = cpu.reg_read(UC_X86_REG_EAX)
    expected = 1 + (value & 0x3fff) * random_race[-1]['g_cdTrackCount'] // 16384
    assert random_race[-1]['g_cdCurrentTrack'] == expected and random_race[-1]['g_cdIsPlaying']
    print(f'{previews} menu draws advanced Windows CRT to {value}, selecting race track {expected}')
    configure(8, 1)
    menu = run(910, '--tap', str(ENTER), '--settings-in', settings)
    assert menu[0]['g_cdCurrentTrack'] == 8 and menu[0]['g_cdIsPlaying']
    assert not menu[898]['g_cdIsPlaying'] and menu[899]['g_cdIsPlaying']
    rows = run(1130, *trial)
    assert rows[2]['g_cdCurrentTrack'] == 8 and rows[2]['g_cdIsPlaying']
    assert not rows[900]['g_cdIsPlaying'] and not rows[1124]['g_cdIsPlaying']
    assert rows[1125]['g_cdIsPlaying'] and rows[1125]['g_cdCurrentFrame'] == rows[1]['g_cdCurrentFrame']
    configure(2, 0)
    assert not any(row['g_cdIsPlaying'] for row in run(390, *trial))
    configure(1, 1)
    assert not any(row['g_cdIsPlaying'] for row in run(8, *trial))
    assert run(8, *trial, '--cd-track', '5')[-1]['g_cdCurrentTrack'] == 5

    def record(name, *args, race=True):
        path = folder / (name + '.wav')
        controls = [*keys, '--hold', '25', '430', '434'] if race else []
        run(500, *controls, '--wav-out', path, *args)
        with wave.open(str(path)) as stream:
            return stream.readframes(stream.getnframes())

    mixed = record('mixed')
    effects = record('effects', '--no-music')
    music = record('music', '--cd-track', '2', race=False)
    # Compare paused audio with a disc-only run aligned to race start.
    assert any(mixed) and mixed != effects and any(music)
    start = 450 * 16 * 44100 // 1000 * 4
    assert any(mixed[start:]) and not any(effects[start:])
    offset = race_start * 16 * 44100 // 1000 * 4
    assert mixed[start:] == music[start-offset:len(mixed)-offset]
    print('Matched seven Windows course selections and checked menu, pause, mute, override and track end.')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        main(Path(tmp))
