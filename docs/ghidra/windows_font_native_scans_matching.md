# Font loader and remaining native scans

The font owner is `decomp/src/font.c`; the historical translation unit is unknown.
This batch changes only Font_Load, RVA56420, complete71-byte extent. Font_InitSystem
56180/134, Font_Shutdown56210/83 and Font_Unload56470/88 are established matches
and must remain so. Parser56270/429, width564D0/397 and drawing56660/978 remain
unfinished. No header, data definition, address correspondence, region mapping,
compiler option, layout assertion or comparator is changed.

## Authenticated instructions and callers

Read-only Ghidra inspection begins with get_program_info and verifies SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782. The complete
four differing font bodies, coefficient span and callers were inspected through
the project-local launcher. Retained evidence is in
build/font-native-scans-ghidra.json and build/font-native-scans-original.txt.
The Ghidra session discards analysis changes. Independent PE decoding authenticates
the same complete regions; no original instruction bytes enter production source.

Font_Load reads filename before saving ESI/EDI and calls File_LoadToMemory4574A0.
A null buffer returns -1, popping EDI before storing1000 to g_fileErrorLine4BAB34
and then popping ESI. Success reads the second caller argument only after the
file call, forwards it with the buffer to Font_Parse456270, caches the parser
result in ESI, calls Mem_Free45B000(0,buffer), and returns the cached result.
It frees the buffer even when parsing returns -1. It performs no filename check,
parser-result check or additional error write on the success path.

Ghidra reports17 incoming calls. Load_SystemGraphicsAndFonts418130 supplies zero
and each filename at4181CE..418268, then publishes the results to the existing
font slots. Font_LoadHUDFonts41AC40 also supplies zero, for example push0,
pushEAX, call456420 at41ACF8..41ACFB; it checks -1 after returning. The existing
two-argument cdecl signature and real file/parser/memory callees are retained.

## Complete-unit C experiment

Six complete production-unit variants test a direct expression, ordinary pointer,
const pointer, function-pointer cast, integer/function-pointer cast and ordinary
pointer with an empty ordering barrier. Retained commands, source/object hashes,
compiler logs, full objects and strict comparisons are under
build/font-native-scans-trials. The pinned flags remain /TC /O2 /Gy /Z7.

The old volatile parser pointer emits87 bytes, including an indirect call and
local storage. All six alternatives emit the same71-byte loader. The direct
expression and the two casts also change sibling floating literal names in the
complete object. The ordinary local pointer leaves every sibling tuple intact
and emits the original direct call and both arguments: all71 bytes and four
references agree under the unchanged
relocation-aware comparator. It requires no assembly, ordering barrier, helper,
padding, original-byte patch, code-address alias or new storage. All six sibling
font function/reference tuples and the complete runtime data remain unchanged.

## Validation and limits

Focused comparison, full workflow completion and the normal actual-index gate
rebuild complete translation units. Preservation checks cover all707 prior
matches, all1087 physical compiled functions, existing headers/assertions/ranges,
compiler flags, runtime storage and append-only tracking history. SQLite, SQL,
registry/inventory and both dashboards are exported from the recorded snapshot.
The standard unit suite, fidelity, provenance and export checks remain required.

Paired root execution compares complete instructions, all general registers,
flags, x87 environment, fixture/stack bytes, ordered memory accesses, call order
and faults. File_LoadToMemory, Font_Parse and Mem_Free are explicit boundary
models; they exercise return/error values, argument/frame aliasing and late
argument mutation. This does not certify native parsing, CRT file/heap behavior,
sprite rendering or a complete game run. Production linking separately proves
retention of all1087 source-built bodies and the114 original import lookups.

## Remaining scan evidence

The compiler trials also separate the original's four fixed/proportional
measurement/drawing scans and inspect numeric constants. That candidate emits953
versus978 original drawing bytes; the width candidate emits390 versus397. The
current production bodies remain520 and384 bytes. These are different results,
not matches. Parser427 versus429 also has different register/load scheduling.

Original proportional spaces multiply signed height times256 by the double0.35
at47AEC8, then by the separate double1/256 at47AED0 before _ftol. The current C
expression lets VC4.2 fold the factors to0.35/256. Public const coefficients retain
both original multiplications in the trial and occupy the same32-byte readonly
extent, but have not been adopted: complete scans and precision-sensitive native
behavior still require reconstruction. No speculative coefficients/bindings or
partial scan replacement are included in this loader commit.

Relocation-aware function agreement and a linked_unverified production diagnostic
remain distinct from original absolute layout and exact executable equality.
