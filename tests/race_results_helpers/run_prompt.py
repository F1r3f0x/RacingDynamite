"""Differential contract for Race_DrawResultsPrompt (results screen prompt & rows)."""
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP
from integer_edges.run import linked_body
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, digest, row, words
from windows_tracking import load_target

ENTRY = 0x43c3c0
EXTENT = 1347
BODY_HASH = '02e532b3fda472ac45ccb9d046edc4174c491ec05069f1719ef3360201b469c2'
RACERS = 0x710000
END = 0x720000
DATA = {
    '_g_NumRacers': 0x6192f0,
    '_g_SystemFonts': 0x552fd0,
    '_g_fonts': 0x63f2e4,
    '_g_gameHeight563C10': 0x563c10,
    '_g_gameMode527F6C': 0x527f6c,
    '_g_gameSavedSettings': 0x6393a0,
    '_g_gameSurfaceBuffer563DB0': 0x563db0,
    '_g_gameWidth553000': 0x553000,
    '_g_pGameColorLookup': 0x525e64,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pGameSurfaceBuffer563D40': 0x563d40,
    '_g_pShadeTable5DFE64': 0x5dfe64,
    '_g_raceHudResultHandles': 0x5286f4,
    '_g_raceNetworkState': 0x552f10,
    '_g_raceOrderingModeFlag553068': 0x553068,
    '_g_resultsContinue': 0x495860,
    '_g_resultsPlayAgain': 0x495698,
    '_g_resultsTitle': 0x495470,
    '_g_resultsWaitingHost': 0x4957a8,
    '_g_spriteRenderLookup': 0x63f2d8,
    '_g_variable5285C8': 0x5285c8,
    '_g_variable553280': 0x553280,
}
CALLS = {
    '_Menu_AddBackgroundNode': 0x401140,
    '_Menu_ClearBackgroundNodes': 0x4010f0,
    '_Menu_DrawBackground': 0x401190,
    '_Font_GetTextWidth': 0x4564d0,
    '_Font_DrawText': 0x456660,
    '_Gfx_ConfigureDispatch': 0x456cc0,
    '_Gfx_DrawDispatch': 0x456d20,
}


class ResultsPromptOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert digest(pe.get_data(ENTRY - BASE, EXTENT)) == BODY_HASH

    def _ret(self, uc, retval=0):
        esp = uc.reg_read(UC_X86_REG_ESP)
        ret = struct.unpack('<I', uc.mem_read(esp, 4))[0]
        uc.reg_write(UC_X86_REG_EIP, ret)
        uc.reg_write(UC_X86_REG_ESP, esp + 4)
        uc.reg_write(UC_X86_REG_EAX, retval)
        return esp

    def _cstr(self, uc, addr):
        return bytes(uc.mem_read(addr, 64)).split(b'\0', 1)[0].decode('latin1')

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(RACERS, bytes(END - RACERS), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        def mk(name):
            def h(uc, pc, size, data):
                esp = self._ret(uc, 12 if name == 'width' else 0)
                if name == 'width':
                    tp, f = struct.unpack('<Ii', uc.mem_read(esp + 4, 8))
                    self.events.append((name, self._cstr(uc, tp), f))
                elif name == 'drawtext':
                    tp, f, x, y = struct.unpack('<Iiii', uc.mem_read(esp + 4, 16))
                    self.events.append((name, self._cstr(uc, tp), f, x, y))
                elif name == 'cfg':
                    args = struct.unpack('<Iiiii', uc.mem_read(esp + 4, 20))
                    self.events.append((name, args))
                elif name == 'sprite':
                    hdl, pptr, fl = struct.unpack('<III', uc.mem_read(esp + 4, 12))
                    px, py = struct.unpack('<ii', uc.mem_read(pptr, 8))
                    self.events.append((name, hdl, px, py, fl))
                elif name == 'addbg':
                    args = struct.unpack('<5i', uc.mem_read(esp + 4, 20))
                    self.events.append((name, args))
                elif name == 'drawbg':
                    args = struct.unpack('<Ii', uc.mem_read(esp + 4, 8))
                    self.events.append((name, args))
                else:
                    self.events.append((name,))
            return h
        add_scoped_code_hooks(vm.uc, {
            0x4564d0: mk('width'),
            0x456660: mk('drawtext'),
            0x456cc0: mk('cfg'),
            0x456d20: mk('sprite'),
            0x401140: mk('addbg'),
            0x401190: mk('drawbg'),
            0x4010f0: mk('clrbg'),
        })
        return vm

    def observe(self, vm, original, *, net=0, mode=0, lang=0, num_racers=2, order=0):
        vm.reset()
        uc = vm.uc
        self.events = []
        vm.write(0x552f10, words(net))
        vm.write(0x527f6c, words(mode))
        vm.write(0x6393a0 + 0x593, words(lang))
        vm.write(0x6192f0, words(num_racers))
        vm.write(0x553280, words(num_racers))
        vm.write(0x553068, words(order))
        vm.write(0x5285c8, words(0))
        vm.write(0x552fd0, words(0, 1, 2, 3, 4, 5, 2, 3))
        vm.write(0x553000, words(320))
        vm.write(0x563c10, words(200))
        vm.write(0x525e64, words(0x710000))
        vm.write(0x5dfe64, words(0x710100))
        vm.write(0x563d40, words(0x710200))
        vm.write(0x5286f4, struct.pack('<6I', 10, 11, 12, 13, 14, 15))
        vm.write(0x5daffc, words(RACERS))
        vm.write(RACERS, bytes(18508 * 3))
        for i in range(num_racers):
            vm.write(RACERS + i * 18508 + 0x3a0, words(i + 1))
        vm.write(0x63f2e4, bytes(1600 * 4))
        vm.write(STACK, words(STOP, 0xbadf00d))
        faults = execute_reusable(uc, ENTRY if original else CANDIDATE)
        assert not faults
        assert uc.reg_read(UC_X86_REG_EIP) == STOP
        assert uc.reg_read(UC_X86_REG_ESP) == STACK + 4
        assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        return dict(
            final=dict(
                var5285c8=struct.unpack('<I', uc.mem_read(0x5285c8, 4))[0],
                lookup=struct.unpack('<I', uc.mem_read(0x63f2d8, 4))[0],
                fonts=digest(uc.mem_read(0x63f2e4, 1600 * 4)),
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
    yield 'waiting-host', dict(net=4, mode=0, lang=0, num_racers=0)
    yield 'play-again', dict(net=0, mode=1, lang=0, num_racers=2)
    yield 'continue-prompt', dict(net=0, mode=0, lang=2, num_racers=2)
    yield 'mode3-rows', dict(net=0, mode=3, lang=1, num_racers=2)
    yield 'ordering-extra-rows', dict(net=0, mode=1, lang=5, num_racers=2, order=1)


if __name__ == '__main__':
    oracle = ResultsPromptOracle()
    owner = 'decomp/src/race_results_helpers.c'
    run_contract_v2(
        'results-prompt-v1', owner, owner, '_Race_DrawResultsPrompt',
        Path(__file__).with_name('caller_prompt.c'), oracle,
        {'negative': ('g_variable5285C8 = 1;', '= 1;', '= 2;')},
        emulated_entry=CANDIDATE, data_targets=DATA, targets=CALLS,
        check_linked_hook=linked_body,
    )
