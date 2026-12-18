"""Compare menu initialization and replay the linked four-profile startup fixture."""
from pathlib import Path
import sys
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP)
import port_harness_v2 as harness
from matching_core import Coff
from port_leaf_contract import check_linked_call
from table_init.contract import (BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES,
                                 OriginalImage, read_word, row, words)
from vendor_runtime import rename_imports

ENTRY, HEAP, END = 0x4029a0, 0x800000, 0x880000
FRAME, CAMERA, PALETTE = 0x810000, 0x800100, 0x801000
CALLS = dict(_Crt_New=0x4694b0, _File_ReadAt=0x457420, _Lisa_InitEngineMemory=0x4468d0,
             _Menu_InitDisplayMode=0x403b10, _Gfx_SetPaletteNative=0x456c40,
             _File_CheckReadable=0x4576b0, _Gfx_ConfigureDispatch=0x456cc0,
             _Font_GetTextWidth=0x4564d0, _Font_DrawText=0x456660, _Menu_FlipScreen=0x403da0,
             _Lisa_InitSpatialGrid=0x446ca0, _Menu_InitRasterizer=0x402be0,
             _Menu_InitAudio=0x403bc0, _Input_PollNative=0x455ef0, _Menu_InitAssets=0x403e80)
ARGS = dict(zip(CALLS.values(), (1, 4, 0, 0, 1, 1, 5, 2, 4, 0, 3, 3, 0, 0, 0), strict=True))
DATA = dict(_g_menuSubState=0x4be600, _g_menuResolutionMode=0x4be730, _g_menuPalette=0x4be614,
            _g_menuSettingsText=0x47e940, _g_menuActivePalette=0x4be5b0, _g_menuFrameBuffer=0x4be840,
            _g_menuSkipInitPresentation=0x4be65c, _g_menuCameraObject=0x4be818,
            _g_menuStartupTables=0x47dc30, _g_menuLanguageIndex=0x4be60c, _g_fonts=0x63f2e0,
            _g_menuTabRawBuffer=0x4be870, _g_menuTabBuffer=0x4be86c, _g_menuLookupFilename=0x47e928,
            _g_menuUnknown4be610=0x4be610, _g_spriteRenderLookup=0x63f2d8, _g_SystemFonts=0x552fd0,
            _g_menuTextResources=0x47dfe8, _g_menuRasterContext=0x498730)
OWNER = 'decomp/src/menu.c'


