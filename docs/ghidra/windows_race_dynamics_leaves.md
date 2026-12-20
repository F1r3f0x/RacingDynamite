# Reviewed dynamics C leaves

The landing (`0x23EA0`), tracking (`0x23F00`) and point-transform (`0x0FEE0`)
functions are complete C. See [landing/tracking behavior and limits](../ports/race-dynamics-leaves.md)
and [the point transform, original/native controls and rounding boundary](../ports/race-point-transform.md).
The source/frame exceptions below are retained historical evidence, without
constraining the C compiler's incidental registers, frame or code sizes.

# Vehicle collision dependency leaves

Owner: existing complete race.c, original source filename unknown. The unchanged
caller interface Race_StepPhysicsFrame(double) remains unsourced; no coordinator stub is
introduced. Fresh identity-first read-only race-update-22680-ghidra.json reads
all3989 original bytes, its dispatcher caller and untruncated decompilation.
Independent full decoding covers1010 instruction starts and every CFG stack
edge/merge. The coordinator accumulates at54F948 and steps while strictly above
0.5, subtracting0.5. A physical72-Hz interpretation of that argument is unproved;
the old Ghidra prose is not timing evidence. It calls24 distinct targets,16
unsourced at inspection. Every mutable literal operand already has a canonical
owner. Twenty-one numeric readonly operands would require separate correspondence
recovery if/when that complete parent is sourced. Those parent constants are not
added by this leaf batch. Original x87/FTOL expressions lost in decompilation
remain explicit work, not invented C expressions or a source-built coordinator.

This batch follows three complete child extents, with fresh identity-first
race-dynamics-leaves-ghidra.json and raw caller windows. Authenticated SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

| RVA | Bytes | Meaning and observed physical interface |
| --- | --- | --- |
| 0x23EA0 | 94 | index DWORD; ordered ground+5.0 > Y check, exact airborne==1, clear then live-base landing-trigger publication |
| 0x23F00 | 101 | index DWORD; zero tracking gate, X/Z velocity integration with two separate live camera-base reads |
| 0x0FEE0 | 177 | camera pointer then binary64 scale; cached X/Z and angle, four rotated point pairs and unscaled/scaled publications |

Landing/tracking each have one reported parent call. The point helper has four
reported calls: coordinator, twice in40F050 and once in40F960. Every call window
is checked against authenticated E8 bytes. No new direct reachability is inferred
from absent xrefs. These are race/vehicle-camera consumers, with shared physics
callers; they stay beside the existing race dynamics rather than in a duplicate
math or state owner.

## Producer and layouts

The complete pinned-TU C candidate emits90/95/163 bytes versus94/101/177. It
preserves every established match but is not accepted. The symbolic native
candidate matches all three complete extents, retaining real register saves,
32-bit wrapped index products, volatile/live loads, stores, comparison flags,
private stack and exit scheduling. The32-byte point frame caches raw X/Z words,
then binary64 cosine and sine; rotated values remain live at x87 precision until
all output uses. VC4.2 long double is8 bytes, asserted explicitly; the C candidate
cannot represent those extended temporaries and the physical fault prefix with
its chosen spills. Header/frame views are compile-time borrowed layouts only.
No extra unused local, padding, copied instruction payload, flag, owner split,
extent trimming or comparison exception is used. Full commands, source/header/
object hashes, actual comparisons and old-match protection are retained in
build/race-dynamics-leaf-candidates/result.json.

The header asserts18508-byte racer stride and464-byte camera stride with only
consumed fields named and intervening bytes opaque. It infers no racer count,
allocation or owned array. Landing retains unordered/equality rejection and the
live global reload after clearing airborne. Tracking retains nonzero gate
suppression and reloads camera storage between X and Z; no negative-index or
NULL guard is added. The point helper loads angle once and preserves original
FSIN/FCOS/stack behavior, live point reads and all four publication orders,
including aliases. Original scope performs no callee call in these native bodies.

Two numeric correspondences add exactly16 readonly bytes: landing margin5.0 at
479BA8 and tracking step0.013888888888888888 at479BB0. Numeric C literals regenerate
them; compiled immutable fields must match all16 original bytes. Canonical racer
and camera pointers are reused. There is no new mutable backing. The original
race.data remains identical; the old rdata prefix/pool remains intact around
the two inserted double definitions. Ten existing differing race routines only
rename generated symbols: nine floating-literal sets and one own-section LABEL.
Their instruction bytes, constant payloads and label offsets remain unchanged. No differing routine is promoted
from that renaming.

## Verification scope

Fresh component execution must bind the complete actual object, full original
ranges, script hash and compiler/input manifest. It must check native register,
x87, fault and access order independently of successful scalar outputs. Full
workflow, tests, data/ownership/history/provenance/export audits and normal staged
index rebuild protect all610 previous matches and every existing assertion.
SQLite, SQL, inventory and both dashboards update together. Modeled/borrowed test
fixtures are not production storage definitions. Native game/x87 exception delivery,
coordinator reconstruction, remaining collision callees, full production linking,
original layout and exact executable equality remain unfinished.

Fresh focused probe:368 paired cases agree,353 returns and15 faults, all119
instruction starts reached in both lanes. Captured scalar oracles cover162
landing publications,31 selected tracking cases and22 zero-angle point transforms.
Scalar tracking checks are restricted to the rounding profiles/operands for which
the exact expected value is specified; full original/source state comparison
covers every tested profile, including directed one-ULP differences. Five masked
x87 control profiles, NaN/infinity/huge angles, unaligned and negative fixture
indices, gates, guarded/readonly buffers and stack/input/global aliases are
observed. No bounded walk or modeled callee is accepted in this corpus. Native
unmasked x87 delivery and caller/physics integration remain unverified.
