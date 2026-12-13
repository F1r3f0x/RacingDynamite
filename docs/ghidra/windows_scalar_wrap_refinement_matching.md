# Scalar wrapping branch reconstruction

Authenticated IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline6ad00f9:267 relocation-aware matches,418 different,1 blocked among686
reconstructed functions and1084 candidates. Existing scalar_math owner; complete
production decomp/src/scalar_math.c, existing /G5 candidate processor profile.
Affected RVAs46330/93 bytes (radian normalization) and46390/113 (range wrapping).
Protect the established sign-double461d0, sign-int46220 and degree462d0 matches.
All original extents, fingerprints and assertions remain intact.

Fresh read-only get_program_info, disassembly and xrefs succeed in all five
requests in build/scalar-wrap-refinement-ghidra.json. Independent full instruction
decoding and ten inventoried direct caller contexts are in -original.txt and
-callers.json; the unmodified comparison is in -baseline.txt. No project mutations.

The native negative range branch retests val<0, performs its addition loop and
returns without entering the positive phase. A tiny negative input can round
to the upper endpoint at the final binary64 store and retain that endpoint.
The inherited sequential-loop C incorrectly wrapped that endpoint to zero.
For val=-1 and range=+infinity, native returns +infinity, while the sequential
version subtracts infinity from infinity and returns NaN. The retained C now
makes the negative and positive phases mutually exclusive, preserving these
observed behaviors. No fmod replacement, input guards or sanitization.

The native positive gate compares range>val and skips only when true; unordered
enters the subtraction body once, whose continuation compares val>=range. This
remains unfinished: VC4.2 canonicalizes the candidate's initial gate into an
ordered value comparison. In particular, val=1/range=NaN returns1 rather than
the native NaN. Explicit !(range>val), a volatile argument view, early returns,
gotos, captured values and reversed predicates do not recover both the gate and
native layout/operand order. These probes are discarded; the retained source is
an ordinary if/else with its actual positive while-loop limitation documented.
No assembly, opcode bytes or comparison exceptions are introduced to hide it.

Report62750179c19c4d64816ef2db1768c1b3 compares all five complete scalar functions:
all three HEAD matches preserved, radians still95 versus93 bytes, range now113
versus113 with17 differing bytes starting at offset23h. The previous range body
was95 bytes. The corrected control flow is progress, not a new relocation match.
Negative addition and positive subtraction stack operands, initial positive
unordered gating and some load/store order still differ. Final disassembly is
in build/scalar-wrap-refinement-retained.txt. Additional complete-TU experiments
are in -orders.json and -gotos.json. One probe changed evidence during compilation
and was rejected by the input-change guard; it supplies no result. Later builds
freeze all inputs. No function is truncated or padded.

Radian normalization retains the exact original binary64 literal6.2831853071796
at47ada0. A named const volatile record produces97 rather than93 bytes and is
discarded; reverse addition, local turn, unary plus and cast forms remain95 and
are discarded. No source change to the radian normalizer is retained.

The body edit renames compiler-private literals. Current $T280 is the degree turn
at47ad90, $T286 the radian turn47ada0, and $T270 the separate range-zero47ada8.
All nine scalar readonly records are checked in full (72 initialized bytes),
including section flags and nonoverlap, against authenticated original data in
build/scalar-wrap-refinement-data.json. Names are bound by function memory operands
and semantic ownership, never by choosing an arbitrary same-valued zero. Original
source/global spellings and linked whole-section layout remain unknown.

Runtime diagnostics distinguish passing output cases from the concrete NaN-gate
limitation; they cannot establish a function match. The normal completion and
staged gates must retain all267 HEAD matches, record actual differing results and
refresh authoritative database/SQL/inventory and both dashboards. Production
linking/layout, LISA mapping and exact executable equality remain unfinished.

Fresh pinned-compiler Wine diagnostics link the complete retained scalar object
from62750179c19c4d64816ef2db1768c1b3 to a kernel32-only driver, without original
instruction bytes or default CRT. Its _fltused cell is only the compiler's data
link marker, not a behavioral routine stub. The independently derived oracle
uses exact rational finite cases and the authenticated endpoint/infinity/NaN
control flow. build/scalar-wrap-refinement-native/result.json records1159 vectors
at both53-bit and64-bit x87 precision (2318 calls):2316 outputs agree; the finite1/
NaN-range discrepancy remains once per precision setting,2 known mismatches.
The initial diagnostic correctly failed on that case; the final diagnostic
records that exact known mismatch separately and rejects unexpected discrepancies.
NaN payloads, exception status and nonterminating inputs are not certified.
All109 repository tests pass; the byte comparator still reports this function
different and its results are never replaced by the diagnostic output checks.
