# Landing and camera tracking

The complete C functions remain in [race.c](../../decomp/src/race.c), using the
existing [borrowed racer/camera views and declarations](../../decomp/include/race_dynamics_leaves.h).
The landing helper is RVA `0x23EA0`; camera tracking is `0x23F00`. Both take one
caller-cleaned 32-bit index and return void. Their index products wrap to 32 bits.
No negative-index, null-pointer or finite-number guard is added. The point
transform helper at `0x0FEE0` has a [separate C acceptance](race-point-transform.md)
and is outside these two contracts.

Landing compares the extended `ground_y + 5` value with racer Y. Equality and
unordered comparisons reject the transition. Only an airborne word of exactly
one is cleared. After that store, the helper reloads the global racer root and
publishes a landing event of one. The reload is observable when the clear
redirects shared state; the event can target another root or fault after the
first publication.

Tracking first reads the racer tracking gate. Any nonzero word returns before
reading camera storage. Otherwise it multiplies X velocity by the original
stored double approximation to `1/72`, adds camera X and writes one binary64
result. It then reloads the camera root and repeats Z velocity/position. The
product stays extended through the addition under the verified pinned compiler.
These operations do not establish a physical frequency for the coordinator.
The original readonly operands remain exactly `0000000000001440` and
`1cc7711cc7718c3f` in little-endian byte order.

## Why the evaluation and discard points matter

With PC64, velocity 72 and position -1, the original tracking operation produces
`-2^-54`. Its stored approximation to `1/72` gives an exact extended product of
`1 - 2^-54`; forcing that product to binary64 first can round it to one and
produce zero after cancellation. Likewise, `ground_y = 2^53` and `Y = 2^53+4`
can distinguish an extended `ground_y+5` comparison from a binary64 threshold.

A first C draft compared the correct extended value, then stored its discarded
local threshold to double. In a native control at PC64/nearest, airborne -1,
ground `2^53` and Y `2^53+4`, the original status word had no exception flags;
the draft additionally set the precision flag. Shared result fields agreed.
The final C expression compares the sum directly, removing that extra rounding
store. This is a behavior correction, independent of code size or registers.
[Retained original/C diagnostic and corrected source compilation](../../build/race-dynamics-next/diagnostic-f69407f615a84eddb389bdcfdeccdd62/summary.json),
[exact tracking arithmetic](../../build/race-dynamics-next/tracking-exact-boundary.json).
The earlier broader failed native trial is also retained; its unprinted precise
flag difference is not inferred from its exit code.

## Differential and native controls

[The differential fixture](../../tests/race_dynamics/oracle.py) compares complete
original and C functions, shared memory, ordered accesses, returning ABI/FP state
and first memory-fault prefixes. It includes signed/large wrapping indices,
nonzero gates, fresh-root redirection, readonly or absent storage, aliases,
raw zeros, infinities, quiet/signaling NaNs, subnormals and all three masked
precisions/four rounding modes with empty/two-value FP stacks. Landing has 2,980
cases; tracking has 2,236. The algorithmic mutations change the event value or
reverse the Z increment. Explicit binary64-spill controls also fail.

The [native fixture](../../tests/race_dynamics/caller.c) compares original/C
results and hardware FP status directly, with 21,960 identical-input cases per
passing image. It checks all bytes outside the four permitted publication
fields, preserved registers/stack/DF, FP control/tags and incoming live FP
payloads. The matrix isolates each helper's exception effects and includes a
combined boundary case. Native status is not inferred from emulator flags.
[Original/C and four failing controls](../../build/race-dynamics-next/native-e1e7b3ef14744dffbc702e0538ba64d6/summary.json).

[Reference generation](../../tests/race_dynamics/original_controls.py) reads the
complete hash-authenticated 94/101-byte original functions and rebinds only
their decoded absolute data operands to the canonical native globals/constants.
Those generated reference bodies exist only in the private test image, never
in production. Native tests enter the actual coordinator's two-call span at
original `0x4228C8`, seed its EDI index, and temporarily stop at `0x422917` after
its real stack cleanup. The reference phase redirects only the two CALLs to
original reference bodies; the C phase restores both measured CALLs. Both
complete C bodies, all 3,989 original caller bytes and readonly operands are
verified in the [native binding checks](../../tests/race_dynamics/native_calls.py).
The failing mutations establish that the C phase executes the candidate.

The [landing verdict](../../tracking/behavior/0x23ea0.json) and
[tracking verdict](../../tracking/behavior/0x23f00.json) bind final source,
fixtures, scoped results and actual `/TC` manifests. The guarded commit replays
all accepted contracts against a fresh production link, including unchanged
siblings whose generated code differs.

The native boundary excludes the full coordinator entry, earlier routing/gates
and remaining continuation. Native inputs return with masked FP exceptions;
unmasked trap delivery, exception recovery and arbitrary concurrency/aliases
are unverified. Fault-time private FP temporaries/frame restoration and
incidental integer/FP condition codes are excluded. Per-function and bounded
caller controls do not establish complete physics, timing, rendering, audio or
gameplay fidelity. The `2eae20b` game checkpoint predates these two conversions
and retains an unresolved presentation issue. Revisit full caller integration
with a traced reproducing coordinator path; the separately reviewed [point-transform controls](race-point-transform.md)
cover its sine, cosine and extended rotated-coordinate lifetimes.

Reviewed installed-source results: [landing](../../build/race-landing/4986ba32bd764772bcee3eb0ee6eb97c/result.json), [tracking](../../build/race-camera-tracking/42e8b6d2c4144c90afced06e9cfcd13d/result.json).
[Complete-owner source/compiler audit](../../build/race-dynamics-next/owner-audit.json)
records the unchanged declaration/layout ownership and the two changed source
definitions. Four unchanged sibling code outputs differ and are replayed with
every accepted contract by the actual-index gate.
