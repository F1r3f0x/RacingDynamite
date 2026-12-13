# Primitive projection and descriptor copying

This records the initial reconstruction batch eeaab16. Subsequent kind3/4
matching and remaining string/chain experiments are documented in
[the copy matching follow-up](windows_primitive_copy_matching.md).

Owner: `graphics_resources`, existing complete production translation unit
`decomp/src/graphics_resources.c`. Authenticated IGN_WIN.EXE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
No public header, compiler flags or established function is changed.

| RVA | Function | Original bytes | Focused result |
| --- | --- | ---: | --- |
| 5FAF0 | Gfx_InitPrimitiveKind2 | 240 | relocation_match |
| 5FE30 | Gfx_CopyPrimitiveDescriptor | 464 | different, 36 bytes |
| 60300 | Gfx_CopyPrimitiveKind2Parameters | 221 | relocation_match |
| 603E0 | Gfx_CopyPrimitiveKind3Parameters | 74 | different, 4 bytes |
| 60430 | Gfx_CopyPrimitiveKind4Parameters | 75 | different, 4 bytes |
| 604D0 | Gfx_CopyPrimitiveKind1Parameters | 499 | different, rebuilt447 bytes |
| 606D0 | Gfx_CopyParameterChainSlots | 78 | different, rebuilt76 bytes |

These are seven whole original functions totaling1651 bytes, with two complete
relocation-aware matches totaling461 bytes. Five different results remain
unfinished. The dispatcher extent includes all432 instruction bytes and the
complete32-byte, eight-entry switch table. Its table pointer and eight entries
have original HIGHLOW relocations and corresponding scoped COFF LABEL references;
no table bytes are omitted, synthesized from the target or globally aliased.

Identity-first Ghidra inspections, decompilations, full disassembly and caller
references are retained in ignored build artifacts:
`primitive-projection-dispatch-ghidra.json` (9 requests),
`primitive-payload-copy-ghidra.json` (17),
`primitive-parameter-chain-ghidra.json` (5), and
`primitive-dispatch-raw-ghidra.json` (34: identity, seven complete extents,
one coefficient span and25 caller windows). Independent PE decoding checks the
caller instruction boundaries and complete extents. Callers include dispatcher
45FE82, descriptor consumers45E7C3/45E97C/45E994/461F1C/46218E/4624BA/
463D0F/463DDA/463E5A/46468A/46820B/46821A, and the copy/replacement group
45FF43/45FF94/45FFB0/45FFCD/46028F/4602A9/4602C3/4602DD/
4603BA/460410/460461/4606A0. Addresses in this paragraph are VAs.

## Projection arithmetic and numeric data

The asserted60-byte kind2 view has angles at0/4, opaque words8/12/16,
width20/height24, zeroed words28/32/36, Y/X scales40/44, signed integer
centers48/52 and link56. Construction leaves word16 untouched. Header kind52
is2, scalar4 has float-one bits and flags8/name0 are zero; allocation is
unchecked. Parameters initialize angles45, dimensions640/480 and opaque
float bits320 at12 and240 at8, then publish parameters before arithmetic.
Owned mirrors reload the live header name and parameters afterward.

For each angle, separate C statements multiply by single2, double3.141596,
then double1/360. Pinned VC4.2 `#pragma intrinsic(tan)` emits FPTAN and the
original x87 stack sequence. Scale is signed `(dimension << 8)` divided by
twice the tangent and stored as float. Centers are signed shifted integer
words divided by2, not floats suggested by a decompiler type guess. Combining
the multiplication expressions changed operand order in compiler experiments;
the retained statements match both complete projection functions.

Four semantic readonly numeric globals have authenticated operand addresses:

| C symbol | Original VA | Type and initializer |
| --- | --- | --- |
| g_primitiveProjectionTwoF32 | 47AF24 | float2.0f |
| g_primitiveProjectionPiF64 | 47AF28 | double3.141596 |
| g_primitiveProjectionInv360F64 | 47AF30 | double1.0/360.0 |
| g_primitiveProjectionTwoF64 | 47AF38 | double2.0 |

