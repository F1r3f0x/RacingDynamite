"""Check the changed-car mesh, live header reads and publication calls."""
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)
from font_scan.contract import FTOL, locked_conversion
from port_harness_v2 import (ReusableEmulator, add_scoped_code_hooks, execute_reusable,
                             run_contract_v2)
from table_init.contract import (BASE, CANDIDATE, STACK, STOP, PRESERVED, VALUES,
                                 OriginalImage, digest, read_word, row, words)

from port_leaf_contract import check_linked_call

ENTRY, SET, SOUND, LOG = 0x4269a0, 0x447070, 0x43e710, 0x45b5c0
PLAYERS, MODELS, DESC, RACERS = 0x552ffc, 0x5db000, 0x5db02c, 0x5daffc
SCRATCH, ERROR, SCALE = 0x603ae0, 0x499248, 0x479d60
PLAYER, MODEL, CAR, END = 0x710000, 0x710100, 0x710300, 0x711000
CALLS = dict(__ftol=FTOL, _Lisa_SetDynamicObjectMesh=SET, _Log_Printf=LOG,
             _Race_PlaySpatialSound=SOUND)
DATA = dict(_g_pGamePlayers=PLAYERS, _g_ghostCarModels5DB000=MODELS,
            _g_pRaceCarDescriptors5DB02C=DESC, _g_pGameRacerStates=RACERS,
            _g_raceChangedCarMeshScratch=SCRATCH, _g_raceRoadResetMeshError=ERROR,
            _g_raceChangedMeshScaleX=SCALE, _g_raceChangedMeshScaleY=SCALE+8,
            _g_raceChangedMeshScaleZ=SCALE+16)


