"""Compare AI selection, formatting and per-racer and per-model stores."""
from pathlib import Path
import struct
import sys

from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_READ, UC_PROT_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPTAG)

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, run_contract_v2
from table_init.contract import BASE, CANDIDATE, STACK, STOP, OriginalImage, digest, execute, read_word, row, words

ENTRY, SPRINTF = 0x4196a0, 0x4695c0
PLAYERS, RACERS, TUNING = 0x700010, 0x701010, 0x493960
DATA = dict(_g_NumRacers=0x6192f0, _g_pGamePlayers=0x552ffc, _g_pGameRacerStates=0x5daffc,
            _g_raceTrackStyle563CE8=0x563ce8, _g_raceAiPreferredModels=0x4997e0,
            _g_raceAiModelCodes=0x497200, _g_logStringFormat=0x4920e8,
            _g_raceAiTuningBase=0x479838, _g_raceAiTuningStyleStep=0x479830,
            _g_raceAiModelRankIndex=0x499a90, _g_raceAiRankAdjustments=0x499880,
            _g_trackSplineModelTuning=TUNING)


class Setup(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 547, '54dcf5466ac4d15212137747bb5e5f7a91e19b455d3928fd2f5167178d3c6c8a',
                         0x41d190, 0x41d28f, 5552, '1f47030f5bb4393daeb4419e9dfef990df08187fbb7debfa180f421a418b9456')

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(PLAYERS-16, b'\xa5'*0x26000, UC_PROT_READ | UC_PROT_WRITE)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {SPRINTF: self.format_name})
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        return vm

    def format_name(self, uc, pc, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        dest, fmt, src = struct.unpack('<III', uc.mem_read(sp+4, 12))
        name = bytes(uc.mem_read(src, 4))
        assert uc.mem_read(fmt, 3) == b'%s\0' and name[3] == 0
        self.trace.append(('sprintf', dest, fmt, src, name.hex()))
        self.vm.write(dest, name)
        uc.reg_write(UC_X86_REG_EAX, 3)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
        uc.reg_write(UC_X86_REG_ESP, sp+4)

    def store(self, uc, kind, address, width, value, data):
        if not STACK-256 <= address <= STACK-width:
            self.trace.append(('write', address, width, value & ((1 << (8*width))-1)))

    def observe(self, vm, entry, style, players, count):
        self.vm, self.trace = vm, []
        vm.reset()
        vm.write(STACK, words(STOP))
        vm.write(0x6192f0, words(count))
        vm.write(0x552ffc, words(PLAYERS))
        vm.write(0x5daffc, words(RACERS))
        vm.write(0x563ce8, words(style))
        for i, (model, kind) in enumerate(players):
            vm.write(PLAYERS+i*76, words(model, kind))
        e = vm.uc
        assert not execute(e, entry)
        assert e.reg_read(UC_X86_REG_FPTAG) == 0xffff
        if entry == ENTRY:
            assert sum(t[0] == 'sprintf' for t in self.trace) == sum(k == 1 for _, k in players)
        return dict(accesses=self.trace, final=dict(control=e.reg_read(UC_X86_REG_FPCW),
                    records=digest(e.mem_read(PLAYERS-16, 0x26000)), tuning=digest(e.mem_read(TUNING-16, 824))))

    def compare(self, variants):
        original = self.engine(None)
        engines = {k: self.engine(code) for k, code in variants.items()}
        ai = (10, 1)
        cases = [('empty', 0, [], 0), ('negative', 0, [], -1)]
        for style in range(4):
            prefs = struct.unpack_from('<10I', self.image, 0x997e0+style*40)
            first, second, alt, next_alt = (prefs[i] for i in (0, 1, 5, 6))
            for label, players in [
                    ('all-ai', [ai]*8), ('reserved', [(i, i%2*2) for i in range(8)]),
                    ('ignored', [(first, -1), ai, (second, 3), ai]),
                    ('repeat', [(first, 0)] + [ai]*7),
                    ('restart', [(next_alt, 2), (alt, 0), ai, (first, 2), ai]),
                    ('two', [ai, (first, 0), ai, (second, 2), ai]),
                    ('duplicate', [(first, 2), ai, (first, 0), ai]),
                    ('native', [(first, 0), ai, (alt, 2)])]:
                cases.append((f'{label}-{style}', style, players, len(players)))
        return [row(label, self.observe(original, ENTRY, *args),
                    {k: self.observe(vm, CANDIDATE, *args) for k, vm in engines.items()})
                for label, *args in cases]


if __name__ == '__main__':
    run_contract_v2('ai-setup-v1', 'decomp/src/race_ai_setup.c', 'decomp/src/race_vehicle_setup.c',
                    '_Race_SetupVehicles', Path(__file__).with_name('caller.c'), Setup(),
                    {'negative': ('int32_t primary = 0, alternate = 5;', '5', '4')},
                    emulated_entry=CANDIDATE, targets={'_sprintf': SPRINTF}, data_targets=DATA)
