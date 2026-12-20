# Four-point camera transform

The complete C implementation of `Race_TransformFourPoints` (RVA `0x0FEE0`) stays in
[race.c](../../decomp/src/race.c). It reuses the existing caller-cleaned
`void(camera *, double scale)` declaration and
[asserted 464-byte camera view](../../decomp/include/race_dynamics_leaves.h).
No owner, compiler profile, mutable backing, capacity assumption or input guard
is added. The full authenticated original is 177 bytes; generated code size
and register choices are incidental.

The helper caches position as raw words in this order: X high, X low, Z high,
angle, Z low. This preserves the original read widths and NaN payloads. It
rounds cosine and sine to binary64 before reading four local X/Z pairs. For
each pair it computes:

```text
rx = cosine * local_x - sine * local_z
rz = sine * local_x + cosine * local_z
unscaled = (cached_x + rx, rz + cached_z)
scaled   = (rx * scale + cached_x, rz * scale + cached_z)
```

Translation is added after scaling. Multiplying the translated coordinates
by scale changes the game behavior. Each point publishes unscaled X, unscaled Z,
scaled X and scaled Z before loading the next local pair. The original does
not validate the pointer, angle, scale or coordinates. It retains native
FSIN/FCOS behavior for NaNs, infinities and angles outside their hardware
range, rather than applying mathematical range reduction.

## Precision and observable controls

The measured pinned VC4.2 `/TC /G5` body emits inline FCOS/FSIN and has no callee
or data relocations. Volatile trigonometric locals enforce the original binary64
rounding boundary; rotated coordinates and scaled products retain the needed
extended lifetimes. [Actual compiler command and decoded C body](../../build/race-point-next/compile-v1-055b9b963a5d4888a716cc54b0ddfa2c/candidate-disassembly.json).

For angle 1, local X 9 and local Z 0, choose cached X as the negative binary64
rounding of `9 * stored_cosine`. At PC64/nearest, the original unscaled X is
`-2^-51`. Rounding the rotated X to binary64 first loses this residual.
[Original-derived exact cancellation](../../build/race-point-next/precision-boundary.json).
The native fixture additionally asserts this scalar result for original and C
through both the direct ABI and actual caller routes.

[The differential fixture](../../tests/race_point/oracle.py) compares complete
original/C shared memory, all ordered shared reads/writes, normal returning
ABI/FP state and first memory-fault prefixes. Its 4,272 cases cover three masked
precisions/four rounding modes, live FP values, sticky flags, zero/negative/
fractional scales, exceptional and varied finite raw inputs, mixed NaN signs,
unaligned views, absent/readonly/truncated buffers, cached-position interference
and a changed later local point. The translation mutation fails 2,602 cases;
forced binary64 rotated temporaries fail 653.
[Private original/C and both failing controls](../../build/race-point-next/controls-1260d708e0d445189a71d01f0da3bb87/summary.json).

[The native fixture](../../tests/race_point/caller.c) compares 8,688 hardware
original/C cases: 181 raw input records, three precisions/four rounding modes,
empty/two-value incoming FP stacks and two caller routes. It checks all 128
output bytes, every unaffected byte in three camera records, preserved
registers/stack/DF, FP control/status/tags and incoming live payloads. Its
reference is generated from all authenticated original instructions, with no
calls or absolute data operands to relocate. Generated reference instructions
are private test inputs and never production code.

The direct route tests by-value arbitrary scales. The actual game route enters
`Race_FindVehiclePairContacts` at original `0x40F6CD`, pushes its unit scale and seeded ECX camera,
runs its real CALL and stack cleanup, then temporarily returns at `0x40F6DD`.
Only the CALL displacement changes in the original-reference phase; the C phase
restores the measured production call. [Binding checks](../../tests/race_point/native_calls.py)
authenticate all 1,693 original caller bytes, the linked caller and complete C
body. Both translation and forced-rounding mutations fail native comparison.
The other original callers are `Race_FindSegmentQuadContacts` and the race coordinator; all four
reported CALL sites were authenticated in the
[retained complete-caller inspection](../../build/race-point-next/caller-windows.json).

## Reviewed limits

The [behavioral verdict](../../tracking/behavior/0xfee0.json) binds the source,
fixtures, measured `/TC` owner and reviewed results. The guarded actual-index
gate replays all accepted contracts using a fresh production link, including
unchanged siblings whose generated instructions differ.

Native tests use masked, initially clear exceptions and compare original
hardware status directly; they do not infer it from emulator flags. The native
boundary excludes complete caller entry, earlier collision routing and remaining
continuation. Unmasked traps/recovery, arbitrary concurrency, private stack/code
aliases, all possible FP payloads/depths and general physics fidelity remain
unverified. At memory faults, shared state/access prefix, first fault and control
word are compared; private FP temporaries/status/frame recovery are excluded.
Incidental integer/FP condition codes and unused private FP payloads are excluded.

The `6247ff8` whole-game checkpoint predates this conversion. Its passing pair
completed one track/vehicle/race path; an earlier interrupted qualified attempt
is excluded, and older presentation/interruption causes remain open. None of
these function controls establishes full gameplay, visual, audio, timing or
multiplayer fidelity. Revisit broader integration with complete caller traces
and paired whole-game controls. Use `python tools/port_status.py` for live counts.

Reviewed installed-source result: [scoped differential and native proof](../../build/race-point-transform/188ead3cbe924f5cb91c81c16a72cacc/result.json).
[Complete-owner source and compiler audit](../../build/race-point-next/owner-audit.json)
records the single changed definition and all sibling output changes.
