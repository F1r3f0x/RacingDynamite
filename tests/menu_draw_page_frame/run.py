"""Differential contract for Menu_DrawPageFrame (0x9fb0, menu.c)."""
import hashlib
import json
from pathlib import Path
import struct
import sys

import pefile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]

from unicorn import UC_PROT_ALL
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPTAG
from font_scan.contract import FTOL, locked_conversion
from integer_edges.run import linked_body
from matching_core import Coff
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from port_leaf_contract import bind_body
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

ENTRY = 0x409fb0
EXTENT = 6127
BODY_HASH = '0d09bece523009cde67c9e57367a23a615430b0853e7f2cba72b64715402934f'

HEAP = 0x760000
ITEMS = 0x760000
SUBDATA = 0x762000
VIS = 0x764000
FB = 0x765000
BG = 0x775000
ALT = 0x785000
CARS = 0x795000
TRACKS = 0x799000
FLAGS = 0x79c000
CTRL = 0x79e000
VAL_CELL = 0x79e200
SYSSPR = 0x79e300
RDATA_BASE = 0x79f000
END = 0x7a0000

DATA = {
    '_g_SystemFonts': 0x552fd0,
    '_g_cdTrackCount': 0x50f070,
    '_g_fonts': 0x63f2e0,
    '_g_gameSysGfxHandles': 0x54f960,
    '_g_joystickDevices': 0x4ba9f0,
    '_g_logStringFormat': 0x4920e8,
    '_g_menuAvailableCarCount': 0x4be858,
    '_g_menuCaptionEditorText': 0x4920ec,
    '_g_menuCarNetworkState': 0x4be6e0,
    '_g_menuCarsPic': 0x4be84c,
    '_g_menuDeltaTime': 0x4beb40,
    '_g_menuFlagHandles': 0x4be618,
    '_g_menuFlagsPic': 0x4be8a8,
    '_g_menuFrameBuffer': 0x4be840,
    '_g_menuFrameCenterRotationFactor': 0x479250,
    '_g_menuFrameRotationFactors': 0x479208,
    '_g_menuFrameTimers': 0x4791b0,
    '_g_menuItemPointers': 0x4be768,
    '_g_menuLanguageIndex': 0x4be60c,
    '_g_menuNetworkPageFrames': 0x4be568,
    '_g_menuPageRuntime': 0x4c4fc8,
    '_g_menuPersistentSettings': 0x4bf580,
    '_g_menuPreviewPhase': 0x4bf570,
    '_g_menuResolutionMode': 0x4be730,
    '_g_menuResourceKeyRestore': 0x47dc70,
    '_g_menuResourceKeys': 0x47dd70,
    '_g_menuResourceTrackNames': 0x47dfa8,
    '_g_menuSpriteArray': 0x4be7d0,
    '_g_menuSpriteDesc': 0x4be738,
    '_g_menuSpriteHandlePrimary': 0x4be800,
    '_g_menuSpriteHandleSecondary': 0x4be824,
    '_g_menuSpriteHandleTertiary': 0x4be844,
    '_g_menuSpriteHandleLogo': 0x4bf558,
    '_g_menuStartupTables': 0x47dc30,
    '_g_menuTextResources': 0x47dfe8,
    '_g_menuTimer598': 0x4be598,
    '_g_menuTimer850': 0x4be850,
    '_g_menuTrackPixelOffsets': 0x47dfc8,
    '_g_menuTrackSprPic': 0x4be820,
    '_g_menuTransitionTimerStorageB': 0x4be8a0,
    '_g_menuTwoPlayerPageTimer': 0x4be588,
    '_g_menuPageRedrawRequired': 0x4be58c,
    '_g_menuSinglePlayerPageTimer': 0x4be594,
    '_g_menuCarSlideDirection': 0x4be5fc,
    '_g_menuShadeTablePtr': 0x4be610,
    '_g_menuLanguageFlagsDirty': 0x4be6d8,
    '_g_menuTrackPreviewAnimTimer': 0x4be724,
    '_g_menuTrackPreviewDirty': 0x4be728,
    '_g_menuBackdropPixelBuffer': 0x4be81c,
    '_g_menuCarBannerSpriteHandle': 0x4be848,
    '_g_menuCarSelectAnimTimer': 0x4be87c,
    '_g_menuPageBackgroundBuffer': 0x4be8b8,
    '_g_menuCarBannerDirty': 0x4bf554,
    '_g_menuTrackPreviewSpriteHandle': 0x4bf55c,
    '_g_multiplayerMode': 0x50f9e4,
    '_g_nativeLastFrameTime': 0x49373c,
    '_g_networkPlayerCount': 0x50f7a8,
    '_g_pGameColorLookup': 0x525e64,
    '_g_pSysGfxSpriteTable': 0x563c58,
    '_g_spriteRenderLookup': 0x63f2d8,
}

