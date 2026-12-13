# Memory allocator and handle cleanup register stability

Authenticated Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baselinec59cdcc:455 relocation-aware matches,466 differences,one blocker;
922 reconstructed functions in98 complete production units. Owner memory:
Mem_Alloc RVA5AE10/406 and Mem_CloseHandleId5B490/84 in complete mem.c.
No header, layout assertion, address correspondence, processor flag, original
range, assembly exception, instruction blob or comparator change.

## Original instructions and the recovered C form

The original allocator walks the existing page-slot, block-slot and size-word
cursors, retains the chosen destinations across malloc and preserves exhaustion
lookahead reads. See windows_memory_allocation_cursor_matching.md for the full
algorithm and known bugs. The prior source agrees outside offsets28h..31h but
moves EAX into EDX before the first block-slot read. The original delays that
MOV until after its nonzero branch. An unmapped first block-slot therefore
previously faulted with the wrong incoming EDX and a different EIP offset.

Use the original first-block nonzero guard and a do/while cursor scan, with the
64-slot test before processing each selected slot. The terminating lookahead
read still precedes that limit test. Declare page cursor, size cursor, block
cursor in that order. The initial page read remains the existing named member;
all subsequent walking addresses retain unsigned32 modular increments. Record
selection, all six malloc sites, attach-before-initialize order, failure leaks,
untouched pointer words and repeated zero-size record reuse are unchanged.

This body reproduces all406 bytes, but initially perturbs the already matched
handle-ID cleanup's ESI/EDI assignment. Define that unchanged cleanup before
the allocator in the same source unit. This retains its complete84-byte match
and every other memory function byte/relocation. The cleanup body is unchanged;
there is no split translation unit, duplicate function, dummy local or helper.
Definition/declaration order is a demonstrated VC4.2 constraint, not a claim
about original source order or final executable function placement. Trials are
retained in build/memory-allocator-stability-trials-next.json. The exact-current-
order candidate is rejected for its cleanup regression; cleanup-before-allocator
adds the allocator match while preserving all16 old memory matches.

Fresh read-only identity-first Ghidra requests are retained in
build/memory-allocator-stability-ghidra-next.json. The allocator's function,
complete instructions and xrefs succeed; four handle function-level requests
fail because that function is absent in the saved project. They establish no
body evidence. The follow-up identity, complete84-byte raw read and address
xrefs succeed in build/memory-allocator-stability-handle-raw-next.json. Independent
PE decoding authenticates both full extents and all inventoried direct callers.

## Validation and limits

The complete focused unit a6632117856f40408b98376bdc493d47 produces17 matches and
two differences. Full406-byte allocator comparison resolves the actual pool
root and six malloc references; no byte is normalized or skipped. The other18
complete memory definitions retain their original pre-batch code and relocations.
All original data/common material, headers and other production units must remain
unchanged in the full and actual-index audits.

Fresh paired component execution covers554 fixtures against an independent
hierarchy oracle: every pool ID, page/block/record selection, all six failure
sites, dense exhaustion and lookahead, seeded sizes, allocator mutation and
repeated zero-size allocation. The receipt records2807713 hierarchy reads,
32635 stores and1388 modeled malloc calls. Full fixture memory, ordered volatile
accesses, all registers, EFLAGS and cdecl stack balance agree on returns. The
modeled malloc is an explicit component fixture, never a production stub or
native heap claim. The previous unmapped-first-block witness is checked again
against original, pre-batch source and final source; only final source must agree
with original fault state.

The unrelated bounded-counter trials earlier in this batch did not recover a
match. Declaration/assignment, unsigned-interface and definition-order variants
are discarded; both bounded-copy source and header are restored to HEAD. Those
results remain unfinished in the ignored build trial artifacts.

Workflow completion,163 tests, fidelity/provenance/export audits and the normal
actual-index commit gate remain required. SQLite and both dashboards distinguish
this complete function match from complete production linking, native heap/game
acceptance, original executable layout and byte-for-byte executable equality.
