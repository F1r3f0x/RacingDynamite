# Tire smoke producer and particle publication

Historical batch receipt: the publisher size and execution results below describe
the original reconstruction. The current publisher refinement and fresh evidence
are recorded in [the publisher refinement](windows_particle_publisher_refinement.md);
its493-byte body remains different from the497-byte original.

Owner: existing complete production `race` unit. Authenticated Windows
IGN_WIN.EXE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Baseline ceb4cd5 has983 reconstructed functions,490 relocation-aware matches,
492 differences and one blocker. This batch supplies two whole source bodies
and their evidenced data/correspondences, not a complete game or exact image.

| RVA | Function | Original bytes | Rebuilt bytes | Result |
| --- | --- | ---: | ---: | --- |
| 33F90 | Race_SpawnTireSmokeParticles | 509 | 508 | different |
| 34380 | Race_PublishSceneryParticle | 497 | 568 | different |

No original ranges, public headers, compiler flags, layout assertions or
established function implementation is changed. No original instructions,
DOS bodies, no-op callees or padding are used. The two different results remain
unfinished. Existing RNG/conversion helpers remain different and unchanged;
local signed-conversion, status-bit, size/speed pragma and intrinsic experiments
did not match and were rejected. The existing matched CRT generator is preserved.

## Original evidence

Identity-first Ghidra sessions inspect the producer and publisher completely:
`build/tire-smoke-producer-ghidra.json` and
`build/particle-publication-ghidra.json` (five requests each). The producer's
caller is42BC6A. The publisher has65 authenticated direct callers spanning
vehicle dynamics, effects, weather and particle updates. Generic PE decoding
checks every caller against its inventoried instruction boundary and scans all
executable sections for the exact direct transfers.

`build/tire-smoke-raw-ghidra.json` (14 successful requests) authenticates both
complete code extents, coefficients, data regions, scratch, two caller windows
and style/priority references. The remaining64 caller windows are authenticated
in `build/particle-publication-caller-windows-ghidra.json` (65 requests including
identity). `build/particle-style-consumer-ghidra.json` inspects type1 handler
42E2E0 (five requests), establishing four-DWORD UV records and their use.

`build/smoke-runtime-helpers-ghidra.json` (nine requests) inspects the complete
76-byte RNG and39-byte x87 helper. Its xref lists are paged: only the first100
of250/1182 references are returned, not all helper callers. Those helpers are
unchanged; no complete caller audit is claimed for them. No Ghidra changes
or historical behavioral receipts establish current matching claims.

## Publication and original bugs

The existing100-byte SceneryParticle view is checked against the original
25-DWORD forward copy. Types1/2/8 undergo visibility tests; other tags bypass
them. Fixed positions divide by1024 toward zero, compare against the cached
leader's truncated X/Z positions and use a3500-unit signed absolute-distance
threshold. Split-screen adds the second vehicle's2500-unit tests. The120.0 time
threshold and existing vehicle-state5532B0 can bypass the first view's distance
rejection; the second view uses the time bypass. Preserve original live/cached
pointer choices and timer-before-threshold reads. Separate C statements retain
coordinate/integer/conversion ordering and avoid reversing volatile timer reads.

Absolute distance deliberately uses unsigned word arithmetic before a signed
comparison. INT_MIN remains negative after wrapped absolute value and passes
the positive threshold, as in the original. No saturation or safety guard is
added. A matching independent case demonstrates this overflow behavior.

Publication chooses the first type-zero slot among200 existing records. When
full, it caches incoming priority, scans all slots for the first strictly lower
minimum starting at100 and replaces only for a strictly higher incoming
priority. Equal priorities do not replace. The replacement work word shares the
original distance scratch and can remain uninitialized when no priority is
below100. Source retains that uninitialized stack word. A stack-prefilledCC case
returnsCCCCCCCC, passes the signed index check and copies100 bytes80 bytes before
the pool, matching the original. This establishes that fixture, not every native
stack history. No tag or negative-index check is invented.

All25 words copy in forward read/store order, including aliases and overlap.
An overlapping source one DWORD before the chosen destination propagates its
first word through the record, as the original does. Failure returnsFFFFFFFF;
success returns the selected word index. Renderer execution and final memory
layout remain unproven.

## Smoke producer

Cache the current racer and prefer surface158 when in0..39, otherwise try15C,
otherwise use0. Only surface codes4/14/24, speed118 strictly greater than20.0 and
zero270 qualify. Compute `probability = speed*speed*0.001` and retain its binary64
spill. Draw from the actual normalized RNG; emit when `draw*70 < probability`.
The active index and racer base reload after that draw. No new RNG is supplied.