The28-byte original span agrees with compiled typed values. Definitions follow
functions to retain external operand loads. Approximate pi is intentional.
The existing32-byte readonly prefix remains identical; the compiled section
adds these28 bytes, four alignment bytes and a compiler-emitted45.0f literal,
growing to68 bytes. No original address is asserted for that padding/literal,
and no complete section-placement or linked-layout claim follows.

## Copy behavior retained

Descriptor IDs below0 become0. IDs above7 and at least the live capacity also
become0; builtins0..7 select kinds1..5 and kind1 capacities100/10000/100000.
Valid higher IDs copy60 bytes without a NULL-slot guard, clone the name, and
perform independent live kind tests. Kind1 mirrors seven owned allocations.
Kind2 and3 increment the live ownership index; kind4 uses its following slot.
Callbacks changing kind can therefore overwrite opaque44/48 and kind52.
Kind3 deliberately passes the SOURCE parameter-pointer slot to its copier,
leaving the destination parameter pointer unchanged. Kind5 remains shallow.
These original bugs are not corrected.

Kind2 allocates/copies60 bytes, recomputes projection scales and integer centers,
then clones the live source link56 into the live destination slot56. Kind3
copies36 bytes; kind4 copies45 including its last byte, then uses the unaligned
link at41. All publish allocation results before copying and leave allocation
failure unchecked. Copies read live source links after publication.

Chain copying allocates each node's raw DWORD length, copies bytes only for a
positive signed length, follows the live original link8 and advances output
pointer slots by8 bytes. The intervening four-byte holes remain untouched;
the final slot is NULL. Copied embedded links are not rewired. High-bit lengths
still pass their raw size to the allocator. Embedded slots32/56/41 may write
beyond the nominal parent allocation, as in the original. No cycle guard or
new bounds check is added.

Kind1 preserves the source-pointer-before-count read; count0 times12 vertex
allocation; conditional clearing of storage8/24; self-describing packed-record
walk; packed DWORD copy; pair allocation using packed count minus live count12;
and unconditional cached-count ID allocation with copy-or-zero behavior.
Output/source pointers and bounds reload at observed sites. If storage16 is
NULL, copied storage20 remains untouched. Chain output starts at32.

Four `__asm { }` sites are documented code-free VC4.2 ordering exceptions:
source storage4 before count0, packed source DWORD before destination storage16,
second pair word's output-root reload before source storage20, and ID source
DWORD before destination storage28. Without these barriers the compiler
reordered volatile accesses despite separate C statements. Fresh paired trace
experiments detected these disagreements at the corresponding accesses;
ignored `probe-disagreement.json` receipts preserve failed experiments. Empty
blocks emit no instruction bytes and do not manufacture a match: kind1 still
has a447-byte extent versus499 original bytes. All arithmetic and copies
remain C. The smaller chain extent and kind3/4 scheduling differences remain.

## Validation scope

A fresh source-object-bound supplemental Unicorn probe executes all seven new
functions and seven actual existing dependencies, with malloc as its sole
service model and no original-code fallback. It enforces complete instruction
extent guards, repairs nine authenticated internal switch HIGHLOW operands,
and uses the four compiled numeric globals. All322 cases agree for fixture
bytes, ordered data accesses, fault locations, allocator calls and callee
argument traces;132 cases fault and80 have independent value/structure oracles.
Normal cdecl preservation agrees. Tests include live kind1→2→3→4 transitions,
source writeback, chain holes, NULL inputs, raw lengths, allocation failure,
angles0/45/90, wrapped signed dimensions and six masked x87 control words.

All tested x87 control/status/tag/data register states agree. Full general
register/flags/IP states differ in134 cases across different routines and
fault paths; these remain explicit limitations. Fixture allocation and emulated
x87 checks do not certify native heap behavior, native x87 exceptions, SEH or
execution of the game. Probe artifacts supplement strict complete-function
comparisons; they do not establish byte matches. Database and dashboard counts
come only from the fresh full workflow and actual staged-index gate. Production
linking, the separate LISA region blocker, original layout and exact executable
equality remain unfinished.
