# Windows collision polygon geometry

This records the C reconstruction at477ad3c. The current state-preserving replacement
and full match evidence are in windows_race_polygon_state_matching.md.

Owner race, complete decomp/src/race.c. RVA295E0/1065 bytes and sibling292C0/791
were inspected identity-first in the authenticated Windows image (SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782).
Evidence: build/race-collision-geometry-ghidra.json and -data-ghidra.json.
Sole callers are429D17 and429E2D respectively in unsourced parent29A40.
Caller pushes four ordinary cdecl arguments: polygon A, count A, polygon B, count B;
Ghidra's inferred fastcall/64-bit return is contradicted by the actual instructions.

Consumed polygon rows are two binary32 coordinates,8 bytes with z at4; no list
capacity is inferred. Native contact offsets begin at zero, advance by4 and test
against32 before storing, establishing exactly eight writable slots per coordinate.
X scratch4CD828 and Z scratch4CD808 are disjoint32-byte ranges. Their only observed
references belong to295E0. Three scalar binary32 publications563C0C/601690/54F90C
are consumed by292C0; these are canonical race-owned handoff cells, no substitute
backing for parent geometry. Native parallel comparison cell479E68 is positive
binary32 zero. All six correspondences bind consumed original operands and storage.

This is edge crossing, not polygon containment. Endpoint zero signs can differ
and count as a crossing; unordered sign handling uses actual Math_SignDouble and
FTOL. Pair traversal order is retained. An attempted ninth valid contact returns
zero after eight scratch pairs without centroid/angle updates. Zero contacts
likewise retains outputs and scratch. Positive contacts publish X/Z averages then
the farthest contact-pair yaw. Strict greater comparison retains the first tie;
single contact uses pair0/0. Original hardware FPATAN, rather than a CRT atan2
replacement, is documented as an arithmetic exception with typed coordinate views.

## Compiler evidence and bounded validation

The initial complete C unit emits1221 bytes, versus1065 native. The component
first caught a centroid error at case309: original extended coordinate sums spill
to binary32 before division. Explicit volatile sum-result spills recover that
boundary. Native42992B/429933 retain both accumulators over the traversal; source
uses binary64 accumulators, so arbitrary extended accumulation is still a limit.

Wider noninteger fixtures then exposed contact-X errors at case485. A live
instruction/operand diagnostic (build/race-collision-geometry-x-diagnostic.log)
shows original and source coordinate/product values agree, but the divisor differs
by one binary32 ULP at an exact rounding tie. VC42 global optimization retains
an extended product across both volatile C stores and inline assembly reloads;
actual emitted FST/FSUBR proves this is not the required pair of rounded reloads.
C volatile-spill, product-only and X-numerator assembly trials still fail that
case. Disabling global optimization for this function preserves the small
arithmetic exception's actual reloads. The pragma is restored immediately after
the function; compiler profile, headers and all earlier race bodies are audited.
This is a local candidate workaround, not historical compiler qualification.

With that setting, C-only ordered denominator tests still fail huge-coordinate
case488: source publishes four NaN contacts where native publishes two. Explicit
x87 FCOM, binary32 spill and status-word zero/unordered gates preserve both
the reload precision and unordered rejection. Product and numerator computations,
traversals, centroid and pair selection remain C. No original instruction bytes,
padding, output patch, comparison change or guessed allocation is used.

The fresh613-case component executes three actual source functions from complete
race/scalar_math/crt_float_to_integer units. It executes original Math_SignDouble
and FTOL on the native side and their source implementations on the source side;
no models or original-code fallback. All ordered scratch/scalar writes, complete
sign-call binary64 arguments, return values, memory fault access tuples and final
76-byte contact state agree. All writes outside this state/private stack fail the
probe. There are16 memory-fault cases,304 positive and293 zero returns, with59
independent geometry checks including disjoint/contained polygons, zero/negative
counts, exact crossing coordinates/centroid and ninth-contact retention. Fixtures
include duplicates, degenerate/self-crossing inputs, NaN/Inf, large/tiny/random
coordinates, unaligned polygons and six x87 control words.

The613 captured integer snapshots and573 physical x87 snapshots differ; these
are recorded limits, not ignored passing claims. Ordinary nonvolatile registers,
normal ESP and result are checked. Arbitrary extended accumulations, nonempty FP
stack/overflow, FIP/FDP, fault integer/ESP/OS exception context, parent behavior,
native game and executable equality remain unproven. Scratch ownership/data
correspondence and bounded numerical behavior do not certify complete code.
Fresh full/index audits must preserve504 matches,83 prior race bodies,98 other
runtime units and every prior datum/correspondence. Only this function,64 explicit
scratch bytes,12 COMMON scalar bytes and4 readonly zero bytes are added; compiler
alignment bytes are checked separately without claiming original link placement.
The whole strict comparator must continue to report the complete extent difference.
Linking remains unfinished with the unsourced parent and sibling dependencies.