The producer publishes type1 into shared scratch639330, converts live racer
positions48/8/50 through the actual private x87 helper after multiplication by
1024, then stores zero horizontal velocity and `(draw*0.5-1)*1024` vertical
velocity. Preserve drag1013, gravity0, words9/10/11 =4/2048/61, randomized size
`(draw*150+150)*1024` and growth `(draw*2+probability*0.125)*1024`. The four RNG
draws and all integer conversions remain in original order.

Store the style address and remaining words in their observed order, set age0
and lifetime100, then call the actual reconstructed publisher. Words92/96 of
the100-byte scratch are not initialized by this producer and survive into the
copy. Shared scratch is a new100-byte COMMON definition, not a duplicate of the
old64-byte retired-port placeholder. Existing200-record backing is reused.

## Typed data and verified correspondences

Ten readonly binary64 initializers have original operand addresses:

| Symbol suffix after g_race | VA | Value |
| --- | --- | ---: |
| SmokeMinimumSpeed | 47A3E8 | 20.0 |
| SmokeProbabilityScale | 47A3F0 | 0.001 |
| SmokeRandomRange | 47A3F8 | 70.0 |
| SmokeFixedScale | 47A400 | 1024.0 |
| SmokeVerticalRange | 47A408 | 0.5 |
| SmokeVerticalBias | 47A410 | 1.0 |
| SmokeSizeRange | 47A418 | 150.0 |
| SmokeGrowthRange | 47A420 | 2.0 |
| SmokeGrowthScale | 47A428 | 0.125 |
| ParticleFarTime | 47A440 | 120.0 |

Compiled typed values agree with all80 authenticated bytes. Definitions remain
readonly and volatile references retain operand reads. No address is inferred
from an equal value elsewhere.

The mutable12-word priority region4986E0 contains
`0,5,2,90,20,10,10,90,2,50,90,10`, corresponding to observed tags0..11.
The mutable18-by-four-word UV region497FF8 covers the64-pixel rectangles of a
256-pixel atlas, retaining duplicate rows8 and17. Its288-byte region ends at
498118, an independently referenced next style base. Do not normalize those
repeats or replace the original data with a regular16-frame grid. These source
array extents describe the authenticated regions, not recovered historical C
symbol-table boundaries. Original data-section ordering is still unrecovered.

The fifteen correspondences include those thirteen new definitions and two
existing canonical race-owned objects: state5532B0 and the20000-byte scenery
pool5DB040..5DFE60. Original producer/consumer operands and publisher iteration
bounds establish them. Original scratch639330..639394 is loader-zeroed writable
storage; the source100-byte COMMON retains that requirement. No second pool or
state backing is introduced.

New compiled readonly data adds80 bytes before existing compiler literals; their
COFF offsets/names can move without changing values or resolved references.
Mutable data keeps the prior prefix and appends four alignment bytes plus336
priority/UV bytes. Artifact audits check those exact changes, the sole new100-byte
COMMON, all48 prior race bodies and every other complete runtime unit. This is
not a final section-order, padding or executable-layout recipe.

## Fresh validation scope

The current-object-bound paired probe executes five actual source functions:
both new bodies, normalized RNG, the matched CRT generator and private x87
conversion. There are no successful service models and no original-code fallback;
the unreachable RNG logger is a failure trap. Complete instruction guards cover
each original and compiled function extent.

All232 cases agree in a single ordered stream of fixture accesses and callee
entries, fault locations and resulting data.19 cases fault;213 have independent
oracles for selection, LCG progression, exact rational velocity/size/growth,
position conversion, copied tails, overlap and poison-stack behavior. Active-index
and racer-base interventions during actual RNG execution verify live reloads.
Tests include eligibility fallback, full-pool priorities/ties, threshold bounds,
NaNs/infinity, five masked control words, guarded reads and partial writes.
All tested x87 control/status/tag/data states and normal cdecl preservation agree.
Full GPR/flags/IP states differ in162 cases. These remain unfinished evidence;
no native unmasked x87, SEH, renderer or game acceptance is claimed.

The complete workflow and actual-index gate preserve every established match
and export genuine fresh results to SQLite and both dashboards. The fresh link
removes unresolved33F90 with no replacement missing child, since34380 and
all new data are supplied:18→17 unresolved symbols and zero duplicates. The remaining link frontier, LISA region blocker,
original executable layout and exact equality remain unfinished.
