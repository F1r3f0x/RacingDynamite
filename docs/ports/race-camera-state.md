# Vehicle state flags and steering smoothing

The legacy-named `Race_UpdateVehicleCamera` (`0x42D70`) and
`Race_UpdateCameraSmoothing` (`0x44C20`) are complete C in
[race.c](../../decomp/src/race.c). Their existing `void(int32_t)` declarations,
production owner and pinned VC4.2 `/TC /G5` profile remain in use. The new
borrowed racer/player views assert strides 18,508/76 and every consumed field;
the existing [464-byte physics view](../../decomp/include/race_collision_math.h)
supplies forward velocity, steering and drift-mode fields. No backing storage,
capacity assumption or input guard is added. Older camera/mirror labels are
historical interpretations; these contracts describe concrete shared effects.

## State updater

The updater reads the active racer. Only flag `+528 == 1` and gate `+604 == 0`
enable its finish override. It subtracts rank from racer count with 32-bit
wrapping, interprets the result as signed, then compares the extended
`gap * stored_0.4 + finish_time` with the elapsed-time field. The original
C0-only branch accepts both less-than and unordered results; either selects
input 100. Equality keeps the supplied input. A binary64 product temporary
can change this decision after cancellation.

Using fresh active-index and physics-root reads, it publishes drift mode one
when the selected signed input exceeds 50, otherwise zero. A timer strictly
above the stored -1 forces another publication of one. If the selected input
exceeds 80 and a freshly selected forward velocity exceeds stored 2, it reloads
the racer index/root and publishes `+2F8 = 10`. The latter two ordered tests
reject NaNs. No camera display interpretation is inferred from these stores.

## Smoothing and its discard points

The helper first updates racer `+B0` using the original operation order:

```text
filtered = ((control * stored_0.01 * integer_input * stored_4 - filtered)
            * stored_0.1) + filtered
```

Both filtered reads remain live. It then reloads the player selection, reads
model and kind, and converts that model's integer divisor. Kind one selects
threshold/scale element 11 while retaining the original model's divisor.
Other kinds use the model's own threshold/scale. The C0-only
`fabs(speed)` comparison also accepts unordered. Its factor numerator uses
the signed speed, and the computed factor is explicitly rounded to binary64;
the default factor retains the original immediate 0.3 bit pattern.

The extended zoom combines the scaled integer input, `5 / racer[+148]` and
that stored factor. The original compares this extended value with +0 before
rounding it to binary64. Both zero and unordered values halve the divisor.
The C implementation keeps the finite zero comparison before the store and
classifies stored NaN bits to preserve the unordered branch. Testing a rounded
zero first can select a different divisor after underflow.

Kind one or a positive player `+8` publishes steering directly: high DWORD
first, then low DWORD. Otherwise the helper reads the selected steering twice
around the division and adds the smoothed change. Cached selections and fresh
global-root reads follow the original schedule. The original 80 readonly
numeric bytes and 240 writable table bytes retain their values and permissions;
no physical timing unit or smoothing frequency is established.

## Why native exception status matters

A rejected C draft skipped the divisor-halving branch for a NaN zoom. With
PC24/nearest, integer input zero, NaN speed and divisor 2,147,483,647, the
original and draft printed the same zero filtered value and NaN steering.
Original native exception status was `0x21`; the draft returned `0x01`.
The original halving rounds the divisor and sets precision in addition to
invalid. The corrected C body preserves that effect, including direct-mode
cases where the divisor is subsequently unused.
[Retained hardware diagnostic and exact input](../../build/race-camera-next/nan-half-diagnostic.json).

The first filter product also needs its extended lifetime. Minimum positive
binary64 control, zero previous filtered value and maximum positive integer
input can produce a representable final filtered value even though the first
`control * 0.01` product would round to zero in binary64. All 24 focused
precision/rounding/stack cases pass; forcing that first product to binary64
fails all 24 and native execution.
[Focused boundary and hardware proof](../../build/race-camera-next/filter-boundary-46aef174ea00451b8475da612dc301ab/summary.json).
A separate forced-rounding control tests the zoom comparison before its store.

## Differential and actual caller controls

[The differential fixture](../../tests/race_camera/oracle.py) compares complete
original/C memory, ordered shared accesses, normal returning ABI/FP state and
first memory-fault prefixes. It covers all three masked precisions/four rounding
modes, valid live FP values, signed/wrapping indices, integer boundaries,
exceptional/mixed-NaN and varied finite inputs, mutable model tables, root
redirection and guarded/readonly/truncated records. Algorithmic and explicit
binary64-rounding mutations must fail.
[Private full matrices and failing controls](../../build/race-camera-next/controls-8c2e176dfb70453bb9034a140bcf1328/summary.json).
The installed contracts additionally retain the underflow and direct-mode
unused-divisor boundaries.

