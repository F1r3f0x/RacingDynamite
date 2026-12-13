# Graphics descriptor release and resource-ID array growth

Owner is the existing complete `graphics_resources.c` translation unit. New
functions are `Gfx_FreeNamedPrimitiveDescriptor`, RVA `0x611B0`, 31 bytes, and
`Gfx_AppendResourceId`, RVA `0x636B0`, 112 bytes. Original image SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Both full COFF extents and all four callee references match the authenticated
original. These are relocation-aware function matches, not executable equality.
No compiler flags, shared headers, address mappings or original ranges change.

## Original ownership and callers

Identity-first metadata, complete decompilation/disassembly and unpaginated xrefs
are retained in `build/graphics-image-construction-ghidra-next.json` (17 requests).
`build/graphics-resource-dependencies-raw-next.json` authenticates both complete
ranges, the two descriptor constructors and 25 caller windows (30 requests).
Ghidra lists four release callers: VAs `0x45F35B`, `0x464B0C`,
`0x46350F` and `0x46334A`. An independent executable-section E8 scan finds
a fifth actual call at `0x4609F0`, within authenticated inventory extent
RVA60860/646. Ghidra has no defined function there: the four function-oriented
requests in `build/graphics-named-release-extra-caller-ghidra-next.json` fail
with FUNCTION_NOT_FOUND and are not successful inspection evidence. A separate
identity-first raw read of the entire 646-byte extent is retained in
`build/graphics-named-release-extra-caller-raw-next.json` (two requests).
Independent instruction decoding validates the call and its preceding descriptor
pointer push; no Ghidra analysis changes are saved. The append helper has 21 calls in geometry, image
and resource loaders. All 26 actual E8 displacements and executable-section call candidates are checked independently;
Ghidra names and historical behavioral annotations are not matching evidence.

The named-primitive constructors at `0x460CB0` and `0x460CF0` copy 19 DWORDs
and one byte, establishing a 77-byte record. They duplicate the name and
parameter pointers and publish the owned pointers at offsets 37 and 41.
The release helper reads the first owned pointer, calls Gfx_FreeBytes, then
reloads the second owned pointer and calls Gfx_FreeBytes. It does not clear either
field or suppress a second call when the two pointers agree. The new packed view
contains the unchanged existing 37-byte prefix, those two pointers and a 32-byte
opaque tail. New assertions prove all three extents/offsets. This creates no new
backing storage and does not extend or replace the existing default global view.
Reconstructing the constructors and the full backing consumed by their 77-byte
copy remains unfinished; this batch does not fabricate its trailing storage.

## Append behavior and compiler constraint

The append routine first reads the signed count and captures the old pointer.
A signed remainder of zero modulo 50 triggers allocation of `count*4+200`
with 32-bit wrapping arithmetic. It copies while the live count exceeds the
index, calls Gfx_FreeBytes on the captured old pointer, and then publishes the
new pointer. It reloads count and output pointer, loads the caller ID argument,
stores the ID and increments the live count. There are no failure, negative-count,
overflow or alias guards. The allocator may return NULL; free may mutate the
count or output pointer. The new pointer is still published after that call.

Ordinary VC4.2 C emits the original 112-byte extent but hoists the ID argument
load before the final output-pointer load (five differing bytes). Equivalent
indexing, operand, local-name and declaration trials retain differences;
qualifying the ID parameter volatile produces ten differing bytes and moves its
load earlier still. Results are retained in
`build/graphics-resource-append-final-trials-next.json`, with the original
ordinary and volatile builds at
`build/matching/bf47956154024be3a41eb6078c56d6a8` and
`build/matching/f44ee7d33dc0410e98898f757c4fab78`.

The documented compiler exception is an empty inline assembly scheduling barrier
between loading the output pointer and reading the ID argument. It emits no
instructions, bytes, padding, data, calls or relocation. The full original code
is generated from the C operations, including the original load order and fault
points. The successful trial is
`build/matching/8896f5f7bb74418788465ede0ce4863f`; fresh commented-source focused
objects are named by `build/graphics-resource-dependencies-focus.path`.
This is not a claim about the original source spelling. No original instruction
bytes are copied into production, and comparisons remain strict.

## Execution and campaign limits

Fresh paired component execution compares the actual full source functions with
original references for 131 release cases and 415 append cases, including ten
fault fixtures. It compares all general registers, flags, stack arguments,
fixture memory and ordered reads/writes, including the final caller ID read.
Independent service/output/count/copy checks cover every ordinary case. Fixtures
include all pointer alignments, NULL/duplicate owned pointers, mutation of the
second owned pointer during the first free, counts around 50-entry boundaries,
negative counts, signed extremes, allocator/free mutations, NULL allocation,
guarded reads, read-only output and partial faults. Allocation/free are two
explicit service models. No source execution falls back into original code.
Receipts reside beside the focused manifest; this is not native allocator,
filesystem, image-loader or full-game execution.

The full and actual-index audits preserve all previous 463 matches, all 31 prior
graphics function bodies/references and runtime material in the other 98 units.
Authoritative SQLite and both dashboards are regenerated by full workflow
completion. Required tests, provenance/export audits and a fresh production link
diagnostic remain part of the commit gate. Image loading, remaining race roots,
470 differing functions, the LISA region blocker, production linking, original
layout and byte-for-byte executable equality remain unfinished.

Discarded independent compiler investigations are retained under build/: backend
selector definition/C forms, File_ReadAt comparison forms, aligned allocation
expressions and pointer-table growth loops. They produce no accepted source,
new match or relaxed comparison. Their concrete remaining differences are the
selector register, the positioned-read CMP operand, aligned allocation extent,
and pointer-growth instruction scheduling/operand bytes respectively.
