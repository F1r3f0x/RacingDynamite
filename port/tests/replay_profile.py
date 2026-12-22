"""Exercise native SDL save and restart with an isolated profile."""
import argparse
from fractions import Fraction
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

from replay_driving import ROOT, BINARY, ENTER, DOWN
from replay_save_trial import CaptureBuffer, Save, ENTRY, IMAGE, SIZE
from ghost_save.run import PLAYER


def check(folder):
    binary = ROOT / 'port/build-san/racing_dynamite'
    env = dict(os.environ, SDL_VIDEO_DRIVER='dummy', SDL_AUDIO_DRIVER='dummy')
    settings = folder / 'IGN_WIN.BTZ'
    ghost = folder / 'GHOSTS/MOOSEJAW.GST'

    def run(ok=True):
        result = subprocess.run([binary, '--profile', folder, '--ticks', '3'], env=env, capture_output=True)
        assert result.returncode == (0 if ok else 1), result.stderr
        if not ok:
            assert b'profile file' in result.stderr or b'Invalid ghost' in result.stderr

    run()
    fresh = settings.read_bytes()
    assert len(fresh) == 1431
    keys = [ENTER, DOWN, DOWN, ENTER] + [DOWN]*3 + [ENTER, ENTER, 46, ENTER]
    edited = folder / 'edited.btz'
    subprocess.run([BINARY, '--settings-out', edited] +
                   [arg for key in keys for arg in ('--tap', str(key))], check=True)
    image = bytearray(edited.read_bytes())
    image[0x587] = 2
    assert image[108:112] == b'PLC\0'
    settings.write_bytes(image)
    ghost.parent.mkdir()
    original = (ROOT / 'build/ghosts/original/MOOSEJAW.GST').read_bytes()
    ghost.write_bytes(original)
    os.utime(ghost, (100, 100))
    for _ in range(2):
        run()
        assert settings.read_bytes() == image and ghost.read_bytes() == original
        assert ghost.stat().st_mtime == 100
    invalid = bytearray(original)
    invalid[2] = 1
    ghost.write_bytes(invalid)
    run(False)
    assert ghost.read_bytes() == invalid and settings.read_bytes() == image
    settings.write_bytes(b'short')
    run(False)
    assert settings.read_bytes() == b'short'
    print('Native profile restart, edited name, unlock tier, original ghost and invalid files passed.')


def completion(folder):
    binary = ROOT / 'port/build-san/rd_sdl_tests'
    env = dict(os.environ, SDL_VIDEO_DRIVER='dummy', SDL_AUDIO_DRIVER='dummy')
    target = folder / 'GHOSTS/MOOSEJAW.GST'
    other = folder / 'GHOSTS/GOLDRUSH.GST'
    other.parent.mkdir(parents=True)
    original = bytearray((ROOT / 'build/ghosts/original/MOOSEJAW.GST').read_bytes())
    original[2] = 1
    other.write_bytes(original)
    os.utime(other, (100, 100))
    oracle = Save()
    records = b''.join(struct.pack('<7h', i * 3, -4, 17, 91, 31, 35, i) for i in range(97))
    vm = CaptureBuffer(oracle.engine(None), records)
    vm.count = 97

    def run(seconds, finished=True):
        subprocess.run([binary, '--trial-profile', folder, str(seconds), str(int(finished))],
                       env=env, check=True)
        assert other.stat().st_mtime == 100 and other.read_bytes() == original

    run(100, False)
    assert not target.exists()
    best = 3000000
    for seconds, improves in [(125.375, True), (125.37, False), (130, False), (105.25, True)]:
        oracle.observe(vm, ENTRY, mode=2, best=best, time=seconds, track=0, index=vm.count, cw=0x37f)
        run(seconds)
        assert any(call[0] == '_File_Write' for call in oracle.calls) == improves
        if improves:
            expected = bytes(vm.uc.mem_read(IMAGE, SIZE))
            best = int.from_bytes(expected[4:6], 'little', signed=True)
            os.utime(target, (100, 100))
        else:
            assert target.stat().st_mtime == 100
        assert target.read_bytes() == expected
    print('Native trial exit, restart, tie, slower time and replacement matched Windows writes')


