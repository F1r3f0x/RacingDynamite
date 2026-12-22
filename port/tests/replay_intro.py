"""Compare the live intro's indexed frames to the Windows CDP routines."""
import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import wave

from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP
from replay_driving import ROOT, BINARY

sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from menu_page_key.oracle import Oracle, PREVIEW
from menu_cdp.contract import CdpOracle, FRAME, OPEN, PIXELS, STREAM
from table_init.contract import STACK, STOP, words


def checksum(data):
    value = 0
    for byte in data:
        value = (value * 31 + byte) & 0xffffffff
    return value


def reference():
    vm = CdpOracle(ROOT, None, 0).mapped((STREAM,), None)
    vm.mem_map(STREAM, 4096)
    vm.mem_map(PIXELS, 65536)
    source = 0x760000
    vm.mem_map(source, 0x100000)
    for name in ('IGN1', 'IGN2', 'IGN3_0', 'IGN3_1', 'IGN3_2', 'IGN3_3'):
        data = (ROOT / f'build/port-assets/data/BALTAZAR/DATA/{name}.CDP').read_bytes()
        vm.mem_write(source, data)
        vm.mem_write(STREAM, words(source, PIXELS))
        count, = struct.unpack_from('<H', data, 6)
        for i in range(count + 1):
            vm.reg_write(UC_X86_REG_ESP, STACK)
            vm.emu_start(FRAME if i else OPEN, STOP, count=2500000)
            assert vm.reg_read(UC_X86_REG_EIP) == STOP
            if i:
                yield name, i, checksum(vm.mem_read(PIXELS, 64000)), checksum(data[16:784])


def playback(folder, name, *args):
    trace, audio = folder / (name + '.jsonl'), folder / (name + '.wav')
    subprocess.run([BINARY, '--intro', '--no-music', '--trace-out', trace, '--wav-out', audio, *args], check=True)
    with wave.open(str(audio)) as stream:
        pcm = stream.readframes(stream.getnframes())
    return [json.loads(line) for line in trace.read_text().splitlines()], pcm


def main(folder):
    for ms in (16, 17, 33, 100, 300):
        result = subprocess.check_output([BINARY.with_name('rd_camera_tests'), '--intro-step', str(ms)])
        elapsed, phase, count = .01, 0., 0
        for tick, actual in enumerate(map(int, result.split()), 1):
            dt = min(10.8, (tick*ms)*.036 - ((tick-1)*ms)*.036)
            for step in [1.]*int(dt) + [dt-int(dt)]:
                elapsed += step
                if 28.8 < elapsed < 1278:
                    phase += step
                    if phase >= 2.393103448275862:
                        count += 1
                        phase -= 2.393103448275862
                        if count == 522:
                            elapsed = 1278.
            assert actual == (count if elapsed < 1335.6 else 0), (ms, elapsed, count, actual)
        assert elapsed >= 1335.6 and count in (521, 522)
        print(ms, 'ms intro step:', count, 'frames')
    rows, pcm = playback(folder, 'full')
    frames = {}
    for row in rows:
        if 'intro' in row:
            frames.setdefault(row['intro']['frame'], row)
    assert len(frames) == 523 and frames[0]['intro']['palette'] == 0
    for n, (clip, index, pixels, palette) in enumerate(reference(), 1):
        row = frames[n]
        key = 'final_frame_hash' if n == 522 else 'pixels'
        assert row['intro'][key] == pixels, (clip, index, row['tick'])
        if index >= 2 and 100 <= row['tick'] < 2168:
            assert row['intro']['palette'] == palette, (clip, index)
    assert n == 522 and frames[n]['tick'] == 2218
    assert 'intro' not in rows[-1] and rows[-1]['menu']['page'] == 23
    assert any(pcm) and not any(pcm[:49*16*44100//1000*4])
    early, silent = playback(folder, 'early', '--ticks', '96', '--hold', '28', '12', '15')
    assert early[12]['intro']['pixels'] == 0 and not any(silent)
    # Page 23 receives unbound keys too. An action of zero still consumes
    # the first flag and silences both movie voices before ordinary navigation.
    oracle = Oracle(ROOT)
    for scan in (30, 57):
        result = oracle.observe(None, dict(page=23, scan=scan, action=0, preview=86.4))
        assert result['final']['result'] == 0x441
        assert ['write', PREVIEW+4, 4, 0x4093f800] in result['accesses']
        calls = [event[1] for event in result['accesses'] if event[0] == 'call']
        assert calls == ['_Menu_UpdateCheatCodes', '_Gfx_SetPaletteNative',
                         '_Audio_ResolveVoiceHandle', '_Audio_ResolveVoiceHandle', '_Audio_SilenceOutputThunk']
        letter, audio = playback(folder, f'key{scan}', '--ticks', '260', '--hold', str(scan), '150', '154')
        assert letter[149]['intro']['pixels'] and not letter[150]['intro']['pixels']
        assert 'intro' not in letter[-1] and letter[-1]['menu']['page'] == 23
        assert any(audio) and not any(audio[155 * 16 * 44100 // 1000 * 4:])
    # Even with events supplied in reverse order, scan 30 skips and 208 moves down.
    pair, _ = playback(folder, 'pair', '--ticks', '260', '--hold', '208', '150', '151',
                       '--hold', '30', '150', '151')
    assert pair[150]['menu']['selection'] == pair[-1]['menu']['selection'] == 1
    # The skip lands exactly at the end of the key suppression interval.
    tail = oracle.observe(None, dict(page=23, scan=208, action=1, preview=1278.))
    assert tail['final']['result'] != 0x441 and not tail['final']['faults']
    fade, _ = playback(folder, 'fade', '--ticks', '260', '--hold', '57', '150', '151',
                       '--hold', '208', '151', '152')
    assert fade[150]['menu']['selection'] == 0 and fade[151]['menu']['selection'] == 1
    assert fade[-1]['menu']['selection'] == 1 and 'intro' not in fade[-1]
    # Navigate to a car and then a track while the fade is still active.
    route = [(9, 28, 18, 0), (13, 208, 18, 1), (17, 28, 17, 0), (24, 28, 15, 0),
             (31, 208, 15, 1), (40, 1, 17, 0), (60, 1, 18, 1), (68, 1, 23, 0)]
    args = [arg for tick, key, _, _ in route for arg in ('--hold', str(key), str(tick), str(tick+1))]
    driving, _ = playback(folder, 'driving', '--ticks', '115', '--hold', '30', '7', '8', *args)
    for tick, _, page, selected in route:
        row = driving[tick]
        assert 'intro' in row and (row['menu']['page'], row['menu']['selection']) == (page, selected)
    short, interrupted = playback(folder, 'skip', '--ticks', '350',
                                  '--hold', '28', '150', '154', '--hold', '28', '300', '302',
                                  '--hold', '28', '325', '327')
    assert short[150]['intro']['pixels'] == 0
    assert 'intro' not in short[260] and short[260]['menu']['page'] == 23
    assert short[324]['menu']['page'] == 23 and short[-1]['menu']['page'] == 18
    # One Enter dismisses credits silently. The next selects Single Player and has its own confirmation sound.
    _, only_skip = playback(folder, 'only_skip', '--ticks', '350', '--hold', '28', '150', '154')
    quiet, selection = (tick * 16 * 44100 // 1000 * 4 for tick in (155, 325))
    assert any(only_skip[:quiet]) and not any(only_skip[quiet:])
    assert interrupted[:selection] == only_skip[:selection] and any(interrupted[selection:])
    print('Matched 522 Windows intro frame hashes and checked palettes, audio, skip and menu return.')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as tmp:
        main(Path(tmp))
