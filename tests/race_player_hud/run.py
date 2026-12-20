"""Differential contract for Race_DrawPlayerHud (race_player_hud.c)."""
import hashlib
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
from port_harness_v2 import ReusableEmulator, execute_reusable, run_contract_v2
from table_init.contract import BASE, CANDIDATE, PRESERVED, STACK, STOP, VALUES, row, words
from windows_tracking import load_target

ENTRY = 0x43ef30
EXTENT = 6284
BODY_HASH = 'c07b89cd7de8874b5fcadfc1a02d3a258172074369afba24d5b67706fdc6e09a'

HEAP = 0x760000
RACERS = 0x760000
PLAYERS = 0x76a000
CONFIGS = 0x76a400
ROADS = 0x76a800
SEGS = 0x76b000
CMDS = 0x76b400
PKT = 0x76b500
SPEEDO = 0x76b700
COORDS = 0x76b800
ASSETS = 0x76b900
FMT_BUF = 0x76bc00
SHADE = 0x76bd00
RNG_VAL = 0x76be00
END = 0x76c000

RACER_STRIDE = 0x484c
PLAYER_STRIDE = 0x4c
CONFIG_STRIDE = 0xc8

DATA = {
    '_g_ActiveFontColor': 0x54f9d4,
    '_g_IsSplitScreen': 0x55306c,
    '_g_NumRacers': 0x6192f0,
    '_g_RaceTimer': 0x54f980,
    '_g_RaceTimer_P2': 0x552e48,
    '_g_SpeedoPosition': 0x553770,
    '_g_TrackSegmentTable': 0x552e40,
    '_g_TrackSplineCount': 0x5287f8,
    '_g_gameMode527F6C': 0x527f6c,
    '_g_gameResolutionMode': 0x552fc0,
    '_g_gameSavedSettings': 0x6393a0,
    '_g_hudCountdown100': 0x47a8f8,
    '_g_hudCountdown150': 0x47a918,
    '_g_hudCountdown200': 0x47a920,
    '_g_hudCountdown50': 0x47a910,
    '_g_hudDecrease': 0x47a8d0,
    '_g_hudFinishFrameRange': 0x47a940,
    '_g_hudFinishTransform': 0x563d70,
    '_g_hudFinishX': 0x552d90,
    '_g_hudFinishY': 0x552df0,
    '_g_hudFinishedFrames': 0x47a908,
    '_g_hudHalf': 0x47a8b0,
    '_g_hudJitterCenter': 0x47a938,
    '_g_hudJitterMinus': 0x47a8c0,
    '_g_hudJitterPlus': 0x47a8b8,
    '_g_hudJitterRange': 0x47a930,
    '_g_hudLowPower': 0x47a8f0,
    '_g_hudNoCountdown': 0x47a8c8,
    '_g_hudPositionFormat': 0x493c78,
    '_g_hudPositionTotalFormat': 0x499728,
    '_g_hudProgressDelay': 0x47a900,
    '_g_hudRoadIcons': 0x497d78,
    '_g_hudUnknownTime': 0x499730,
    '_g_hudWarningEnglish': 0x499710,
    '_g_hudWarningFrench': 0x499690,
    '_g_hudWarningGerman': 0x4996fc,
    '_g_hudWarningItalian': 0x4996e4,
    '_g_hudWarningSpanish': 0x4996cc,
    '_g_hudWarningSwedish': 0x4996b0,
    '_g_lisaDrawCommands': 0x63c5bc,
    '_g_lisaRasterPacketStorage': 0x63c600,
    '_g_menuRasterContext': 0x498730,
    '_g_pGamePlayers': 0x552ffc,
    '_g_pGameRacerStates': 0x5daffc,
    '_g_pShadeTable5DFE64': 0x5dfe64,
    '_g_pTrackRoadSequence': 0x552f60,
    '_g_pVehicleConfigs': 0x5daff4,
    '_g_raceDeltaTime563D80': 0x563d80,
    '_g_raceHudAssetGridHandles': 0x528764,
    '_g_raceHudAssetHandles': 0x5285e0,
    '_g_raceHudAssetTable': 0x563d8c,
    '_g_raceHudCoordinateTable': 0x553780,
    '_g_raceHudMarkerHandle': 0x5287f4,
    '_g_raceHudPanelHandle': 0x528794,
    '_g_raceHudSmallGridHandles': 0x52873c,
    '_g_raceHudTallHandle': 0x5287ec,
    '_g_raceHudWideTallHandle': 0x5287f0,
    '_g_raceNetworkState': 0x552f10,
    '_g_raceOrderingElapsedTime5285D8': 0x5285d8,
    '_g_raceOrderingModeFlag553068': 0x553068,
    '_g_racePaused': 0x494990,
    '_g_raceTrackStyle563CE8': 0x563ce8,
    '_g_resetBeep563C38': 0x563c38,
    '_g_resetEliminationCount527F24': 0x527f24,
    '_g_resetFinish5531C0': 0x5531c0,
    '_g_resetHudTimers6192A0': 0x6192a0,
    '_g_resetShake527F40': 0x527f40,
    '_g_spriteRenderLookup': 0x63f2d8,
}

