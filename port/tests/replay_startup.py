"""Replay the startup clock and diff the Windows hardware breakpoint stream."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from replay_driving import BINARY, ROOT, load_target, pefile
from replay_road import STACK, STOP
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EAX
import struct


def init_state():
    # Stub only media status and track discovery. Run the original startup
    # function, including both writes of the track lengths to the shake word.
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(pe.OPTIONAL_HEADER.ImageBase, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(pe.OPTIONAL_HEADER.ImageBase, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x10000)
    probe, tracks = 0x457b50, 0x457da0

    def write(address, value):
        cpu.mem_write(address, struct.pack('<I', value))

    def read(address):
        return struct.unpack('<I', cpu.mem_read(address, 4))[0]

    def service(vm, address, size, data):
        calls.append(address)
        if address == probe:
            write(0x50ef4c, int(count > 0))
        else:
            for i in range(1, count + 1):
                write(0x50f2cc + 4*i, 3000 + i)

    for address in (probe, tracks):
        cpu.mem_write(address, b'\xc3')
        cpu.hook_add(UC_HOOK_CODE, service, begin=address, end=address)
    output = subprocess.check_output([BINARY.with_name('rd_core_tests'), '--startup-media'], text=True)
    for count, line in zip((0, 1, 2, 3, 4, 7, 99, 0), output.splitlines(), strict=True):
        calls = []
        cpu.mem_write(0x50f2cc, bytes(600))
        write(0x639394, 2)
        write(0x5530dc, 0)
        write(0x4949e0, 0xffffffff)
        write(STACK, STOP)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(0x4184c0, STOP, count=1000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP and cpu.reg_read(UC_X86_REG_EAX) == 1
        assert calls == [probe] + [tracks] * bool(count)
        expected = [count, calls.count(probe), calls.count(tracks), read(0x639394), read(0x5530dc), read(0x4949e0)]
        assert list(map(int, line.split())) == expected, (line, expected)
    print('Matched eight Windows startup states including absent media and engine reuse')


def changes(folder):
    assets = ROOT / 'build/port-assets'
    (folder / 'music').symlink_to(assets / 'music', target_is_directory=True)
    toc = folder / 'toc.json'
    with subprocess.Popen([BINARY.with_name('rd_core_tests'), '--media-changes', toc],
                          stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True) as process:
        def request(command='poll'):
            print(command, file=process.stdin, flush=True)
            return list(map(int, process.stdout.readline().split()))

        assert request() == [0, 0, 0, 0, 0]
        toc.write_bytes((assets / 'toc.json').read_bytes())
        assert request() == [1, 8, 0, 127*4500, 1]
        playing = request('play')
        assert playing[:3] == [1, 8, 1] and playing[3] > 25690
        assert request() == playing[:4] + [0]
        toc.write_text(json.dumps(dict(kernel_toc=dict(leadout_frame=50000,
                            tracks=[dict(track=1, frame=150, type='data')]))))
        assert request() == [1, 1, 0, 127*4500, 1]
        toc.write_text('{')
        assert request()[:4] == [0, 0, 0, 0]
        toc.write_bytes((assets / 'toc.json').read_bytes())
        assert request('relaunch') == [1, 8, 0, 127*4500, 1]
        assert request('play')[:3] == [1, 8, 1]
        toc.unlink()
        assert request()[:4] == [0, 0, 0, 0]
        assert request('relaunch') == [0, 0, 0, 0, 0]
        process.stdin.close()
        assert process.wait(timeout=10) == 0
    print('Checked media insertion, uninterrupted playback, replacement, invalid table, removal and relaunch')



def main():
    init_state()
    baseline = ROOT / 'build/traces/baseline_original.ndjson'
    rows = [json.loads(line) for line in baseline.read_text().splitlines()]
    sites = {r['site'] for r in rows}
    assert sites == {'Game_ProcessFrame', 'Menu_Tick', 'Audio_CheckCDMediaPresent', 'Audio_InitCDTracks'}
    assert len(rows) >= 20 and rows[0]['site'] == 'Game_ProcessFrame'
    # Replay only environmental inputs. The final entry may be a frame start
    # before the next timer sample, in which case that sample is unobserved.
    samples = [r['scalars']['g_nativeLastFrameTime'] for r in rows if r['site'] == 'Menu_Tick']
    assert samples
    if rows[-1]['site'] == 'Game_ProcessFrame':
        samples.append(samples[-1])
    with tempfile.TemporaryDirectory(dir=os.environ['RACING_BUILD_SCRATCH']) as folder:
        changes(Path(folder))
        actual = Path(folder) / 'startup.ndjson'

        def compare(inputs, assets=ROOT / 'build/port-assets'):
            with actual.open('w') as output:
                subprocess.run([BINARY, '--startup-trace', assets],
                               input=json.dumps(inputs), stdout=output, text=True, check=True)
            result = subprocess.run([sys.executable, '-B', ROOT / 'tools/port_trace.py',
                                     'diff', baseline, actual], capture_output=True, text=True)
            report = json.loads(result.stdout)
            assert result.returncode == int(not report['match']), result.stderr
            return report

        inputs = dict(limit=len(rows), clock_ms=samples)
        aligned = compare(inputs)
        assert aligned['match'] and aligned['matched_ticks'] == len(rows), aligned
        print('Recorded clock and native headless CD backend', aligned)
        changed = compare(dict(inputs, clock_ms=[t + 1 for t in samples]))
        assert changed['first_divergence']['field'] == '$.scalars.g_nativeLastFrameTime', changed
        # Keep the recorded clock unchanged and independently vary the disc.
        assets = Path(folder)
        (assets / 'data').symlink_to(ROOT / 'build/port-assets/data', target_is_directory=True)
        toc = dict(leadout_frame=48649, tracks=[dict(track=1, frame=150, type='data'),
                                               dict(track=2, frame=25690, type='audio')])
        (assets / 'toc.json').write_text(json.dumps(dict(kernel_toc=toc)))
        changed = compare(inputs, assets)['first_divergence']
        assert changed['field'] == '$.scalars.g_cdTrackCount' and changed['actual'] == 2, changed
        print('Detected changed clock and disc track count')


if __name__ == '__main__':
    main()
