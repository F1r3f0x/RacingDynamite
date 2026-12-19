"""Compare the Windows ghost loader, including partial failure state."""
import hashlib
from pathlib import Path
import struct
import sys

from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_READ, UC_PROT_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_EFLAGS, UC_X86_REG_FPCW, UC_X86_REG_FPTAG)

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, run_contract_v2
from font_scan.contract import locked_conversion
from table_init.contract import (BASE, CANDIDATE, STACK, STOP, OriginalImage, digest,
                                 read_word, row, words, PRESERVED, VALUES)

import pefile
from port_leaf_contract import check_linked_call

ENTRY, RACER, DESC, MODEL = 0x420240, 0x701000, 0x702000, 0x704000
TRACK, IMAGE, SIZE = 0x780020, 0x800020, 302412
CALLS = dict(_Mem_CreatePool=0x45ad80, _Mem_Calloc=0x45afb0, __ftol=0x46950c,
             _sprintf=0x4695c0, _File_ReadAt=0x457420, _Log_Printf=0x45b5c0,
             _exit=0x4697e0, _Mem_DestroyPool=0x45b080, _Mem_FatalOutOfMemory=0x446560,
             _Lisa_CreateDynamicObject=0x446d90)
DATA = dict(_g_gameMode527F6C=0x527f6c, _g_variable5530B8=0x5530b8,
            _g_ghostBestTime525E44=0x525e44, _g_pGameRacerStates=0x5daffc,
            _g_raceOrderingModeFlag553068=0x553068, _g_pRaceOrderingTrackRecords563D7C=0x563d7c,
            _g_CurrentTrackIndex=0x552fc4, _g_logStringFormat=0x4920e8,
            _g_raceTrackDisplayName5532A0=0x5532a0, _g_ghostSaveFilenameFormat=0x499164,
            _g_ghostCarId563D30=0x563d30, _g_ghostDescriptors525E40=0x525e40,
            _g_ghostWheelMeshes525EA0=0x525ea0, _g_ghostCarMesh6016A0=0x6016a0,
            _g_ghostWheelModels552E60=0x552e60, _g_ghostCarModels5DB000=0x5db000,
            _g_ghostWheelOffsetX5533B0=0x5533b0, _g_ghostWheelOffsetZ553300=0x553300,
            _g_ghostDisplayName601680=0x601680, _g_ghostLoaderAngleScale=0x4799b0,
            _g_variable55307C=0x55307c, _g_variable494980=0x494980)
DATA.update({
    '??_C@_0BM@BKEG@TO?5LITTLE?5CAR?5MSH?5MEMORY?$CB?$CB?6?$AA@': 0x499148,
    '??_C@_0BP@DIP@Error?5while?5creating?5ghostcar?6?$AA@': 0x499128,
    '??_C@_0BO@BILF@TO?5LITTLE?5WHEEL?5MSH?5MEMORY?$CB?$CB?6?$AA@': 0x499108,
    '??_C@_0CC@GABL@Error?5while?5creating?5ghost?5wheel@': 0x4990e4,
})


