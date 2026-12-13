# Low-IO startup and descriptor lookup

Authenticated Windows IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline5ef1f61:634 relocation-aware matches,429 differences,1 blocked mapping;
1064 reconstructed functions/1130 candidates. All101 complete units compile.
Baseline full actual-index objects: build/matching/5657794213854168a24b95f942cfb765.

## Ownership and evidence

Keep the existing complete crt_stdio owner decomp/src/crt_stdio.c. Recover
_get_osfhandle RVA70D40/67 and _ioinit6EF10/472. Preserve established helper
matches at Crt_FlushStreamTable6A610/137, _getstream6BB50/126, _lseek6F820/188,
get_short_arg6CDA0/16 and _isatty71F40/42 through their complete symbolic
instruction schedules. The unchanged C _chsize73800/359 is also inspected. No source movement,
new unit, global address correspondence, data storage or compiler flag change.

Preflight logs use crt-lowio-init-lookup, crt-lowio-context, crt-lowio-vararg and
crt-lowio-guard.
Fresh identity-first read-only Ghidra records with those prefixes inspect complete
original extents, pseudocode, all indexed xrefs and48-byte caller windows. Xref
counts: lookup7,init1,flush-table1,getstream1,seek16,isatty2,short-vararg1,resize1.
The flush-table index omits the known _flushall wrapper: its original11-byte
body at46A600 is separately read under crt-lowio-wrapper, proving its call to
46A610. Its failed Ghidra function-decompilation lookup is retained as such;
no missing Ghidra function is treated as absent executable behavior. The original
error cells4BB0B0/8 are read. No analysis changes are saved.

## Compiler evidence and exception

Pinned CL10.20.6166 /TC /O2 /Gy /Z7 builds complete59-function production units.
The existing C lookup differs only at the bounds CMP/Jcc; C init emits469 versus
472 bytes, with different descriptor-store scheduling, bounds operand directions
and register allocation. Earlier lookup trials remain in the existing descriptor
and file-handle evidence. No two-byte comparison exception is introduced.

Retain complete source, objects, compiler commands, hashes and protected-match
results under these build candidate families:

- crt-lowio-init-lookup:20 trials. Control, five unsigned bounds/cache forms,
  six real declaration rotations and three init expression forms stay different.
  Ordinary explicit RET adds a compiler RET (68 bytes). Ordinary implicit RET
  and naked lookup schedules match locally but regress other functions. Init alone also regresses four old matches. Both roots
  together leave flush-table,getstream,seek,isatty different.
- crt-lowio-context:24 generated trials, of which22 are valid evidence. They
  include control, six actual C loop/cache forms and15 native helper subsets.
  Two initially generated isatty trials only add an unused local; they are excluded
  from compiler-limitation/preservation evidence and never installed. Corrected
  real capacity reads are retained as two crt-lowio-context-valid trials.
  The native flush-table/getstream/seek group restores C isatty and leaves only
  the16-byte short-vararg helper different, in five register operand bytes.
- crt-lowio-vararg:9 trials. Control and five real short-return/cursor forms
  remain16 bytes/five differences, except a cached cursor form at15 bytes.
  Explicit ordinary RET adds a compiler RET (17 bytes) and is rejected. Ordinary
  assembly with its real compiler epilogue and naked complete assembly both match
  without old-match regressions before the new layout assertions. Retain this
  initial candidate and its limited focused six-function comparison as evidence.
- Adding the three startup layout assertions leaves isatty/resize different by
  their two bounds CMP/Jcc bytes. Full completion rejects that candidate before
  recording/exporting new matches (build/matching/950d8d24be124090bafb8e4aeee101d9).
  crt-lowio-guard retains32 real cache/unsigned-condition and short-helper
  ordinary/naked combinations; all regress old matches. crt-lowio-guard-native
  retains24 terminal-check assembly/resize-cache/short-helper combinations.
  Sixteen preserve all old matches. Accept native-isatty-naked-C-chsize-0: the
  resize source remains unchanged, short-vararg retains the ordinary epilogue,
  and all three startup assertions remain in place.

Use symbolic native schedules for the two roots and five preserved helpers;
get_short_arg uses an ordinary C function containing symbolic assembly and the
compiler's RET. Preserve every actual access/callee/import and full section;
no _emit, copied opcode arrays, artificial padding, dummy context locals or
comparison relaxation. The five support COMDATs retain their established raw
bytes and relocation tuples. The internal cause of the compiler's cross-function
context changes is unproved; no historical source layout is inferred.

