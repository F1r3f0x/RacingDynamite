"""Differential contract for Race_UpdateElimination (race elimination check)."""
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from font_scan.contract import FTOL, locked_conversion
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, row, words
from windows_tracking import load_target

ENTRY = 0x423620
EXTENT = 1144
BODY_HASH = '19737016d8c964ada391f0e87f7a762317c5e36d264661b967868019859b671d'
PUBLISH = 0x434380
SOUND = 0x43e710
NOTIFY = 0x441170
LOG = 0x45b5c0
SPRINTF = 0x4695c0
RACERS = 0x710000
PLAYERS = 0x720000
END = 0x722000
SCRATCH = 0x639330
DATA = {
    '_g_CinematicCameraAngleState': 0x563d20,
    '_g_IsSplitScreen': 0x55306c,
    '_g_NumRacers': 0x6192f0,
    '_g_RaceTimer': 0x54f980,
    '_g_gameNetworkEventCode': 0x54f97c,
    '_g_gameQuittingPlayerIndex': 0x54f9a8,
    '_g_gameSavedSettings': 0x6393a0,
    '_g_leaderDebounceTimer4949A8': 0x4949a8,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_raceEliminationEnglish': 0x499220,
    '_g_raceEliminationFrench': 0x4991d0,
    '_g_raceEliminationGerman': 0x499208,
    '_g_raceEliminationItalian': 0x4991fc,
    '_g_raceEliminationLogFormat': 0x49922c,
    '_g_raceEliminationSpanish': 0x4991ec,
    '_g_raceEliminationSpawnScale': 0x479b20,
    '_g_raceEliminationSwedish': 0x4991e0,
    '_g_raceNetworkState': 0x552f10,
    '_g_raceParticleScratch': SCRATCH,
    '_g_resetEliminationCount527F24': 0x527f24,
    '_g_resetShake527F40': 0x527f40,
    '_g_variable553280': 0x553280,
}
CALLS = {
    '_Log_Printf': LOG,
    '_Race_AddNotification': NOTIFY,
    '_Race_PlaySpatialSound': SOUND,
    '__ftol': FTOL,
    '_sprintf': SPRINTF,
    '_Race_PublishSceneryParticle': PUBLISH,
}


class EliminationOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert digest(pe.get_data(ENTRY - BASE, EXTENT)) == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(RACERS, bytes(END - RACERS), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {
            PUBLISH: self.on_publish,
            SOUND: self.on_sound,
            NOTIFY: self.on_notify,
            LOG: self.on_log,
        })
        return vm

    def _ret(self, uc):
        esp = uc.reg_read(UC_X86_REG_ESP)
        ret = struct.unpack('<I', uc.mem_read(esp, 4))[0]
        uc.reg_write(UC_X86_REG_EIP, ret)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)
        return esp

    def on_publish(self, uc, pc, size, data):
        esp = self._ret(uc)
        ptr = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
        self.events.append(('pub', bytes(uc.mem_read(ptr, 32)).hex()))

    def on_sound(self, uc, pc, size, data):
        esp = self._ret(uc)
        args = struct.unpack('<7I2f', uc.mem_read(esp + 4, 36))
        self.events.append(('snd', args))

    def on_notify(self, uc, pc, size, data):
        esp = self._ret(uc)
        tptr, p1, p2, p3 = struct.unpack('<Iiii', uc.mem_read(esp + 4, 16))
        text = bytes(uc.mem_read(tptr, 100)).split(b'\0', 1)[0].decode('latin1')
        self.events.append(('notify', text, p1, p2, p3))

    def on_log(self, uc, pc, size, data):
        esp = self._ret(uc)
        fmt, v, f, b = struct.unpack('<Iii d', uc.mem_read(esp + 4, 20))
        self.events.append(('log', v, f, b))

    def observe(self, vm, original, *, scores=(10, 5), done=(0, 0), blow=(0.0, 0.0),
                split=0, net_state=0, net_event=0, quit_idx=0, lang=0,
                rem_count=2, timer=5.0):
        vm.reset()
        uc = vm.uc
        self.events = []
        n = len(scores)
        vm.write(0x6192f0, words(n))
        vm.write(0x55306c, words(split))
        vm.write(0x552f10, words(net_state))
        vm.write(0x54f97c, words(net_event))
        vm.write(0x54f9a8, words(quit_idx))
        vm.write(0x6393a0 + 0x593, words(lang))
        vm.write(0x527f24, words(rem_count))
        vm.write(0x553280, words(0))
        vm.write(0x527f40, words(11, 22, 33, 44))
        vm.write(0x563d20, words(0))
        vm.write(0x4949a8, words(0))
        vm.write(0x54f980, struct.pack('<d', timer))
        vm.write(0x5daffc, words(RACERS))
        vm.write(0x552ffc, words(PLAYERS))
        vm.write(SCRATCH, b'\x5a' * 100)
        vm.write(RACERS, bytes(18508 * 3))
        vm.write(PLAYERS, bytes(76 * 3))
        for i in range(n):
            r = RACERS + i * 18508
            vm.write(r + 0x374, words(scores[i]))
            vm.write(r + 0x528, words(done[i]))
            vm.write(r + 0x39c, words(1000 + i))
            vm.write(r + 0x60c, struct.pack('<d', blow[i]))
            vm.write(PLAYERS + i * 76 + 0x3c, f'P{i}\0'.encode('ascii'))
        vm.write(STACK, words(STOP, 0xbadf00d))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert not faults
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
        return dict(
            final=dict(
                racers=digest(uc.mem_read(RACERS, 18508 * 3)),
                scratch=digest(uc.mem_read(SCRATCH, 100)),
                timer=uc.mem_read(0x54f980, 8).hex(),
                cam=struct.unpack('<I', uc.mem_read(0x563d20, 4))[0],
                debounce=struct.unpack('<I', uc.mem_read(0x4949a8, 4))[0],
                shake=uc.mem_read(0x527f40, 16).hex(),
                rem=struct.unpack('<I', uc.mem_read(0x527f24, 4))[0],
                var553280=struct.unpack('<I', uc.mem_read(0x553280, 4))[0],
                net_evt=struct.unpack('<I', uc.mem_read(0x54f97c, 4))[0],
                quit_idx=struct.unpack('<I', uc.mem_read(0x54f9a8, 4))[0],
            ),
            accesses=self.events,
        )

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for label, args in fixtures():
            orig = self.observe(retail, True, **args)
            outcomes = {k: self.observe(vm, False, **args) for k, vm in engines.items()}
            cases.append(row(label, orig, outcomes))
        return cases


def fixtures():
    yield 'no-candidate-tied', dict(scores=(10, 10))
    yield 'elim-racer-1', dict(scores=(10, 5))
    yield 'elim-racer-0', dict(scores=(5, 10))
    yield 'elim-racer-1-split', dict(scores=(10, 5), split=1)
    yield 'elim-3-racers-no-finish', dict(scores=(10, 10, 5), done=(0, 0, 0), blow=(0.0, 0.0, 0.0), rem_count=3)
    yield 'elim-already-blown', dict(scores=(10, 5), blow=(0.0, 1.0))
    yield 'elim-net-host-3', dict(scores=(10, 5), net_state=3)
    yield 'elim-net-quit-4', dict(scores=(10, 10), net_state=4, net_event=3, quit_idx=1)
    for lang in range(6):
        yield f'elim-lang-{lang}', dict(scores=(10, 5), lang=lang)


if __name__ == '__main__':
    oracle = EliminationOracle()
    owner = 'decomp/src/race.c'
    run_contract_v2(
        'race-elimination-check-v1', owner, owner, '_Race_UpdateElimination',
        Path(__file__).with_name('caller_elim.c'), oracle,
        {'negative': ('*(int32_t *)(racer + 0x354) = 1;', '0x354) = 1;', '0x354) = 2;')},
        emulated_entry=CANDIDATE, data_targets=DATA, runtime=oracle.runtime,
        targets=CALLS, check_linked_hook=linked_body,
    )
