"""Compare original menu setup and the rebuilt C on identical controlled resources."""
import json
import struct
from itertools import product

from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_INVALID, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE, UcError
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_EDX,
                              UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG,
                              UC_X86_REG_FP7, UC_X86_REG_ESP, UC_X86_REG_EIP,
                              UC_X86_REG_EFLAGS)
from table_init.contract import (BASE, STACK, STOP, CANDIDATE, PRESERVED, VALUES,
                                 OriginalImage, digest, row, words, read_word)
from memory_digest import memory_digest

SCENE, ASSETS = 0x40ca60, 0x403e80
NAMES = {SCENE: '_Menu_InitSceneResources', ASSETS: '_Menu_InitAssets'}
HEAP, END = 0x1000000, 0x1200000
CAMERA, DESC, SHEETS = HEAP+0x1000, HEAP+0x2000, HEAP+0x3000
TABLE, SYSTEM = HEAP+0x6000, HEAP+0x8000
SIZES = (0x4be760, 0x4be734, 0x4be758, 0x4bf578, 0x4be814)
SCENE_CALLS = {
    '_Crt_New': 0x4694b0,
    '_File_GetSize': 0x457630,
    '_File_ReadAt': 0x457420,
    '_Menu_LoadTexturePages': 0x40cd60,
    '_Menu_LoadShadeTables': 0x40ce00,
    '_Menu_LoadModelChunks': 0x40ffe0,
    '_Lisa_GenerateMipmaps': 0x447280,
    '_Lisa_CreateDynamicObject': 0x446d90,
}
ASSET_CALLS = {
    '_Crt_New': 0x4694b0,
    '_File_ReadAt': 0x457420,
    '_Gfx_SurfaceRestoreDispatch': 0x456c50,
    '_Menu_InitConfiguration': 0x404a60,
    '_Gfx_HandleOpDispatch': 0x456d40,
    '_Menu_GetDeltaTime': 0x403df0,
}
SCENE_DATA = {
    '_g_menuTexturePagesRawBuffer': 0x4be898,
    '_g_menuSceneScratchBuffer': 0x4be804,
    '_g_menuSceneResourcePaths': 0x49211c,
    '_g_menuScriptTableByteSize': 0x4be760,
    '_g_menuLoadedFileBuffer': 0x4be630,
    '_g_menuScriptSeqIndex': 0x4be5dc,
    '_g_menuScriptFrameOffset': 0x4be75c,
    '_g_menuScriptModelByteSize': 0x4be734,
    '_g_menuScriptModelsBuffer': 0x4be5f8,
    '_g_menuShadeLookupPages': 0x4be860,
    '_g_menuTexturePages': 0x4be660,
    '_g_menuPreviewPhase': 0x4bf570,
    '_g_menuCarPlacementByteSize': 0x4be758,
    '_g_menuCarPlacementsBuffer': 0x4be604,
    '_g_menuCarMeshByteSize': 0x4bf578,
    '_g_menuCarMeshBuffer': 0x4be5f4,
    '_g_menuCarTextureByteSize': 0x4be814,
    '_g_menuCarTextureRawBuffer': 0x4be658,
    '_g_lisaTextureSheets': 0x63c5c8,
    '_g_menuActivePalette': 0x4be5b0,
    '_g_menuShadeTablePtr': 0x4be610,
    '_g_menuCameraObject': 0x4be818,
    '_g_menuResolutionMode': 0x4be730,
    '_g_menuStartupTables': 0x47dc30,
    '_g_menuModelObjects': 0x4be570,
}
ASSET_DATA = {
    '_g_menuExitRequested': 0x4be828,
    '_g_menuPresentedFrameCount': 0x4be72c,
    '_g_menuTimer5a8': 0x4be5a8,
    '_g_menuTransitionTimerA': 0x4be8c0,
    '_g_menuTransitionTimerStorageB': 0x4be8a0,
    '_g_menuPendingMultiplayerSelection': 0x4be634,
    '_g_menuTickResult': 0x4be5a0,
    '_g_menuPaletteData': 0x4beb38,
    '_g_menuPaletteBufferPrimary': 0x4be580,
    '_g_menuPaletteBufferSecondary': 0x4be720,
    '_g_menuBackdropPixelBuffer': 0x4be81c,
    '_g_menuPageBackgroundBuffer': 0x4be8b8,
    '_g_menuPalette': 0x4be614,
    '_g_menuSettingsText': 0x47e940,
    '_g_menuCarsPic': 0x4be84c,
    '_g_menuTrackSprPic': 0x4be820,
    '_g_menuLogoPic': 0x4beb48,
    '_g_menuCarSelPic': 0x4bf560,
    '_g_menuFlagsPic': 0x4be8a8,
    '_g_menuSpriteFilenames': 0x47e9c8,
    '_g_menuTimer850': 0x4be850,
    '_g_menuTimer560': 0x4be560,
    '_g_menuTimer598': 0x4be598,
    '_g_menuCdpClipIndex': 0x4be56c,
    '_g_menuCdPollTimer': 0x4be608,
    '_g_menuAppliedCdTrackMode': 0x4be62c,
    '_g_menuAppliedCdMusicLevel': 0x4be8bc,
    '_g_menuIntroVoiceHandleA': 0x4be8b0,
    '_g_menuIntroVoiceHandleB': 0x4be8b4,
    '_g_menuKeyConflictTimer': 0x4bf564,
    '_g_menuCarBannerSpriteHandle': 0x4be848,
    '_g_menuCarBannerDirty': 0x4bf554,
    '_g_menuTrackPreviewSpriteHandle': 0x4bf55c,
    '_g_menuTrackPreviewDirty': 0x4be728,
    '_g_menuTrackPreviewAnimTimer': 0x4be724,
    '_g_menuSpriteDesc': 0x4be738,
    '_g_menuPendingSceneInit': 0x4bf550,
    '_g_menuSpriteHandleLogo': 0x4bf558,
    '_g_pSysGfxPic': 0x54f998,
    '_g_menuSpriteHandleSecondary': 0x4be824,
    '_g_menuSpriteArray': 0x4be7d0,
    '_g_menuSpriteHandleTertiary': 0x4be844,
    '_g_menuSpriteHandlePrimary': 0x4be800,
    '_g_menuFlagHandles': 0x4be618,
    '_g_menuLanguageFlagsDirty': 0x4be6d8,
    '_g_menuCarSelectAnimTimer': 0x4be87c,
    '_g_menuCarSlideDirection': 0x4be5fc,
    '_g_menuPageRedrawRequired': 0x4be58c,
    '_g_menuJoystickPrevAxisX': 0x4be5e0,
    '_g_menuJoystick2PrevAxisX': 0x4be5e4,
    '_g_menuJoystickPrevAxisY': 0x4be5e8,
    '_g_menuJoystick2PrevAxisY': 0x4be5ec,
    '_g_menuSinglePlayerPageTimer': 0x4be594,
    '_g_menuTwoPlayerPageTimer': 0x4be588,
    '_g_menuJoystickPrevButtonA': 0x4be830,
    '_g_menuJoystick2PrevButtonA': 0x4be834,
    '_g_menuJoystickPrevButtonB': 0x4be838,
    '_g_menuJoystick2PrevButtonB': 0x4be83c,
}
CALLS = {SCENE: SCENE_CALLS, ASSETS: ASSET_CALLS}
DATA = {SCENE: SCENE_DATA, ASSETS: ASSET_DATA}
NARGS = {'_Crt_New': 1, '_File_GetSize': 1, '_File_ReadAt': 4, '_Menu_LoadTexturePages': 0,
         '_Menu_LoadShadeTables': 0, '_Menu_LoadModelChunks': 3, '_Lisa_GenerateMipmaps': 9,
         '_Lisa_CreateDynamicObject': 7, '_Gfx_SurfaceRestoreDispatch': 0,
         '_Menu_InitConfiguration': 0, '_Gfx_HandleOpDispatch': 2, '_Menu_GetDeltaTime': 0}


