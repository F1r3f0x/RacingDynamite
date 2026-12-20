# Collision particles and live ghost capture

## Collision emitter in C

The [review](../../tracking/behavior/0x242b0.json) covers the two-index call
at 0x422c58. The first racer supplies sound X/Z directly as floats. The
emitter samples the first camera for each of six type-5 requests, uses
both cached racers for X velocity and reloads the racer base after draw
three for Z velocity. It adds jitter before subtracting the bias. Separate
C statements preserve that x87 order under VC4.2. Gravity is -614 and
the publisher receives the previous 20 bytes from offset 0x50 onward.

The [differential cases](../../tests/impact_particles/run.py) include
redirected bases, full pools and two guarded reads. The [native driver](../../tests/impact_particles/caller.c)
calls the emitter directly with playback disabled and checks the published
particles and RNG after 36 draws. Neither test establishes full coordinator
behavior, audible effects or visible sparks.

## Historical assembly recovery

Owner: existing complete race.c; original source names remain unknown. Fresh
identity-first read-only build/race-collision-dependencies-ghidra.json authenticates
full403/703/516-byte bodies and every reported caller window. Original SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

This batch sources complete Race_CaptureImpactParticles/703 and Race_CaptureGhostFrame/516. Mesh change269A0
stays analyzed and unsourced: scratch603AE0 has8000-byte stride but no authenticated
allocation end. No slot count, undersized backing or replacement is introduced.
The coordinator22680 remains unsourced. These two recovered dependencies reduce
its remaining unsourced direct callees from13 to11, without a coordinator stub.

## Original behavior and producer

The emitter has two cdecl index DWORDs, read at entry+4/+8. The decompiler's
void/no-argument rendering is wrong; all caller windows and native stack merges
are checked. It computes sound volume from both camera impact fields, clamps
only the signed positive upper bound65536, and passes the first racer's binary32
X/Z to real spatial audio. It then publishes six100-byte shared particle requests,
writing only the first80 bytes and retaining the final20. Each iteration uses
current camera/racer bases, original cached racers across two RNG calls and a
separate live racer-base read for Z velocity. Six actual unit-RNG returns and
nine actual FTOL conversions per particle retain their native ST0 lifetimes,
low32 indefinite/wrap behavior, partial-store order and existing publisher boundary.
No geometry, request-tail, negative index, volume or allocation guard is added.

The native body retains two authenticated one-byte scheduling NOP instructions
at42432E and424332. Their position and bytes are part of the original complete
routine, not trailing extent filler. The symbolic producer spells those actual
instructions; it uses no _emit, copied opcode payload, ALIGN guess or extra padding.
All branch displacements are emitted by the pinned compiler. Its12-byte private
frame has asserted camera-offset, racer-offset and remaining-count homes; every
original CFG stack edge/merge balances. The original reason for those NOPs is
unknown and no historical compiler-flag claim is made.

The recorder receives no arguments. It suppresses only exact trial flag1 and
ordered elapsed<0: unordered elapsed is accepted by the original FNSTSW/test.
It writes six low16 FTOL results (X/Y/Z and three normalized angles) and a wrapped
progress word into a14-byte record. X/Z subtract25600; alternate Y adds5000;
angles call actual Math_NormalizeAngleRadians then multiply1024 before FTOL.
Every field reloads live index/storage; output aliases can change subsequent
addresses. Signed absolute section retains INT_MIN wrap. Lap/section arithmetic
wraps32 bits before low16 storage. Signed divide-by-four truncates through zero.
After all writes, the live index increments, then signed index>=21600 resets it
and sets the existing flag. No capacity or pre-write clamp is inferred or added.

Complete-TU C producers emit705/529 bytes against703/516 and recover no match.
Their original/source/compiler/object/header hashes and protected old-match set
are retained in build/race-collision-capture-candidates/result.json. Documented
symbolic native schedules match the entire extents, including x87 call ABI,
original saves, genuine NOPs, narrowing and live publications. They add no unused
local, duplicate state, original instruction blob, unit split, altered flag,
trimmed range or weakened comparison. Borrowed view/frame/record assertions
allocate no storage and preserve every existing assertion.

Eleven source numeric doubles add88 readonly bytes: emitter479C00..479C38
(0.5,30,22282.24,1024,6,3,100,50) and recorder47AD38/40/48 (25600,5000,1024).
C numeric initializers must reproduce all original bytes in immutable compiled
fields. Existing100-byte particle scratch, racer/camera pointers, RNG, recorder
control and dynamic record storage are reused. No mutable backing is added.
The ownership audit bounds the two previous dynamics doubles by their actual
8-byte declarations/next COFF object, excluding the following private literal
pool from the last scalar's extent; no source data comparison is relaxed.

## Validation scope

Fresh execution must run actual FTOL, RNG/CRT RNG and angle-normalization bodies
from their complete production units. Spatial audio and the still-differing
particle publisher remain explicit boundary models; native audio/pool/game and
unmasked exception delivery are outside that component proof. Full processor,
x87, access, fault, fixture/global/stack and call-order receipts bind actual
objects and current inputs. Independent ordinary output oracles supplement those
comparisons; malformed/bounded executions stay explicit and unfinished.

Full workflow,171 tests, fidelity/provenance/history/data/ownership/export audits,
fresh production-link diagnostics and the normal actual-index rebuild protect
all613 prior matches. SQLite, SQL, inventory and both dashboards record genuine
fresh results. Complete coordinator/mesh source, other physics dependencies,
LISA region mapping, original executable layout and byte equality remain unfinished.

The fresh paired corpus has237 cases:228 returns,8 faults and1 bounded positive-
infinity normalization walk. Every151 emitter and133 recorder instruction start
is exercised in both lanes. Real child entries include4955 FTOL,2838 unit RNG,
2838 CRT RNG and307 angle normalization calls. Independent checks cover66 complete
emitters/396 packets and134 recorder outcomes. Three unvisited unit-RNG error/log
starts remain explicit; there is no original-code fallback or log stub. Six masked
x87 control words, signed/overflow indices, unordered times, aliasing stores,
readonly/tail faults, live base mutations and scratch-tail retention are covered.
This component receipt does not establish native unmasked exception delivery,
audio/pool behavior or game integration.

## Pure C ghost capture at 0x45c10

The [C recorder](../../decomp/src/race.c) replaces the historical assembly
schedule for this function. The [review](../../tracking/behavior/0x45c10.json)
and [28 comparisons](../../tests/ghost_capture/run.py) confirm that a NaN
elapsed time admits a sample. The first X write can redirect later stores
through the index or buffer pointer. Slot 21599 publishes index 21600 before
resetting it and setting the completion flag. A fault on any output word
leaves earlier stores visible.

Changing the lap stride from spline count plus ten to plus eleven changes
19 outcomes. The [native caller](../../tests/ghost_capture/caller.c) checks
all seven words and the wrap using the linked angle normalizer. These tests
cover masked x87 execution with finite angles and selected aliasing. They
do not exercise the full collision coordinator, file saving or ghost playback.
