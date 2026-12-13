Current reader/mode follow-up: [windows_file_read_state.md](windows_file_read_state.md). Writer definition placement below is historical; the current complete-unit placement is documented there.

# File-write definition order and native register selection

Authenticated Windows IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baselineaaed43e:456 relocation-aware matches,466 differences,one blocker;
923 reconstructed functions and98 complete production units. Owner file:
File_Write RVA57590/84, positioned-read57420/123 and loader574A0/230 are
preflighted in the existing complete file.c. No header, named type, assertion,
address correspondence, original range, processor profile or comparator changes.

## Original instructions and reproduced compiler constraint

Fresh read-only identity-first Ghidra metadata, full disassembly, decompilation
and xrefs for File_ReadAt/File_Write are retained in
build/file-definition-register-ghidra-next.json. All9 requests succeed with no further xref pages. Independent PE decoding
checks every instruction and30 inventoried direct caller sites. The seven write
calls include Menu_SaveSpatialGrid at4129AE, absent from the saved Ghidra xrefs;
its actual E8 displacement resolves457590 and its preceding three pushes match
the ordinary caller-cleanup ABI. Ghidra's returned lists alone are not proof of
complete caller coverage. Earlier ABI/behavior evidence
in windows_file_read_write.md and windows_file_loader_lifetimes_matching.md
remains applicable. Original source filenames and translation-unit order are unknown.

The old write wrapper has the original84-byte extent and control flow but holds
stream in EDI and requested count in ESI. The original uses ESI and EDI
respectively, leaving seven differing operand bytes. Define the unchanged write
function immediately before File_ReadAt, after the already matched loader.
Pinned VC4.2 now selects the original registers and reproduces every instruction
and all four actual references. The retained whole-unit trial is
build/matching/584c17fc96654fe5835908b218034ce6. Six earlier placement trials
add no write match or regress the loader and are discarded; all results remain
in build/file-definition-register-trials-next.json. There is no dummy local,
assembly exception, instruction padding, source-unit split or original byte copy.

Both moved function bodies are textually unchanged, and all eight other file
functions retain identical complete code and relocations. All old data/common
backing and other production units must remain identical in the full/index audit.
This is a demonstrated source/compiler-order constraint, not a claim about the
original definition order or final linker function placement. File_ReadAt remains
different with its one CMP operand byte; no equivalence normalization is allowed.

File_Write still forwards binary mode wb, returns2000 for null fopen, returns2020
on any unequal fwrite result without closing, and otherwise closes while ignoring
its result and returns1. Zero/high-bit counts and null/opaque forwarded pointers
receive no added validation. Stream/count stay cached across fwrite as originally;
caller buffer/count arguments are loaded after fopen. Known short-write leakage
and ignored close failure are retained.

## Fresh component execution and required gates

The actual complete production object is executed alongside the full original
body in Unicorn for2624 cases:965 open failures,1083 unequal write counts and576
close paths.1712 cases mutate caller arguments at explicit callee boundaries.
An independent call/status oracle checks arguments, call order, returns, cdecl
stack balance, all general registers, EFLAGS, input-read traces and unchanged
nonstack fixture memory. Every case agrees. The complete compiled wb initializer
and resolved code operands must additionally authenticate the mode correspondence.
The receipt is retained beside the focused manifest as file-write-paired.json.

Fopen/fwrite/fclose are explicit component fixtures, not production stubs or
replacement CRT definitions. No source execution falls back into original code.
There is no actual native filesystem, complete game or arbitrary concurrent
mutation claim. Return-address differences between code placements are not used
as instruction-match evidence; the strict comparator still checks all84 bytes.

Full completion,163 tests, fidelity/provenance/export checks, a fresh complete
production-link diagnostic and the actual-index staged gate remain required.
Authoritative SQLite and both dashboard exports separate complete function
matches from production link completion, native acceptance, original layout and
byte-for-byte executable equality.