class Load(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 1571, '51b6a1acb30bae8a170bb1d1b60ae354ae6be1f46355d72549144c70da063014',
                         0x418c40, 0x418cb0, 400, 'b4ce54c13e1deb245a4adf65660b0cfab3801558ae519b79bc88affce4a4ebbb')

    def linked(self, image, path, body, owner, *args):
        result = check_linked_call(image, path, body, (image.parent / 'driver.obj').read_bytes(), *args)
        pe = pefile.PE(str(image), fast_load=True)
        for name, rva in result['data_targets'].items():
            addr = DATA[name]
            if addr < 0x500000 and addr != 0x494980:
                data = self.image[addr-BASE:addr-BASE+80]
                data = data[:8] if addr == 0x4799b0 else data[:data.index(0)+1]
                assert pe.get_data(rva, len(data)) == data
        return result

    def engine(self, code):
        regions = [(0x700000, bytes(0x26000)), (TRACK-32, b"\xa5"*(SIZE+64)),
                   (IMAGE-32, b'\xa5'*(SIZE+64))]
        vm = ReusableEmulator(BASE, self.image, [(a, b, UC_PROT_READ | UC_PROT_WRITE) for a, b in regions])
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        add_scoped_code_hooks(vm.uc, {a: self.service for n, a in CALLS.items() if n != '__ftol'})
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        return vm

    def store(self, uc, kind, address, width, value, data):
        if not STACK-256 <= address <= STACK-width:
            self.writes.update(struct.pack('<IIQ', address, width, value & ((1 << (8*width))-1)))

    def service(self, uc, pc, size, data):
        name = next(n for n, a in CALLS.items() if a == pc)
        sp = uc.reg_read(UC_X86_REG_ESP)
        a, b, c, d = struct.unpack('<4I', uc.mem_read(sp+4, 16))
        self.calls.append((name, self.writes.hexdigest()))
        result = 0
        if name == '_Mem_CreatePool':
            assert a == 0
            result = 17
        elif name == '_Mem_Calloc':
            if a == 17:
                assert b == SIZE
                self.vm.write(IMAGE, bytes(SIZE))
                result = IMAGE
            else:
                assert (a, b) == (8, 160)
                result = 0 if self.fail == 'alloc' else DESC
        elif name == '_sprintf':
            if b == 0x4920e8:
                assert (a, c) == (0x601680, IMAGE+6)
            else:
                assert (b, c) == (0x499164, 0x5532a0) and STACK-128 <= a < STACK
                self.filename = a
            fmt, arg = (bytes(uc.mem_read(p, 24)).split(b'\0')[0] for p in (b, c))
            text = fmt % arg
            self.vm.write(a, text+b'\0')
            result = len(text)
        elif name == '_File_ReadAt':
            assert (a, b, c, d) == (self.filename, IMAGE, SIZE, 0)
            assert bytes(uc.mem_read(a, 16)) == b'GHOSTS\\TEST.GST\0'
            self.vm.write(IMAGE, self.file)
            if self.change:
                self.vm.write(self.change, words(0))
            result = self.status
        elif name == '_Lisa_CreateDynamicObject':
            args = struct.unpack('<7I', uc.mem_read(sp+4, 28))
            self.calls.append(args)
            result = int(self.created == self.fail)
            self.created += 1
        elif name == '_Log_Printf':
            self.calls.append(('message', a))
        elif name in ('_exit', '_Mem_FatalOutOfMemory'):
            assert name != '_exit' or a == 1
            uc.emu_stop()
            return
        elif name == '_Mem_DestroyPool':
            assert a == 17
        uc.reg_write(UC_X86_REG_EAX, result)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
        uc.reg_write(UC_X86_REG_ESP, sp+4)

    def observe(self, vm, entry, mode=2, active=1, status=1, change=0, track=3,
                fail=None, car=3, car_shape=(3, 3), wheel_shape=(2, 2), cw=0x37f):
        self.vm, self.status, self.change, self.fail = vm, status, change, fail
        self.created, self.writes, self.calls = 0, hashlib.sha256(), []
        self.file = struct.pack('<hhh4s', car, track, -234, b'PL1') + (bytes(range(251))*1206)[:SIZE-10]
        vm.reset()
        for address, value in [(STACK, STOP), (0x527f6c, mode), (0x553068, active),
                               (0x525e44, 123), (0x5daffc, RACER), (0x55307c, 8),
                               (0x563d7c, TRACK), (0x494980, -16), (0x552fc4, 3)]:
            vm.write(address, words(value))
        vm.write(0x5532a0, b'TEST\0')
        for offset, value in zip((0, 8, 16, 0x108, 0xf8, 0x110), (-12.5, 6.75, 99., -1.2, .002, 3.14)):
            vm.write(RACER+offset, struct.pack('<d', value))
        if track == 3:
            vm.write(0x5db000+4*car, words(MODEL))
            for i, shape in enumerate([car_shape]+[wheel_shape]*4):
                addr = MODEL+i*0x2000
                vm.write(addr, words(*shape)+bytes(range(256))*31+b'Z'*64)
                if i:
                    offset = 16*car+4*(i-1)
                    vm.write(0x552e60+offset, words(addr))
                    vm.write(0x5533b0+offset, words(-i))
                    vm.write(0x553300+offset, words(0x7fffffff-i))
        e = vm.uc
        e.reg_write(UC_X86_REG_FPCW, cw)
        e.emu_start(entry, STOP, count=4000000)
        assert e.reg_read(UC_X86_REG_FPTAG) == 0xffff and e.reg_read(UC_X86_REG_FPCW) == cw
        if fail is None:
            assert self.calls[-1][0] == '_Mem_DestroyPool'
            assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK+4
            assert read_word(e, STACK) == STOP and not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
            if mode == 2 and active == status == 1 and not change and track == 3:
                assert self.created == 5 and e.mem_read(TRACK, SIZE-12) == self.file[10:-2]
        elif fail == 'alloc':
            assert self.calls[-1][0] == '_Mem_FatalOutOfMemory'
        else:
            assert self.calls[-1][0] == '_exit'
        return dict(accesses=self.calls, final=dict(writes=self.writes.hexdigest(),
                    records=digest(e.mem_read(TRACK-32, SIZE+64)), file=digest(e.mem_read(IMAGE-32, SIZE+64)),
                    descriptors=digest(e.mem_read(DESC-32, 224)), meshes=digest(e.mem_read(0x525ea0, 8320)
                    + e.mem_read(0x601680, 8032)), best=read_word(e, 0x525e44)))

    def compare(self, variants):
        original = self.engine(None)
        engines = {k: self.engine(code) for k, code in variants.items()}
        cases = dict(other=dict(mode=1), inactive=dict(active=2), missing=dict(status=2000),
                     short=dict(status=2010), changed_mode=dict(change=0x527f6c),
                     changed_flag=dict(change=0x553068), mismatch=dict(track=-1, car=-5),
                     normal={}, empty=dict(car=0, car_shape=(0, 0), wheel_shape=(0, 0)),
                     capacity=dict(car=10, car_shape=(666, 0), wheel_shape=(169, 1), cw=0x27f),
                     null=dict(fail='alloc'), large_car=dict(car_shape=(667, 0), fail='size'),
                     large_wheel=dict(wheel_shape=(173, 0), fail='size'), reject_car=dict(fail=0),
                     reject_wheel=dict(fail=3))
        return [row(label, self.observe(original, ENTRY, **args),
                    {k: self.observe(vm, CANDIDATE, **args) for k, vm in engines.items()})
                for label, args in cases.items()]


if __name__ == '__main__':
    oracle = Load()
    owner = 'decomp/src/race_ghost_motion.c'
    run_contract_v2('ghost-load-v1', owner, owner, '_main', Path(__file__).with_name('caller.c'), oracle,
                    {'negative': ('g_ghostBestTime525E44 = 3000000;', '3000000', '3000001')},
                    emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA,
                    runtime=locked_conversion(ROOT, oracle.image), check_linked_hook=oracle.linked)
