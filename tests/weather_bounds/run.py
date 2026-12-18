"""Compare live weather gates, per-view writes and invalid racer accesses."""
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from port_leaf_contract import check_linked_call
from table_init.contract import (BASE, CANDIDATE, STACK, STOP, PRESERVED, VALUES,
                                 OriginalImage, read_word, row, words)

ENTRY, POSITION, GUARD = 0x434580, 0x710364, 0x720000
TYPE, TRACK, ACTIVE, RACERS, SPLIT, FLAGS = 0x553774, 0x552fc4, 0x5285c0, 0x5daffc, 0x55306c, 0x552f30
DATA = dict(_g_WeatherType=TYPE, _g_CurrentTrackIndex=TRACK, _g_ActiveVehicleIndex=ACTIVE,
            _g_pGameRacerStates=RACERS, _g_IsSplitScreen=SPLIT, _g_WeatherActive=FLAGS)


def fixtures():
    for weather, track, lo, hi in ((1, 0, 45, 120), (3, 1, 0, 30), (2, 4, 28, 100)):
        for index, split in ((0, 0), (1, 1), (1, 0), (1, 2), (2, 1), (-1, 1), (1 << 30, 0)):
            for pos in sorted({-2**31, 2**31-1, 0} | {
                    sign*(edge+d) for edge in (lo, hi) for d in (-1, 0, 1) for sign in (-1, 1)}):
                yield weather, track, index, split, pos, 'normal'
        for index in (0, 1):
            for mode in ('alias', 'redirect', 'switch-track', 'switch-type', 'switch-view'):
                yield weather, track, index, 1, lo+1, mode
        yield weather, track, 0, 0, 0, 'fault'
        yield weather, track+1, 0, 0, 0, 'skip'
    for weather in (-1, 0, 4):
        yield weather, 0, 0, 1, 50, 'skip'


class Weather(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 703,
                         '5065ac8fda911b620a9f3c990a45114d8db3a7db04759f31540770b672c92425',
                         0x4172b0, 0x417787, 2664,
                         'cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614987f2')

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(0x70b000, bytes(0xa000), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        for hook, op in ((UC_HOOK_MEM_READ, 'read'), (UC_HOOK_MEM_WRITE, 'write')):
            vm.uc.hook_add(hook, self.access, op, begin=BASE, end=GUARD-1)
        return vm

    def access(self, uc, kind, address, width, value, op):
        assert width == 4
        if op == 'read':
            value = read_word(uc, address)
        self.trace.append((op, address, value))
        if op == 'write' and self.change:
            target, replacement = self.change
            self.vm.write(target, words(replacement))
            self.change = None

    def observe(self, vm, entry, weather, track, index, split, pos, mode):
        vm.reset()
        uc = vm.uc
        self.vm, self.trace = vm, []
        offset = index*0x484c + 0x364
        field = POSITION
        if mode == 'alias':
            field = FLAGS + 4*index
        elif mode in ('fault', 'skip'):
            field = GUARD
        self.change = {'redirect': (RACERS, POSITION+4-offset), 'switch-track': (TRACK, 9),
                       'switch-type': (TYPE, 0), 'switch-view': (ACTIVE, 1-index)}.get(mode)
        for address, value in ((STACK, STOP), (TYPE, weather), (TRACK, track), (ACTIVE, index),
                               (SPLIT, split), (RACERS, field-offset), (FLAGS, 17), (FLAGS+4, 19)):
            vm.write(address, words(value))
        if field != GUARD:
            vm.write(field, words(pos))
        faults = execute_reusable(uc, entry)
        assert bool(faults) == (mode == 'fault'), (mode, faults, self.trace)
        if faults:
            assert faults[0][1:] == (GUARD, 4)
        else:
            assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        state = [read_word(uc, a) for a in (*DATA.values(), FLAGS+4, POSITION, POSITION+4)]
        return dict(final=dict(faults=faults, state=state), accesses=self.trace)

    def compare(self, variants):
        retail = self.engine(None)
        engines = {k: self.engine(code) for k, code in variants.items()}
        cases = []
        for args in fixtures():
            original = self.observe(retail, ENTRY, *args)
            outcomes = {k: self.observe(vm, CANDIDATE, *args) for k, vm in engines.items()}
            cases.append(row(str(args), original, outcomes))
        return cases


def linked(image, path, body, owner, *args):
    return check_linked_call(image, path, body, (image.parent / 'driver.obj').read_bytes(), *args)


if __name__ == '__main__':
    owner = 'decomp/src/race_weather_bounds.c'
    run_contract_v2('weather-bounds-v1', owner, owner, '_main',
                    Path(__file__).with_name('caller.c'), Weather(),
                    {'negative': ('if (position > 45 && position < 120)', '45', '46')},
                    emulated_entry=CANDIDATE, data_targets=DATA, check_linked_hook=linked)
