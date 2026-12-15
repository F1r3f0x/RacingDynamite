"""Compare timer accounts and the x87 result through the authentic race dispatcher."""
from dataclasses import dataclass
import struct

from font_scan.contract import locked_conversion
from table_init.contract import BASE, PRESERVED, OriginalImage, row, words
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EFLAGS, UC_X86_REG_EIP,
                               UC_X86_REG_ESP, UC_X86_REG_FP0, UC_X86_REG_FPCW, UC_X86_REG_FPSW,
                               UC_X86_REG_FPTAG)

ENTRY, CALLER, CALL_SITE, RESTORE = 0x420C00, 0x4172B0, 0x41740E, 0x456C50
FTOL, FACTORS, CAP = 0x46950C, 0x4799B8, 0x4799F0
TICK, ACCUMULATOR, RATE, SUM, COUNT = 0x49373C, 0x603AD0, 0x494984, 0x494988, 0x49498C
PAUSE, MODE, MILLISECONDS, RACE_TIME = 0x494990, 0x552F10, 0x525E48, 0x553090
MODE_WORDS = (0x639394, 0x563C3C, 0x563D9C, 0x553290, 0x525E5C)
CALLS = dict(__ftol=FTOL)
DATA = dict(_g_nativeLastFrameTime=TICK, _g_timerFrameDeltaAccumulator=ACCUMULATOR,
            _g_timerFrameRateEstimate=RATE, _g_frameRateEstimateSum=SUM, _g_frameRateSampleCount=COUNT,
            _g_racePaused=PAUSE, _g_raceNetworkState=MODE, _g_racePauseElapsedMilliseconds=MILLISECONDS,
            _g_raceTime553090=RACE_TIME, _g_timerDeltaFactors=FACTORS, _g_timerMaximumDelta=CAP)
STATE_WORDS = ((TICK, 4), (ACCUMULATOR, 8), (RATE, 4), (SUM, 4), (COUNT, 4),
               (PAUSE, 4), (MODE, 4), (MILLISECONDS, 4), (RACE_TIME, 8))
OBSERVED = (*STATE_WORDS, (FACTORS, 40))


@dataclass(frozen=True)
class Scenario:
    tick: int = 50
    second_tick: int | None = None
    accumulator: str = "0"
    paused: int = 0
    mode: int = 2
    pause_ms: int = 12
    change_pause: int | None = None
    flags: int = 0
    control: int = 0x037F