def cases(entry):
    if entry == SCENE:
        for slot, length in product(range(5), (-2147483648, -65537, -5, -3, 0, 1, 3, 4, 5, 2147483647)):
            yield dict(slot=slot, length=length)
        for width in (-2147483648, -641, -640, -1, 0, 1, 319, 320, 641, 2147483647):
            yield dict(width=width)
        for mode in (-1, 0, 1, 2, 3, 4, 7, 8, 0x20000001, 0x02000000):
            yield dict(mode=mode)
        for effect in ('camera', 'table', 'sheets', 'mesh', 'placement', 'descriptor', 'alternate',
                       'alias', 'size', 'resolution', 'null-camera', 'null-list', 'null-sheets'):
            yield dict(effect=effect)
        for i in range(11):
            yield dict(fail=i)
        for i in range(7):
            yield dict(null=i)
        for i in (0, 1, 2, 15, 65534, 65535):
            yield dict(align=i)
    else:
        for i in range(16):
            yield dict(zero=i)
            yield dict(change=i)
        for i in range(11):
            yield dict(null=i)
        for slot, length in product((0, 1), (0, 1, 31, 256, 767)):
            yield dict(cut=slot, prefix=length)
        for effect in ('config', 'aliases', 'black', 'white', 'system', 'before-logo', 'zero'):
            yield dict(effect=effect)
    for i in range(6 if entry == ASSETS else 5):
        yield dict(read_error=i)
    for precision, rounding in product((0x7f, 0x27f, 0x37f), range(0, 0x1000, 0x400)):
        yield dict(cw=precision | rounding)


