"""Replay independently measured Windows and SDL clocks through the original timer and physics scheduler."""
import argparse
import json
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_HOOK_MEM_WRITE, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG

from replay_opening_clock import race_scalars
from replay_road import ROOT, STACK, STOP, load_target

TIMER, COORDINATOR = 0x420c00, 0x422680
TICK, TIMER_ACC, PHYSICS_ACC, TOGGLE = 0x49373c, 0x603ad0, 0x54f948, 0x5531b8


def sdl_clock(path):
    frames = {}
    with path.open() as trace:
        for line in trace:
            row = json.loads(line)
            frames.setdefault(row['updates'], row)
    first = frames[0]
    assert first['countdown'] == 0 and first['physics_steps'] == 0
    assert list(frames) == list(range(len(frames))), 'The SDL trace missed a race update'
    origin = first['time']
    times = [origin]
    green = False
    for i in range(1, len(frames)):
        row = frames[i]
        # Between updates the SDL socket can report a later poll timestamp
        # with the same race clock. Recover the accepted sample from seconds.
        sample = origin + round(row['seconds'] * 1000)
        assert 0 <= row['time'] - sample < 28
        times.append(sample)
        if row['countdown'] < 0 and not green:
            green = True
            origin = sample
    return times, list(frames.values())


def original_steps(times):
    pe = pefile.PE(data=load_target(ROOT)[1])
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    base = pe.OPTIONAL_HEADER.ImageBase
    cpu.mem_map(base, pe.OPTIONAL_HEADER.SizeOfImage)
    cpu.mem_write(base, pe.get_memory_mapped_image())
    cpu.mem_map(0x900000, 0x20000)
    cpu.mem_write(STOP, b'\xdd\x1d' + struct.pack('<I', STOP + 16))
    # With no racers the coordinator only needs the timer and accumulator.
    # Stub Race_RecalculateStandings, which has no effect on step counts.
    cpu.mem_write(0x440c90, b'\xc3')
    steps = 0

    def stepped(*_):
        nonlocal steps
        steps += 1

    def put(address, value, fmt='I'):
        cpu.mem_write(address, struct.pack('<' + fmt, value))

    def call(entry):
        put(STACK, STOP)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x037f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        cpu.emu_start(entry, STOP, count=10000)
        assert cpu.reg_read(UC_X86_REG_EIP) == STOP

    put(0x6192f0, 0)  # g_NumRacers
    put(0x527f6c, 0)   # g_gameMode
    put(TOGGLE, 0)
    put(PHYSICS_ACC, 0., 'd')
    put(TIMER_ACC, 0., 'd')
    put(TICK, times[0])
    call(TIMER)
    cpu.hook_add(UC_HOOK_MEM_WRITE, stepped, begin=TOGGLE, end=TOGGLE)
    for sample in times[1:]:
        put(TICK, sample)
        call(TIMER)
        cpu.emu_start(STOP, STOP + 6, count=1)
        delta, = struct.unpack('<d', cpu.mem_read(STOP + 16, 8))
        assert delta >= 1., (sample, delta)
        put(STACK + 4, delta, 'd')
        call(COORDINATOR)
        yield steps


def compare(windows_path, sdl_path):
    with windows_path.open() as trace:
        windows = [state for line in trace if (state := race_scalars(json.loads(line))) is not None]
    origin = windows[0]['g_nativeLastFrameTime'] - round(windows[0]['g_RaceTimer_P2'] / .036)
    win_times = [origin, *(row['g_nativeLastFrameTime'] for row in windows)]
    sdl_times, sdl_rows = sdl_clock(sdl_path)
    for name, times, expected in (
        ('Windows', win_times, [round((r['g_raceOrderingElapsedTime'] - r['g_physicsStepAccumulator']) * 2)
                                for r in windows]),
        ('SDL', sdl_times, [row['physics_steps'] for row in sdl_rows[1:]]),
    ):
        for i, (original, captured) in enumerate(zip(original_steps(times), expected, strict=True), start=1):
            assert original == captured, (name, i, times[i], original, captured)
        print(f'Original timer and coordinator matched {len(expected)} {name} updates from clock origin {times[0]} ms.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('windows_trace', type=Path)
    parser.add_argument('sdl_trace', type=Path)
    args = parser.parse_args()
    compare(args.windows_trace, args.sdl_trace)
