# Dynamic-source volume update

`Race_UpdateDynamicSourceVolumes` (original RVA `0x2aa00`, 681 bytes) updates voice volume;
the historical Doppler name does not imply a frequency update. The complete C
definition stays in [race.c](../../decomp/src/race.c), with its existing
`void __cdecl(void)` interface and
[eight-byte source records](../../decomp/include/race_doppler_update.h).
The reviewed contract and its private evidence are linked from
[the behavioral record](../../tracking/behavior/0x2aa00.json). Live progress
comes from `python tools/port_status.py`.

The authenticated original and its complete 496-byte particle gateway were
inspected together. The original gateway calls the updater at `0x4342a6`.
[Instruction, caller and data inspection](../../build/race-doppler-next/original-inspection-v3.json)
locks the complete bodies, actual 58-byte voice resolver, 39-byte locked FTOL,
56-byte numeric aggregate and 420-byte camera table. The aggregate retains
120, 1500, 1/1500, 1, eight opaque zero bytes, 0.75 and 65536, including unused
values. No source-list capacity is inferred.

The voice resolver runs before the POS/setting gate, even for a source later
skipped. A null voice still runs coordinate and attenuation calculations when the gate admits the source.
The signed count is read live between iterations, with an unchecked eight-byte
cursor. Ordinary, finished/cinematic and split-listener paths retain their
cached and fresh roots. Source descriptor coordinates are signed integers at
offsets 4 and 12 of 32-byte records; racer and camera layouts are unchanged.
The first listener's root remains cached across its coordinate conversions;
the second Z coordinate rereads the racer root after its X conversion.

Each absolute coordinate difference uses the real signed 64-bit FTOL result's
low 32 bits before the two wrapping 32-bit squares are added. A zero wrapped sum
produces 1.0, including huge displacements whose squares wrap to zero. A nonzero
sum is interpreted as signed before square root. A negative wrapped sum reaches
masked invalid arithmetic and can produce NaN; it is not repaired.

Only the first listener's negative factor is clamped. Split flag 1 also evaluates
the second listener, without a second clamp. Unordered comparison selects that
second factor. Thus a NaN first factor can select a negative finite second
factor and publish negative volume. A NaN second factor can replace a finite
first factor. The C source performs the floating comparison and explicitly
classifies binary64 NaNs: the pinned compiler's equality/relational inversions
did not implement the required unordered selection in the earlier C trials.
The timer is captured before the finish threshold is read. Neither the
comparator nor the observed game bugs were changed to accept the C port.

A valid voice first receives `factor * 0.75 * 65536` through the real FTOL,
writing only `SoundVoice.volume` at offset 12. On track 4, cursor values below
16 perform a second ordered conversion and overwrite with `factor * 65536`.
The track read follows the first publication. Neither frequency nor the rest
of the voice is reset. The source count and track may change between the
observed phases; the tests retain their actual read and write order.

The original-only controls and complete-owner C trials are retained under
[`build/race-doppler-next`](../../build/race-doppler-next/). Original self-controls
were repeated, and the complete original/C comparisons include nonpositive and
live counts, gates, masked precision/rounding modes, incoming live x87 values,
sticky exceptions, wrapped arithmetic, NaNs, root changes, aliases and first
faults. Complete supplied memory, shared access order, actual FTOL operands and
defined floating status are compared. Fault checks stop at the first invalid
access and exclude private temporary stack/register context and unmasked traps.

The registered runner additionally compares the gain mutation and executes the
actual native no-argument gateway CALL with a guarded return frame. Full root,
gateway (including switch labels), readonly contribution, resolver and FTOL
providers are authenticated in both native images. Native comparisons cover
the complete voice pool, generations, sources, descriptors, POS entries,
racers, camera table, roots/configuration, ABI and defined floating status.
The recorded result gives exact counts and the reviewed verdict; a fresh
actual-index production link and the full accepted ledger are still required
for promotion.

The native span excludes earlier gateway routing and later systems. Malformed
roots, synthetic interleavings and first faults are model coverage, not native
recovery tests. No exhaustive count/index range, arbitrary concurrency/MMIO,
bank/device/mixing/audibility, timing, pixel or audio-fidelity verdict is implied.
The paired game run on `bdc1d53` predates this volume C body. See
[whole-game smoke coverage](../game_smoke.md) separately.

The [reviewed result](../../build/race-doppler/09c0fb33da44465c8e2a8ef7b69f86be/result.json) records all 6,096 comparisons, 4,248 gain-mutation detections and 4,776 native original/C pairs. The native mutation exits 181 at its first candidate volume comparison. This is a scoped behavioral acceptance; promotion requires the fresh production gate.
