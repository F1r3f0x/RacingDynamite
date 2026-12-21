"""Differential contract for Menu_Tick (0x2c00, menu.c)."""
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

ENTRY = 0x402c00
EXTENT = 3307
BODY_HASH = 'c29db725ca57cfbf02a44801ac7313c6af0b9dec036b8b966a583f0520f9115e'

HEAP = 0x760000
CTRL = 0x760000
PAGE = 0x760400
BUF1 = 0x761000
BUF2 = 0x771000
BUFS = 0x781000
HELPER_BASE = 0x784000
END = 0x788000

STATIC_HELPERS = (
    '_Menu_StoredDoubleNonZero',
    '_Menu_DoubleBitsNonZero',
    '_Menu_IsNaNBits',
    '_Menu_LtOrUnord',
    '_Menu_LeOrUnord',
    '_Menu_PollAndStartCDTrack',
    '_Menu_FreeCdpBuffers',
)

DATA = {
    '_g_cdAudioMediaPresent': 0x50ef4c,
    '_g_cdTrackCount': 0x50f070,
    '_g_joystickDevices': 0x4ba9f0,
    '_g_menuActivePalette': 0x4be5b0,
    '_g_menuAudioEnabled': 0x4be874,
    '_g_menuAudioInitialized': 0x4be5f0,
    '_g_menuCarNetworkState': 0x4be6e0,
    '_g_menuCdpFileBuffers': 0x4be880,
    '_g_menuCdpStream': 0x4be5b8,
    '_g_menuDeltaTime': 0x4beb40,
    '_g_menuFrameBuffer': 0x4be840,
    '_g_menuItemPointers': 0x4be768,
    '_g_menuMasterVolume': 0x4be590,
    '_g_menuPageRuntime': 0x4c4fc8,
    '_g_menuPaletteData': 0x4beb38,
    '_g_menuPersistentSettings': 0x4bf580,
    '_g_menuSettingsText': 0x47e940,
    '_g_menuStartupTables': 0x47dc30,
    '_g_menuStepDeltaTime': 0x4be578,
    '_g_menuSubState': 0x4be600,
    '_g_menuTickCoefficients': 0x479060,
    '_g_menuTickStepIndex': 0x4be878,
    '_g_menuTimer560': 0x4be560,
    '_g_menuTimer598': 0x4be598,
    '_g_menuTimer5a8': 0x4be5a8,
    '_g_menuTimer850': 0x4be850,
    '_g_menuTransitionTimerA': 0x4be8c0,
    '_g_menuTransitionTimerStorageB': 0x4be8a0,
    '_g_menuCdpClipIndex': 0x4be56c,
    '_g_menuPaletteBufferPrimary': 0x4be580,
    '_g_menuAudioVoiceHandle': 0x4be584,
    '_g_menuTwoPlayerPageTimer': 0x4be588,
    '_g_menuPageRedrawRequired': 0x4be58c,
    '_g_menuSinglePlayerPageTimer': 0x4be594,
    '_g_menuTickResult': 0x4be5a0,
    '_g_menuJoystickPrevAxisX': 0x4be5e0,
    '_g_menuJoystickPrevAxisY': 0x4be5e8,
    '_g_menuCarSlideDirection': 0x4be5fc,
    '_g_menuCdPollTimer': 0x4be608,
    '_g_menuAppliedCdTrackMode': 0x4be62c,
    '_g_menuPendingMultiplayerSelection': 0x4be634,
    '_g_menuPaletteBufferSecondary': 0x4be720,
    '_g_menuTrackPreviewAnimTimer': 0x4be724,
    '_g_menuTrackPreviewDirty': 0x4be728,
    '_g_menuPresentedFrameCount': 0x4be72c,
    '_g_menuExitRequested': 0x4be828,
    '_g_menuJoystickPrevButtonA': 0x4be830,
    '_g_menuJoystickPrevButtonB': 0x4be838,
    '_g_menuCarSelectAnimTimer': 0x4be87c,
    '_g_menuIntroVoiceHandleA': 0x4be8b0,
    '_g_menuIntroVoiceHandleB': 0x4be8b4,
    '_g_menuPageBackgroundBuffer': 0x4be8b8,
    '_g_menuAppliedCdMusicLevel': 0x4be8bc,
    '_g_menuPendingSceneInit': 0x4bf550,
    '_g_menuCarBannerDirty': 0x4bf554,
    '_g_menuKeyConflictTimer': 0x4bf564,
}

