# Native graphics resource address correspondences

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owners: complete production graphics_resources and graphics_sine translation
units, with existing shared geputget.h layout assertions. Original source
filenames/TU boundaries unknown. All31 existing routines in these two modules
are affected by correspondence validation; their source/range ownership remains.
The baseline is171 relocation_match/397 different/51 blocked among619 sourced.
Historical behavior/emulator receipts in earlier documents are not match proof.
Fresh original instruction/caller inspection and strict COFF results follow.

## Authenticated instructions, callers and storage

Read-only Ghidra get_program_info SHA256 agrees before instructions/xrefs for
14 initializer/consumer routines (build/gfx-resource-bindings-ghidra.json).
Complete authenticated decoding of all31 routines and174 inventoried direct
call/jump sites is retained in build/gfx-resource-original.txt and
build/gfx-resource-callers.json. Existing complete FPO extents are unchanged.
Sprite installer456e60 calls both workspace initializers and handle setup.
Primitive startup45e610, called from45b184, invokes pair/sine/default/packing/
primitive/secondary/line/named initializers in original order, tail-forwarding
to named initialization. Generic pair initializer463ab0 has two original callers.

Workspace initializers45d840/45c9f0 clear separate reset DWORDs, compare each
file-backed flag exactly with zero, publish three ordered malloc(20d8) results,
then set flag1. No failure guard/retry/free is inserted. All pointer/reset cells
are independent loader-zero storage; no aggregate is inferred from spacing.
Handle setup45c7f0 initializes2000 four-byte freelist entries with pool pointers
stepped by12, clearing only each image-ID word. It sets cursor to freelist+8000
(514b98, also separate scratch address), then copies default into scratch using
4612e0. Pool extent is24000 bytes at514bd8. Default/image-table accesses in
4612e0 corroborate the64-byte descriptor and16-byte control at520380; ID alias
is offset0, capacity8 and records12, not independent overlapping globals.

Primitive startup clears source control51fd00 and copies four DWORDs to each
of51fe98/5203b8/520360/51fe30/51fc88/5203a0/520380. Direct initializer
writes establish pair51fc20, line51fe30=8, primitive51fe98=1 and eleven
secondary DWORDs51fbc8..51fbf0. Named initializer460b50 passes520370 to pair
setup, writes the packed record51aae0 with flag+32 and unaligned pointer+33,
leaves+8 untouched, and sets5203b8=1. Header type/offset assertions preserve
these observed views, without asserting unknown object tails or general semantics.

Default initializer4611d0 writes name4bacf8 and zero words1..6 at51fb88,
then image-control ID520380=1; words7..15 survive. Packing reset4614d0 clears
all six template DWORDs51fc00 in observed nonsequential order,257 pointer buckets
at51ff58 via REP STOSD and page head51fe40; pool/bucket counts are original
instruction immediates, not inferred from neighboring allocations.

Sine initializer460740 loads index to x87, multiplies binary64 constants at
47af48/50, executes FSIN, multiplies47af58 and calls original conversion46950c.
The store operand is51bb5c with an ALREADY incremented index, establishing first
element51bb60 and4096 entries, preserving preceding word51bb5c. Correspondence
uses base51bb60 and actual COFF addends; it does not shift the object to fake
agreement. Constants exactly equal IEEE binary64 encodings of0.000244140625,
6.283192 and2147418112.0. The default eight bytes are `default` plus NUL and
the two workspace flag DWORDs are file-backed zero. All other listed state is
loader-zero within the original .data virtual tail; final link placement remains
unfinished. No original instruction bytes are copied into source.

## Symbol correspondence table

| C symbol | Original VA |
| --- | --- |
| g_spriteWorkspaceAAllocated | 0x4bace8 |
| g_spriteWorkspaceACount | 0x51aa50 |
| g_spriteWorkspaceABuffer0 | 0x51aa5c |
| g_spriteWorkspaceABuffer1 | 0x51aa60 |
| g_spriteWorkspaceABuffer2 | 0x51aa64 |
| g_spriteWorkspaceBAllocated | 0x4bace4 |
| g_spriteWorkspaceBCount | 0x51a9cc |
| g_spriteWorkspaceBBuffer0 | 0x51a9d8 |
| g_spriteWorkspaceBBuffer1 | 0x51a9dc |
| g_spriteWorkspaceBBuffer2 | 0x51a9e0 |
| g_nativeSpriteFreeList | 0x512c58 |
| g_nativeSpriteHandles | 0x514bd8 |
| g_nativeSpriteFreeCursor | 0x51a998 |
| g_nativeSpriteScratch | 0x514b98 |
| g_nativeSpriteDefault | 0x51fb88 |
| g_nativeSpriteDefaultName | 0x4bacf8 |
| g_nativeImageControl | 0x520380 |
| g_nativeEmptyControl | 0x51fd00 |
| g_nativePrimitiveControl | 0x51fe98 |
| g_nativeNamedControl | 0x5203b8 |
| g_nativeSecondaryControl | 0x520360 |
| g_nativeLineControl | 0x51fe30 |
| g_nativePrimitiveRecordControl | 0x51fc88 |
| g_nativeAuxiliaryControl | 0x5203a0 |
| g_nativeGraphicsPairStorage | 0x51fc20 |
| g_nativeNamedPairStorage | 0x520370 |
| g_nativeNamedPrimitiveDefault | 0x51aae0 |
| g_nativeSecondaryDefaultWords | 0x51fbc8 |
| g_nativeSineStep | 0x47af48 |
| g_nativeSineFullCircle | 0x47af50 |
| g_nativeSineAmplitude | 0x47af58 |
| g_nativeSineTable | 0x51bb60 |
| g_spritePackingTemplate | 0x51fc00 |
| g_spritePackingBuckets | 0x51ff58 |
| g_spritePackingPages | 0x51fe40 |

