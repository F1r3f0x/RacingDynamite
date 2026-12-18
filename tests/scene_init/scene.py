"""Compare the complete Windows scene initializer at its service boundaries."""
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

import pefile
from unicorn import UC_HOOK_MEM_WRITE, UC_PROT_ALL
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                               UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP,
                               UC_X86_REG_FPCW, UC_X86_REG_FPTAG, UC_X86_REG_FPSW)
from port_harness_v2 import ReusableEmulator, add_scoped_code_hooks, execute_reusable, run_contract_v2
from port_leaf_contract import check_linked_call
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, OriginalImage, read_word, row, words

ENTRY, FTOL = 0x41b470, 0x46950c
# Entry addresses and cdecl argument counts in DWORDs.
SERVICES = {
    0x4468d0: ('_Lisa_InitEngineMemory', 0),
    0x4692c0: ('_calloc', 2),
    0x447280: ('_Lisa_GenerateMipmaps', 9),
    0x448620: ('_Lisa_LoadOrCreateShadingTable', 2),
    0x4693b0: ('_free', 1),
    0x446ca0: ('_Lisa_InitSpatialGrid', 3),
    0x446560: ('_Mem_FatalOutOfMemory', 0),
    0x45afb0: ('_Mem_Calloc', 2),
    0x446d90: ('_Lisa_CreateDynamicObject', 7),
    0x45b5c0: ('_Log_Printf', 1),
    0x4697e0: ('_exit', 1),
    0x446eb0: ('_Lisa_MoveDynamicObject', 1),
    0x4695c0: ('_sprintf', 4),
    0x43e710: ('_Race_PlaySpatialSound', 9),
    0x456cc0: ('_Gfx_ConfigureDispatch', 5),
    0x456660: ('_Font_DrawText', 4),
}
CALLS = {name: va for va, (name, _) in SERVICES.items()}
CALLS['__ftol'] = FTOL
DATA = {
    '_g_ActiveFontColor': 0x54f9d4,
    '_g_CurrentTrackIndex': 0x552fc4,
    '_g_IsSplitScreen': 0x55306c,
    '_g_NumRacers': 0x6192f0,
    '_g_ScreenSizeSetting': 0x527f28,
    '_g_SystemFonts': 0x552fd0,
    '_g_TrackSegmentTable': 0x552e40,
    '_g_fonts': 0x63f2e0,
    '_g_gameHeight563C10': 0x563c10,
    '_g_gameResolutionMode': 0x552fc0,
    '_g_gameSurfaceBuffer563DB0': 0x563db0,
    '_g_gameWidth553000': 0x553000,
    '_g_ghostCarModels5DB000': 0x5db000,
    '_g_lisaCamera': 0x63c5f0,
    '_g_lisaTextureSheets': 0x63c5c8,
    '_g_pActiveMSH': 0x525e60,
    '_g_pActivePLC': 0x54f9cc,
    '_g_pCarNameHandles553788': 0x553788,
    '_g_pGameColorLookup': 0x525e64,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pRaceCarDescriptors5DB02C': 0x5db02c,
    '_g_pRaceModel7Descriptors552F70': 0x552f70,
    '_g_pRaceShadowDescriptors552F20': 0x552f20,
    '_g_pRaceWheelDescriptors552FBC': 0x552fbc,
    '_g_pShadeTable5DFE64': 0x5dfe64,
    '_g_pTrackCOL': 0x54f900,
    '_g_posAnimatedDescriptors': 0x54f908,
    '_g_raceCheckpointCount54F954': 0x54f954,
    '_g_raceCheckpointRecords': 0x54f904,
    '_g_raceDopplerCount563CF0': 0x563cf0,
    '_g_raceDopplerSources553078': 0x553078,
    '_g_raceEnvironmentalCount563D78': 0x563d78,
    '_g_raceEnvironmentalSources': 0x563c68,
    '_g_raceHudFontLayoutIndex527F2C': 0x527f2c,
    '_g_raceHudLayoutSelectorTable': 0x563c80,
    '_g_raceNetworkState': 0x552f10,
    '_g_raceObjectUpdateSuppression54F930': 0x54f930,
    '_g_raceSceneryParticleSources': 0x525e6c,
    '_g_raceSetting525E68': 0x525e68,
    '_g_raceSetting527F78': 0x527f78,
    '_g_raceSetting553084': 0x553084,
    '_g_raceSetupProjection': 0x527f80,
    '_g_raceShadowGeometryScratch': 0x603710,
    '_g_raceTextureEnd553110': 0x553110,
    '_g_raceTrackPositions553064': 0x553064,
    '_g_raceTrackStyle563CE8': 0x563ce8,
    '_g_raceTrackTexture5530F0': 0x5530f0,
    '_g_raceTrackTextureBytes54F974': 0x54f974,
    '_g_raceWeatherParticleCount552F78': 0x552f78,
    '_g_raceWheelGeometryScratch': 0x5537d0,
    '_g_roadPlacementLookup553784': 0x553784,
    '_g_sceneAngleScale': 0x479878,
    '_g_sceneArrowError': 0x498e4c,
    '_g_sceneArrowMesh552F80': 0x552f80,
    '_g_sceneCarError': 0x498ed0,
    '_g_sceneCarNameMeshes639940': 0x639940,
    '_g_sceneCheckpointError': 0x498f10,
    '_g_sceneFlareError': 0x498eec,
    '_g_sceneFlareMeshPrefix': 0x498448,
    '_g_sceneLensFlareCount54F9B8': 0x54f9b8,
    '_g_sceneLensFlareDescriptors553460': 0x553460,
    '_g_sceneNameError': 0x498e70,
    '_g_scenePostInitState563D98': 0x563d98,
    '_g_sceneShadowError': 0x498e94,
    '_g_sceneSurfaceFormat': 0x4989fc,
    '_g_sceneWheelError': 0x498eb4,
    '_g_sceneWorldError': 0x498f38,
    '_g_spriteRenderLookup': 0x63f2d8,
    '_g_variable494980': 0x494980,
    '_g_variable552F40': 0x552f40,
    '_g_variable55307C': 0x55307c,
    '_g_variable553790': 0x553790,
}

