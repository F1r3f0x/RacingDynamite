# Windows countdown and finish update

Owner race_countdown: sub_00420D10, RVA20d10, complete325-byte FPO extent.
Original source filename unknown. Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Complete original routine SHA256:
27e2c28f89b3280587a29808dad99cff0ac33e38c28d6bc14e97108de4ef74bb.

## Original routine and precision boundaries

Read-only build/game-dependency-next-ghidra.json authenticates program identity
before metadata, complete instructions, decompile and caller queries. The actual
Game_StateDispatcher calls420d10 at417475. No arguments, unadjusted RET, no
new callees. Actual original children are Timer_GetDeltaTime420c00,
Race_ResetRacerTiming41f8f0, Race_UpdateLapTimes4410c0,
Race_ConfigureScreenResolution43dea0 and ST0 conversion46950c.

The entry compares timer552e48 against binary64 minus1. Ordered greater enters;
unordered skips. Timestamp49373c minus elapsed525e48 wraps as a DWORD and is
then interpreted SIGNED for FILD. Multiply by the exact original binary64 .036.
Original420d45 FCOM200 occurs before420d4b FSTP publishes the rounded binary64
timer, and FNSTSW follows the store. A C local scaled value retains this
comparison-before-store sequence in the actual pinned output. The second test
reloads the stored timer. A qualifying timer calls the actual timer/reset pair;
otherwise state1 chooses the original signed timestamp/skip expression and
actual _ftol. No millisecond unsigned-conversion repair is added.

Publish minus1, load the shared racer base, publish state2, then write10 to
racer+4844. An ordinary pointer local trial let VC4.2 move that base load after
the state store; a volatile local used ONLY for this publication preserves the
original order. There is no extra racer guard. Increment the existing DWORD
ordering counter with explicit wrap, then call the real lap updater.

Split-screen must equal1, and both racers' fields at528/4d74 must equal1.
Read the shared base once for those two fields. Existing mode552f58 must be zero
and the race timer54f980 must be ORDERED >=120. A direct volatile-global
comparison trial loaded the boundary first and tested AH,41h, incorrectly taking
the finish path for a NaN timer. Loading the timer into a C local first emits
the original value-first comparison and AH,1 test. Publish mode1 before the
actual resolution request; its result is ignored. No graphics success is assumed.

A positive trial counter is read again, converted to extended FP, added to the
live delta563d80 and converted by the real _ftol helper. Publish its low DWORD
and set the new limit flag only if that signed result exceeds20. In the masked
nonfinite cases _ftol performs a QWORD integer conversion: indefinite's LOW
DWORD is zero, not the DWORD FISTP indefinite80000000. The component oracle
retains this actual original/compiler behavior. No NaN/overflow clamp is added.

## Sixteen authenticated data correspondences

Ten mutable cells already have unique production owners; none is duplicated.
Their original operand addresses and actual old initializers are checked.

| Current symbol | Original VA | Owner / bytes |
| --- | --- | --- |
| g_RaceTimer_P2 | 552e48 | race /8 |
| g_nativeLastFrameTime | 49373c | platform /4 |
| g_racePauseElapsedMilliseconds | 525e48 | race /4 |
| g_variable5532C8 | 5532c8 | game_state /4 |
| g_raceOrderingResetState5530E0 | 5530e0 | race /4 |
| g_IsSplitScreen | 55306c | race /4 |
| g_SplitScreenMode | 552f58 | race /4 |
| g_RaceTimer | 54f980 | race /8 |
| g_TimeTrialActive | 563da0 | race /4 |
| g_raceDeltaTime563D80 | 563d80 | game_state /8 |
| g_raceTrialLimitFlag563C60 | 563c60 | new countdown owner /4 |

All11 initial cell extents are zero in both authenticated image and actual
owning COFF definition/COMMON storage. The only new mutable backing is the
four-byte trial-limit flag; future reset reconstruction must reuse it.
Existing canonical racer pointer5daffc and its platform owner stay unchanged.

Five new named const-volatile binary64 records preserve original memory operands:

| Current definition | Original VA | Value / full initialized bits |
| --- | --- | --- |
| g_countdownIdle4799F8 | 4799f8 | minus1 /000000000000f0bf |
| g_countdownScale479A00 | 479a00 | .036 /3bdf4f8d976ea23f |
| g_countdownStart479A08 | 479a08 | 200 /0000000000006940 |
| g_countdownSkip479A10 | 479a10 | 5555.555555555556 /398ee3388eb3b540 |
| g_countdownFinish479A18 | 479a18 | 120 /0000000000005e40 |

These40 initialized bytes occupy one readonly48-byte source section. Its final
eight bytes are a PRIVATE, UNREFERENCED minus1 literal ($T24273 at offset40),
not padding. It is emitted for the C minus1 assignment despite the actual code
using two immediate DWORD stores. Retain and audit that complete definition;
no original address is guessed for this unused record. There is no function
relocation naming it. An initial audit assumption that these bytes were zero
padding failed and was corrected by inspecting the actual COFF symbol/initializer.
The complete section remains equal to the actual emulated object. These five
addressed records and the unused compiler literal do not establish original
whole-pool layout, pooling/discard policy or placement of the next original
literal. No section is trimmed. The function uses no assembly or copied
instruction bytes. Layout assertions and strict comparisons remain.

## Fresh complete production evidence

Focused whole-TU build d091acb40d33432b9aef29bb721c6cde emits339 bytes, original325:
DIFFERENT. Object SHA256
73f89bda4ee8d97c3b4b4a22b30c83be0f0aa7a0c3b65c6406a31ef912d25352.
Other register, scheduling and signed-conversion forms remain unreconstructed.
Every prior69 complete units/797 definitions must retain their full runtime
code/data and all341 established relocation-aware matches must survive.

build/race-countdown-component/9f8e786b8ee1419a88bf3c4aed102eac records426 actual
original/compiled component pairs,4626 checks,6 guarded faults and96 calls of
the real timer (and subsequent real reset). Actual complete-TU countdown,
platform/race and _ftol COFF bodies/data/COMMON locations are used. All lap
updates and conversions are real bodies; source execution cannot enter original
code. Only23 resolution-service calls are explicitly modeled, returning failure0
which the actual caller ignores. There is no replacement production helper.

Within this scope, full racer/global fixture state, actual call sequence,
ordered CALLER input/global reads/writes/faults and normal-return registers,
stack, direction flag, x87 control and balanced TOP agree. An independent
integer/control oracle checks counter wrap and low-DWORD trial conversion.
Fixtures cover signed timestamp wrap, positive/idle/unordered countdowns,
forced starts, pause/network timer state, different accumulators, racer counts,
both finish fields, exact/adjacent/NaN finish timers, fractional/negative/
nonfinite trial deltas and53/64-bit masked x87 precision. Callee internal read
order, transient FP condition/status bits and private frames are not certified.

This is component emulation, not enabled graphics/native gameplay, all rounding/
precision/unmasked exception modes, arbitrary alias/concurrent/private history,
complete production link, original layout or executable equality. Fresh full
and actual-index objects must equal the tested runtime material. DB and both
dashboards are refreshed from the same full comparison snapshot. Unresolved
children elsewhere and the two complete code-region mappings remain unfinished.

## Later full native schedule reconstruction

The 339-byte result above is historical. See
[the complete native schedule investigation](windows_race_countdown_schedule.md)
for the matching 325-byte C owner, /G5 evidence, typed memory reads, one empty
publication barrier, native frame and rejected precision-changing alternatives.