## Source recovery and strict comparison results

Eight initializers match after binding their actual operands: sprite handles
5c7f0 (62 bytes), workspaceB5c9f0 (84), workspaceA5d840 (84), graphics-pair
wrapper5f490 (14), secondary defaults5f640 (68), line5fa50 (11), primitive
control607c0 (11) and default descriptor611d0 (53). These are complete COMDATs,
not historical emulator/behavior results. All eleven former reference blockers
in these modules now resolve; the remaining named and packing initializers
are explicitly different rather than silently skipped.

Sine60740 now matches60 bytes. The single compound C expression let VC4.2 read
full-circle before step, reversing the two FMUL operands and potentially changing
x87 rounding. Separate C expressions sequence the volatile constant reads while
keeping the intermediate in x87 extended precision; no extra spill, helper,
compiler flag or assembly exception is introduced. Exact original FSIN, private
ftol conversion and table-base-minus-four addend agree. No modern compiler or
constant replacement supplies a match.

Primitive startup5e610 now matches326 bytes using seven assignments of the
verified16-byte control view rather than manually flattened field code. The
compiler reproduces the exact ordered DWORD loads/stores and original final
tail call. Generic pair initialization63ab0 now matches72 bytes: its signed
byte offset runs0..120 in steps of8, with two independent live storage-pointer
loads per iteration and original limit/prefix writes. The previous unsigned
index selected JB rather than original JL. Neither a narrowed loop nor a
cached pointer changes the original alias/failure behavior.

Descriptor copying612e0 now matches114 bytes using complete64-byte memcpy
intrinsics on the independently observed zero/null/live/invalid branches. The
zero-ID path exits first; subsequent nonnegative validation therefore emits the
original negative-only JL rather than redundant zero-inclusive JLE. Live copies
clear ownership words6/7; default copies preserve them and original EAX behavior.
No arbitrary bitmap/structure tail is inferred. Fresh Ghidra identity, code and
callers for table/string/pixel/descriptor helpers are retained in
build/gfx-copy-helpers-ghidra.json in addition to full authenticated raw decoding.

Table growth5f560 remains133 bytes with seven differing register/scheduling
bytes in the first copy loop. It retains live capacity/base reads, wrapped byte
count, unchecked allocation and post-copy free. String copy60480 emits70 versus72
bytes; source-null handling and both byte loops remain unfinished instruction
recovery. Pixel copy612a0 emits the correct61 bytes with register/scheduling
differences. Its live signed dimensions, separate row strides, ordered byte
loads/stores and incidental source return remain. The new33 named compile-time
assertions cover the actual handle/control/descriptor/packed/pixel/packing views
and pool/table extents; unknown surrounding fields stay opaque.

Named initialization60b50 remains130 bytes with29 differing scheduling/register
bytes; packing reset614d0 remains61 bytes with28 such differences. Bulk bucket
zeroing is semantic memset compiled to the original REP STOSD footprint. Other
resource create/packing/alignment/release routines remain different and are not
certified by these new matches. Their complete original extents remain compared.

Expected full result:183 relocation_match (+12),396 different,40 blocked (-11)
among619 reconstructed; completion verifies counts and preserves every HEAD
match plus every established focused match in the affected owners. Total new
matched code is959 bytes. Final linked addresses/section ordering, other globals,
complete production linking and exact executable equality remain unfinished.

## Non-code/storage checks

The six file-backed objects exactly match40 bytes: both zero flag DWORDs, the
eight-byte default string and three binary64 constants. All29 other mapped
objects have the expected COFF common sizes and original loader-zero storage,
total49,845 bytes, with no overlapping view ranges. The37-byte named view includes
the observed unaligned pointer; it does not assert an unknown larger object size.
Data results are retained in build/gfx-resource-data-check.json. These checks
establish initializer values/storage classes and verified C view extents, not
final section flags, addresses or full non-code reconstruction.

Final source-context check: adding the five pixel-view assertions before the
function bodies changed the descriptor helper's CMP/Jcc operand encoding in
VC4.2. All33 checks are retained; the five pixel-prefix checks are grouped after
the production bodies. Fresh complete-TU comparison again preserves all17
established focused matches, including the114-byte copy. No assertion is removed,
no branch byte is masked and no object is patched. The rejected full rebuild
remains a genuine historical report, not current passing proof. Final full and
staged rebuilds verify this source organization independently.

Compiler-log review restored the explicit32-bit conversion when capturing the
old pointer-table base; the native pointer-size assertion remains4. This avoids
an unintended implicit pointer/integer conversion while retaining the original
flat32-bit cursor arithmetic. The final complete-TU and staged gates revalidate
all matches after this correction.
