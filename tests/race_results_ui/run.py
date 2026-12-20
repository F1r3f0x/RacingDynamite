"""Differential contract for Race_UpdateResultsUi (race_results_ui.c)."""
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

ENTRY = 0x438a60
EXTENT = 14688
BODY_HASH = 'd32d1479a5e49c597807e55a4cef8a9b9bce594d357ba9896b9b13d962eee9ba'

HEAP = 0x760000
RACERS = 0x760000
PLAYERS = 0x774000
SURF = 0x776000
SURF_SIZE = 0x25800
SHADE = 0x79c000
LUT = 0x79c200
TAB = 0x79c400
CMDS = 0x79c600
FMT_BUF = 0x79c800
HELPER_BASE = 0x79e000
END = 0x7a2000

RACER_STRIDE = 0x484c
PLAYER_STRIDE = 0x4c

STATIC_HELPERS = (
    '_results_lt_or_unord',
    '_results_le_or_unord',
    '_results_clear_surface',
    '_results_restore_display',
    '_results_draw_prompt_banner',
    '_results_draw_points_rows',
    '_results_capture_rank_order',
)

DATA = {
    '_g_ChampionshipCredits': 0x552f28,
    '_g_CurrentTrackIndex': 0x552fc4,
    '_g_IsSplitScreen': 0x55306c,
    '_g_NumRacers': 0x6192f0,
    '_g_PlayerCarChoice': 0x5530a8,
    '_g_ScreenSizeSetting': 0x527f28,
    '_g_SystemFonts': 0x552fd0,
    '_g_TimeTrialActive': 0x563da0,
    '_g_fonts': 0x63f2e0,
    '_g_gameHeight563C10': 0x563c10,
    '_g_gameMode527F6C': 0x527f6c,
    '_g_gameResolutionMode': 0x552fc0,
    '_g_gameSavedSettings': 0x6393a0,
    '_g_gameSurfaceBuffer563DB0': 0x563db0,
    '_g_gameWidth553000': 0x553000,
    '_g_ghostBestTime525E44': 0x525e44,
    '_g_ghostDisplayName601680': 0x601680,
    '_g_hudFinishTransform': 0x563d70,
    '_g_hudFinishX': 0x552d90,
    '_g_hudFinishY': 0x552df0,
    '_g_hudPositionFormat': 0x493c78,
    '_g_leaderVehicle4949A4': 0x4949a4,
    '_g_lisaDrawCommands': 0x63c5bc,
    '_g_logStringFormat': 0x4920e8,
    '_g_menuRasterContext': 0x498730,
    '_g_pActiveTAB': 0x563be4,
    '_g_pCreditIconSprite': 0x5287e8,
    '_g_pGameColorLookup': 0x525e64,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pGameSurfaceBuffer563D40': 0x563d40,
    '_g_pShadeTable5DFE64': 0x5dfe64,
    '_g_pauseMenuStrings': 0x494d58,
    '_g_raceGhostStyleScores': 0x492a08,
    '_g_raceHudAlternateHandles': 0x5287b8,
    '_g_raceHudPanelHandle': 0x528794,
    '_g_raceHudResultHandles': 0x5286f4,
    '_g_raceHudSystemGridHandles': 0x52870c,
    '_g_raceNetworkState': 0x552f10,
    '_g_raceOrderingModeFlag553068': 0x553068,
    '_g_raceResultsSelection563D68': 0x563d68,
    '_g_raceTime553090': 0x553090,
    '_g_raceTrackStyle563CE8': 0x563ce8,
    '_g_raceTrialLimitFlag563C60': 0x563c60,
    '_g_resetHudPhase552F68': 0x552f68,
    '_g_resetHudTimers6192A0': 0x6192a0,
    '_g_resetPlayerWords553010': 0x553010,
    '_g_resetRacePosition54F9D0': 0x54f9d0,
    '_g_resetSavedPositions563D00': 0x563d00,
    '_g_resetTrack619310': 0x619310,
    '_g_resetTurbo5DB038': 0x5db038,
    '_g_resetWord54F978': 0x54f978,
    '_g_resetWord54F988': 0x54f988,
    '_g_resetWord563CE0': 0x563ce0,
    '_g_resultsAdvance': 0x4961c8,
    '_g_resultsAwardScale': 0x47a650,
    '_g_resultsCentiseconds': 0x47a630,
    '_g_resultsCompleted': 0x495f70,
    '_g_resultsCongratulations': 0x4969a8,
    '_g_resultsContinue': 0x495860,
    '_g_resultsFixedScale': 0x47a648,
    '_g_resultsGoldFirst': 0x47a698,
    '_g_resultsGoldRequired': 0x497058,
    '_g_resultsGoldSecond': 0x47a6a0,
    '_g_resultsLeagues': 0x496678,
    '_g_resultsNextLeague': 0x496f68,
    '_g_resultsNextLeagueLine': 0x47a6a8,
    '_g_resultsPanelScale': 0x47a658,
    '_g_resultsParticleFrames': 0x47a6b8,
    '_g_resultsParticleRange': 0x47a6b0,
    '_g_resultsPlayAgain': 0x495698,
    '_g_resultsPointsFormat': 0x496948,
    '_g_resultsRankedPlayers': 0x525e70,
    '_g_resultsRejectWaveOrigin': 0x47a640,
    '_g_resultsRejectWaveScale': 0x47a638,
    '_g_resultsRejected': 0x496420,
    '_g_resultsState601664': 0x601664,
    '_g_resultsTextFifth': 0x47a690,
    '_g_resultsTextFourth': 0x47a688,
    '_g_resultsTextScale': 0x47a668,
    '_g_resultsTextSecond': 0x47a678,
    '_g_resultsTextThird': 0x47a680,
    '_g_resultsTextTop': 0x47a670,
    '_g_resultsTitle': 0x495470,
    '_g_resultsTotalPoints': 0x553040,
    '_g_resultsTotalScore': 0x4955e0,
    '_g_resultsTrackScore': 0x495528,
    '_g_resultsWaitingHost': 0x4957a8,
    '_g_spriteRenderLookup': 0x63f2d8,
    '_g_variable5285C8': 0x5285c8,
    '_g_variable553070': 0x553070,
    '_g_variable553280': 0x553280,
}