CALLS = {
    '_Font_DrawText': 0x456660,
    '_Gfx_DrawDispatch': 0x456d20,
    '_Gfx_SetClipDispatch': 0x456cf0,
    '_Race_AddNotification': 0x441170,
    '_Race_DrawNotifications': 0x441250,
    '_Race_ExecuteRasterCommands': 0x438030,
    '_Race_FormatLapTime': 0x4407c0,
    '_Race_PlaySpatialSound': 0x43e710,
    '_Random_GetUnitFloat': 0x446180,
    '_sprintf': 0x4695c0,
    '_Race_DrawSpeedometer': 0x440840,
    '__ftol': FTOL,
}

CASES = [
    ('mode1-lap0-normal', dict(mode=1, laps=0, timer_p2=-1.0, n_racers=1)),
    ('mode1-lap3-standings-finished', dict(mode=1, laps=3, timer_p2=-1.0, n_racers=2, done=1, rank=2, rank_fin=1, font=1)),
    ('mode1-shake-minus-and-power-inc', dict(mode=1, shake=25.0, rng=0.2, pwr_lvl=1.0, pwr_tgt=2, dt=10.0, warn_state=0, power=50.0, font=0)),
    ('mode1-shake-plus-and-power-dec', dict(mode=1, shake=25.0, rng=0.8, pwr_lvl=9.0, pwr_tgt=1, dt=10.0, warn_state=0, power=110.0, font=2)),
    ('mode1-paused-net-freeze-and-countdown-100', dict(mode=1, shake=25.0, paused=1, net=2, timer_p2=120.0, beep=0, warn_state=0, power=120.0, warn_timer=3)),
    ('mode1-countdown-50-and-150', dict(mode=1, timer_p2=75.0, beep=1, power=10.0, warn_timer=0)),
    ('mode1-countdown-150-beep', dict(mode=1, timer_p2=175.0, beep=1, power=10.0, warn_state=1)),
    ('mode1-countdown-go-beep', dict(mode=1, timer_p2=-1.0, elapsed=100.0, beep=2, sec=-2, seg_icon=19, flash=3, style=3)),
    ('mode1-wrong-way-icon', dict(mode=1, timer_p2=-1.0, sec=3, prev_sec=8, wrong_way=30, ordering=1)),
    ('mode3-elim-lang5-split-p1', dict(mode=3, player=1, split=1, res=1, n_racers=2, elim_cnt=2, rank=2, lang=5, elapsed=300.0, r0_done=1, r0_fin_frame=4.0, r0_rank_fin=2, r1_done=0)),
    ('mode3-elim-lang0-single-and-finish', dict(mode=3, player=0, split=0, res=0, n_racers=2, elim_cnt=2, rank=2, lang=0, timer=5.0, done=1, rank_fin=1, timer_5d4=15, shake_cnt=10, hud_t0=120, finish_snd=0)),
    ('mode1-finish-panel-no-xf-and-particles', dict(mode=1, timer=10.0, done=1, rank_fin=2, timer_5d4=30, shake_cnt=5, hud_t0=50, finish_snd=1, rng=0.4)),
    ('nan-timers-and-power', dict(mode=1, timer_p2=float('nan'), timer=float('nan'), power=float('nan'), elapsed=float('nan'), warn_state=0, done=1, rank_fin=1)),
]


