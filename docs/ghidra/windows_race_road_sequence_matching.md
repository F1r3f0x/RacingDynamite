# Windows road-sequence reconstruction

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline9789BA6:364 relocation-aware matches,451 different,2 blockers among817
reconstructed functions;26 unresolved production-link symbols. Ownership is the
complete direct race_road_sequence unit. Original filename/TU boundary unknown.
Preflight declares builder RVA16250, caller18BE0, the new source/header, race.h
return declaration, race.c consumers, ownership, maps and this evidence.

## Original extent, caller and data

The complete4113-byte FPO function is called by Race_LoadStage2 at418BE5; its
only two direct calls are Mem_Calloc45AFB0. All eight fresh read-only identity,
metadata, decompilation, disassembly and caller requests succeed in build/race-
mesh-instances-next-ghidra.json and race-road-tail-next-ghidra.json. The1162
instructions are fetched500+500+162. Each audited build independently decodes
all original instructions and inventoried callers from the authenticated PE.
Legacy semantic names and DOS annotations are not source or behavior proof.

Correct the existing race.h declaration from void to int32_t: native17256 clears
EAX and returns zero. The existing stage2 caller ignores it. Full-unit and index
checks must preserve all prior callers and established matches.

Reuse race-owned PLC54F9CC, MSH525E60 and pool55307C, menu-owned road-sequence
pointer552F60 and spline count5287F8. New ownership is placement lookup pointer
553784 and candidate count553074, each one4-byte COMMON definition. The lookup
cell ends exactly at the existing game-state-owned553788 name-descriptor pointer;
there is no duplicate backing or fabricated static wheel/shadow array.

Two allocations are exactly18000 and36000 bytes:1500 lookup records of12 bytes
and1500 forward/reverse records of24 bytes. No null/fatal/cleanup/accounting guard
is added. The original does not separately increment the accounting word here.
The native two calls reload the pool cell, publish the lookup before the second
call, and re-read live input pointers afterwards. Dedicated fixtures exercise
those publications and callback mutations.

Readonly zero4797A0 and turn4797A8 are emitted from numeric0.0 and the original
binary64 initializer6.2831853071796; actual original memory operands establish
both correspondences. Add the evidenced existing spline-count correspondence
5287F8. This totals five new bindings. New COMMON is8 bytes; immutable globals
are16 bytes. A further8-byte private99999999.0 literal remains in the compiler's
readonly section even when its initialization uses immediates. Its existence is
reported, not assigned an original address by value matching or claimed as a
recovered final data layout.

Named views assert20-byte placements,12-byte lookup records with angle at4,
24-byte sequence records with reverse index/angle at12/16, and1500-byte local
visited storage (375 DWORD clears). Input indexes and addresses remain unchecked
DWORD arithmetic; heap allocation and local visited extents come from instructions,
not an assumed maximum racer count or guessed source allocation.

## Retained preprocessing and graph behavior

Type300 meshes are translated X/Z by addition and Y by subtraction, accumulated
into unused native sums, then translated back. Retain the reads and discarded
sums with volatile locals. For every signed placement type<51, translate vertices,
then recenter using selected triangle vertices. Full faces contain11 DWORDs.
First accept high16 type values whose below40 remainder mod10 is<5 or6; then
fall back to raw high16<40; finally all faces. Sums wrap DWORD before signed
integer division and truncation toward zero. No-face meshes retain IDIV-by-zero
failure. Write the three placement coordinates before inverse translation, keeping
the unusual original Y signs. Types<50 except8 contribute to the candidate count;
50 recenters but does not count,51 skips, and300 only takes its initial pass.

Initialize1500 lookup sections to10000, preserving zeroed allocated angle fields.
Find type0 and type1 with the original unbounded scans; mark type0 visited and
write its initial sequence entry. Nearest search considers2/3/7/9, with signed
wrapped X/Z differences and wrapped double Y weighting. Strictly-less selection
preserves first ties; its bound is99999999. Type3 constructs separate4/6 and5/6
branches with negative reverse lookup sections, preserving sentinel-2/angle-2.
Type7 performs the extra same-type nearest transition. Ordinary sentinels are
-1/angle-1. Closing search uses the first type0 and publishes candidate and spline
counts only at the end. No-candidate searches retain the previous next index;
its first use can be uninitialized. No invented default, validation or bounds
check repairs the malformed-input bugs.

## Hardware expressions and compiler evidence

FPATAN consumes wrapped signed32 X/Z differences, negates its extended result,
compares against the original zero before a binary64 spill, then normalizes once.
Nearest distance computes (X*X + weightedY*weightedY) + Z*Z, FSQRT and the strict
nearest comparison before spilling to binary64. Double/long double in the pinned
compiler cannot name those80-bit intermediates. The bounded hardware expressions
use named scalar operands and typed union widths; no instruction-byte payload,
standalone copied routine or unoriginal runtime helper is introduced.

Two C orientations of the final angle/turn predicate emit the opposite comparison
operand order. Data still agrees, but a representative modeled status is0100
original versus0000 source, reproduced for all420 cases. Explicitly compare
angle against turn in the hardware expression and inspect C0 as the original
TEST AH,1 does. The retained unit then agrees on modeled status/tags as well as
output. VC4.2 requires explicit qword widths for the union operands; delta locals
also avoid the assembler's DX register name. Failed compile/trial manifests remain
historical diagnostics, without a result claim.

## Focused/component/native evidence and limits

The complete retained source is5394 versus4113 original bytes and remains different.
Register allocation, loop lowering, spills and original source/layout details need
further reconstruction. Full comparison never trims, masks or substitutes bytes.
All79 old units,818 physical definitions and364 existing matches must survive the
header correction and new unit. Data/COMMON and every prior correspondence are
audited separately; new mutable objects must not overlap prior mapped COMMON.