CALLS = {
    '_Audio_PlayCDTrack': 0x457ed0,
    '_Font_DrawText': 0x456660,
    '_Font_GetTextWidth': 0x4564d0,
    '_Gfx_ConfigureDispatch': 0x456cc0,
    '_Gfx_DrawDispatch': 0x456d20,
    '_Gfx_SetClipDispatch': 0x456cf0,
    '_Menu_AddBackgroundNode': 0x401140,
    '_Menu_ClearBackgroundNodes': 0x4010f0,
    '_Menu_DrawBackground': 0x401190,
    '_Race_ConfigureScreenResolution': 0x43dea0,
    '_Race_FormatLapTime': 0x4407c0,
    '_Race_ShadeBlit': 0x446240,
    '_Random_GetUnitFloat': 0x446180,
    '_sprintf': 0x4695c0,
    '_Race_DrawResultsPrompt': 0x43c3c0,
    '__ftol': FTOL,
}

CASES = [
    ('early-return-active-human-with-resize', dict(screen_sz=1, r0_done=0, p0_cpu=0)),
    ('page0-normal-mode1-lang0', dict(page=0, mode=1, lang=0, finished_cnt=2, cached_cnt=0, word_978=1, pos_9d0=1, net=0)),
    ('page0-net4-waiting-host', dict(page=0, mode=0, lang=2, net=4, finished_cnt=2, cached_cnt=0)),
    ('page0-mode0-continue-lang1', dict(page=0, mode=0, lang=1, net=0, finished_cnt=1, cached_cnt=0)),
    ('page0-ghost-ordering-beats-ghost', dict(page=0, mode=1, ordering=1, ghost_time=5000, r0_time=45.0, race_time=55.0, word_978=1, pos_9d0=0, finished_cnt=1, cached_cnt=0)),
    ('page0-ghost-ordering-nan-time', dict(page=0, mode=1, ordering=1, n_racers=1, ghost_time=5000, r0_time=float('nan'), race_time=float('nan'), word_978=1, pos_9d0=1, finished_cnt=1, cached_cnt=0)),
    ('page0-mode3-elimination', dict(page=0, mode=3, r0_place=3, r1_place=4, word_978=1, pos_9d0=0, finished_cnt=2, cached_cnt=0)),
    ('page2-track-score-lang3', dict(page=2, mode=1, lang=3, word_978=1, res=1, pos_9d0=1, finished_cnt=2, cached_cnt=0)),
    ('page4-total-score-advance', dict(page=4, mode=1, lang=4, style=4, diff=1, r0_place=1, r1_place=3, word_978=1, pos_9d0=1, finished_cnt=2, cached_cnt=0)),
    ('page4-total-score-completed-style6', dict(page=4, mode=1, lang=5, style=6, diff=3, r0_place=2, r1_place=5, finished_cnt=2, cached_cnt=0)),
    ('page4-total-score-failed', dict(page=4, mode=1, lang=0, style=4, diff=0, r0_place=5, r1_place=6, split=0, finished_cnt=2, cached_cnt=0)),
    ('page6-finalize-unlock-style4-award', dict(page=6, mode=1, lang=0, style=4, diff=0, r0_place=1, r1_place=2, saved0=20, saved1=5, timer_5d4=10, hud_t0=100, snd_cd=0, rng=0.35)),
    ('page6-finalize-unlock-style6-diff3', dict(page=6, mode=1, lang=2, style=6, diff=3, r0_place=1, r1_place=2, saved0=30, saved1=1, timer_5d4=30, hud_t0=50, split=0, snd_cd=1, res=1)),
    ('page6-award-second-place-gold-required', dict(page=6, mode=1, lang=1, style=5, diff=1, r0_place=2, r1_place=1, saved0=2, saved1=20, timer_5d4=12, hud_t0=5, split=0, snd_cd=1)),
    ('page6-reject-credits-retry', dict(page=6, mode=1, lang=0, r0_place=5, credits=2, sel_988=0)),
    ('page6-reject-zero-credits-wave', dict(page=6, mode=1, r0_place=5, credits=0, phase=1.2345)),
    ('page8-two-player-p2-wins-lowres', dict(page=8, lang=0, res=0, r0_place=3, r1_place=1, saved0=5, saved1=15, style=1, n_racers=2)),
    ('page8-two-player-p1-wins-highres', dict(page=8, lang=5, res=1, r0_place=1, r1_place=4, saved0=15, saved1=5, style=2, n_racers=2)),
    ('record-insertion-best-and-laps-split', dict(page=1, split=1, r0_done=1, r1_done=1, p0_cpu=0, rec_w0=0, rec_w1=0, track=1, r0_time=10.5, r0_lap1=3.0, r0_lap2=2.5, r0_lap3=4.0, r1_time=9.0, r1_lap1=2.0, net=2)),
    ('record-insertion-nan-time', dict(page=1, split=0, r0_done=1, p0_cpu=0, rec_w0=0, track=0, r0_time=float('nan'), r0_lap1=float('nan'), r0_lap2=50.0, r0_lap3=50.0, net=2)),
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
    assert addr <= END, f'Helper region overflow: {hex(addr)} > {hex(END)}'
    return blobs, addrs


class ResultsUiOracle:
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
        obj_path = ROOT / mf['objects']['decomp/src/race_results_ui.c']['object']
        self.helper_blobs, self.helper_addrs = _extract_helpers(obj_path)

        self.data = dict(DATA)
        self.calls = dict(CALLS)
        self.calls.update(self.helper_addrs)

        self.helper_mem = bytearray(END - HELPER_BASE)
        for name, (haddr, code, refs) in self.helper_blobs.items():
            needed_calls = {n: self.calls[n] for _, n, k in refs if k == 20}
            needed_data = {n: self.data[n] for _, n, k in refs if k == 6}
            bound = bind_body((code, refs), haddr, needed_calls, needed_data)
            off = haddr - HELPER_BASE
            self.helper_mem[off:off + len(bound)] = bound

    def engine(self, code):
        vm = ReusableEmulator(BASE, self.image, [(HEAP, bytes(END - HEAP), UC_PROT_ALL)],
                              candidate_size=0x4000)
        if code:
            vm.uc.mem_write(CANDIDATE, code)
        return vm

    def _cstr(self, uc, addr):
        out = bytearray()
        for i in range(96):
            b = bytes(uc.mem_read(addr + i, 1))[0]
            if b == 0:
                break
            out.append(b)
        return out.hex()

    def observe(self, vm, original, page=1, mode=1, lang=0, style=4, diff=0,
                track=0, res=0, split=0, net=0, n_racers=2, screen_sz=0,
                ordering=0, ghost_time=5000, race_time=40.0,
                finished_cnt=0, cached_cnt=0, word_978=0, pos_9d0=0,
                r0_done=1, r1_done=1, p0_cpu=0, rec_w0=1, rec_w1=1,
                r0_place=1, r1_place=2, r0_time=20.0, r1_time=25.0,
                r0_lap1=6.0, r0_lap2=7.0, r0_lap3=8.0, r1_lap1=50.0,
                saved0=0, saved1=0, timer_5d4=0, hud_t0=100, snd_cd=0,
                credits=0, sel_988=0, phase=0.0, rng=0.25):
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

        def do_resize(uc_, sp_):
            events.append(('resize',))
            return 0

        def do_clip(uc_, sp_):
            args = struct.unpack('<4i', bytes(uc_.mem_read(sp_ + 4, 16)))
            events.append(('clip', *args))
            return 1

        def do_cfg(uc_, sp_):
            args = struct.unpack('<5I', bytes(uc_.mem_read(sp_ + 4, 20)))
            events.append(('cfg', *args))
            return 1

        def do_draw(uc_, sp_):
            h, pp, xp = struct.unpack('<3I', bytes(uc_.mem_read(sp_ + 4, 12)))
            px, py = struct.unpack('<2i', bytes(uc_.mem_read(pp, 8)))
            xf = None
            if xp:
                sc, ang = struct.unpack('<2f', bytes(uc_.mem_read(xp, 8)))
                xf = (round(sc, 4), round(ang, 4))
            events.append(('draw', h, px, py, xf))
            return 1

        def do_width(uc_, sp_):
            tp, fid = struct.unpack('<Ii', bytes(uc_.mem_read(sp_ + 4, 8)))
            s = self._cstr(uc_, tp)
            events.append(('width', s, fid))
            return (len(s) // 2) * 6 + 4

        def do_font(uc_, sp_):
            tp, fid, fx, fy = struct.unpack('<I3i', bytes(uc_.mem_read(sp_ + 4, 16)))
            events.append(('font', self._cstr(uc_, tp), fid, fx, fy))
            return 1

        def do_bg_add(uc_, sp_):
            args = struct.unpack('<5i', bytes(uc_.mem_read(sp_ + 4, 20)))
            events.append(('bg_add', *args))
            return None

        def do_bg_draw(uc_, sp_):
            dst, pitch = struct.unpack('<Ii', bytes(uc_.mem_read(sp_ + 4, 8)))
            events.append(('bg_draw', dst, pitch))
            return None

        def do_bg_clear(uc_, sp_):
            events.append(('bg_clear',))
            return None

        def do_fmt_time(uc_, sp_):
            val = struct.unpack('<d', bytes(uc_.mem_read(sp_ + 4, 8)))[0]
            txt = 'NaN' if val != val else f'T{int(val)}'
            uc_.mem_write(FMT_BUF, txt.encode('ascii') + b'\x00')
            events.append(('fmt_time', 'nan' if val != val else round(val, 2)))
            return FMT_BUF

        def do_shade(uc_, sp_):
            args = struct.unpack('<I4iI2iI2i', bytes(uc_.mem_read(sp_ + 4, 44)))
            events.append(('shade', *args))
            return None

        def do_cd(uc_, sp_):
            tr = struct.unpack('<i', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            events.append(('cd', tr))
            return 0

        def do_child(uc_, sp_):
            events.append(('child_3c3c0',))
            return None

        def do_sprintf(uc_, sp_):
            dst, fmt_p = struct.unpack('<2I', bytes(uc_.mem_read(sp_ + 4, 8)))
            fmt = bytes.fromhex(self._cstr(uc_, fmt_p))
            if fmt == b'%s':
                arg_p = struct.unpack('<I', bytes(uc_.mem_read(sp_ + 12, 4)))[0]
                out = bytes.fromhex(self._cstr(uc_, arg_p))
            elif b'%s' in fmt:
                arg_p = struct.unpack('<I', bytes(uc_.mem_read(sp_ + 12, 4)))[0]
                out = fmt.replace(b'%s', bytes.fromhex(self._cstr(uc_, arg_p)), 1)
            elif b'%d' in fmt:
                a1 = struct.unpack('<i', bytes(uc_.mem_read(sp_ + 12, 4)))[0]
                out = fmt.replace(b'%d', str(a1).encode('ascii'), 1)
            else:
                out = fmt
            uc_.mem_write(dst, out + b'\x00')
            events.append(('sprintf', dst if dst >= 0x6393a0 else 'stk', out.hex()))
            return len(out)

        vm.write(HEAP, b'\x00' * (END - HEAP))
        vm.write(HELPER_BASE, bytes(self.helper_mem))
        vm.write(SURF, b'\xcc' * SURF_SIZE)

        for i in range(2):
            po = PLAYERS + i * PLAYER_STRIDE
            vm.write(po + 0x00, struct.pack('<i', i + 1))
            vm.write(po + 0x04, struct.pack('<i', p0_cpu if i == 0 else 0))
            vm.write(po + 0x2c, struct.pack('<4i', 0, 0, 320, 200))
            name = b'P1' if i == 0 else b'P2'
            vm.write(po + 0x3c, name + b'\x00')

        for i in range(2):
            ro = RACERS + i * RACER_STRIDE
            vm.write(ro + 0x3a0, struct.pack('<i', r0_place if i == 0 else r1_place))
            vm.write(ro + 0x3a4, struct.pack('<d', r0_time if i == 0 else r1_time))
            vm.write(ro + 0x3bc, struct.pack('<d', r0_lap1 if i == 0 else r1_lap1))
            vm.write(ro + 0x3c4, struct.pack('<d', r0_lap2 if i == 0 else 50.0))
            vm.write(ro + 0x3cc, struct.pack('<d', r0_lap3 if i == 0 else 50.0))
            vm.write(ro + 0x528, struct.pack('<i', r0_done if i == 0 else r1_done))
            vm.write(ro + 0x5d4, struct.pack('<i', timer_5d4 if i == 0 else 0))

        vm.write(0x527f28, struct.pack('<i', screen_sz))
        vm.write(0x5530a8, struct.pack('<i', page))
        vm.write(0x527f6c, struct.pack('<i', mode))
        vm.write(0x563ce8, struct.pack('<i', style))
        vm.write(0x552fc4, struct.pack('<i', track))
        vm.write(0x552fc0, struct.pack('<i', res))
        vm.write(0x55306c, struct.pack('<i', split))
        vm.write(0x552f10, struct.pack('<3i', net, 0, 0))
        vm.write(0x6192f0, struct.pack('<i', n_racers))
        vm.write(0x553068, struct.pack('<i', ordering))
        vm.write(0x525e44, struct.pack('<i', ghost_time))
        vm.write(0x553090, struct.pack('<d', race_time))
        vm.write(0x553280, struct.pack('<i', finished_cnt))
        vm.write(0x553070, struct.pack('<i', cached_cnt))
        vm.write(0x54f978, struct.pack('<i', word_978))
        vm.write(0x54f9d0, struct.pack('<i', pos_9d0))
        vm.write(0x5db038, struct.pack('<i', 120))
        vm.write(0x552f28, struct.pack('<i', credits))
        vm.write(0x54f988, struct.pack('<i', sel_988))
        vm.write(0x563ce0, struct.pack('<i', snd_cd))
        vm.write(0x552f68, struct.pack('<d', phase))
        vm.write(0x563c60, struct.pack('<i', 0))
        vm.write(0x563da0, struct.pack('<i', 0))
        vm.write(0x563d68, struct.pack('<i', 9))
        vm.write(0x5285c8, struct.pack('<i', 9))
        vm.write(0x619310, struct.pack('<i', 9))
        vm.write(0x601664, struct.pack('<i', 9))
        vm.write(0x4949a4, struct.pack('<i', 9))
        vm.write(0x553000, struct.pack('<i', 320 if res == 0 else 640))
        vm.write(0x563c10, struct.pack('<i', 200 if res == 0 else 480))
        vm.write(0x552fd0, struct.pack('<8i', 0, 1, 2, 3, 4, 5, 6, 7))
        vm.write(0x552ffc, struct.pack('<I', PLAYERS))
        vm.write(0x5daffc, struct.pack('<I', RACERS))
        vm.write(0x563d40, struct.pack('<I', SURF))
        vm.write(0x5dfe64, struct.pack('<I', SHADE))
        vm.write(0x525e64, struct.pack('<I', LUT))
        vm.write(0x563be4, struct.pack('<I', TAB))
        vm.write(0x63c5bc, struct.pack('<I', CMDS))
        vm.write(0x63f2d8, struct.pack('<I', 0))
        vm.write(0x553010, struct.pack('<8i', rec_w0, rec_w1, 0, 0, 0, 0, 0, 0))
        vm.write(0x563d00, struct.pack('<8i', saved0, saved1, 0, 0, 0, 0, 0, 0))
        vm.write(0x6192a0, struct.pack('<20i', *([hud_t0] * 20)))
        vm.write(0x525e70, struct.pack('<8i', 0, 1, 2, 3, 4, 5, 6, 7))
        vm.write(0x553040, struct.pack('<8i', 0, 0, 0, 0, 0, 0, 0, 0))
        vm.write(0x5286f4, struct.pack('<6I', *[300 + i for i in range(6)]))
        vm.write(0x52870c, struct.pack('<12I', *[400 + i for i in range(12)]))
        vm.write(0x528794, struct.pack('<I', 500))
        vm.write(0x5287b8, struct.pack('<12I', *[600 + i for i in range(12)]))
        vm.write(0x5287e8, struct.pack('<I', 700))
        vm.write(0x601680, b'GHOST\x00' + b'\x00' * 26)
        vm.write(0x563d70, struct.pack('<2f', 0.0, 0.0))
        vm.write(0x552d90, struct.pack('<6i', 0, 0, 0, 0, 0, 0))
        vm.write(0x552df0, struct.pack('<6i', 0, 0, 0, 0, 0, 0))
        vm.write(0x498730, b'\x00' * 32)
        vm.write(0x63f2e0, b'\x00' * (8 * 1600))

        # Game saved settings
        settings = bytearray(0x600)
        struct.pack_into('<i', settings, 0x0c, diff)
        struct.pack_into('<i', settings, 0xf3, style)
        struct.pack_into('<i', settings, 0x587, 0)
        struct.pack_into('<i', settings, 0x58b, 0)
        struct.pack_into('<i', settings, 0x593, lang)
        settings[0x6c:0x70] = b'AL\x00\x00'
        settings[0x7b:0x7f] = b'BO\x00\x00'
        for t in range(3):
            tb = t * 120
            for slot in range(5):
                settings[tb + 0x1bf + slot * 4:tb + 0x1bf + slot * 4 + 3] = f'R{slot}'.encode('ascii') + b'\x00'
                struct.pack_into('<d', settings, tb + 0x1d3 + slot * 8, 100.0 + slot * 10.0)
                settings[tb + 0x1fb + slot * 4:tb + 0x1fb + slot * 4 + 3] = f'L{slot}'.encode('ascii') + b'\x00'
                struct.pack_into('<d', settings, tb + 0x20f + slot * 8, 30.0 + slot * 5.0)
        vm.write(0x6393a0, bytes(settings))

        # RNG stub
        vm.write(FMT_BUF + 0x100, struct.pack('<d', rng))
        vm.write(0x446180, b'\xdd\x05' + struct.pack('<I', FMT_BUF + 0x100) + b'\xc3')

        hook_ret(0x43dea0, do_resize)
        hook_ret(0x456cf0, do_clip)
        hook_ret(0x456cc0, do_cfg)
        hook_ret(0x456d20, do_draw)
        hook_ret(0x4564d0, do_width)
        hook_ret(0x456660, do_font)
        hook_ret(0x401140, do_bg_add)
        hook_ret(0x401190, do_bg_draw)
        hook_ret(0x4010f0, do_bg_clear)
        hook_ret(0x4407c0, do_fmt_time)
        hook_ret(0x446240, do_shade)
        hook_ret(0x457ed0, do_cd)
        hook_ret(0x43c3c0, do_child)
        hook_ret(0x4695c0, do_sprintf)

        sp = STACK
        vm.write(sp, words(STOP, 0xdeadbeef))
        uc.reg_write(UC_X86_REG_ESP, sp)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            uc.reg_write(reg, value)
        execute_reusable(uc, ENTRY if original else CANDIDATE, STOP, max_insns=5000000)
        for h in hooks:
            uc.hook_del(h)
        assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
        assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff

        tb = track * 120
        return dict(
            final=dict(
                ret=uc.reg_read(UC_X86_REG_EAX),
                page=struct.unpack('<i', bytes(uc.mem_read(0x5530a8, 4)))[0],
                screen_sz=struct.unpack('<i', bytes(uc.mem_read(0x527f28, 4)))[0],
                sel=struct.unpack('<i', bytes(uc.mem_read(0x563d68, 4)))[0],
                var_c8=struct.unpack('<i', bytes(uc.mem_read(0x5285c8, 4)))[0],
                var_70=struct.unpack('<i', bytes(uc.mem_read(0x553070, 4)))[0],
                next_tr=struct.unpack('<i', bytes(uc.mem_read(0x619310, 4)))[0],
                state_64=struct.unpack('<i', bytes(uc.mem_read(0x601664, 4)))[0],
                leader=struct.unpack('<i', bytes(uc.mem_read(0x4949a4, 4)))[0],
                snd_cd=struct.unpack('<i', bytes(uc.mem_read(0x563ce0, 4)))[0],
                ctx=list(struct.unpack('<8I', bytes(uc.mem_read(0x498730, 32)))),
                lookup=struct.unpack('<I', bytes(uc.mem_read(0x63f2d8, 4)))[0],
                surf_sha=hashlib.sha256(bytes(uc.mem_read(SURF, SURF_SIZE))).hexdigest(),
                ranked=list(struct.unpack('<6i', bytes(uc.mem_read(0x525e70, 24)))),
                totals=list(struct.unpack('<6i', bytes(uc.mem_read(0x553040, 24)))),
                timers=list(struct.unpack('<20i', bytes(uc.mem_read(0x6192a0, 80)))),
                fx=list(struct.unpack('<6i', bytes(uc.mem_read(0x552d90, 24)))),
                fy=list(struct.unpack('<6i', bytes(uc.mem_read(0x552df0, 24)))),
                xf=[round(v, 5) for v in struct.unpack('<2f', bytes(uc.mem_read(0x563d70, 8)))],
                rec_w=list(struct.unpack('<2i', bytes(uc.mem_read(0x553010, 8)))),
                diff=struct.unpack('<i', bytes(uc.mem_read(0x6393a0 + 0x0c, 4)))[0],
                unlock=list(struct.unpack('<2i', bytes(uc.mem_read(0x6393a0 + 0x587, 8)))),
                rec_race=bytes(uc.mem_read(0x6393a0 + tb + 0x1bf, 60)).hex(),
                rec_lap=bytes(uc.mem_read(0x6393a0 + tb + 0x1fb, 60)).hex(),
                font_aligns=[struct.unpack('<i', bytes(uc.mem_read(0x63f2e0 + f * 1600 + 4, 4)))[0] for f in (1, 6, 7)],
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
    oracle = ResultsUiOracle()
    owner = 'decomp/src/race_results_ui.c'
    run_contract_v2(
        'race-results-ui-v1', owner, owner, '_Race_UpdateResultsUi',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '    return g_gameHeight563C10 - 1;',
            'g_gameHeight563C10 - 1;',
            'g_gameHeight563C10;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