CALLS = {
    '_Audio_CheckCDMediaPresent': 0x457b50,
    '_Audio_FreeSampleEntry': 0x458d80,
    '_Audio_InitCDTracks': 0x457da0,
    '_Audio_IsCDPlaying': 0x457b10,
    '_Audio_PlayCDTrack': 0x457ed0,
    '_Audio_ResolveVoiceHandle': 0x457aa0,
    '_Audio_SetCDAudioEnabled': 0x457cf0,
    '_Audio_SetMasterVolume': 0x457ae0,
    '_Audio_SilenceOutputThunk': 0x457910,
    '_Color_BlendPalette': 0x4464f0,
    '_Crt_Delete': 0x4694c0,
    '_Crt_Random': 0x4694e0,
    '_File_Write': 0x457590,
    '_Game_SetPalette': 0x412560,
    '_Gfx_SetPaletteNative': 0x456c40,
    '_Gfx_SetViewDistance': 0x410d70,
    '_Gfx_SurfaceRestoreDispatch': 0x456c50,
    '_Input_PollNative': 0x455ef0,
    '_Joystick_PollDevices': 0x459a20,
    '_Menu_ApplySettings': 0x404800,
    '_Menu_CdpDecodeFrame': 0x412610,
    '_Menu_CdpOpenFile': 0x412580,
    '_Menu_DrawNotifications': 0x404380,
    '_Menu_DrawTransitionWave': 0x4043f0,
    '_Menu_FlipScreen': 0x403da0,
    '_Menu_GetDeltaTime': 0x403df0,
    '_Menu_InitSceneResources': 0x40ca60,
    '_Menu_PlaySound': 0x403d40,
    '_Menu_SetViewDistanceA': 0x4045b0,
    '_Menu_SyncMultiplayerTransition': 0x40d200,
    '_Menu_TickStub': 0x403b00,
    '_Menu_UpdateAudio': 0x403e70,
    '_Menu_UpdateVehiclePreview': 0x4109d0,
    '__ftol': FTOL,
}