def live_trial(folder, windows_capture=None):
    binary = ROOT / 'port/build-san/rd_sdl_tests'
    env = dict(os.environ, SDL_VIDEO_DRIVER='dummy', SDL_AUDIO_DRIVER='dummy')
    profile = folder / 'profile'
    capture = folder / 'poses.bin'
    target = profile / 'GHOSTS/MOOSEJAW.GST'
    args = [binary, '--live-trial', profile, ROOT / 'build/port-assets/data', capture]
    route = 'drive'
    if windows_capture:
        profile.mkdir(parents=True)
        shutil.copyfile(windows_capture / 'starting-settings.btz', profile / 'IGN_WIN.BTZ')
        route = 'drive-saved'
    output = subprocess.check_output([*args, route], env=env, text=True)
    car, track, seconds, count = output.split()
    car, track, seconds, count = int(car), int(track), float(seconds), int(count)
    assert track == 0 and 0 < count < 21600 and seconds > 0
    actual = target.read_bytes()
    saved_car, saved_track, _, name = struct.unpack_from('<3h4s', actual)
    assert (saved_car, saved_track) == (car, track)
    if windows_capture:
        original = (windows_capture / 'MOOSEJAW.GST').read_bytes()
        original_car, original_track, _, original_name = struct.unpack_from('<3h4s', original)
        assert (car, track, name) == (original_car, original_track, original_name), (
            (car, track, name), (original_car, original_track, original_name))
    else:
        assert name == b'BAN\0'
    oracle = Save()
    vm = CaptureBuffer(oracle.engine(None), capture.read_bytes())
    vm.count = count
    original_write = vm.write

    def player_write(address, data):
        # The shared Windows save fixture supplies car 9. Use the live car.
        original_write(address, struct.pack('<i', car) if address == PLAYER else data)

    vm.write = player_write
    oracle.observe(vm, ENTRY, best=3000000, time=seconds, track=track, index=count,
                   name=name.rstrip(b'\0'), cw=0x37f)
    assert any(call[0] == '_File_Write' for call in oracle.calls)
    assert actual == bytes(vm.uc.mem_read(IMAGE, SIZE))
    print(f'Matched {len(actual)} Windows ghost-save bytes from {count} poses in a complete SDL trial '
          f'(car {car}, {seconds:.3f} seconds).')
    os.utime(target, (100, 100))
    subprocess.run([*args, 'reload'], env=env, check=True)
    assert target.stat().st_mtime == 100 and target.read_bytes() == actual


def reload_windows_trial(folder, capture):
    """Check a complete Windows Time Trial file in a fresh native process."""
    drive = json.loads((capture / 'drive.json').read_text())
    assert drive['mode'] == 2 and not drive['split'] and drive['track'] == 0
    assert drive['results']['scalars']['g_PlayerCarChoice'] == 1
    assert drive['menu_after_save']['scalars']['g_gameInRace'] == 0
    assert drive['menu_after_save']['scalars']['g_raceExitRequested'] == 2
    crossings = {}
    frozen_cursors = set()
    with (capture / 'frames.ndjson').open() as trace:
        for line in trace:
            row = json.loads(line)
            if row['site'] != 'Race_RenderViewportFrame_return':
                continue
            state = row['scalars']
            if not state['g_gameInRace'] or state['g_IsAttractDemoMode']:
                continue
            if state['g_RaceTimer_P2'] < 0:
                crossings.setdefault(row['racers'][0]['laps'], state['g_raceTime'])
            if state['g_raceTrialLimitFlag']:
                assert state['ghost_disabled'] == 0
                frozen_cursors.add(state['ghost_cursor'])
    assert sorted(crossings) == [0, 1, 2, 3]
    assert crossings[1] < crossings[2] < crossings[3]
    count, = frozen_cursors
    assert 0 < count < 21600
    image = (capture / 'MOOSEJAW.GST').read_bytes()
    assert len(image) == SIZE and image[-2:] == bytes(2)
    car, track, centiseconds = struct.unpack_from('<3h', image)
    assert track == 0 and 0 <= car < 11
    assert centiseconds == int(Fraction(crossings[3]) * 100)
    end = 10 + count * 14
    expected_tail = (image[end - 14:end - 2] + bytes(2)) * (21600 - count)
    assert image[end:-2] == expected_tail

    target = folder / 'GHOSTS/MOOSEJAW.GST'
    target.parent.mkdir(parents=True)
    shutil.copyfile(capture / 'race-settings.btz', folder / 'IGN_WIN.BTZ')
    target.write_bytes(image)
    os.utime(target, (100, 100))
    binary = ROOT / 'port/build-san/rd_sdl_tests'
    env = dict(os.environ, SDL_VIDEO_DRIVER='dummy', SDL_AUDIO_DRIVER='dummy')
    subprocess.run([binary, '--live-trial', folder, ROOT / 'build/port-assets/data', folder / 'unused', 'reload'],
                   env=env, check=True)
    assert target.stat().st_mtime == 100 and target.read_bytes() == image
    print(f'Original Time Trial saved {centiseconds} centiseconds and {count} poses after laps {crossings}.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--windows-trial', type=Path, help='Independent Windows capture and its saved GST')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as folder:
        check(Path(folder))
        completion(Path(folder) / "trial")
        live_trial(Path(folder) / 'live', args.windows_trial)
        if args.windows_trial:
            reload_windows_trial(Path(folder) / 'windows-trial', args.windows_trial)