class HudOracle:
    def __init__(self):
        self.target, raw = load_target(ROOT)
        pe = pefile.PE(data=raw)
        assert pe.OPTIONAL_HEADER.ImageBase == BASE
        self.image = pe.get_memory_mapped_image()
        assert hashlib.sha256(pe.get_data(ENTRY - BASE, EXTENT)).hexdigest() == BODY_HASH
        self.runtime = locked_conversion(ROOT, self.image)
        self.data = dict(DATA)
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
        return out.decode('ascii', errors='replace')

    def observe(self, vm, original, player=0, mode=1, laps=0, timer=0.0, timer_p2=-1.0,
                elapsed=0.0, n_racers=1, ordering=0, split=0, res=0, elim_cnt=2,
                done=0, rank=1, rank_fin=1, shake=0.0, rng=0.25, paused=0, net=0,
                pwr_lvl=0.0, pwr_tgt=0, dt=1.0, warn_state=0, power=0.0, warn_timer=0,
                font=0, beep=0, sec=1, prev_sec=1, wrong_way=0, seg_icon=0, flash=0,
                style=0, lang=0, r0_done=0, r0_fin_frame=0.0, r0_rank_fin=2,
                r1_done=0, timer_5d4=0, shake_cnt=0, hud_t0=0, finish_snd=0):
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

        def do_clip(uc_, sp_):
            args = struct.unpack('<4i', bytes(uc_.mem_read(sp_ + 4, 16)))
            events.append(('clip', *args))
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

        def do_fmt_time(uc_, sp_):
            val = struct.unpack('<d', bytes(uc_.mem_read(sp_ + 4, 8)))[0]
            txt = f'T{int(val)}'
            uc_.mem_write(FMT_BUF, txt.encode('ascii') + b'\x00')
            events.append(('fmt_time', round(val, 2)))
            return FMT_BUF

        def do_font(uc_, sp_):
            tp, fid, fx, fy = struct.unpack('<I3i', bytes(uc_.mem_read(sp_ + 4, 16)))
            events.append(('font', self._cstr(uc_, tp), fid, fx, fy))
            return 1

        def do_sprintf(uc_, sp_):
            dst, fmt_p = struct.unpack('<2I', bytes(uc_.mem_read(sp_ + 4, 8)))
            fmt = self._cstr(uc_, fmt_p)
            if '%d/%d' in fmt:
                a1, a2 = struct.unpack('<2i', bytes(uc_.mem_read(sp_ + 12, 8)))
                txt = fmt % (a1, a2)
            elif '%d' in fmt:
                a1 = struct.unpack('<i', bytes(uc_.mem_read(sp_ + 12, 4)))[0]
                txt = fmt % a1
            else:
                txt = fmt
            uc_.mem_write(dst, txt.encode('ascii') + b'\x00')
            events.append(('sprintf', txt))
            return len(txt)

        def do_speedo(uc_, sp_):
            idx = struct.unpack('<i', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            events.append(('speedo', idx))
            return 0

        def do_raster(uc_, sp_):
            ctx = struct.unpack('<I', bytes(uc_.mem_read(sp_ + 4, 4)))[0]
            c0, c1, c2 = struct.unpack('<3I', bytes(uc_.mem_read(CMDS, 12)))
            p0 = struct.unpack('<12I', bytes(uc_.mem_read(PKT, 48)))
            p1 = struct.unpack('<12I', bytes(uc_.mem_read(PKT + 48, 48)))
            events.append(('raster', ctx, c0 == PKT, c1 == PKT + 48, c2, p0, p1))
            return 0

        def do_sound(uc_, sp_):
            args = struct.unpack('<7i2f', bytes(uc_.mem_read(sp_ + 4, 36)))
            events.append(('sound', *args[:7], round(args[7], 2), round(args[8], 2)))
            return 0

        def do_notify_add(uc_, sp_):
            tp, dur, yoff, tgt = struct.unpack('<I3i', bytes(uc_.mem_read(sp_ + 4, 16)))
            events.append(('notify_add', self._cstr(uc_, tp), dur, yoff, tgt))
            return 1

        def do_notify_draw(uc_, sp_):
            events.append(('notify_draw',))
            return 0

        vm.write(HEAP, b'\x00' * (END - HEAP))
        for i in range(2):
            po = PLAYERS + i * PLAYER_STRIDE
            vm.write(po + 0x00, struct.pack('<i', i + 1))
            vm.write(po + 0x2c, struct.pack('<4i', i * 160, 0, 160 + i * 160, 120))
            co = CONFIGS + i * CONFIG_STRIDE
            vm.write(co + 0x38, struct.pack('<d', shake if i == player else 0.0))

        for i in range(2):
            ro = RACERS + i * RACER_STRIDE
            vm.write(ro + 0x48, struct.pack('<d', 12.5 + i))
            vm.write(ro + 0x50, struct.pack('<d', -33.75 - i))
            vm.write(ro + 0x27c, struct.pack('<i', pwr_tgt if i == player else 0))
            vm.write(ro + 0x280, struct.pack('<d', pwr_lvl if i == player else 0.0))
            vm.write(ro + 0x364, struct.pack('<i', sec if i == player else 2))
            vm.write(ro + 0x368, struct.pack('<i', prev_sec if i == player else 2))
            vm.write(ro + 0x374, struct.pack('<i', laps if i == player else 0))
            vm.write(ro + 0x39c, struct.pack('<i', rank if i == player else 1))
            vm.write(ro + 0x3a0, struct.pack('<i', rank_fin if i == player else (r0_rank_fin if i == 0 else 2)))
            vm.write(ro + 0x3a4, struct.pack('<d', 10.0))
            vm.write(ro + 0x3ac, struct.pack('<d', 20.0))
            vm.write(ro + 0x3bc, struct.pack('<d', 30.0))
            vm.write(ro + 0x3c4, struct.pack('<d', 40.0))
            vm.write(ro + 0x3cc, struct.pack('<d', 50.0))
            if i == player:
                vm.write(ro + 0x528, struct.pack('<i', done))
            elif i == 0:
                vm.write(ro + 0x528, struct.pack('<i', r0_done))
            else:
                vm.write(ro + 0x528, struct.pack('<i', r1_done))
            vm.write(ro + 0x534, struct.pack('<d', power if i == player else 0.0))
            vm.write(ro + 0x53c, struct.pack('<i', warn_state if i == player else 0))
            vm.write(ro + 0x540, struct.pack('<i', warn_timer if i == player else 0))
            vm.write(ro + 0x580, struct.pack('<i', wrong_way if i == player else 0))
            vm.write(ro + 0x5d4, struct.pack('<i', timer_5d4 if i == player else 0))
            vm.write(ro + 0x5f8, struct.pack('<i', flash if i == player else 0))
            vm.write(ro + 0x60c, struct.pack('<d', r0_fin_frame if i == 0 else 0.0))

        for i in range(16):
            vm.write(ROADS + i * 24, struct.pack('<6i', i % 8, 0, 0, (i % 8), 0, 0))
            vm.write(SEGS + i * 12, struct.pack('<3i', 0, 0, seg_icon))

        vm.write(SPEEDO, struct.pack('<8i', 10, 20, 30, 40, 50, 60, 70, 80))
        vm.write(COORDS, struct.pack('<28i', *[i * 2 + 1 for i in range(28)]))
        vm.write(ASSETS + 0x228, struct.pack('<i', 16))

        vm.write(0x5285e0, struct.pack('<49I', *[1000 + i for i in range(49)]))
        vm.write(0x52873c, struct.pack('<10I', *[2000 + i for i in range(10)]))
        vm.write(0x528764, struct.pack('<12I', *[3000 + i for i in range(12)]))
        vm.write(0x528794, struct.pack('<4I', *[4000 + i for i in range(4)]))
        vm.write(0x5287ec, struct.pack('<3I', 5000, 5001, 5002))

        vm.write(0x54f9d4, struct.pack('<i', font))
        vm.write(0x55306c, struct.pack('<i', split))
        vm.write(0x6192f0, struct.pack('<i', n_racers))
        vm.write(0x54f980, struct.pack('<d', timer))
        vm.write(0x552e48, struct.pack('<d', timer_p2))
        vm.write(0x5285d8, struct.pack('<d', elapsed))
        vm.write(0x553068, struct.pack('<i', ordering))
        vm.write(0x553770, struct.pack('<I', SPEEDO))
        vm.write(0x552e40, struct.pack('<I', SEGS))
        vm.write(0x5287f8, struct.pack('<i', 16))
        vm.write(0x527f6c, struct.pack('<i', mode))
        vm.write(0x552fc0, struct.pack('<i', res))
        vm.write(0x6393a0 + 0x593, struct.pack('<i', lang))
        vm.write(0x63c5bc, struct.pack('<I', CMDS))
        vm.write(0x63c600, struct.pack('<I', PKT))
        vm.write(0x552ffc, struct.pack('<I', PLAYERS))
        vm.write(0x5daffc, struct.pack('<I', RACERS))
        vm.write(0x5dfe64, struct.pack('<I', SHADE))
        vm.write(0x552f60, struct.pack('<I', ROADS))
        vm.write(0x5daff4, struct.pack('<I', CONFIGS))
        vm.write(0x563d80, struct.pack('<d', dt))
        vm.write(0x563d8c, struct.pack('<I', ASSETS))
        vm.write(0x553780, struct.pack('<I', COORDS))
        vm.write(0x552f10, struct.pack('<3i', net, 0, 0))
        vm.write(0x494990, struct.pack('<i', paused))
        vm.write(0x563ce8, struct.pack('<i', style))
        vm.write(0x563c38, struct.pack('<i', beep))
        vm.write(0x527f24, struct.pack('<i', elim_cnt))
        vm.write(0x5531c0, struct.pack('<2i', finish_snd, finish_snd))
        vm.write(0x6192a0, struct.pack('<20i', *([hud_t0] * 20)))
        vm.write(0x527f40, struct.pack('<2i', shake_cnt, shake_cnt))
        vm.write(0x563d70, struct.pack('<2f', 0.0, 0.0))
        vm.write(0x552d90, struct.pack('<20i', *([0] * 20)))
        vm.write(0x552df0, struct.pack('<20i', *([0] * 20)))
        vm.write(0x63f2d8, struct.pack('<I', 0))

        vm.write(RNG_VAL, struct.pack('<d', rng))
        vm.write(0x446180, b'\xdd\x05' + struct.pack('<I', RNG_VAL) + b'\xc3')

        hook_ret(0x456cf0, do_clip)
        hook_ret(0x456d20, do_draw)
        hook_ret(0x4407c0, do_fmt_time)
        hook_ret(0x456660, do_font)
        hook_ret(0x4695c0, do_sprintf)
        hook_ret(0x440840, do_speedo)
        hook_ret(0x438030, do_raster)
        hook_ret(0x43e710, do_sound)
        hook_ret(0x441170, do_notify_add)
        hook_ret(0x441250, do_notify_draw)

        sp = STACK
        vm.write(sp, words(STOP, player, 0xdeadbeef))
        uc.reg_write(UC_X86_REG_ESP, sp)
        uc.reg_write(UC_X86_REG_EFLAGS, 0x202)
        uc.reg_write(UC_X86_REG_FPTAG, 0xffff)
        for reg, value in zip(PRESERVED, VALUES):
            uc.reg_write(reg, value)
        execute_reusable(uc, ENTRY if original else CANDIDATE, STOP)
        for h in hooks:
            uc.hook_del(h)
        assert uc.reg_read(UC_X86_REG_ESP) == sp + 4
        assert tuple(uc.reg_read(reg) for reg in PRESERVED) == VALUES
        assert not uc.reg_read(UC_X86_REG_EFLAGS) & 0x400
        assert uc.reg_read(UC_X86_REG_FPTAG) == 0xffff

        ro = RACERS + player * RACER_STRIDE
        return dict(
            final=dict(
                lookup=struct.unpack('<I', bytes(uc.mem_read(0x63f2d8, 4)))[0],
                pwr_lvl=round(struct.unpack('<d', bytes(uc.mem_read(ro + 0x280, 8)))[0], 6),
                warn_timer=struct.unpack('<i', bytes(uc.mem_read(ro + 0x540, 4)))[0],
                flash=struct.unpack('<i', bytes(uc.mem_read(ro + 0x5f8, 4)))[0],
                beep=struct.unpack('<i', bytes(uc.mem_read(0x563c38, 4)))[0],
                finish_snd=list(struct.unpack('<2i', bytes(uc.mem_read(0x5531c0, 8)))),
                xf=[round(v, 4) for v in struct.unpack('<2f', bytes(uc.mem_read(0x563d70, 8)))],
                fx=list(struct.unpack('<6i', bytes(uc.mem_read(0x552d90 + player * 40, 24)))),
                fy=list(struct.unpack('<6i', bytes(uc.mem_read(0x552df0 + player * 40, 24)))),
                hud_t=list(struct.unpack('<6i', bytes(uc.mem_read(0x6192a0 + player * 40, 24)))),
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
    oracle = HudOracle()
    owner = 'decomp/src/race_player_hud.c'
    run_contract_v2(
        'race-player-hud-v1', owner, owner, '_Race_DrawPlayerHud',
        Path(__file__).with_name('caller.c'), oracle,
        {'negative': (
            '        g_spriteRenderLookup = g_pShadeTable5DFE64;',
            '= g_pShadeTable5DFE64;',
            '= g_pShadeTable5DFE64 + 1;',
        )},
        emulated_entry=CANDIDATE, data_targets=oracle.data, runtime=oracle.runtime,
        targets=oracle.calls, check_linked_hook=linked_body,
    )
