# Small foundation routines and processor-profile recovery

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baselineefc4aef:211 relocation-aware matches,407 different,1 blocked among619
reconstructed functions;29 production TUs compile. All established matches and
layout assertions remain protected. Original filenames/TU boundaries are unknown.

## Declared ownership and evidence

Preflight covers memory19 routines, file9 and the previous combined math3d23.
Target RVAs:5b410,5b490,57590,461d0,46220,462d0,46330,46390,65960. Scalar
helpers now have their own complete production owner (five functions); vector/
lightmap math retains18 functions. The reconstruction queue remains619 and the
production build has30 TUs. Module ownership and database source paths agree.

Authenticated whole-module decoding is in build/small-memory-original.txt,
build/small-file-original.txt and build/small-math-original.txt. Their caller
scans cover131/58/77 direct call/jump sites. Font_Shutdown456230 calls handle
release; file writing is consumed by Menu_Tick, spatial-grid save, screenshot
and race helpers. Vector dot calls include46594d and the lightmap pipeline.
Read-only Ghidra program identity precedes instruction/xref inspection in
build/small-foundation-ghidra.json. The current inventoried call scan finds
no direct calls to integer sign or range wrapping; no stronger reachability
claim is made. Original instructions and data are not modified.

## Handle scans

Release45b410 and close45b490 now use signed byte offsets0..796 in steps4,
matching separate200-DWORD status, ID, parameter and callback views. The disabled
return is0; enabled returns1 after the full ascending scan. Every duplicate ID
is processed. Close clears status, reads the raw parameter and invokes the live
callback; later slots remain observable after callback mutation. Existing table
addresses and all pointer/word-width assertions remain. The complete62-byte
release and84-byte close functions now match with relocation resolution.

## Complete-unit processor evidence

The combined math unit under /GB,/G3,/G4 preserves11 vector matches but emits
34-byte integer sign code rather than original30. /G5 reproduces the original
SETL/SUB integer tail but regresses five vectors. /O1 produces an isolated dot
match while regressing five vectors; /O2 /Os regresses three. None is adopted
for the vector unit. Artifacts: build/small-math-cpu-probe.json and
build/small-math-size-probe.json. Further /Og- and /Ol- scalar probes do not
improve the accepted combined result and are not adopted
(build/scalar-optimization-probe.json).

Five scalar utility helpers near461d0..463ff are grouped in scalar_math.c,
using /G5, while vector/lightmap source and its blended-model flags remain.
This is a coherent production module and an experimental processor candidate,
not proof of the historical filename or TU boundary. The overall compiler
profile remains unqualified. All five routines compile together; no extracted
function harness, per-function switch or conditional matching body is used.

matching_build.processor_options accepts a candidate only for an existing,
manifest-owned direct TU with evidence. Only/G3,/G4,/G5,/GB are accepted; function
keys, arbitrary switches and extra function configuration are rejected. The
actual processor override and full compiler command are recorded in the object
manifest. Source, ownership, config, evidence and tooling hashes bind each build.
Seven new policy tests exercise those acceptance/rejection boundaries; full
staged validation recompiles every production unit with the same policy.

## Scalar code and original data

Integer sign explicitly retains >0,==0 and the final (val<0)-2 relation. Its-2
fallback is unreachable for ordinary int inputs but present in the original
SETL/SUB instruction form. /G5 emits all30 original bytes. Double sign retains
its original71-byte comparisons, bitwise signed-zero test and physical return
constants. No extra NaN, infinity, overflow or range guards are added.

Degree normalization retains original FLDZ entry classification, extended
intermediates inside the add/subtract loops, and the phase-boundary stores.
A named volatile readonly zero preserves its separate original boundary record;
360.0 remains the original compiler literal. All93 bytes agree. The radians
constant is exactly6.2831853071796 as stored in the target, not mathematical pi.
Its95-byte candidate remains different from the original93: the negative loop
uses FLD/FADD/FCOM/FSTP instead of FADD/FLD/FCOMP. No range is truncated.

The literal-pool symbols below are the actual final scalar COFF spellings,
verified against complete8-byte initializers and original memory operands.
Sign zero, degree zero, radian zero and wrapper zero have distinct records;
they are not collapsed onto an arbitrary shared address. The wrapper literal
is used only by its original zero comparison in the accepted scalar unit.
All nine records occupy authenticated readonly .rdata; no instructions are data
initializers. Complete readonly bytes, flags and nonoverlap are audited.

| Source/COFF record | Verified VA | Binary64 value |
|---|---|---:|
| `g_mathSignZero` | `0x0047ad68` | 0.0 |
| `g_mathSignPositive` | `0x0047ad70` | 1.0 |
| `g_mathSignNegative` | `0x0047ad78` | -1.0 |
| `g_mathSignFallback` | `0x0047ad80` | -2.0 |
| `g_mathDegreesBoundary` | `0x0047ad88` | 0.0 |
| `$T280` | `0x0047ad90` | 360.0 |
| `g_mathRadiansBoundary` | `0x0047ad98` | 0.0 |
| `$T286` | `0x0047ada0` | 6.2831853071796 |
| `$T270` | `0x0047ada8` | 0.0 |

## Remaining reconstruction

Math_WrapRange still differs. The original negative phase returns without
entering the positive phase; tiny negative inputs may round to and retain the
upper endpoint. The later refinement in windows_scalar_wrap_refinement_matching.md
corrects the inherited sequential-loop C to mutually exclusive phases. The complete
candidate is now113 bytes with17 differences; the initial positive unordered gate
and x87 operand/load/store order remain unfinished. A finite value with NaN range
still returns the finite value rather than native NaN. No behavioral or byte-match
claim covers that discrepancy. The current literal spellings above supersede the
historical ones from the original foundation report.

File_Write remains84 bytes with seven register-allocation differences; the
named-result probe is discarded. Its original short-write stream leak and
ignored fclose status remain. Vec3d_DotProduct retains29 bytes with eight
operand/load-order differences. Volatile-view and operand-form probes did not
improve its accepted baseline body and are discarded; no commutative-math
shortcut is claimed as instruction equality.

Five new accepted matches are handle release62, handle close84, double sign71,
integer sign30 and degree normalization93. Other differing results, the LISA
code-region blocker, production linking, readonly placement and whole-executable
byte equality remain unfinished. No established assertions or comparisons are
weakened, no original instruction bytes are copied, and no new assembly is used.