HEAP, CAMERA, SHEETS = 0x800000, 0x800100, 0x800300
PLC, POS, ROAD, SEGMENTS = 0x801000, 0x802000, 0x803000, 0x804000
PLAYERS, RACERS = 0x805000, 0x810000
TAGS = (400, 99, 100, -1, 150, 152, 153, 154, 302, 304, 305, 349, 350, 351,
        354, 357, 357, 359, 360, 399, 406, 498, 499, 500)


class Scene(OriginalImage):
    def __init__(self):
        super().__init__(ROOT, ENTRY, 6396,
                         '608ad600c99240eb198126fa91de7667e88add24f2f04e2ed263f81c2375b03f',
                         0x418be0, 0x418c30, 96,
                         '0e262c486030b369fec444623715996f812baa919ef15c119f30bde95d145ead')
        self.runtime = {'__ftol': ('ftol.obj', self.image[FTOL-BASE:FTOL-BASE+39])}

    def linked(self, image, path, body, owner, *args):
        driver = (image.parent / 'driver.obj').read_bytes()
        result = check_linked_call(image, path, body, driver, *args)
        pe = pefile.PE(str(image), fast_load=True)
        for name, rva in result['data_targets'].items():
            if name.startswith('_g_scene') and name.endswith(('Error', 'Format', 'Scale', 'Prefix')):
                offset = DATA[name]-BASE
                size = (8 if name.endswith('Scale') else 48 if name.endswith('Prefix')
                        else self.image.index(b'\0', offset)-offset+1)
                assert pe.get_data(rva, size) == self.image[offset:offset+size], name
        sheets = result['data_targets']['_g_raceTrackTexture5530F0']
        assert result['data_targets']['_g_raceTextureEnd553110'] == sheets+32
        return result

    def engine(self, code):
        image = self.image.ljust(self.size, b'\0')
        heap = bytes(0x40000)
        vm = ReusableEmulator(BASE, image, [(HEAP, heap, UC_PROT_ALL)], candidate_size=8192)
        add_scoped_code_hooks(vm.uc, dict.fromkeys(SERVICES, self.service))
        vm.uc.hook_add(UC_HOOK_MEM_WRITE, self.store)
        return vm, code, vm.track_digest(BASE, image), vm.track_digest(HEAP, heap)

    def store(self, uc, kind, address, size, value, data):
        if not STACK-512 <= address < STACK:
            self.trace.append((address, size, value & ((1 << (8*size))-1)))

    def service(self, uc, address, size, data):
        name, count = SERVICES[address]
        sp = uc.reg_read(UC_X86_REG_ESP)
        args = [read_word(uc, sp+4*i) for i in range(1, count+1)]
        result = 0
        if name == '_Lisa_InitEngineMemory':
            self.vm.write(0x63c5f0, words(CAMERA))
            self.vm.write(0x63c5c8, words(SHEETS))
            result = CAMERA
        elif name == '_calloc':
            result = self.options.get('scratch', 0x880001)
        elif name == '_Lisa_InitSpatialGrid':
            result = -1 if self.options.get('grid_fail') else 0
        elif name == '_Mem_Calloc':
            self.allocations += 1
            assert args[1] < 4096
            if self.allocations != self.options.get('oom'):
                result = 0x820000 + self.allocations*4096
        elif name == '_Lisa_CreateDynamicObject':
            self.created += 1
            if self.created == self.options.get('fail'):
                result = self.options.get('error', -1)
            else:
                self.vm.write(args[0], words(0x700000+self.created*128))
        elif name == '_Lisa_MoveDynamicObject' and self.options.get('retag'):
            self.vm.write(PLC+8, words(499))
        elif name == '_Race_PlaySpatialSound':
            result = 100+args[2]
        elif name == '_sprintf':
            assert STACK-160 <= args[0] < STACK
            self.vm.write(args[0], b'LEVELS\\TEST01.SRF\0')
            args[0] = 'stack'
        elif name in ('_exit', '_Mem_FatalOutOfMemory'):
            self.terminal = (name, args)
        self.trace.append((name, args, result))
        if self.terminal:
            uc.emu_stop()
            return
        uc.reg_write(UC_X86_REG_EAX, result & 0xffffffff)
        uc.reg_write(UC_X86_REG_ECX, 0xdeadbeef)
        uc.reg_write(UC_X86_REG_EDX, 0x88776655)
        uc.reg_write(UC_X86_REG_ESP, sp+4)
        uc.reg_write(UC_X86_REG_EIP, read_word(uc, sp))

    def observe(self, engine, options):
        vm, code, image, heap = engine
        vm.reset()
        self.vm, self.options = vm, options
        self.trace, self.terminal = [], None
        self.allocations = self.created = 0
        uc = vm.uc
        if code:
            vm.write(CANDIDATE, code)
        vm.write(STACK, words(STOP, 0xabcdef))
        cw = options.get('cw', 0x37f)
        uc.reg_write(UC_X86_REG_FPCW, cw)
        tags = options.get('tags', TAGS)
        vm.write(PLC, words(len(tags)))
        for i, tag in enumerate(tags):
            vm.write(PLC+4+i*20, words(i*32, tag, 0x7fffffff-i, -i, 123+i))
            vm.write(POS+i*4, words(-1 if tag == 350 else i))
            vm.write(ROAD+i*12, words(80+i))
            vm.write(SEGMENTS+i*12, words(60+i))
        for i in range(2):
            vm.write(PLAYERS+i*76, words(7 if i else 1, 2))
            vm.write(PLAYERS+i*76+60, b'Driver\0')
            racer = RACERS+i*0x484c
            xyz = (float('inf'), float('nan'), 1e30) if options.get('invalid') else (-3.9, 17.5+i, 2**32+9)
            vm.write(racer, struct.pack('<3d', *xyz))
            for offset, angle in [(0x108, -1.234), (0xf8, 3.14), (0x110, 0.51)]:
                vm.write(racer+offset, struct.pack('<d', angle))
        vm.write(0x553790, b'TEST\0')
        vm.write(0x552f40, b'01\0')
        vm.write(0x5530f0, words(*range(0xa00000, 0xa90000, 65536)))
        vm.write(0x5db000, words(*range(0xb00000, 0xb00800, 256)))
        selector = options.get('hud', 19)
        cells = {
            0x54f9cc: PLC, 0x553064: POS, 0x553784: ROAD, 0x552e40: SEGMENTS,
            0x552ffc: PLAYERS, 0x5daffc: RACERS, 0x525e60: 0xc00000, 0x54f900: 0xd00000,
            0x525e68: 71, 0x563ce8: options.get('style', 3), 0x527f78: options.get('mode', 1),
            0x54f974: options.get('length', 0xfffffc01), 0x553084: options.get('override', 1),
            0x552fc4: options.get('track', 2), 0x6192f0: options.get('racers', 2),
            0x54f930: options.get('suppress', 0), 0x552f10: options.get('network', 0),
            0x55306c: selector % 2, 0x527f28: selector//2 % 4, 0x552fc0: selector//8,
            0x55307c: 7, 0x494980: 0xfffffff0, 0x552fe8: 1, 0x525e64: 0xe00000,
            0x5dfe64: 0xf00000, 0x553000: 320, 0x563c10: 200, 0x563d98: 9,
        }
        for address, value in cells.items():
            vm.write(address, words(value))
        faults = execute_reusable(uc, CANDIDATE if code else ENTRY, STOP, 200000)
        assert not faults, (options, faults, hex(uc.reg_read(UC_X86_REG_EIP)))
        if not self.terminal:
            assert uc.reg_read(UC_X86_REG_EIP) == STOP and uc.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(uc.reg_read(r) for r in PRESERVED) == VALUES
            assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
            assert uc.reg_read(UC_X86_REG_FPCW) == cw and uc.reg_read(UC_X86_REG_FPTAG) == 0xffff
            assert read_word(uc, STACK+4) == 0xabcdef
        return dict(accesses=self.trace, final=dict(image=image.hexdigest(uc), heap=heap.hexdigest(uc),
                    status=uc.reg_read(UC_X86_REG_FPSW), terminal=self.terminal))

    def compare(self, variants):
        original = self.engine(None)
        engines = {k: self.engine(body) for k, body in variants.items()}
        cases = {
            'mixed': {}, 'disabled': dict(override=0, track=1, mode=0, style=2),
            'override-two': dict(override=2, length=65537), 'invalid': dict(invalid=True),
            'single-precision': dict(cw=0x7f), 'double-precision': dict(cw=0x27f),
            'phase-wrap': dict(tags=(150, 154)*5+(305,)*7),
            'suppressed': dict(suppress=1, network=2), 'null-scratch': dict(scratch=0),
            'retag': dict(tags=(400,), retag=True), 'grid': dict(grid_fail=True),
            'unknown-kind': dict(tags=(151,)), 'world-positive': dict(fail=1, error=1),
        }
        cases.update({f'hud-{i}': dict(hud=i, racers=0, tags=(), mode=2) for i in range(24)})
        cases.update({f'pool-{i}': dict(oom=i) for i in range(1, 12)})
        # Two world objects, extra flare, then car/wheels/shadow, model 7, name and arrows.
        cases.update({f'create-{i}': dict(tags=(99, 354), fail=i, error=-1 if i <= 3 else 1)
                      for i in range(1, 20)})
        rows = []
        for label, options in cases.items():
            expected = self.observe(original, options)
            terminal = ('_Mem_FatalOutOfMemory', []) if label.startswith('pool-') or label == 'grid' else None
            if label == 'unknown-kind' or label.startswith('create-'):
                terminal = ('_exit', [int(label != 'unknown-kind')])
            assert expected['final']['terminal'] == terminal, label
            rows.append(row(label, expected, {k: self.observe(v, options) for k, v in engines.items()}))
        return rows


if __name__ == '__main__':
    owner = 'decomp/src/race_scene_init.c'
    scene = Scene()
    mutation = ('g_lisaCamera->projection_mode = TRACK == 2 ? 25 : 0;', '25', '24')
    run_contract_v2('scene-init-v1', owner, owner, '_main', Path(__file__).with_name('caller.c'),
                    scene, {'negative': mutation}, emulated_entry=CANDIDATE, targets=CALLS,
                    data_targets=DATA, runtime=scene.runtime, check_linked_hook=scene.linked)
