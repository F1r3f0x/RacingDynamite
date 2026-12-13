# Windows CRT allocated-string result lifetime and frame reconstruction

Owner `crt_string_duplicate`, existing `_strdup` RVA `0x773d0`, complete38-byte
original extent. Header and original module ownership stay unchanged. Its real
callees remain strlen `0x477400`, malloc `0x469400` and strcpy `0x477480`.

## Historical C candidate (superseded below)

Read-only Ghidra queries in `build/crt-strdup-refinement-ghidra.json` authenticate
the program first, establish `0x4773d0..0x4773f5`, and identify copy_environ's call
at `0x477168`. The authenticated body keeps the allocator result in EAX, skips
the copy when it is zero, and uses one common return. There is no added source-null
check, allocation-size overflow check, fallback allocator or cleanup on success.

The historical C expression assigned a successful strcpy return into the result variable
and returned that variable once. A failed malloc already supplies the zero return.
Focused full-unit build `6623424898744f7f9291f99b84ce4fde` emits40 bytes instead of
the prior44; this removes the separate XOR-zero failure return and duplicate exit.
That candidate remained different from the38-byte original.

Full-production-unit option diagnostics in `build/crt-strdup-refinement-flags`
test the revised C with frame pointers, favor-size, O1, O1+frame, 386/486 processor
candidates and disabled global optimization. None matches: default40, frame43,
size+frame42, O1=40, O1+frame42, O1+frame+386/486=42, no-global+frame76. A register
parameter annotation produces identical code and was removed. These experiments
are retained separately; production flags, headers and compiler are unchanged.
That earlier C-only batch introduced no assembly or instruction-byte directives.

This refinement is unfinished byte reconstruction, not executable equality.

## Historical focused preservation and native validation

Full four-unit build `818bb3e1eb064aa1a3720dbdf4ab5c3b` includes the complete
crt_string_duplicate, crt_byte_strings, crt_heap and crt_small_block units.
The focused comparison preserves all17 established matches in those owners;
there are8 remaining differences. That earlier function was40 versus38.

`build/crt-strdup-refinement-native/result.json` binds all four actual production
objects. The pinned compiler and kernel32 link use /NODEFAULTLIB, no substituted
helper/global definitions and no original instruction bytes. Independent byte
expectations cover3349 normal string cases: alignments, lengths0..256, high-bit
bytes, page-end NULs, source/destination guard boundaries, heap alignment, separate
allocation and byte-for-byte copies, and larger479/480/481/1023/8191-byte strings.
The shared copy-tail ABI is tested against the actual complete tail as well.

An additional real failure case uses a65536-byte fixed Windows heap created by
HeapCreate and a131072-byte allocation request through the actual production
malloc/_strdup. The test temporarily sets the real owned g_crtHeapHandle to that
real OS heap, then restores its original value; it does not supply alternate
storage, replace a global definition, intercept a callee or fabricate an allocator
return. _strdup returns NULL without copying and leaves every source byte intact.
The fixed heap is then destroyed and normal production heap shutdown runs.

All3350 cases pass14054788 assertions. Six separate executions observe actual
access violations: protected start and unterminated strlen, character search,
copy, unterminated duplication, and NULL duplication. This retains the original
absence of a NULL-source check. No failure is silently converted to a success.

These are native tests under Wine, not original-binary differential execution.
A fresh full-workflow complete-code/reference/material-data audit must bind all
four objects to those actual tested objects. Full comparison and the actual-index
gate must preserve all336 HEAD matches and regenerate the database and both
dashboards. This byte reduction is progress, not a relocation match or complete
link/layout/executable equality. The original register choice, stack cleanup,
frame and return encoding still differ and remain reconstruction work.


## Current complete38-byte reconstruction (supersedes C candidate)

Fresh identity-first read-only inspection is retained in
`build/crt-strdup-exact-ghidra.json` and
`build/crt-strdup-caller-current-ghidra.json`. Both authenticate Windows SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782. The entire
21-instruction extent is38 bytes; the sole caller is still copy_environ at477168.
Its cursor advances before this call and the returned pointer is stored afterward;
the wrapper must cache the original source across strlen/malloc/strcpy. The real
callee addresses and original complete extent are unchanged.

Fresh full-unit C experiments in `build/crt-strdup-exact-c-candidates/result.json`
reproduce default40, frame43, size/frame42, O1=40, O1/frame42, O1/frame/386 or486=42,
and no-global/frame76. The saved source is the complete prior production unit from
commit5ad5cf9. These are diagnostic options, never changes to the production profile.
They demonstrate the pinned C compiler limitation for the native frame/register
and cleanup sequence, rather than assuming a different historical compiler.

The documented assembly exception keeps the ordinary cdecl signature and real
external calls. It establishes EBP, saves EDI, retains the source in EDI, pops each
argument into EDX, and shares EAX between allocation failure and strcpy's return.
OR EAX,EAX selects the copy branch without introducing a separate zero return.
POP EDI/LEAVE/RET restore the caller. No emitted instruction bytes, code arrays,
padding, trimming, replacement helpers or changed address correspondences are used.
The focused comparison reports a relocation-aware match for the entire38-byte
COMDAT and all three verified call operands. This is not executable equality.

Fresh native validation now links five complete current production units:
crt_string_duplicate, crt_byte_strings, crt_heap, crt_small_block and crt_substring.
The fifth supplies the real shared character-search return; an initial four-unit
attempt stopped at that unresolved symbol, rather than supplying a substitute.
The fresh executable passes3350 cases/14054788 assertions, including the real fixed-
heap131072-byte allocation failure and six observed access-violation executions.
The earlier byte-string expectations and real shared-copy entry are rerun, not
accepted from their historical receipts. Each final native run gets a new directory
under `build/crt-strdup-exact-native/`, binding current manifest, all five objects,
probe source and executable hashes. No helper/global is modeled or substituted.
This remains component execution under Wine, not original-binary differential
execution, a full game smoke check or proof that differing callees match.

Preservation compares commit5ad5cf9's captured actual-index99 objects against fresh
full and actual-index builds. Only this wrapper body may change; all98 other runtime
units, headers, mutable/readonly data, COMMON definitions, matching configuration
and every established507 match must remain intact. Full workflow and staged gates
update the authoritative database and both dashboards. The target now contributes
38 newly matched code bytes; production linking/layout and exact executable
identity remain unfinished.
