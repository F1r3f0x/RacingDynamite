# Windows CRT copy-region reconstruction

Owner crt_byte_strings: copy entry RVA77480/7 and shared tail774f1/127;
length77400 and search6f6b0 remain in the same complete production unit. The
established two original code regions and106-byte gap are unchanged.
The concatenation entry77490/224 reaches the same tail; its source is not yet
reconstructed. Original source filenames are unknown.

## Private-ABI assembly exception

The original copy entry saves EDI, loads its destination from the C caller stack,
and jumps into shared code. At the tail, EDI is the current output position,
[ESP] is saved EDI, [ESP+4] is the caller return address, [ESP+8] is the original
destination and [ESP+12] is the source. The concatenation scan can instead supply
its destination terminator in EDI. Every terminal path restores EDI and returns
directly to the original caller, leaving the ordinary cdecl arguments for that
caller to remove. This is a shared code region, not an independently callable C
function. Normal C cannot declare that entry/register/stack-return contract.

The existing full C unit compiled and passed native checks, but emitted one copy
COMDAT for two original regions, leaving comparison blocked. Reconstruct the
private shared kernel as a naked assembly region and the public copy entry as a
naked adapter. The void spelling of Crt_CopyStringTail supplies a COFF label only;
there is no ordinary C call prototype in a public header. All copy behavior is
implemented in the kernel, without a replacement C helper, backing state or stub.
This exception is for the evidenced shared ABI and region ownership, not register
binding added to hide a C instruction difference.

The source expresses byte alignment, the original DWORD detector and second
payload read, whole-word iteration, terminal1/2/3/4-byte stores and cdecl return
with symbolic constants and named paths. No raw byte directives, instruction
arrays, copied code bytes, added padding, section slicing or comparison changes
are allowed. Full existing function extents must remain different if the compiler
cannot reproduce their encoding or linked placement.

## Complete-region mapping and compiler limitations

Fresh read-only inspection calls get_program_info before both477480 and4774f1;
metadata, decompilation, instructions and xrefs are retained in
build/crt-copy-regions-ghidra.json/log. The tail address belongs to the original
copy function, not a new independently inventoried routine. Independent original
instructions and five direct call/jump contexts are in
build/crt-copy-regions-original.txt and its callers JSON: the duplicate calls the
public entry, that entry jumps into the tail, and three concatenation scan paths
jump into the same tail. Its fourth path falls through. Original ranges and
shared-code coverage accounting are unchanged.

matching.json now maps original7-byte77480 and127-byte774f1 regions to the complete
_strcpy and _Crt_CopyStringTail COMDATs. Source code is compiled as the complete
production translation unit, without slicing either section. The source tail is
one physical implementation, not a duplicate copied into the entry. The private
source label is covered by the parent's explicit region map; it is not added to
the inventory or counted as a separate original function. No guessed global
address is required: each mapped region is placed at its authenticated start.

The pinned compiler emits a10-byte public adapter with a REL32 jump to the other
COMDAT, versus the original7-byte entry's short jump. Its optimizer also moves
the word-write block after the terminal-word return and adds a back jump, producing
a129-byte tail versus127. The actual aggregate is139 versus134. The new mapping
resolves the former blocked state, but both full regions remain different.
No byte-match claim is made for this parent or private source label.

Diagnostics4ee7ae43902d4623887c2cface8d3f5e record the default129-byte tail;
21dd94ff9e77405fb0e6cfde5496b749 records165 bytes with global optimization disabled;
8a4f382a5ce5484f85879a4b245cb705 records159 bytes with explicit local short jumps
under that setting; f0e6d472c5c94a8eaffb9261c262724c records129 bytes with compact-code
preference. These experiments do not reproduce the original layout and none of
their pragmas/branch qualifiers is adopted. Production compiler options remain
unchanged. No code bytes, padding or assembly opcode directives repair the gap.

## Native validation

build/crt-copy-regions-native/result.json binds the actual four complete production
units from build6049c91080654c9e8bb218cb94ffe162: byte strings, duplication, heap
and small-block heap. The pinned linker uses /NODEFAULTLIB and actual kernel32;
there are no replacement production helpers, synthetic globals, instruction blobs
or default CRT. It passes3349 cases and13923712 assertions, plus five actual access
violations for protected-pointer length and unterminated length/search/copy/duplicate.

The prior all-byte, alignment, canary, guarded-ending and real heap-boundary checks
are retained. Additional test-only assembly adapters enter the real production
tail with EDI advanced beyond the original destination argument, just as the
concatenation scan can. They verify the advanced write position, unchanged prefix,
return of the original destination, and exact guarded destination ending. This
adapter sets up the tested ABI; it does not replace any production helper or body.
Ordinary public copy calls and real _strdup calls exercise the same production
kernel. The private entry has no ordinary C call in either the source or probe.

The complete full-workflow objects must agree with these native-tested objects
for all26 code/reference tuples, including the private kernel, plus non-debug
material data and COMMON definitions. Existing330 HEAD matches must survive the
full and actual-index gates. Native testing is under Wine with independent byte
expectations; original-binary differential execution, full environment/startup
integration, original linked layout and exact EXE equality remain unproven.
The separate Lisa multi-range mapping and remaining production link dependencies
remain unfinished; this batch does not certify a complete image.

## Whole-section ownership follow-up after691bf9a

Locked intel/strcat.asm member716118 authenticates the complete240-byte section,
public copy/concat entries0/16 and shared tail113. The copy hole is nine alignment
bytes plus the97-byte concat scan. Combined-source and tail-order experiments
remain different and are uninstalled. See windows_crt_copy_concat_section.md for
complete source/object/original evidence; no production range, map or comparison
rule changes, and neither copy nor concat receives a new match claim.

## Kernel scheduling follow-up after3f4ed80

An existing word-write target is now a C label, preserving native block order.
The complete private kernel matches127 bytes instead of129. The public adapter
remains10 versus seven, so the parent still differs at137 versus original134.
No mapping, range, profile, header or comparison rule changes. Fresh paired and
native scope, failed alternatives and remaining shared-placement limitations are
in windows_crt_copy_tail_anchor_matching.md. No new function match is claimed.