CALLS = {
    '_Font_DrawText': 0x456660,
    '_Font_GetTextWidth': 0x4564d0,
    '_Gfx_ConfigureDispatch': 0x456cc0,
    '_Gfx_HandleOpDispatch': 0x456d40,
    '_Menu_AddBackgroundNode': 0x401140,
    '_Menu_ApplySettings': 0x404800,
    '_Menu_ClearBackgroundNodes': 0x4010f0,
    '_Menu_DrawBackground': 0x401190,
    '_Menu_DrawCarModel': 0x40c5a0,
    '_Menu_DrawPageBackground': 0x40b820,
    '_Menu_DrawSprite': 0x40b7a0,
    '_Menu_DrawSpriteTransformed': 0x40b7d0,
    '_Menu_DrawTrackRecords': 0x40c1e0,
    '_Menu_NetworkLobbyTick': 0x40cec0,
    '_Menu_RenderScriptPlayerFrame': 0x40c740,
    '_Menu_SetViewDistanceB': 0x4045e0,
    '_Menu_SyncMultiplayerTransition': 0x40d200,
    '_Menu_UpdateAudio': 0x403e70,
    '_Race_ShadeBlit': 0x446240,
    '_sprintf': 0x4695c0,
    '__ftol': FTOL,
}

CASES = [
    ('basic-editor0-intro-timer', dict(edit=0, t850=100.0, cd_tracks=30, cd_sel=26, p1_empty=1, d0_empty=1)),
    ('basic-editor1-page21-flags-and-lang', dict(edit=1, page=21, page_changed=1, diff=2, t850=0.0, vis_y=10)),
    ('car-page4-stationary-models', dict(edit=0, page=4, page_changed=1, dt=1.25, sel_car=1, car_cnt=4, mode_sel=1, sub_sel=0, lang=0)),
    ('car-page5-moving-neg-dir-and-keys', dict(edit=0, page=5, page_changed=1, dt=2.5, sel_car=0, car_cnt=4, move_t=80, move_dir=-1, mode_sel=1, sub_sel=0, lang=2)),
    ('car-page4-moving-pos-dir', dict(edit=0, page=4, page_changed=0, dt=0.75, sel_car=3, car_cnt=4, move_t=120, move_dir=1)),
    ('track-page6-dirty-and-scale', dict(page=6, page_changed=1, track_sel=2, track_t=50, p15_sub2=0, mode_sel=1, sub_sel=1)),
    ('records-page16-dirty-and-bg', dict(page=16, page_changed=1, bg_dirty=1, t598=100.0, script_phase=3.0)),
    ('credit-active-shade-low-and-high', dict(page=0, t598=1100.0, last_t=100.0, vis_y=20)),
    ('credit-active-shade-short-bottom', dict(page=0, t598=1100.0, last_t=600.0, vis_y=20)),
    ('lobby-page8-net0-state3-players', dict(page=8, net_frames=0, net_mode=3, net_ready=0, net_players=2, game_diff=2, lang=0)),
    ('lobby-page8-net1-state4-sync', dict(page=8, net_frames=2, net_mode=4, net_ready=1, net_players=0, lang=1)),
    ('lobby-page8-net2-trigger-vd', dict(page=8, net_frames=1, net_mode=3, net_ready=2, trans_b=0.0)),
    ('shade-page17-and-page19-and-22', dict(page=17, vis_y=5, bg_dirty=1, t598=1200.0)),
    ('shade-page19', dict(page=19, vis_y=5)),
    ('shade-page22-resets-disabled', dict(page=0, vis_y=5, t850=1320.0)),
]