class Menu(OriginalImage):
    def __init__(self, root, entry):
        self.entry = entry
        if entry == ASSETS:
            super().__init__(root, entry, 1165, 'ab185e980a65a1874eb05df561d71a2cc81e94ea4977fa076c9f5d2178650417',
                             0x4029a0, 0x402bd4, 575, '89f113db063a8b524c100243cdf0fc769983b3d4e57ed5f4e5a4fbcde404369e')
        else:
            super().__init__(root, entry, 760, 'd69fbcc27ff1192a47e216a88ba70901d0652e0bd1addf885f191ad300135caf',
                             0x402c00, 0x403756, 3307, 'c29db725ca57cfbf02a44801ac7313c6af0b9dec036b8b966a583f0520f9115e')
            assert self.image[0x9b96:0x9b9b] == b'\xe8'+words(entry - 0x409b9b)
        args = json.loads((root/'decomp/matching.json').read_bytes())['global_symbols']
        for symbol, va in DATA[entry].items():
            if symbol in args:
                assert args[symbol]['va'] == va

    def observe(self, code, c, verbose=False):
        entry = self.entry
        e = self.mapped((), code)
        e.mem_map(HEAP, END-HEAP)
        e.mem_write(HEAP, b'\x6b'*(END-HEAP))
        e.mem_write(0x4be550, b'\x73'*0x1030)
        e.mem_write(0x4be730, words(c.get('mode', 0)))
        if 'width' in c:
            e.mem_write(0x47dc30, words(c['width']))
        e.mem_write(0x4be818, words(CAMERA))
        e.mem_write(0x4be570, words(DESC))
        e.mem_write(0x63c5c8, words(SHEETS))
        e.mem_write(0x4be5b0, words(HEAP+0x4000))
        e.mem_write(0x4be610, words(TABLE))
        e.mem_write(0x54f998, words(SYSTEM))
        e.reg_write(UC_X86_REG_FPCW, c.get('cw', 0x37f))
        e.reg_write(UC_X86_REG_FPTAG, 0xffff)
        e.reg_write(UC_X86_REG_FPSW, 0)
        effect = c.get('effect')
        widths = [48, 91, 220, 0x380, 25600]
        if 'slot' in c:
            widths[c['slot']] = c['length']
        events, calls, faults = [], [], []
        alloc = reads = sizes = objects = handles = 0

        def boundary(uc, addr, length, name):
            nonlocal alloc, reads, sizes, objects, handles
            sp = uc.reg_read(UC_X86_REG_ESP)
            n = NARGS[name]
            pc, *args = struct.unpack('<'+'I'*(n+1), uc.mem_read(sp, 4*(n+1)))
            result, detail = 0x50127384, None
            if name == '_Crt_New':
                result = HEAP + (alloc+1)*0x20000
                if entry == SCENE and alloc == 6:
                    result += c.get('align', 0x1030)
                if c.get('null') == alloc:
                    result = 0
                if c.get('cut') == alloc:
                    result = END - c['prefix']
                if alloc == 1 and effect == 'aliases':
                    result = read_word(uc, 0x4beb38)
                if alloc == 4 and effect in ('black', 'white'):
                    uc.mem_write(0x4beb38 if effect == 'black' else 0x4be580, words(HEAP+0x1f1000))
                if alloc >= 2 and effect == 'size':
                    uc.mem_write(SIZES[alloc-2], words(11+alloc))
                if alloc == 6 and effect == 'null-sheets':
                    uc.mem_write(0x63c5c8, words(0))
                alloc += 1
            elif name == '_File_GetSize':
                result = widths[sizes]
                sizes += 1
            elif name == '_File_ReadAt':
                path, dest, size, off = args
                detail = bytes(uc.mem_read(path, 44)).split(b'\0')[0].decode()
                result = 0 if c.get('read_error') == reads else size
                if dest and result:
                    uc.mem_write(dest, bytes([reads+15])*min(size, 4096))
                    if entry == SCENE and reads == 2:
                        for j in range(11):
                            uc.mem_write(dest+4+20*j, words(-1 if j == 6 else 0x40000000+j*3))
                if effect == 'before-logo' and reads == 2:
                    uc.mem_write(0x4beb48, words(TABLE))
                reads += 1
            elif name == '_Menu_LoadModelChunks':
                if effect == 'table':
                    uc.mem_write(0x4be5f8, words(TABLE))
                if effect == 'sheets':
                    uc.mem_write(0x63c5c8, words(SHEETS+80))
            elif name == '_Lisa_GenerateMipmaps':
                uc.mem_write(args[0], words(HEAP+0x5abc))
                if effect in ('camera', 'null-camera'):
                    uc.mem_write(0x4be818, words(CAMERA+180 if effect == 'camera' else 0))
                if effect == 'alias':
                    uc.mem_write(0x4be818, words(0x4be818))
                if effect == 'null-list':
                    uc.mem_write(0x4be570, words(0))
                if effect == 'resolution':
                    uc.mem_write(0x4be730, words(1))
            elif name == '_Lisa_CreateDynamicObject':
                result = 0 if objects == c.get('fail') else 1000+objects
                detail = bytes(uc.mem_read(args[0], 32)).hex()
                uc.mem_write(args[0], words(result))
                if effect in ('descriptor', 'alternate'):
                    uc.mem_write(0x4be570, words(DESC+512*((objects+1) % 2)))
                if effect in ('placement', 'alternate'):
                    uc.mem_write(0x4be604, words(TABLE))
                if effect in ('mesh', 'alternate'):
                    uc.mem_write(0x4be5f4, words(TABLE+1024))
                objects += 1
            elif name == '_Menu_InitConfiguration' and effect == 'config':
                uc.mem_write(0x4beb48, words(TABLE))
                uc.mem_write(0x4bf560, words(0))
                uc.mem_write(0x4be738, bytes(range(32)))
            elif name == '_Gfx_HandleOpDispatch':
                result = 0 if c.get('zero') == handles or effect == 'zero' else 0x85030101 + handles
                detail = bytes(uc.mem_read(args[0], 32)).hex()
                if c.get('change') == handles or effect == 'system':
                    uc.mem_write(0x54f998, words(SYSTEM+128*(handles+1)))
                    uc.mem_write(0x4bf560, words(SYSTEM+0x57000))
                    uc.mem_write(args[0], bytes([handles+1])*32)
                handles += 1
            elif name == '_Menu_GetDeltaTime':
                uc.reg_write(UC_X86_REG_FP7, (0xc000000000000000, 0x3fff))
                uc.reg_write(UC_X86_REG_FPTAG, 0x3fff)
                uc.reg_write(UC_X86_REG_FPSW, 7 << 11)
            event = (name, args, result & 0xffffffff, detail)
            events.append(event)
            calls.append(event)
            uc.reg_write(UC_X86_REG_EAX, result & 0xffffffff)
            uc.reg_write(UC_X86_REG_ECX, 0xe2345089)
            uc.reg_write(UC_X86_REG_EDX, 0x1f378954)
            uc.reg_write(UC_X86_REG_ESP, sp + 4)
            uc.reg_write(UC_X86_REG_EIP, pc)

        def access(uc, kind, a, size, value, op):
            if BASE <= a < BASE+self.size or HEAP <= a < END:
                if op == 'r':
                    value = int.from_bytes(uc.mem_read(a, size), 'little')
                events.append((op, a, size, value & ((1 << (8*size))-1)))

        def fault(uc, kind, a, size, value, arg):
            faults.append((kind, a, size))
            return False

        for name, va in CALLS[entry].items():
            e.hook_add(UC_HOOK_CODE, boundary, name, begin=va, end=va)
        e.hook_add(UC_HOOK_MEM_INVALID, fault)
        e.hook_add(UC_HOOK_MEM_READ, access, 'r')
        e.hook_add(UC_HOOK_MEM_WRITE, access, 'w')
        try:
            e.emu_start(entry if code is None else CANDIDATE, STOP, count=120000)
        except UcError:
            if not faults:
                raise
        final = dict(faults=faults, image=memory_digest(e, BASE, self.size),
                     heap=memory_digest(e, HEAP, END-HEAP), stack=read_word(e, STACK),
                     calls=digest(json.dumps(calls).encode()), count=len(calls))
        if not faults:
            assert e.reg_read(UC_X86_REG_EIP) == STOP and e.reg_read(UC_X86_REG_ESP) == STACK+4
            assert tuple(e.reg_read(r) for r in PRESERVED) == VALUES
            assert not e.reg_read(UC_X86_REG_EFLAGS) & 0x400
            final['fp'] = [e.reg_read(r) for r in (UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG)]
            if entry == ASSETS:
                final['eax'] = e.reg_read(UC_X86_REG_EAX)
                assert alloc == 11 and reads == 6 and handles == 16
            else:
                assert alloc == 7 and reads == 5 and sizes == 5 and objects == 11
        if not verbose:
            events = dict(count=len(events), first=events[:4], last=events[-4:],
                          sha256=digest(json.dumps(events, separators=(',', ':')).encode()))
        return dict(final=final, accesses=events)

    def compare(self, bodies):
        results = []
        for c in cases(self.entry):
            ref = self.observe(None, c)
            assert self.observe(None, c) == ref
            observed = {n: self.observe(b, c) for n, b in bodies.items()}
            results.append(row(json.dumps(c, sort_keys=True), ref, observed))
        assert len(results) == len({r['case'] for r in results}) == (78 if self.entry == ASSETS else 124)
        assert sum(bool(r['original']['final']['faults']) for r in results) == (12 if self.entry == ASSETS else 6)
        return results
