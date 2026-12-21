"""Check engine voice parameters against Windows and run races through the WAV sink."""
import os
from pathlib import Path
import random
import struct
import subprocess
import sys
import tempfile
import wave

from menu_timing import car_route, key_args

from replay_driving import ROOT, BINARY, ENTER, DOWN, RIGHT

sys.path.insert(0, str(ROOT / 'tests'))
from race_control_voice_batch.run_engine import EngineVoiceOracle, VOICES


def voices():
    oracle = EngineVoiceOracle()
    vm = oracle.engine(None)
    rng = random.Random(450)
    inputs, expected = [], []
    pitch = [11025, 32001]
    for i in range(300):
        x, z, lx, lz = (rng.randrange(-1500, 1500) for _ in range(4))
        split, mute, rpm = i % 2, int(i % 7 == 0), rng.randrange(110)
        inputs.append(f'{x} {z} {lx} {lz} {rpm} {split} {mute}')
        oracle.observe(vm, True, active=1, leader=0, split=split, mute=mute,
                       pos=(x, z), lpos=(lx, lz), rpm=rpm)
        ref = []
        for k in range(2):
            volume, frequency = struct.unpack('<2i', vm.uc.mem_read(VOICES + 36*k + 12, 8))
            if not mute:
                pitch[k] = frequency
            ref.extend([volume, pitch[k]])
        expected.append(ref)
    result = subprocess.run([BINARY.with_name('rd_audio_tests'), '--race-voices'],
                            input='\n'.join(inputs), text=True, capture_output=True, check=True)
    for case, ref, line in zip(inputs, expected, result.stdout.splitlines(), strict=True):
        assert list(map(int, line.split())) == ref, (case, ref, line)
    print(f'Matched {len(inputs)} Windows engine voice pairs.')


def menu(folder):
    def cue(name, *taps):
        path = folder / (name + '.wav')
        keys = [item for key in taps for item in ('--tap', str(key))]
        subprocess.run([BINARY, '--no-music', '--ticks', '120', '--wav-out', path, *keys], check=True)
        with wave.open(str(path)) as wav:
            return wav.readframes(wav.getnframes())

    assert not any(cue('language', RIGHT, ENTER))
    move = cue('move', ENTER, DOWN)
    select = cue('select', ENTER, ENTER)
    assert any(move) and any(select) and move != select
    route = (ENTER, DOWN, DOWN, ENTER, ENTER)
    assert cue('locked', *route, RIGHT) != cue('options', *route)
    print('Checked silent language selection, movement, selection and locked difficulty feedback.')


def races(folder):
    def record(name, *args, taps=(ENTER,)*4):
        path = folder / (name + '.wav')
        keys = key_args(car_route(taps))
        subprocess.run([BINARY, '--no-music', '--ticks', '700', '--wav-out', path, *keys,
                        '--hold', '200', '380', '550', *args], check=True)
        with wave.open(str(path)) as wav:
            assert (wav.getframerate(), wav.getnchannels(), wav.getsampwidth()) == (44100, 2, 2)
            assert wav.getnframes() == 700 * 16 * 44100 // 1000
            pcm = wav.readframes(wav.getnframes())
            start = (2 if taps else 1) * 16 * 44100 // 1000
            assert not any(pcm[:start*4])
            assert pcm[0::4] == pcm[2::4] and pcm[1::4] == pcm[3::4]
            return pcm

    settings = folder / 'settings.btz'
    normal = record('normal', '--settings-out', settings)
    assert any(normal) and normal == record('repeat')
    turbo = record('boost', '--hold', '54', '440', '450')
    assert normal[:440*16*44100//1000*4] == turbo[:440*16*44100//1000*4] and normal != turbo
    data = bytearray(settings.read_bytes())
    data[0xff] = 0
    settings.write_bytes(data)
    assert not any(record('mute', '--settings-in', settings))
    assert any(record('split', taps=(ENTER, DOWN, ENTER, ENTER, ENTER, RIGHT, ENTER, RIGHT, RIGHT, ENTER)))
    assert any(record('trial', '--race-ghost', ROOT / 'build/ghosts/original/MOOSEJAW.GST', taps=()))
    print('Verified deterministic stereo race audio, boost, mute, split screen and time trial.')


if __name__ == '__main__':
    voices()
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        menu(Path(tmp))
        races(Path(tmp))
