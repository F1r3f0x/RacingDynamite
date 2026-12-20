# Racer-attached sprite update

`Race_UpdateAttachedSpriteParticleType11` (original RVA `0x32BB0`) updates type 11 particles through the
native particle gateway, whose original call is at `0x43420D`. The complete
880-byte original has SHA-256
`47a9a33ed94c5cf2ee797dccb820cd167819f383923c8d9ef35af30d1e5dcd32`.
The existing `race.c` production owner now uses readable C under the pinned
VC4.2 `/TC` invocation. Its two-argument cdecl interface, backing arrays,
renderer providers and declarations are retained.

The 100-byte packet caches racer index, three angles, three angular steps,
age and lifetime before callbacks. Age zero creates one vertex and one
primitive-7 sprite with texture coordinates `0x2100,0x5400,0x4200,0x7500`.
Width and height are the live projection dimensions multiplied by 150 with
32-bit wrap. Height is read before the descriptor root; the root is captured
before publishing mesh height and supplies the seven-argument mesh setter.
The setter uses auxiliary value 2, options 200/0, radius 20 and final option 0.

Each update first writes wrapped `250 - age * 8` to vertex X, then separately
writes 50 if the signed result is lower. The first store remains observable.
Each cached angle is normalized to a nonnegative remainder modulo 368640;
the C retains the original unsigned quotient paths and wrapped numerators.
Descriptor parameters use signed wrapped `angle * 10 / 1024`, truncating toward
zero. Positions use three real signed 64-bit FTOL conversions, publishing
the low 32 bits. Racer roots are read freshly for each coordinate; descriptor
roots are read freshly after each conversion, for each parameter and for the
renderer decision. Invalid/nonfinite inputs are not repaired.

Runtime state zero moves the object; a nonzero state updates its spatial grid.
Any nonzero update return logs the original sprite diagnostic at offset zero
of the unchanged 248-byte aggregate. Cached angles advance by their cached
steps and age increments with 32-bit wrap. Expiry hides the current descriptor
before clearing packet type, then publishes X/Y/Z angles and age in that order.
Callbacks do not replace cached packet values with later writes.

## Evidence and limits

The [behavioral record](../../tracking/behavior/0x32bb0.json) binds the reviewed
source, executable inputs, fixtures and standalone result. The differential
suite compares complete supplied memory, ordered shared reads/writes, callback
arguments, real FTOL operands, defined floating state and normal cdecl
stack/nonvolatile/DF guards. Original-only controls repeat each observation
and independently check mathematical remainders, clamp stores, cached final
values, renderer/log/expiry ordering and descriptor-root timing.

The initial C trial produced equal final memory but reordered the height and
root reads. A subsequent 48-case root-redirection control demonstrated a
changed setter argument in every old-C case. The volatile height capture
preserves the original read order. [Retained first difference and revisit
record](../../build/race-attached-next/first-difference-v1.json) and
[private trial history](../../build/race-attached-next/latest-compile-v3.txt).
Failed and partial trials remain evidence, not acceptances.

The native fixture executes the full production gateway through birth, update,
expiry and later inactive frames, with separate valid buffers, three racers,
mode zero and other count-driven effects disabled. The reference phase changes
only the target CALL displacement and restores it for C. Real mesh, move,
update, hide, log and FTOL providers and the complete gateway/switch are
independently authenticated against the production closure. Native comparisons
cover the entire particle/geometry/descriptor pools, spatial objects/grid,
notifications, racer/projection/configuration state and defined FP after each
frame. This is bounded scenario coverage, not a measured count of target calls.

Model aliases, scripted root changes, arbitrary update errors and first faults
are not native concurrency, MMIO or recovery guarantees. Private stack/code
aliases, exception-register context and unmasked traps are excluded; the void
EAX result and caller-saved registers are unspecified. Real native normal grid
scenarios do not necessarily execute the log-error path. No raster, device,
physics, pixel, timing or audio fidelity, multiplayer, exhaustive assets or
whole-game equivalence is claimed. The separate Championship pair at `9544a83`
predates this C body; see [integration coverage](../game_smoke.md). Live progress
comes from `python tools/port_status.py`.

The [reviewed result](../../build/race-attached/ec340710e4d540b5b24d4fa95e52cc52/result.json)
records all 6,360 comparisons: 5,808 returns and 552 first faults. The primitive
mutation changes 4,560 final states. All 384 native original/C scenario pairs
pass; the native mutation exits 181 at case 0, phase 2, field 12, after one
completed original scenario. Fresh production qualification is required for
promotion.
