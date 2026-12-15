# Windows wrong-way sector and timer

`Race_UpdateWrongWayWarning` (`0x3EDF0`) is complete C in
[race.c](../../decomp/src/race.c), with its existing cdecl
`void(int32_t, double)` declaration and pinned VC4.2 `/TC /G5` owner. Borrowed,
packed views assert the 18,508-byte racer stride, heading `+F8`, signed road
index `+364`, timer `+580`, and the 24-byte road stride with headings `+4/+16`.
No storage, capacity assumption, input guard or replacement math service is added.

The [original inspection](../../build/race-wrong-way-next/original-inspection.json)
authenticates the complete 311-byte original, its calls and data. The original
32 readonly numeric bytes retain the four stored doubles
`1.5707963267949`, `6.2831853071796`, `2.0943951023932` and
`4.1887902047864`. Mathematical pi substitutes have different bits. The original
period argument is immediate words `54442D28/401921FB`, equal to the stored period.

## Heading and timer schedule

Racer addressing wraps at 32 bits. A nonnegative road index selects its forward
heading at `+4`; a negative index uses the wrapping unsigned magnitude and
reverse heading at `+16`. This includes the original `INT_MIN` behavior.
The road-heading subtraction rounds to binary64 before `Math_WrapRange`, and
its result rounds again. A freshly selected racer supplies the second angle;
that wrapper return stays extended through subtraction from the stored track
angle. The absolute difference then rounds to binary64.

The original loads delta before testing the sector, including paths that leave
a nonpositive timer unchanged. An ordered difference above the stored lower
bound and below the upper bound selects increase. NaN already selects decay
at the lower comparison. The C body captures the lower comparison's floating
effects before explicit stored-NaN rejection, preserving the original schedule
when VC4.2 combines comparison branches.

Increase reads a fresh racer root, converts the signed timer to extended x87,
adds delta and calls the locked CRT conversion. It publishes the low DWORD of
that signed-64 result, then reloads the root. If that newly selected signed
timer exceeds 120, it publishes 120. Both publications and the intervening
reload matter; a synthetic root change can select another record for the clamp.
Out-of-range conversion and low-word wrapping are preserved.

Decay also reads a fresh root. A signed timer above zero gates a second timer
read, subtraction, conversion and publication through the cached pointer.
**There is no lower clamp.** With zero relative heading, timer 1 and delta 2,
both original and C return timer -1. Negative deltas are not repaired.
[Native original/C observations and controls](../../build/race-wrong-way-next/native-v2b-8ab014602f6c4f549547d4f5cb6a5525/result.json).
No physical unit or four-second duration is established by these tests.

## Discarded loads are observable

The first C draft copied delta with integer MOVs and evaluated it only when
updating the timer. A native case with zero heading, timer -1 and signaling-NaN
delta returned the same unchanged timer in both implementations, but original
exception status was `0x01` and the draft's was `0x00`. This is direct hardware
evidence, not an emulator prediction.
[Exact input, precision and status diagnostic](../../build/race-wrong-way-next/native-v2b-diagnostic.json).

The adopted sign-only round trip forces early x87 evaluation without an
add-zero or multiply-one rounding operation. All tested masked precisions and
rounding modes preserve original status, including exact subnormal inputs.
A separate rejected draft used two DWORD road reads; a truncated road produced
an original eight-byte fault versus a four-byte draft fault.
[Retained first-difference probe](../../build/race-wrong-way-next/probe-v1-4d6f0c51aecb4712827268a451cdd514/result.json).
Another draft's extra immutable threshold read is a schedule difference; its
focused final states agreed, and no hardware output difference is claimed for it.

## Original dependencies and actual caller

The differential executes the original `Math_WrapRange` and `__ftol` instructions
in the authenticated image. Native controls verify that the complete 113-byte
production scalar helper relocates to the original and that its zero backing
retains its value and readonly permission. The 39-byte CRT helper is checked
against both the original and hash-locked `LIBC.LIB` member.

The complete 2,664-byte original dispatcher and call at `0x41779D` are
authenticated. The actual production C dispatcher's complete COFF body and
relocations are checked against each native image. Compiler-private literals
are bound through measured offsets in its complete readonly contribution and
the public numeric anchor, rather than guessed from equal values. The dispatcher
itself remains unreviewed and open.

Native execution uses the real stack-word loads, fresh active-index read,
argument pushes, direct CALL and 12-byte cleanup. A guarded private frame adapts
to measured stack offsets and volatile-register allocation. Only the reference
phase CALL displacement changes, and a temporary RET stops the owned span after
cleanup. The C phase restores the measured direct call. Original reference
instructions exist only in generated private fixtures, never production.

## Coverage and limits

The [differential fixture](../../tests/race_wrong_way/oracle.py) compares 6,932
original/C cases: 6,704 returning, 60 faulting and 168 bounded. It checks full
shared memory, ordered accesses and helper inputs, normal ABI/FP state, root
redirection and first-fault prefixes. The bad-clamp mutation changes 120 to 119
and causes 398 final-state differences.
[Private complete matrix](../../build/race-wrong-way-next/full-v2d-78e0846f2a5d47f39fd7fc869d936e7f/result.json).

Bounds count 20,000 instructions inside the shared scalar helper, with equal
stop offset and active FP state; differing caller preludes consume no helper
budget. A separate safety cap rejects unknown loops. This replaces an initial
whole-function limit whose trace lengths differed only because it measured
different helper iteration counts.
[Aligned bounded controls](../../build/race-wrong-way-next/bound-v2-bd006e50f4204d498031db46d4add809/result.json).
The 168 bounded cases include 144 large finite angle cases and 24 infinite-angle
cases. They establish agreement at the bound, not termination or arbitrary
infinite-run equivalence. Some finite loops may be very long or stagnate under
particular precision/rounding modes.

The [native fixture](../../tests/race_wrong_way/caller.c) compares 33,240
original/C cases: 277 raw records, three precisions, four rounding modes,
empty/two-value FP stacks and five signed/wrapping indices. It checks the selected
timer, every unaffected byte in three racer and three road records, roots/index,
guard and forwarded argument words, nonvolatile registers, stack/DF, FP control,
exception flags, TOP/tags and live payloads. Both the bad-clamp mutation and
discarded-load draft fail native comparison.

Native angle magnitudes are at most 1000, with NaNs also covered. Large finite
and infinite angles stay in the separately bounded matrix. Huge, infinite, NaN
and subnormal **delta** values remain native inputs. Unmasked trap delivery and
recovery, arbitrary concurrency/private frame aliases, all FP payloads/depths,
full dispatcher entry/routing/continuation and warning presentation are outside
this acceptance. Fault checks cover shared prefixes, first fault and control
word; private FP temporaries and frame recovery at faults remain unverified.

The [reviewed record](../../tracking/behavior/0x3edf0.json) binds installed-source
evidence and fixtures; fresh actual-index qualification replays the full ledger.
The `6c76db2` whole-game checkpoint predates this function and covers one ordinary
track/vehicle/race path. Older presentation and interruption causes remain open.
This is no general gameplay, timing, visual or audio fidelity verdict. Use
`python tools/port_status.py` for live progress counts.

Installed-source result: [complete replay](../../build/race-wrong-way-contract/8f0a5063095d410999f406ab5d703c41/result.json).
[Complete-owner audit](../../build/race-wrong-way-next/owner-audit.json) binds
the actual `/TC /G5` command, the sole changed source definition and all
unchanged siblings with incidental generated-code differences. Those siblings
receive no new credit and replay through the fresh production link.