Complete original/source execution covers70 fixtures across six x87 control words
(420 pairs). Cases include normal routes, both type3 branches, type7 transitions,
all face fallback stages,8/50/51/300 behavior, shared input meshes, high-bit wrap,
negative coordinates, pool changes and input-pointer mutation at allocation calls.
Independent integer preprocessing and graph-topology oracles check outputs, not
just original/source agreement. Full PLC/MSH buffers,18000/36000-byte outputs,
publication/counter cells, allocation arguments/order, ordered writes, preserved
callee-saved registers, stack/control and modeled FPU status/tags agree. Three
additional paired failures retain IDIV-zero and first/second null-allocation memory
faults, including preceding writes and deferred count publication. Source execution
cannot enter original executable code; the two allocations are explicit test models.

A96-case native test links the complete production unit with /NODEFAULTLIB and
actual kernel32. Its explicit test-only Mem_Calloc boundary validates arguments/
order and calls zeroed HeapAlloc; it is not the source pool allocator and does not
enter the production link. Fixture-only shared cells and an unreferenced9875 FP
linkage datum likewise supply no production substitute. Axis-aligned integer
geometry covers all six controls, branch/same-type transitions and fallback stages.
Complete outputs, x87 condition/TOP/tag/control and clear non-precision exception
flags agree with original state plus an independent Fraction-based axis-angle
oracle using100-digit pi and the actual binary64 turn initializer.

The first native attempt exposed an emulation oracle limit: Unicorn's directed-
rounding FPATAN results are not a hardware oracle. The independent extended/result-
store/PC/RC oracle corrects142 expected angle fields across the96 cases, without
relaxing byte comparison. Precision flags are captured without claiming a Unicorn
PE oracle. No arbitrary-angle hardware, unmasked trap or native full-game acceptance
is inferred. Invalid graphs' uninitialized stack-slot identity and out-of-range
visited writes also remain unproven; the routine is different, not certified.

Full completion, required tests/fidelity/DB provenance/exports and the normal actual-
index gate remain required. A fresh production link must resolve Race_BuildRoadSequence with
no new missing callee; other roots, both discontiguous-function blockers, original
non-code placement and whole-executable equality remain unfinished.

## Complete native code and frame

The complete source-built road-sequence entry at RVA `0x16250` now matches
all 4,113 bytes with verified relocations. The authenticated stage-two call at
VA `0x418BE5` targets this entry. Both pool allocations retain the original
call, pointer reload and publication order. The symbolic x86 schedule also
preserves the native unchecked placement reads, the visited array clear,
x87 angle normalization and final candidate and spline count stores.

The frame reserves 1,556 bytes. Its 1,500-byte visited array follows a
56-byte local prefix. The original 30-byte FPO prologue includes the
first placement-count comparison. The epilogue publishes each count
between register restores. The production gate checks those instruction
boundaries and verifies the full matching body before assigning the
original frame fields to the compiled linker input.

The previous C build emitted 1,281 extra instruction bytes before the
scene range. The source-built correction substantially reduces the start-address
error of the downstream 33-function LISA range. Its absolute placement
and whole-file verification remain open.

## Pure C behavioral port (0x16250)

`Race_BuildRoadSequence` in `decomp/src/race_road_sequence.c` has been ported from inline
x86 assembly to pure assembly-free C compiled under pinned VC4.2 `/TC /O2 /Gy
/Z7 /G5`, completing the migration of `race_road_sequence.c`.

Preserved behaviors:
- Type-300 (`0x12c`) mesh shift/unshift pass, `Mem_Calloc` allocation of
  `g_roadPlacementLookup` (`0x4650`) and `g_pTrackRoadSequence`
  (`0x8ca0`), and `type <= 50` centroid recentering across all three fallback
  tiers (`mat < 40 ? mat % 10 : mat` in `{0..4, 6}`, `mat < 40`, all faces).
- Visited clear (`1500` bytes), lookup initialization (`10000`), unchecked
  initial `type == 0` / `type == 1` scans, doubled-Y distance metric,
  `-atan2(dx, dz)` angle normalization against `g_roadAngleZero` /
  `g_roadAngleTurn` with NaN-safe raw C0 checks, split-rail `type 3 -> 4/5 -> 6`
  forward and negative-indexed reverse sequencing, `type 7` jump/bridge pairs,
  final loop-closure back to `type == 0`, and `g_roadCandidateCount` /
  `g_TrackSplineCount` stores.
- Zero compiler-generated temp relocations (`ROAD_DIST_INIT` and
  `ROAD_SET_DOUBLE_BITS` emit exact IEEE-754 bit patterns `0x4197d783fc000000`,
  `-1.0`, and `-2.0`).

Verified under contract `race-road-sequence-v1`
(`tests/race_road_sequence/{caller.c,run.py}`,
`tracking/contracts/race_road_sequence.json`,
`tracking/behavior/0x16250.json`): 6/6 differential cases passed against
`0x416250`, 6/6 detected the `g_TrackSplineCount = out_idx + 2` mutation, and
the native caller passed (candidate exit `0`, negative exit `86`).
Evidence:
`build/race-road-sequence/ca5d30311b104d28a9e6139c8c043e8d/result.json` linked
against
`build/production-link/2799eda8686345b8a36d12bd6a17082f/result.json`.

Exclusions: end-to-end gameplay, unmasked x87 exception traps, and invalid
graphs with missing start/merge nodes or out-of-range visited indices.