class TimerOracle(OriginalImage):
    def __init__(self, root):
        super().__init__(root, ENTRY, 263, "89fae4ec6985053b56038b7ca074dacf918202ef9a7ebeb41f77e83295735527",
                         CALLER, CALL_SITE, 2664, "cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614987f2")
        self.runtime = locked_conversion(root, self.image)
        assert self.image[FACTORS - BASE:FACTORS - BASE + 40] == struct.pack("<5d", 0.036, 1.0, 36.0,
                                                                             27.77777777777778, 0.001)
        assert self.image[CAP - BASE:CAP - BASE + 8] == struct.pack("<Q", 0x4025999999999999)

    def observe(self, code, case):
        e = self.mapped((), code, caller=True)
        e.reg_write(UC_X86_REG_EFLAGS, 0x202 | (case.flags << 10))
        e.reg_write(UC_X86_REG_FPCW, case.control)
        e.reg_write(UC_X86_REG_FPSW, 0)
        e.reg_write(UC_X86_REG_FPTAG, 0xFFFF)
        for address in MODE_WORDS:
            e.mem_write(address, words(address == MODE_WORDS[-1]))
        for address, value in ((TICK, case.tick), (RATE, 123), (SUM, 0x7FFFFFF1), (COUNT, 0xFFFFFFFF),
                               (PAUSE, case.paused), (MODE, case.mode), (MILLISECONDS, case.pause_ms)):
            e.mem_write(address, words(value))
        old_amount = (int(case.accumulator, 16).to_bytes(8, "little") if case.accumulator.startswith("0x")
                      else struct.pack("<d", float(case.accumulator)))
        e.mem_write(ACCUMULATOR, old_amount)
        e.mem_write(RACE_TIME, struct.pack("<d", 123.0))
        e.mem_write(RESTORE, b"\xc3")
        events, conversions = [], []
        reads = 0
        tick_pending = False
        timer_stack = None
        register_state = None

        def restored(uc, address, size, data):
            uc.reg_write(UC_X86_REG_EAX, 1)

        def step(uc, address, size, data):
            nonlocal tick_pending, timer_stack, register_state
            if tick_pending:
                uc.mem_write(TICK, words(case.second_tick))
                tick_pending = False
            if address == CALL_SITE:
                timer_stack = uc.reg_read(UC_X86_REG_ESP)
                register_state = tuple(uc.reg_read(reg) for reg in PRESERVED)
            if address == FTOL:
                status = uc.reg_read(UC_X86_REG_FPSW)
                top = (status >> 11) & 7
                conversions.append(tuple(uc.reg_read(UC_X86_REG_FP0 + top)))
                events.append(("ftol", len(conversions)))

        def access(uc, kind, address, size, value, operation):
            nonlocal reads, tick_pending
            if not any(start <= address < start + count for start, count in OBSERVED):
                return
            if operation == "read":
                if address == TICK:
                    reads += 1
                    if reads == 1 and case.second_tick is not None:
                        tick_pending = True
                if address == FACTORS + 24 and case.change_pause is not None:
                    uc.mem_write(MILLISECONDS, words(case.change_pause))
                value = int.from_bytes(uc.mem_read(address, size), "little")
            events.append((operation, address, size, value))

        e.hook_add(UC_HOOK_CODE, step)
        e.hook_add(UC_HOOK_CODE, restored, begin=RESTORE, end=RESTORE)
        e.hook_add(UC_HOOK_MEM_READ, access, "read")
        e.hook_add(UC_HOOK_MEM_WRITE, access, "write")
        e.emu_start(CALLER, CALL_SITE + 5, count=2000)
        assert e.reg_read(UC_X86_REG_EIP) == CALL_SITE + 5
        assert timer_stack == e.reg_read(UC_X86_REG_ESP) and reads == 2 and not tick_pending
        assert e.reg_read(UC_X86_REG_FPCW) == case.control
        assert tuple(e.reg_read(reg) for reg in PRESERVED) == register_state
        status = e.reg_read(UC_X86_REG_FPSW)
        top = (status >> 11) & 7
        assert top == 7
        return dict(final=dict(result=tuple(e.reg_read(UC_X86_REG_FP0 + top)),
                              status=status & 0x7f3f, tags=e.reg_read(UC_X86_REG_FPTAG),
                              direction=e.reg_read(UC_X86_REG_EFLAGS) & 0x400,
                              state=[bytes(e.mem_read(address, count)).hex()
                                     for address, count in STATE_WORDS], conversions=conversions),
                    accesses=events)

    def compare(self, bodies):
        parameters = [
            {}, {"tick": 0}, {"tick": 27}, {"tick": 28}, {"tick": 1, "accumulator": "-0.964"},
            {"tick": 28, "accumulator": "0.008"}, {"tick": 1000000000, "accumulator": "35999999"},
            {"tick": -200}, {"tick": 9999}, {"tick": -7, "accumulator": "-5999"},
            {"accumulator": "inf"}, {"accumulator": "-inf"},
            {"accumulator": "0x7ff8000000000123"}, {"accumulator": "0x7ff0000000000123"},
            {"accumulator": "0x8000000000000000", "tick": 0},
            {"tick": 31, "paused": 1, "mode": 2, "pause_ms": 34},
            {"tick": 31, "paused": 1, "mode": 2, "pause_ms": -87, "change_pause": 4000},
            {"tick": 31, "paused": 2, "mode": 2}, {"tick": 31, "paused": 1, "mode": 0},
            {"tick": 50, "second_tick": 777}, {"tick": 50, "second_tick": -0x80000000},
        ]
        cases = (Scenario(**item, flags=i % 2, control=control) for i, item in enumerate(parameters)
                 for control in (0x037F, 0x027F, 0x007F, 0x067F, 0x0B7F, 0x0F7F))
        return [row(str(case), self.observe(None, case),
                    {role: self.observe(body, case) for role, body in bodies.items()}) for case in cases]