class Mesh(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 403,
                         'ccbdfb8563cea47716de63d047deff5f17d25485059aefb89ec4c9f5d3b58882',
                         0x422be0, 0x422bf7, 48,
                         '1e651d8c516ae55b1aec38ae7ccb9e436e99790e7c83c23d7c6148b75cc3cfd2')
        assert digest(self.image[0x264b0:0x264ec]) == '32c3036142a62bbdbe738b348ca6f138ef1106a41412cba01380bbfaa2e7484c'
        assert self.image[ERROR-BASE:ERROR-BASE+31] == b'Error while changing car mesh\n\0'
        assert self.image[SCALE-BASE:SCALE-BASE+24] == struct.pack('<3d', 1.2, .2, 1.6)
        self.runtime = locked_conversion(ROOT, self.image)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(PLAYER, bytes(END-PLAYER), UC_PROT_ALL)])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {pc: self.boundary for pc in (SET, LOG, SOUND, FTOL+38)})
        for hook, op in ((UC_HOOK_MEM_READ, 'read'), (UC_HOOK_MEM_WRITE, 'write')):
            vm.uc.hook_add(hook, self.access, op, begin=BASE, end=END-1)
        return vm

    def access(self, uc, kind, address, width, value, op):
        if op == 'read':
            value = int.from_bytes(uc.mem_read(address, width), 'little')
        self.trace.append((op, address, width, value))
        if op == 'write':
            self.stores += 1
            if self.mode == 'shrink' and self.stores == 1:
                self.vm.write(MODEL+4, words(-1))
            if self.mode == 'grow' and self.stores == 2:
                self.vm.write(MODEL, words(3))
            if self.mode == 'stop-scale' and self.stores == 9:
                self.vm.write(MODEL, words(1))

    def boundary(self, uc, pc, size, data):
        if pc == FTOL+38:
            self.trace.append(('ftol', uc.reg_read(UC_X86_REG_EAX), uc.reg_read(UC_X86_REG_EDX)))
            return
        sp = uc.reg_read(UC_X86_REG_ESP)
        args = [read_word(uc, sp+4+4*i) for i in range({SET: 7, LOG: 1, SOUND: 9}[pc])]
        self.calls.append((pc, args))
        self.trace.append(('call', pc, args))
        if pc == LOG:
            self.vm.write(RACERS, words(self.base+32))
        uc.reg_write(UC_X86_REG_EAX, self.error & 0xffffffff if pc == SET else 123)
        uc.reg_write(UC_X86_REG_ECX, 0xdeadcafe)
        uc.reg_write(UC_X86_REG_EDX, 0x12345678)
        uc.reg_write(UC_X86_REG_ESP, sp+4)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

    def observe(self, vm, entry, mode, index=1, vertices=2, faces=0, error=0, cw=0x37f,
                xyz=(5, -19, 17), x=-3.75, z=123.875):
        vm.reset()
        uc = vm.uc
        self.vm, self.mode, self.error = vm, mode, error
        self.trace, self.calls, self.stores = [], [], 0
        self.base = CAR-index*0x484c
        dest = (SCRATCH+8000*index) & 0xffffffff
        src = {'alias': dest, 'overlap': dest+4, 'guard': END-12}.get(mode, MODEL)
        uc.reg_write(UC_X86_REG_FPCW, cw)
        for addr, val in ((PLAYERS, PLAYER-76*index), (PLAYER, 10), (MODELS+40, src),
                          (DESC, 0x712000), (RACERS, self.base)):
            vm.write(addr, words(val))
        vm.write(STACK, words(STOP, index))
        vm.write(CAR, struct.pack('<6d', x, 0, z, -99.9, 0, 77.75))
        vm.write(dest-4, b'\xa5'*132)
        payload = words(vertices, faces, *xyz, -8, 21, -10, *range(22))
        vm.write(src, payload[:12] if mode == 'guard' else payload)
        faults = execute_reusable(uc, entry)
        assert bool(faults) == (mode == 'guard')
        if faults:
            assert faults[0][1:] == (END, 4)
        else:
            assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert uc.reg_read(UC_X86_REG_FPCW) == cw and uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
            assert not uc.reg_read(UC_X86_REG_FPSW) & 0x3800
            assert [pc for pc, args in self.calls] == ([SET, LOG, SOUND] if error else [SET, SOUND])
        return dict(final=dict(faults=faults, calls=self.calls, mesh=uc.mem_read(dest-4, 132).hex(),
                               racer=read_word(uc, RACERS)), accesses=self.trace)

    def compare(self, variants):
        retail = self.engine(None)
        engines = {k: self.engine(code) for k, code in variants.items()}
        cases = []
        for mode, args in fixtures():
            original = self.observe(retail, ENTRY, mode, **args)
            outcomes = {k: self.observe(vm, CANDIDATE, mode, **args) for k, vm in engines.items()}
            cases.append(row(mode+str(args), original, outcomes))
        return cases


def fixtures():
    for mode in ('alias', 'overlap', 'guard', 'grow', 'shrink', 'stop-scale'):
        yield mode, {}
    for index in (0, 1, -1, 0x40000002, -2**31):
        for vertices, faces in ((0, 0), (0, 2), (2, 1), (-1, 0), (1, -1), (2, 0x40000000)):
            for error in (0, 1, -1):
                yield 'header', dict(index=index, vertices=vertices, faces=faces, error=error)
    for precision in (0, 2, 3):
        for rounding in range(4):
            cw = 0x7f | precision << 8 | rounding << 10
            for value in (-2**31, -5, 0, 5, 2**31-1):
                yield 'numeric', dict(cw=cw, xyz=(value,)*3, x=value+.75, z=-value-.75)


def linked(image, path, body, owner, *args):
    return check_linked_call(image, path, body, (image.parent / 'driver.obj').read_bytes(), *args)


if __name__ == '__main__':
    oracle = Mesh()
    owner = 'decomp/src/race_dynamics.c'
    run_contract_v2('mesh-reset-v1', owner, owner, '_main',
                    Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('option = (index & 0xffff0000u) | (uint16_t)(index + 100u)', '100u', '101u')},
                    emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA,
                    runtime=oracle.runtime, check_linked_hook=linked)