def _extract_rdata_literals(obj_path):
    coff = Coff(obj_path.read_bytes())
    _, refs = coff.function('_Menu_DrawPageFrame')
    names = sorted({n for _, n, k in refs if k == 6 and n not in DATA})
    mem = bytearray(END - RDATA_BASE)
    addrs = {}
    cursor = 0
    syms_by_name = {}
    for sym in coff.symbols.values():
        if sym['section'] > 0:
            syms_by_name[sym['name']] = sym
    for name in names:
        sym = syms_by_name[name]
        sec = coff.sections[sym['section'] - 1]
        raw = sec['data'][sym['value']:sym['value'] + 8]
        assert len(raw) == 8, f'Unexpected literal size for {name}'
        mem[cursor:cursor + 8] = raw
        addrs[name] = RDATA_BASE + cursor
        cursor += 8
    assert cursor <= len(mem)
    return bytes(mem), addrs


class FrameOracle:
    def __init__(self, prod_link_path=None):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)

        link_path = prod_link_path
        if link_path is None:
            for i, a in enumerate(sys.argv):
                if a == '--production-link' and i + 1 < len(sys.argv):
                    link_path = Path(sys.argv[i + 1])
        assert link_path is not None, 'Pass --production-link'
        link = json.loads(Path(link_path).read_bytes())
        mf = json.loads(Path(link['manifest']).read_bytes())
        obj_path = ROOT / mf['objects']['decomp/src/menu.c']['object']
        self.rdata_mem, self.rdata_addrs = _extract_rdata_literals(obj_path)

        self.data = dict(DATA)
        self.data.update(self.rdata_addrs)
        self.calls = dict(CALLS)

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)],
                              candidate_size=0x4000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def _cstr(self, uc, addr):
        out = bytearray()
        for i in range(64):
            b = bytes(uc.mem_read(addr + i, 1))[0]
            if b == 0:
                break
            out.append(b)
        return out.hex()

    def observe(self, vm, original, edit=0, page=0, page_changed=0, t850=0.0, t598=0.0,
                cd_tracks=0, cd_sel=0, p1_empty=0, d0_empty=0, bg_dirty=0, script_phase=0.0,
                diff=0, dt=0.0, sel_car=0, car_cnt=4, move_t=0, move_dir=0,
                mode_sel=0, sub_sel=0, lang=0, track_sel=0, track_t=0, p15_sub2=2,
                last_t=0.0, vis_y=None, net_frames=0, net_mode=2, net_ready=0,
                net_players=0, game_diff=0, trans_b=0.0):
        vm.reset()
        uc = vm.uc
        events = []
        hooks = []

        def hook_ret(addr, fn):
            def cb(uc_, a, s, _):
                sp_ = uc_.reg_read(UC_X86_REG_ESP)
                ret = struct.unpack('<I', bytes(uc_.mem_read(sp_, 4)))[0]
                rc = fn(uc_, sp_)
                if rc is not None:
                    uc_.reg_write(UC_X86_REG_EAX, rc & 0xffffffff)
                uc_.reg_write(UC_X86_REG_ESP, sp_ + 4)
                uc_.reg_write(UC_X86_REG_EIP, ret)
            hooks.append(uc.hook_add(4, cb, begin=addr, end=addr))

        def stub(name, rc=0, fmt=''):
            def fn(uc_, sp_):
                args = struct.unpack(fmt, bytes(uc_.mem_read(sp_ + 4, struct.calcsize(fmt)))) if fmt else ()
                events.append((name, *args))
                return rc
            return fn

        def do_handle(uc_, sp_):
            desc, h = struct.unpack('<2I', bytes(uc_.mem_read(sp_ + 4, 8)))
            d = struct.unpack('<8I', bytes(uc_.mem_read(desc, 32))) if desc else ()
            events.append(('handle', h, d))
            return h + 1

        def do_car(uc_, sp_):
            model, rot, dist, cx, cy = struct.unpack('<2id2i', bytes(uc_.mem_read(sp_ + 4, 24)))
            events.append(('car', model, rot, round(dist, 6), cx, cy))
            return None

        def do_xf(uc_, sp_):
            h, x, y, sc, ang = struct.unpack('<3i2f', bytes(uc_.mem_read(sp_ + 4, 20)))
            events.append(('spr_xf', h, x, y, round(sc, 5), round(ang, 5)))
            return None

        def do_width(uc_, sp_):
            tp, fid = struct.unpack('<Ii', bytes(uc_.mem_read(sp_ + 4, 8)))
            s = self._cstr(uc_, tp)
            events.append(('width', s, fid))
            return (len(s) // 2) * 5 + 3

        def do_font(uc_, sp_):
            tp, fid, x, y = struct.unpack('<I3i', bytes(uc_.mem_read(sp_ + 4, 16)))
            events.append(('font', self._cstr(uc_, tp), fid, x, y))
            return 1

        def do_sprintf(uc_, sp_):
            dst, fmt_p, arg_p = struct.unpack('<3I', bytes(uc_.mem_read(sp_ + 4, 12)))
            s = bytes.fromhex(self._cstr(uc_, arg_p))
            uc_.mem_write(dst, s + b'\x00')
            events.append(('sprintf', s.hex()))
            return len(s)

        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(RDATA_BASE, self.rdata_mem)
        vm.write(ALT, b'\x55' * 64000)

        # Menu items (25 items, stride 0x40)
        ptrs = [ITEMS + i * 0x40 for i in range(25)]
        vm.write(0x4be768, struct.pack('<25I', *ptrs))
        for i in range(25):
            sub = SUBDATA + i * 0x100
            vm.write(ptrs[i] + 0x0c, struct.pack('<i', 2))  # count
            vm.write(ptrs[i] + 0x10, struct.pack('<I', sub))  # items/sub_data
            vm.write(ptrs[i] + 0x14, struct.pack('<i', track_sel if i == 6 else (mode_sel if i == 0 else (sub_sel if i == 2 else 0))))
            # widget[0].value -> VAL_CELL, widget[0].visuals -> VIS (or NULL)
            vm.write(sub + 0x00, struct.pack('<I', VAL_CELL))
            if vis_y is not None:
                vm.write(sub + 0x0c, struct.pack('<I', VIS))
                vm.write(VIS + 0x06, struct.pack('<h', vis_y))
            vm.write(VAL_CELL, struct.pack('<i', sel_car))
        vm.write(SUBDATA + 15 * 0x100 + 8, struct.pack('<i', p15_sub2))

        vm.write(0x4c4fc8 + 0x358, struct.pack('<I', ptrs[page]))
        vm.write(0x4c4fc8 + 0x36e, struct.pack('<i', page_changed))
        vm.write(0x4c4fc8 + 0x36c, struct.pack('<H', edit))
        vm.write(0x4c4fc8 + 0x118, struct.pack('<I', CTRL))

        vm.write(0x50f070, struct.pack('<i', cd_tracks))
        vm.write(0x50f7a8, struct.pack('<i', net_players))
        vm.write(0x50f9e4, struct.pack('<i', net_mode))
        vm.write(0x4be60c, struct.pack('<i', lang))
        vm.write(0x4be858, struct.pack('<i', car_cnt))
        vm.write(0x4beb40, struct.pack('<d', dt))
        vm.write(0x4be850, struct.pack('<d', t850))
        vm.write(0x4be598, struct.pack('<d', t598))
        vm.write(0x4bf570, struct.pack('<d', script_phase))
        vm.write(0x4be8a0, struct.pack('<d', trans_b))
        vm.write(0x4be58c, struct.pack('<i', bg_dirty))
        vm.write(0x4bf554, struct.pack('<i', 0))
        vm.write(0x4be728, struct.pack('<i', 0))
        vm.write(0x4be6d8, struct.pack('<i', 0))
        vm.write(0x4be87c, struct.pack('<i', move_t))
        vm.write(0x4be5fc, struct.pack('<i', move_dir))
        vm.write(0x4be724, struct.pack('<i', track_t))
        vm.write(0x4be568, struct.pack('<i', net_frames))
        vm.write(0x4be6e0 + 0x30, struct.pack('<4i', 2, 0, net_ready, 0))
        vm.write(0x4be6e0, struct.pack('<4i', 0, 1, 2, 3))
        vm.write(0x4be730, struct.pack('<i', 0))
        vm.write(0x47dc30, struct.pack('<2i', 320, 200))
        vm.write(0x49373c, struct.pack('<d', last_t))
        vm.write(0x4be840, struct.pack('<I', FB))
        vm.write(0x4be8b8, struct.pack('<I', BG))
        vm.write(0x4be81c, struct.pack('<I', ALT))
        vm.write(0x4be84c, struct.pack('<I', CARS))
        vm.write(0x4be820, struct.pack('<I', TRACKS))
        vm.write(0x4be8a8, struct.pack('<I', FLAGS))
        vm.write(0x4be848, struct.pack('<i', 100))
        vm.write(0x4bf55c, struct.pack('<i', 200))
        vm.write(0x4bf558, struct.pack('<i', 300))
        vm.write(0x4be824, struct.pack('<i', 301))
        vm.write(0x4be844, struct.pack('<i', 302))
        vm.write(0x4be800, struct.pack('<i', 303))
        vm.write(0x4be618, struct.pack('<5i', 400, 401, 402, 403, 404))
        vm.write(0x4be7d0, struct.pack('<12i', *[500 + i for i in range(12)]))
        vm.write(0x54f960, struct.pack('<4i', 600, 601, 602, 603))
        vm.write(0x563c58, struct.pack('<I', SYSSPR))
        vm.write(SYSSPR, struct.pack('<4i', 0, 0, 16, 12))
        vm.write(0x4be610, struct.pack('<I', 0x770000))
        vm.write(0x525e64, struct.pack('<I', 0x770100))
        vm.write(0x552fd0, struct.pack('<8i', 0, 1, 2, 3, 4, 5, 6, 7))
        vm.write(0x63f2e0, b'\x00' * (8 * 1600))
        vm.write(0x47dc70, bytes(range(256)))
        vm.write(0x47dd70, bytes(256))

        # Persistent settings
        settings = bytearray(0x200)
        settings[0x00:0x04] = b'\x00\x00\x00\x00' if p1_empty else b'P1\x00\x00'
        settings[0x0f:0x13] = b'\x00\x00\x00\x00' if d0_empty else b'D0\x00\x00'
        struct.pack_into('<i', settings, 0x0c, diff)
        struct.pack_into('<i', settings, 0xf3, game_diff)
        struct.pack_into('<i', settings, 0xf7, cd_sel)
        struct.pack_into('<i', settings, 0x123, 1)
        struct.pack_into('<i', settings, 0x127, 0)
        struct.pack_into('<i', settings, 0x153, 2)
        struct.pack_into('<i', settings, 0x15f, 0)
        struct.pack_into('<i', settings, 0x163, 2)
        struct.pack_into('<4i', settings, 0x17f, 10, 11, 12, 13)
        struct.pack_into('<2i', settings, 0x19f, sel_car, sel_car)
        vm.write(0x4bf580, bytes(settings))
        vm.write(0x4ba9f0, struct.pack('<2i', 1, 1))
        vm.write(0x4ba9f0 + 0x44, struct.pack('<2i', 1, 1))

        hook_ret(0x456d40, do_handle)
        hook_ret(0x40b820, stub('draw_page_bg'))
        hook_ret(0x40c1e0, stub('draw_records'))
        hook_ret(0x40c740, stub('script_frame'))
        hook_ret(0x40b7a0, stub('spr', fmt='<3i'))
        hook_ret(0x40b7d0, do_xf)
        hook_ret(0x403e70, stub('upd_audio'))
        hook_ret(0x446240, stub('shade', fmt='<I4iI2iI2i'))
        hook_ret(0x4564d0, do_width)
        hook_ret(0x456660, do_font)
        hook_ret(0x40c5a0, do_car)
        hook_ret(0x404800, stub('apply_cfg'))
        hook_ret(0x456cc0, stub('cfg', fmt='<5I'))
        hook_ret(0x4010f0, stub('bg_clear'))
        hook_ret(0x401140, stub('bg_add', fmt='<5i'))
        hook_ret(0x401190, stub('bg_draw', fmt='<2I'))
        hook_ret(0x4695c0, do_sprintf)
        hook_ret(0x40cec0, stub('lobby', fmt='<2I'))
        hook_ret(0x40d200, stub('net_sync', fmt='<2I'))
        hook_ret(0x4045e0, stub('set_vd_b', fmt='<Ii'))

        sp = STACK
        vm.write(sp, words(STOP, 0xdeadbeef))
        uc.reg_write(UC_X86_REG_ESP, sp)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            uc.reg_write(reg, value)
        execute_reusable(uc, ENTRY if original else CANDIDATE, STOP, max_insns=1000000)
        for h in hooks:
            uc.hook_del(h)
        assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
        assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff

        return dict(
            final=dict(
                keys14=bytes(uc.mem_read(0x47dd70 + 14, 1))[0],
                keys_sub=[bytes(uc.mem_read(0x47dd70 + k, 1))[0] for k in (10, 11, 12, 13)],
                p1=bytes(uc.mem_read(0x4bf580, 4)).hex(),
                d0=bytes(uc.mem_read(0x4bf580 + 0x0f, 4)).hex(),
                joy_en=[struct.unpack('<i', bytes(uc.mem_read(0x4ba9f0 + 4, 4)))[0],
                        struct.unpack('<i', bytes(uc.mem_read(0x4ba9f0 + 0x48, 4)))[0]],
                net_state=struct.unpack('<i', bytes(uc.mem_read(0x4be6e0 + 0x30, 4)))[0],
                net_frames=struct.unpack('<i', bytes(uc.mem_read(0x4be568, 4)))[0],
                fb_sha=hashlib.sha256(bytes(uc.mem_read(FB, 64000))).hexdigest(),
                bg_sha=hashlib.sha256(bytes(uc.mem_read(BG, 64000))).hexdigest(),
                ctrl_cd=bytes(uc.mem_read(CTRL + 0xcd, 1))[0],
                p10_max=struct.unpack('<i', bytes(uc.mem_read(SUBDATA + 10 * 0x100 + 64, 4)))[0],
                lookup=struct.unpack('<I', bytes(uc.mem_read(0x63f2d8, 4)))[0],
                phase=round(struct.unpack('<d', bytes(uc.mem_read(0x4bf570, 8)))[0], 8),
                flags=[struct.unpack('<i', bytes(uc.mem_read(a, 4)))[0] for a in (
                    0x4bf554, 0x4be728, 0x4be6d8, 0x4be58c, 0x4be588, 0x4be594,
                    0x4be848, 0x4bf55c,
                )],
            ),
            accesses=events,
        )

    def compare(self, variants):
        retail = self.engine(None)
        engines = {name: self.engine(code) for name, code in variants.items()}
        cases = []
        for label, args in CASES:
            orig = self.observe(retail, True, **args)
            outcomes = {k: self.observe(vm, False, **args) for k, vm in engines.items()}
            cases.append(row(label, orig, outcomes))
        return cases


if __name__ == '__main__':
    oracle = FrameOracle()
    owner = 'decomp/src/menu.c'
    run_contract_v2(
        'menu-draw-page-frame-v1', owner, owner, '_Menu_DrawPageFrame',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '    if (editing == 0) keys[14] = 250;',
            '250;',
            '251;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