[Native controls](../../tests/race_camera/caller.c) compare original and C
hardware results/status on identical raw inputs, three precisions/four rounding
modes, empty/two-value FP stacks and five indices. All selected outputs,
unaffected bytes in three racer/player/physics records, mutable tables,
roots/selection, preserved registers/stack/DF, FP control/TOP/tags and incoming
live payloads are checked. Generated references contain the complete authenticated
322/499-byte original functions. Only their exhaustively decoded absolute data
operands are rebound to canonical native globals/tables. Those instructions
exist solely in private tests and never in production.

The [caller binding](../../tests/race_camera/native_calls.py) verifies the actual
production control parent's complete COFF body and relocations against each
native image, then executes its real one-argument push/CALL/cleanup spans with
seeded EBX or EAX. Only reference-phase CALL displacements change; the C phase
restores the measured calls. A temporary RET stops each owned test span after
cleanup. The full 1,595-byte original parent and all four original CALL sites
were authenticated in the [original inspection](../../build/race-camera-next/original-inspection.json).
The production parent remains hybrid and open; its complete behavior and
instruction identity are outside these leaf acceptances.

The [updater verdict](../../tracking/behavior/0x42d70.json) and
[smoothing verdict](../../tracking/behavior/0x44c20.json) bind measured `/TC`
compilation, source snapshots, fixtures and reviewed results. All accepted
contracts replay against the fresh production link during actual-index
qualification, including unchanged siblings whose generated code differs.

Native inputs use masked exceptions and direct hardware comparison; native
status is not inferred from emulation. Full parent entry/routing/continuation,
unmasked traps/recovery, arbitrary concurrency/private stack or code aliases,
all possible FP payloads/depths and general physics fidelity are unverified.
At memory faults the shared prefix, first fault and control word are compared;
private FP temporaries/status/frame recovery and incidental condition codes
are excluded. The `17b8f0c` whole-game checkpoint predates this pair and covers
one track/vehicle/race path. Older presentation/interruption causes remain open.
Broader integration requires complete caller tracing and paired game runs.
Use `python tools/port_status.py` for live progress counts.

Reviewed installed-source results: [state updater](../../build/race-vehicle-camera/b4414519608a4820b6ff334e6e849ca4/result.json), [smoothing](../../build/race-camera-smoothing/f26bf6ef90414f8fae52985f84f64913/result.json).
The updater has 3,492 differential cases; smoothing has 5,004. Each native
passing image compares 39,720 original/C cases. Mutation detections: {'0x42d70': {'negative': 1396, 'spill': 4}, '0x44c20': {'negative': 4512, 'spill': 6, 'filter-spill': 134}}.
[Complete-owner source/compiler audit](../../build/race-camera-next/owner-audit.json)
records the two changed definitions and all unchanged sibling output changes;
no sibling gains a new behavioral acceptance from those incidental differences.

## Caller register binding during spatial-sound recovery

The spatial-sound C conversion changes generated code in the unchanged control
caller. Its smoothing argument is now loaded from the same third cdecl stack
parameter (`EBP + 16`) into ECX and pushed from ECX; the earlier object used EAX.
The first vehicle-camera call still pushes EBX. The tests derive the actual
CALL locations and require the canonical parameter load, instruction boundaries,
direct call and four-byte cleanup. The native fixture seeds both observed
volatile argument registers. Earlier argument construction and the rest of the
hybrid parent's routing remain outside the executed spans.

Both contracts were re-reviewed against the new complete owner: 3,492 vehicle
and 5,004 smoothing model cases, with exactly the prior canonical case digests,
mutation detections and native raw inputs. Each native candidate completed
39,720 original/C comparisons. The primary and auxiliary precision mutations
still failed. Complete caller/leaf bodies, relocations, tables, state, defined
floating state and ABI checks remain required. Model evidence is now saved
before native execution so a later driver failure retains that evidence.

[Vehicle review](../../tracking/behavior/0x42d70.json),
[smoothing review](../../tracking/behavior/0x44c20.json) and
[private renewal and retained prior reviews](../../build/race-spatial-next/camera-record-renewal-v4.json)
bind the unchanged model digests and fresh hardware results. The
[failed qualification](../../build/race-spatial-next/failed-qualification-v1.json)
and interrupted diagnostic attempts remain retained. This renews the native
binding of existing acceptances; it adds no camera function acceptance or
whole-game coverage and preserves the exclusions above.

## Caller offsets during the landing dust port

The [first vehicle replay](../../build/port-proofs/05a1d52ee5da30ff8744cd4f0bcf9c5d11545a4f/run-8t0a_g0n/build/race-vehicle-camera/9c28e27cdada4c5b8b10ea29e671a18c/reference-inputs.json)
timed out in the forced finish-product spill control. VC4.2 moved both
call operands in that control to offsets 241 and 753 in the parent.
The driver used the candidate offsets 240 and 752. The [fixture](../../tests/race_camera/native_controls.py)
now decodes each object's spans and shares a driver only across identical
boundaries. Each linked image must agree with its driver.

The [vehicle](../../tracking/behavior/0x42d70.json) and
[smoothing](../../tracking/behavior/0x44c20.json) refreshes keep the same
case digests and native inputs. Both candidates completed 39,720 native
comparisons. All five controls failed the intended comparison, including
the finish-product spill at case 4880. The parent remains open.