class Menu(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 575,
                         '89f113db063a8b524c100243cdf0fc769983b3d4e57ed5f4e5a4fbcde404369e',
                         0x4172de, 0x4172de, 16,
                         'cb0e944b3bb09b03de6c77ceba1bc31cd1f1c8e3be5f20345b3cfe83007cd8fd')

    def engine(self, code):
        image = self.image.ljust(self.size, b'\0')
        heap = b'\xa5' * (END - HEAP)
        vm = harness.ReusableEmulator(BASE, image, [(HEAP, heap, UC_PROT_ALL)])
        harness.add_scoped_code_hooks(vm.uc, dict.fromkeys(ARGS, self.callback))
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store, begin=BASE, end=END-1)
        return vm, code, vm.track_digest(BASE, image), vm.track_digest(HEAP, heap)

    def store(self, uc, kind, address, size, value, data):
        # Compress contiguous zero dwords but retain ordering and exact bounds.
        if address >= HEAP and size == 4 and value == 0:
            if self.trace and self.trace[-1][0] == 'clear' and self.trace[-1][2] == address:
                self.trace[-1][2] += 4
            else:
                self.trace.append(['clear', address, address+4])
        else:
            self.trace.append(('write', address, size, value & 0xffffffff))

    def callback(self, uc, pc, size, data):
        sp = uc.reg_read(UC_X86_REG_ESP)
        args = [read_word(uc, sp+4+4*i) for i in range(ARGS[pc])]
        result = self.returns.get(pc, 0)
        if pc == CALLS['_Crt_New']:
            result = next(self.allocations)
        elif pc == CALLS['_File_ReadAt']:
            path, dest, count, offset = args
            if path == 0x47e940 and offset == 0:
                assert STACK-128 < dest < STACK and read_word(uc, dest) == 0
                args[1] = 'version'
                payload = self.version
            elif path == 0x47e940:
                payload = self.language
            else:
                payload = b'\x5c' * count
            if dest and payload:
                self.vm.write(dest, payload[:count])
            result = int(len(payload) == count and dest != 0)
        self.trace.append(('call', pc, args, result))
        if self.swap:
            if pc == 0x457420 and args[0] == 0x47e94c:
                self.vm.write(0x4be614, words(PALETTE+32))
            if pc == 0x457420 and args[0] == 0x47e928:
                self.vm.write(0x4be86c, words(0x870000))
            for address, value in {
                0x403b10: [(0x4be5b0, PALETTE+64), (0x4be730, 1)],
                0x456cc0: [(0x4be840, FRAME+65536)],
                0x4564d0: [(0x4be60c, 3), (0x552fec, 6)],
                0x446ca0: [(0x4be818, CAMERA+256), (0x4be730, 2), (0x4be840, FRAME)]
            }.get(pc, []):
                self.vm.write(address, words(value))
        uc.reg_write(UC_X86_REG_EAX, result & 0xffffffff)
        uc.reg_write(UC_X86_REG_ECX, 0xdead)
        uc.reg_write(UC_X86_REG_EDX, 0xbeef)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))
        uc.reg_write(UC_X86_REG_ESP, sp+4)

    def observe(self, engine, *, load=1, readable=1, version=words(30), language=words(5),
                raw=0x830001, width=71, assets=1, swap=False, bad=None):
        vm, code, image, heap = engine
        vm.reset()
        uc = vm.uc
        self.vm, self.trace, self.swap = vm, [], swap
        self.version, self.language = version, language
        self.allocations = iter([PALETTE, 0 if bad == 'frame' else FRAME, raw])
        self.returns = {0x4576b0: readable, 0x4564d0: width, 0x403e80: assets,
                        0x4468d0: 0 if bad == 'camera' else CAMERA}
        if code:
            vm.write(CANDIDATE, code)
        vm.write(STACK, words(STOP, 123))
        vm.write(0x47dc68, words(load))
        vm.write(0x4be60c, words(2))
        vm.write(0x552fec, words(7))
        vm.write(0x63f2e0, b'\xcd' * 17600)
        faults = harness.execute_reusable(uc, CANDIDATE if code else ENTRY, STOP, 50000)
        assert bool(faults) == bool(bad)
        if not faults:
            assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert read_word(uc, STACK+4) == 123
            assert uc.reg_read(UC_X86_REG_EAX) == assets & 0xffffffff
        return dict(accesses=self.trace, final=dict(image=image.hexdigest(uc), heap=heap.hexdigest(uc),
                    faults=faults, result=None if faults else uc.reg_read(UC_X86_REG_EAX)))

    def compare(self, variants):
        original = self.engine(None)
        engines = {k: self.engine(body) for k, body in variants.items()}
        cases = dict(normal={}, skipped=dict(load=0), absent=dict(readable=0), old=dict(version=words(29)),
                     empty=dict(version=b''), short=dict(version=b'\x1e'), stale=dict(language=b''),
                     partial=dict(language=b'\x01'), aligned=dict(raw=0x830000), null=dict(raw=0),
                     edge=dict(raw=0x83ffff), failure=dict(assets=0), redirect=dict(swap=True, assets=-1),
                     camera=dict(bad='camera'), frame=dict(bad='frame'))
        for width in (-2147483648, -39, 0, 320, 2147483647):
            cases[str(width)] = dict(width=width, readable=-1, load=-1)
        return [row(label, self.observe(original, **opts),
                    {k: self.observe(engine, **opts) for k, engine in engines.items()})
                for label, opts in cases.items()]


native = harness._native_v2


def linked(image, path, body, owner, *args):
    return check_linked_call(image, path, body, (image.parent/'driver.obj').read_bytes(), *args)


def with_operator_new(output, variants, report, fixture, owner, caller, parent, symbol,
                      compiler, env, targets, data, runtime, **options):
    def canonical(name):
        return '??2@YAPAXI@Z' if name == '_Crt_New' else name

    bound = {}
    for key, obj in variants.items():
        bound[key] = rename_imports(obj)[0]
        code, refs = Coff(obj).function(symbol)
        assert Coff(bound[key]).function(symbol) == (code, [(i, canonical(n), t) for i, n, t in refs])
    results = native(output, bound, report, fixture, owner, caller, parent, symbol, compiler, env,
                     {canonical(k): v for k, v in targets.items()}, data, runtime, **options)
    assert (output/'candidate/run.log').read_text().splitlines() == ['startup scenarios 4; scene via page 21']
    assert (output/'negative/run.log').read_text().splitlines() == ['startup mismatch 28 0 7']
    return results


if __name__ == '__main__':
    mutation = ('g_menuCameraObject->render_pass_options[1] = 0;', '= 0', '= 1')
    with patch.object(harness, '_native_v2', with_operator_new):
        harness.run_contract_v2('menu-init-data-v1', OWNER, OWNER, '_StartMenu',
                                Path(__file__).with_name('caller.c'), Menu(), {'negative': mutation},
                                emulated_entry=CANDIDATE, targets=CALLS, data_targets=DATA,
                                check_linked_hook=linked)
