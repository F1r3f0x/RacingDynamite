# Vehicle-transition particle producer

## Ownership and authenticated evidence

Race owns RVA43640, the complete3586-byte body at VA00443640..00444441.
The1119-byte transition parent42EC0 remains unsourced. Preflights cover both
RVAs, race.c, matching/modules metadata, this document and the new opt-in
race_vehicle_transition.h. No established header or translation unit is split.

Identity-first read-only Ghidra sessions use the separate project and authenticate
SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Evidence is retained in build/vehicle-transition-ghidra.json,
build/vehicle-transition-complete-ghidra.json and
build/vehicle-transition-extra-ghidra.json. The first500 and remaining228
instructions together cover every original byte without gaps or truncation.
The complete42EC0 parent is inspected, together with its callers4178C2/4420F0.
An independent executable-section E8/E9 scan and instruction-boundary check
identify the sole direct43640 caller443312, inside42EC0. Its64-byte window
is authenticated separately. No unsaved analysis changes are retained.

## Behavior retained

Two base particles use fresh RNG noise and canonical racer position, velocity,
size and angle views. Publication consumes the shared100-byte scratch record;
its final two words remain stale. The producer increments the live racer's54C
counter modulo32 bits, reloads globals and emits ten burst particles when state
53C equals2 and counter bits0A are both set. The burst uses distinct constants
and angular conversion from the adjacent43320 producer; it does not call that
producer or introduce its audio effects.

Model3 uses the signed counter remainder modulo8, scaled by0.5 and truncated
through the real private x87 remainder/conversion closure. The counter DWORD
read precedes the byte read used for side bit8. A volatile local keeps VC4.2
from deferring that DWORD read until after the byte access. Negative signed
remainders retain their unsigned32 coordinate-pointer arithmetic; no clamping,
normalization or bounds check is added.

Model8 independently draws four chances against live energy534. The native
C0-only floating comparison accepts unordered energy as well as ordered less;
the C expression !(chance >= energy) retains that behavior in the pinned build.
Successful chances add two noise draws; failed chances still allow later draws.
The four angular offsets remain22,-22,22,-22. Global pointer/index reloads,
publication ordering and saved scratch words are retained, including mutation
of active index by the actual publisher-entry fixture.

## Numeric and coordinate ownership

Fourteen distinct readonly doubles47AB40..47ABA8 are reconstructed from numeric
initializers:1024,512,10,30,15,572.957795130822,4,2,20,60,8,0.5,100,921.6.
Their identity follows original operands, not equality to constants elsewhere.
All112 compiled bytes are checked against the authenticated target.

Three mutable coordinate views cover only consumed fields:

-4983A8: four16-byte rows, horizontal42-pixel cells at y0..42.
-4983E8: four16-byte rows, horizontal42-pixel cells at y42..84.
-498438: one16-byte row,0,148,33,181.

The144 initialized bytes have matching compiled/original values and writable
COFF ownership. The16-byte gap498428..498437 is deliberately unclassified;
no padding, asset capacity or encompassing allocation is inferred. Existing
smoke/effect frames, priorities, players, racer pointers, RNG seed, particle pool
and scratch backing are reused. Seventeen new address correspondences are tied
to this evidence. Layout assertions remain active.

## Complete-unit comparison and preservation

Focused manifest build/matching/ed5a3f6749f34b259ca38216f186ddd4/build.json
compiles thirteen complete production units and compares29 functions. The new
producer is3451 versus3586 original bytes and remains different. There are21
relocation matches and eight differences in this closure, including the existing
493/497 publisher difference. No code-region mapping, CPU flag, instruction
comparison or original extent is relaxed.

The race readonly section grows5168 to5280 bytes:112 new numeric bytes enter
at4928; the existing240 private numeric bytes move intact to5040. Writable data
grows2920 to3064 by the144 new coordinate bytes. All56 prior race bodies,
existing data, COMMON extents and directives are checked unchanged. Private
compiler numeric references are compared using their proven record offsets after
the insertion; the production comparator itself remains strict. The other98
complete units retain identical runtime material.

## Fresh component checks and remaining work

The focused vehicle-transition-paired.json binds all thirteen actual object
hashes.141 paired original/source cases agree on ordered game accesses, callee
entries, all25-word publications, fault prefixes and complete fixture data.
Four guarded/read-only cases fault; all normal returns balance cdecl and retain
saved registers.116 cases independently check publications, counter increment
and exact RNG progression using a rational oracle. Actual remainder, RNG,
conversion and publication bodies execute; no successful service models or
source fallback into original instructions are used. Source executable sections
of the original image are cleared before execution.

Coverage includes models0/3/8; states0/1/2; signed/unsigned counter wrap and bit
patterns; multiple seeds; negative/zero/equal/NaN/infinite energy; six masked
FP control settings; full/last/replacement pools; guarded coefficients/racer;
read-only scratch/pool; and index/racer changes at RNG/publication entries.
The tests do not establish arbitrary invalid-pointer, unmasked FP-exception or
native game behavior.55 full general processor states and46 full physical x87
states differ. These remain unfinished reconstruction evidence.

The probe and material/caller audit are retained beside the focused build.
Full workflow completion,163 tests, fidelity/DB/export checks, preservation audit,
fresh production-link diagnostic and normal actual-index gate are required.
Expected full counts are994 reconstructed,494 relocation matches,499 differences
and the unchanged single Lisa perspective-region blocker. No compilation blocker
is introduced or resolved in this batch. The14 unresolved production symbols
include parent42EC0; complete linking, original executable layout and source-built
whole-file equality remain unfinished.

Follow-up: the complete parent42EC0 now has source and remains different; see
[the parent evidence](windows_vehicle_transition_parent.md). The preceding
counts and parent status describe this producer's original reconstruction batch.

## Windows C behavioral review

The [review](../../tracking/behavior/0x43640.json) covers the existing C
producer. The [differential cases](../../tests/vehicle_transition/run.py)
confirm that the burst tests bits 1 and 3 of the incremented counter.
For model 8 an equal draw fails the energy test, while unordered energy
admits all four attempts. Each success consumes two extra draws. The
publisher receives 100 bytes including eight unchanged trailing bytes.

The [native caller](../../tests/vehicle_transition/caller.c) enters through
the production parent at RVA 0x42ec0. It checks 16 publications and 70
draws for model 8 with a burst, then checks model 3's second frame bank.
Changing the base lifetime from 26 to 27 fails this caller. These tests
cover selected states and masked x87 exceptions. They do not qualify the
parent, demonstrate rendering or establish a race finish.