CASES = [
    ('substate-nonzero-early-return', dict(substate=2, ret_val=5)),
    ('negative-dt-skip-loop-and-present', dict(dt=-1.0, ret_val=0)),
    ('multistep-joystick-axes-and-buttons', dict(dt=1.5, j0_en=1, j0_b0=1, j0_b1=1, j0_ax=-40, j0_ay=35, j1_en=1, j1_b0=0, j1_ax=50, j1_ay=-50)),
    ('joystick-page-skip-and-deadzone', dict(dt=0.5, j0_en=1, j0_b0=1, j0_ax=10, page_slot=5, j1_en=1, j1_b1=1, j1_ay=10)),
    ('cdp-decode-wrap-and-palette-fade-in', dict(dt=0.5, t850=35.0, t560=5.5, cdp_rc=1, cdp_frame=2)),
    ('cdp-decode-eof-next-file-and-fade-out', dict(dt=0.5, t850=1255.0, t560=3.0, cdp_rc=0, cdp_idx=2, cdp_frame=1)),
    ('cdp-decode-last-file-and-complete', dict(dt=0.5, t850=1336.0, t560=3.0, cdp_rc=0, cdp_idx=5, voice_ok=1, free_cdp=1)),
    ('cdp-intro-fade-in-and-final-fade', dict(dt=-1.0, t850=15.0)),
    ('cdp-intro-voices-start-and-zero-buffers', dict(dt=-1.0, t850=100.0, intro_flag=1)),
    ('cdp-final-fade-out', dict(dt=-1.0, t850=1315.0, free_cdp=1)),
    ('idle-anim-wrap-and-trigger', dict(dt=0.5, t850=0.0, t598=3780.0)),
    ('settings-timer-exit3', dict(dt=1.0, t_a=28.0, t5a8=28.0)),
    ('multiplayer-timer-net0-ready0-exit2', dict(dt=1.0, t_b=28.0, net_state=0, net_ready=0)),
    ('multiplayer-timer-net2-ready1-exit2', dict(dt=1.0, t_b=28.0, net_state=2, net_ready=1)),
    ('multiplayer-timer-net2-ready2-no-sync', dict(dt=1.0, t_b=28.0, net_state=2, net_ready=2)),
    ('timers-notices-cd-random-and-volume', dict(dt=0.5, t_ctrl=150, page_slot=4, t_n1=580, t_n2=580, t_prev=180, cd_en=10, cd_old=5, cd_track=-1, cd_poll=1990, cd_playing=0, cd_media=1, vol=5, audio_init=1)),
    ('timers-cd-track-zero-and-change', dict(dt=0.5, t_ctrl=390, page_slot=6, cd_en=1, cd_old=1, cd_track=0, cd_old_tr=2, cd_media=1, load_set=0, vol=0, vol_old=6553, audio_init=1, audio_en=1)),
    ('preview-minus1-and-adjust', dict(dt=-1.0, preview_rc=-1)),
    ('preview-adjust-and-three-waves', dict(dt=-1.0, page_slot=0x1c // 4, preview_adj=2, t5a8=10.0, t_a=2.0, t_b=25.0, t_idle=1080)),
    ('nan-timer-edges', dict(dt=0.0, t850=float('nan'), t560=float('nan'), t5a8=float('nan'), t_a=float('nan'), t_b=float('nan'))),
]


def _extract_helpers(obj_path):
    coff = Coff(obj_path.read_bytes())
    addr = HELPER_BASE
    blobs = {}
    addrs = {}
    for name in STATIC_HELPERS:
        code, refs = coff.function(name)
        addrs[name] = addr
        blobs[name] = (addr, code, refs)
        addr = (addr + len(code) + 15) & ~15
    assert addr <= END
    return blobs, addrs


class MenuTickOracle:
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
        self.helper_blobs, self.helper_addrs = _extract_helpers(obj_path)

        self.all_data = dict(DATA)
        self.data = {k: v for k, v in self.all_data.items() if k not in (
            '_g_cdAudioMediaPresent', '_g_cdTrackCount',
        )}
        self.all_calls = dict(CALLS)
        self.all_calls.update(self.helper_addrs)
        self.calls = {k: v for k, v in self.all_calls.items() if k not in (
            '_Audio_CheckCDMediaPresent', '_Audio_InitCDTracks', '_Audio_PlayCDTrack',
            '_Crt_Delete', '_Crt_Random', '_Menu_IsNaNBits',
        )}

        self.helper_mem = bytearray(END - HELPER_BASE)
        for name, (haddr, code, refs) in self.helper_blobs.items():
            needed_calls = {n: self.all_calls[n] for _, n, k in refs if k == 20}
            needed_data = {n: self.all_data[n] for _, n, k in refs if k == 6}
            bound = bind_body((code, refs), haddr, needed_calls, needed_data)
            off = haddr - HELPER_BASE
            self.helper_mem[off:off + len(bound)] = bound

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)],
                              candidate_size=0x4000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def observe(self, vm, original, substate=0, ret_val=0, dt=0.0,
                j0_en=0, j0_b0=0, j0_b1=0, j0_ax=0, j0_ay=0,
                j1_en=0, j1_b0=0, j1_b1=0, j1_ax=0, j1_ay=0,
                page_slot=-1, t850=0.0, t560=0.0, t598=0.0, t5a8=0.0,
                t_a=0.0, t_b=0.0, cdp_rc=1, cdp_idx=0, cdp_frame=0,
                voice_ok=0, intro_flag=0, net_state=0, net_ready=0,
                t_ctrl=0, t_n1=0, t_n2=0, t_prev=0, t_idle=0,
                cd_en=0, cd_old=0, cd_track=1, cd_old_tr=1, cd_poll=0,
                cd_playing=1, cd_media=0, vol=0, vol_old=0, audio_init=0,
                audio_en=0, load_set=1, free_cdp=0, preview_rc=0, preview_adj=0):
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

        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(HELPER_BASE, bytes(self.helper_mem))
        vm.write(BUF1, b'\xaa' * 0xfa00)
        vm.write(BUF2, b'\xbb' * 0xfa00)

        # Joystick devices (stride 0x44)
        for j, (en, b0, b1, ax, ay) in enumerate(((j0_en, j0_b0, j0_b1, j0_ax, j0_ay), (j1_en, j1_b0, j1_b1, j1_ax, j1_ay))):
            base_j = 0x4ba9f0 + j * 0x44
            vm.write(base_j + 0x00, struct.pack('<2i', en, en))
            vm.write(base_j + 0x10, struct.pack('<2h', ax, ay))
            vm.write(base_j + 0x20, struct.pack('<2B', b0, b1))

        # Item pointers + runtime
        ptrs = [0x900000 + i * 0x100 for i in range(24)]
        vm.write(0x4be768, struct.pack('<24I', *ptrs))
        saved_page = ptrs[page_slot] if page_slot >= 0 else PAGE
        vm.write(0x4c4fc8 + 0x358, struct.pack('<I', saved_page))
        vm.write(0x4c4fc8 + 0x118, struct.pack('<I', CTRL))

        # Globals
        vm.write(0x4be600, struct.pack('<i', substate))
        vm.write(0x4be5a0, struct.pack('<i', ret_val))
        vm.write(0x4be828, struct.pack('<i', 0))
        vm.write(0x4be72c, struct.pack('<i', 100))
        vm.write(0x4be850, struct.pack('<d', t850))
        vm.write(0x4be560, struct.pack('<d', t560))
        vm.write(0x4be598, struct.pack('<d', t598))
        vm.write(0x4be5a8, struct.pack('<d', t5a8))
        vm.write(0x4be8c0, struct.pack('<d', t_a))
        vm.write(0x4be8a0, struct.pack('<d', t_b))
        vm.write(0x4be56c, struct.pack('<i', cdp_idx))
        vm.write(0x4be5b8 + 0x2c, struct.pack('<H', cdp_frame))
        vm.write(0x4be880, struct.pack('<6I', 0x1111, 0x2222, 0x3333, 0x4444, 0x5555, 0x6666))
        vm.write(0x4be6e0 + 0x30, struct.pack('<4i', net_state, 0, net_ready, 0))
        vm.write(0x47dc30 + 24, struct.pack('<i', intro_flag))
        vm.write(0x47dc30 + 56, struct.pack('<i', load_set))
        vm.write(0x4be8b8, struct.pack('<I', BUF1))
        vm.write(0x4be840, struct.pack('<I', BUF2))
        vm.write(0x4be8b0, struct.pack('<i', 11))
        vm.write(0x4be8b4, struct.pack('<i', 22))
        vm.write(0x4be87c, struct.pack('<i', t_ctrl))
        vm.write(0x4be594, struct.pack('<i', t_n1))
        vm.write(0x4be588, struct.pack('<i', t_n2))
        vm.write(0x4be724, struct.pack('<i', t_prev))
        vm.write(0x4bf564, struct.pack('<i', t_idle))
        vm.write(0x4be608, struct.pack('<i', cd_poll))
        vm.write(0x4be8bc, struct.pack('<i', cd_old))
        vm.write(0x4be62c, struct.pack('<i', cd_old_tr))
        vm.write(0x50ef4c, struct.pack('<i', cd_media))
        vm.write(0x50f070, struct.pack('<i', 5))
        vm.write(0x4be590, struct.pack('<i', vol_old))
        vm.write(0x4be5f0, struct.pack('<i', audio_init))
        vm.write(0x4be874, struct.pack('<i', audio_en))
        vm.write(0x4bf550, struct.pack('<i', free_cdp))
        vm.write(0x4be634, struct.pack('<i', preview_adj))
        vm.write(0x4be5b0, struct.pack('<I', 0x550000))
        vm.write(0x4beb38, struct.pack('<I', 0x550100))
        vm.write(0x4be580, struct.pack('<I', 0x550200))
        vm.write(0x4be720, struct.pack('<I', 0x550300))
        vm.write(0x4be5b8 + 0x04, struct.pack('<I', 0x550400))
        vm.write(0x4be830, struct.pack('<2i', 0, 0))
        vm.write(0x4be838, struct.pack('<2i', 0, 0))
        vm.write(0x4be5e0, struct.pack('<2i', 0, 0))
        vm.write(0x4be5e8, struct.pack('<2i', 0, 0))
        vm.write(0x4be58c, struct.pack('<i', 0))
        vm.write(0x4bf554, struct.pack('<i', 0))
        vm.write(0x4be728, struct.pack('<i', 0))
        vm.write(0x4be5fc, struct.pack('<i', 1))
        vm.write(0x4bf580 + 0xf7, struct.pack('<3i', cd_track, cd_en, vol))

        # Menu_GetDeltaTime stub returns dt on x87 ST(0)
        vm.write(BUFS, struct.pack('<d', dt))
        vm.write(0x403df0, b'\xdd\x05' + struct.pack('<I', BUFS) + b'\xc3')

        def do_resolve(uc_, sp_):
            h = struct.unpack('<i', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            events.append(('resolve', h))
            if not voice_ok:
                return 0
            addr = BUFS + 0x100 + (h & 0xf) * 0x40
            uc_.mem_write(addr + 0x10, struct.pack('<i', 99))
            return addr

        def do_wave(uc_, sp_):
            w = struct.unpack('<d', bytes(uc_.mem_read(sp_ + 4, 8)))[0]
            events.append(('wave', 'nan' if w != w else round(w, 6)))
            return None

        hook_ret(0x456c50, stub('restore'))
        hook_ret(0x459a20, stub('joy_poll'))
        hook_ret(0x455ef0, stub('in_poll'))
        hook_ret(0x403b00, stub('tick_stub'))
        hook_ret(0x403e70, stub('upd_audio'))
        hook_ret(0x412610, stub('cdp_dec', rc=cdp_rc, fmt='<I'))
        hook_ret(0x412580, stub('cdp_open', fmt='<I'))
        hook_ret(0x412560, stub('game_pal', fmt='<I'))
        hook_ret(0x410d70, stub('view_dist', fmt='<i'))
        hook_ret(0x456c40, stub('set_pal', fmt='<I'))
        hook_ret(0x457aa0, do_resolve)
        hook_ret(0x457910, stub('silence'))
        hook_ret(0x458d80, stub('free_smp', fmt='<3i'))
        hook_ret(0x404800, stub('apply_cfg'))
        hook_ret(0x457590, stub('file_wr', fmt='<2Ii'))
        hook_ret(0x40d200, stub('net_sync', fmt='<2I'))
        hook_ret(0x457b10, stub('cd_play', rc=cd_playing))
        hook_ret(0x457b50, stub('cd_media'))
        hook_ret(0x457da0, stub('cd_init'))
        hook_ret(0x4694e0, stub('rand', rc=16384))
        hook_ret(0x457ed0, stub('play_cd', fmt='<i'))
        hook_ret(0x4464f0, stub('blend', fmt='<3Ii'))
        hook_ret(0x403d40, stub('play_snd', rc=77, fmt='<4i'))
        hook_ret(0x457cf0, stub('cd_en', fmt='<i'))
        hook_ret(0x457ae0, stub('master_vol', fmt='<i'))
        hook_ret(0x4694c0, stub('del', fmt='<I'))
        hook_ret(0x40ca60, stub('init_scene'))
        hook_ret(0x4109d0, stub('preview', rc=preview_rc))
        hook_ret(0x4045b0, stub('set_vd_a', fmt='<Ii'))
        hook_ret(0x4043f0, do_wave)
        hook_ret(0x404380, stub('draw_notif'))
        hook_ret(0x403da0, stub('flip'))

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

        def rd_d(va):
            v = struct.unpack('<d', bytes(uc.mem_read(va, 8)))[0]
            return 'nan' if v != v else round(v, 8)

        return dict(
            final=dict(
                ret=uc.reg_read(UC_X86_REG_EAX),
                cnt=struct.unpack('<i', bytes(uc.mem_read(0x4be72c, 4)))[0],
                t850=rd_d(0x4be850), t560=rd_d(0x4be560), t598=rd_d(0x4be598),
                t5a8=rd_d(0x4be5a8), t_a=rd_d(0x4be8c0), t_b=rd_d(0x4be8a0),
                step_dt=rd_d(0x4be578), dt=rd_d(0x4beb40),
                exit_flag=struct.unpack('<i', bytes(uc.mem_read(0x4be828, 4)))[0],
                load_set=struct.unpack('<i', bytes(uc.mem_read(0x47dc30 + 56, 4)))[0],
                intro_flag=struct.unpack('<i', bytes(uc.mem_read(0x47dc30 + 24, 4)))[0],
                net_ready=struct.unpack('<i', bytes(uc.mem_read(0x4be6e0 + 0x38, 4)))[0],
                ctrl=bytes(uc.mem_read(CTRL, 0xe0)).hex(),
                page14=struct.unpack('<i', bytes(uc.mem_read(saved_page + 0x14, 4)))[0],
                buf1_sha=hashlib.sha256(bytes(uc.mem_read(BUF1, 0xfa00))).hexdigest(),
                buf2_sha=hashlib.sha256(bytes(uc.mem_read(BUF2, 0xfa00))).hexdigest(),
                flags=[struct.unpack('<i', bytes(uc.mem_read(a, 4)))[0] for a in (
                    0x4be56c, 0x4be58c, 0x4bf554, 0x4be728, 0x4be5fc, 0x4be87c,
                    0x4be594, 0x4be588, 0x4be724, 0x4bf564, 0x4be608, 0x4be8bc,
                    0x4be62c, 0x4be590, 0x4be5f0, 0x4be874, 0x4bf550, 0x4be634,
                    0x4be8b0, 0x4be8b4,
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
    oracle = MenuTickOracle()
    owner = 'decomp/src/menu.c'
    run_contract_v2(
        'menu-tick-v1', owner, owner, '_Menu_Tick',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '    if (g_menuSubState != 0)\n        return g_menuTickResult;',
            'return g_menuTickResult;',
            'return g_menuTickResult + 1;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
