"""Compare confirmations and network end-of-race counters with Windows."""
from itertools import product
import struct
import subprocess

from replay_pause import BINARY, Hotkeys, SITES, read_word
from race_hotkeys.run import DATA, FIELDS
from game_state_dispatcher.run import DispatcherOracle, STACK, words
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_FPCW, UC_X86_REG_FPTAG

TEST = BINARY.with_name('rd_input_tests')


def confirmations():
    win = Hotkeys()
    vm = win.engine(None)
    cases = list(product(range(6), (2, 3, 4), (0, 1, 2), (0, 1), (0, 49, 77), range(8)))
    payload = bytearray()
    answers = (21, 36, 31, 31, 36, 24)
    inputs = []
    for language, network, prompt, mode, last, mask in cases:
        pending = int(bool(prompt or (mode and network != 4)))
        keys = (answers[language], 49, answers[(language + 2) % 6])
        held = {key for bit, key in enumerate(keys) if mask & (1 << bit)}
        inputs.append((pending, held))
        payload.extend(struct.pack('<16i', last, 0, pending, prompt, language, mode, network, 3, *([0]*8)))
        payload.extend(bytes(scan in held for scan in range(256)))
    raw = subprocess.check_output([TEST, '--confirmation'], input=payload)
    outputs = ('gameNetworkEventCode', 'gameQuittingPlayerIndex', 'gameHostQuitFlag',
               'gameHostRestartFlag', 'raceExitRequested', 'raceTrialLimitFlag', 'raceExitFlag',
               'IsAttractDemoMode')
    for case, (pending, held), actual in zip(cases, inputs, struct.iter_unpack('<16i', raw), strict=True):
        language, network, prompt, mode, last, mask = case
        win.observe(vm, SITES[0], held, language=language, network=network, prompt=prompt,
                    pending=pending, paused=int(bool(prompt)),
                    phase=4, mode=mode, last=last, credits=3, choice=1)
        expected = [read_word(vm.uc, FIELDS[key]) for key in ('last', 'pending', 'prompt', 'credits')]
        expected.extend(read_word(vm.uc, DATA['_g_' + key]) for key in outputs)
        got = [actual[i] for i in (0, 2, 3, *range(7, 16))]
        assert got == expected, (case, got, expected)
    print(f'Matched {len(cases)} Windows confirmation key combinations')


def counters():
    win = DispatcherOracle()
    vm = win.engine(None)
    cpu = vm.uc
    flags = [win.data['_g_' + key] for key in ('gameHostQuitFlag', 'gameHostRestartFlag',
                                              'raceExitFlag', 'raceExitRequested')]
    values = (0, 1, 2, 28, 29, 30, 31)
    cases = list(product(values, values, (1, 1.25, 1.999, 2, 2.999, 10, 29.75, 30)))
    lines = subprocess.check_output([TEST, '--host-ticks'], text=True,
                                    input=''.join(f'{q} {r} {d}\n' for q, r, d in cases))
    for case, line in zip(cases, lines.splitlines(), strict=True):
        quit_time, restart, delta = case
        vm.reset()
        for address, value in zip(flags, (quit_time, restart, 0, 0), strict=True):
            vm.write(address, words(value))
        vm.write(win.data['_g_raceDeltaTime'], struct.pack('<d', delta))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.reg_write(UC_X86_REG_FPCW, 0x37f)
        cpu.reg_write(UC_X86_REG_FPTAG, 0xffff)
        # After Race_UpdateCountdown, up to the multiplayer check. Run both
        # original x87 conversions in the locked dispatcher image.
        cpu.emu_start(0x41747a, 0x4174e8, count=500)
        assert cpu.reg_read(UC_X86_REG_EIP) == 0x4174e8
        q, r, exit_flag, request = (read_word(cpu, addr) for addr in flags)
        assert list(map(int, line.split())) == [q, r, request if exit_flag else -1], (case, line)
    print(f'Matched {len(cases)} Windows host countdown updates')


if __name__ == '__main__':
    counters()
    confirmations()