The extended descriptor-block pointer uses symbolic g_crtIoBlocks+4, the actual
second four-byte slot, rather than a guessed global. The startup frame reserves
68 bytes. Added compile-time assertions bind STARTUPINFOA size68, cbReserved2
offset50 and lpReserved2 offset52 to the authenticated stack accesses. Existing
descriptor, vararg, FILE and all other layout assertions remain unchanged.

## Preserved behavior

Lookup compares the unsigned descriptor against live capacity, checks bit1 at
descriptor offset4 and returns the native handle verbatim, including-1 or zero.
Failure sets errno9 then doserrno0. No signed-index or extra NULL checks.

Init allocates32 eight-byte records, publishes the block/capacity and initializes
handle=-1,flags0,lookahead10 while retaining reserved bytes6..7. First allocation
failure invokes the real fatal message27 path. Additional blocks advance capacity
by32; allocation failure clamps inherited count to current capacity. Original
unsigned pointer-wrap guards and live block reloads remain.

STARTUPINFO inheritance requires only nonzero cbReserved2 and non-NULL pointer;
there is no payload-length validation. The signed count is capped at2048, but the
handle-vector pointer is calculated using the original count before that cap.
Each inherited record requires handle!=-1,active bit1 and either pipe bit8 or
nonzero GetFileType. Native handle and flag bytes are reloaded for publication.
Negative counts skip inheritance. No validation, bug fix or active reservation
is added.

The first three records are completed through GetStdHandle and GetFileType only
when handle==-1. They receive81h, then character40h or pipe8 as appropriate;
nonzero type is tested before masking to its low byte. A NULL handle is accepted
if GetFileType is nonzero. Existing inherited handles only gain text80h. Finish
with the real SetHandleCount call. Its result remains in EAX although the existing
public C interface is void and its startup caller ignores that value.

Flush-table preserves its live count/table loads, mode1 success count, mode0
write-only flushes and sticky failure status. Getstream preserves first free/null
slot selection, allocation32, table reloads and only its original six field writes;
fields20/24 remain untouched. Terminal-check returns only bit40h without requiring the active bit, and leaves
error cells unchanged for out-of-capacity descriptors. Seek retains real lookup and mapper calls, zero
LastError success, invalid-descriptor/error ordering and descriptor bit2 clear.
Short-vararg advances the cursor by4, then loads exactly one WORD into AX,
preserving the original high EAX bits and fault/publication order.

## Validation and limits

Focused current-source comparison build/matching/37e2008124c64217a50c7fb63bc4d6d3
matches all seven changed extents and unchanged C resize. Full completion and actual-index gates must
preserve634 previous matches and add2/539 bytes:636 matches,427 differences,
1 blocked mapping,86,860 matched bytes; game327/library308/shared1. Required
171 tests, fidelity, DB/provenance/history/data/ownership/export checks and
normal staged gate apply. Database, SQL, registry, inventory and both dashboards
are refreshed together.

/tmp/probe-crt-lowio.py executes actual complete production objects paired against
the authenticated originals, with manifest/object/script hashes and complete
instruction-state, memory/call/fault comparisons. Its retained crt-lowio-paired.json
records1328 paired cases:1310 returns,4 modeled fatal stops and14 processor/memory
faults, with all374 instruction starts covered and1297 independent oracles. No
modeled-service faults occur. Independent oracles check lookup, startup
blocks/flags/error/fatal boundaries, live stream count, first free stream, real
seek/mapper paths and partial-register varargs. Nine explicit service models cover
malloc,fatal_exit,fflush,GetStartupInfoA,GetStdHandle,GetFileType,SetHandleCount,
GetLastError and SetFilePointer; no original-code fallback or native OS acceptance.
All360 existing writable error-map bytes are independently authenticated.

All100 other runtime units and every initialized-data/COMMON owner remain unchanged.
The existing different _output C source is unchanged. Its compiler output moves
2446->2442 with the inverse ESI/EBP body binding swap and LEA ECX,[ECX] versus NOP
alignment; the three repeated initial private-word loads reorder ESI,EDI,EBP to
ESI,EBP,EDI. /tmp/check-crt-lowio-output.py checks all592 code instructions,
complete control/reference mapping and all266 inline table bytes/36 relocations.
The repeated loads use the same uninitialized private word; the static check does
not certify all fault/register states or an original formatter match (2466 bytes).
Two other payloads only rename own-section compiler labels at unchanged offsets.
This check does not modify the production matching comparator.

No blocked mapping is resolved. Formatter, LISA's537DC discontiguous mapping,
missing game/data definitions, complete production linking, native OS/game checks,
original executable layout and source-built whole-file equality remain unfinished.
