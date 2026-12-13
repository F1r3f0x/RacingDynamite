# Whole pinned extended-decimal parser and packed80 wrapper

Target IGN_WIN.EXE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
This batch uses the explicitly authorized compiler libraries to replace the
unfinished hand-reconstructed decimal parser and its same-member packed80 wrapper.
It does not certify an identical executable or native gameplay.

| Owner | Original RVA | Logical API | Whole COFF key | Bytes |
| --- | --- | --- | --- | ---: |
| crt_float_parser | 0x74030 | Crt_StringToExtended | ___strgtold12 | 1867 |
| crt_float_parser | 0x74780 | Crt_StringToLongDouble | ___STRINGTOLD | 73 |

The complete strgtold.c member supplies both functions. The redundant parser
source unit is removed, as is the last wrapper definition in crt_long_double_input.c.
That source keeps the complete 129-byte converter at 0x71ae0 and 53-byte text
adapter at 0x71bb0. Shared declarations/types remain in use, including both legacy
API names. No existing code extent, type, layout assertion or caller is removed.
The prior source parser is 1,859 bytes against original 1,867; the wrapper and
both retained packed80 functions already match and remain protected.

## Fresh authenticated evidence

Identity-first Ghidra inspection read both full member bodies, both retained
packed80 bodies, the 232-byte digit converter, 123-byte decimal scaler, 145-byte
ctype callee and complete 529-byte locale initializer. Two 64-byte caller windows
were also inspected. All memory reads agreed with the authenticated PE. The
15-response, 3,279-byte local receipt SHA-256 is
`562ad8a26814041913194e535782ecd1d79b8c67ccbeeaaa925d076a92101fc5`.
No analysis was saved. Full PE instruction decoding is retained locally.

Ghidra reports parser calls at VA 0x471b8a and 0x471c0a. Independent decoding
of the fully read adapter bodies also confirms parser calls at 0x471bca and
0x47479e, and packed80 converter calls at 0x471bdc and 0x4747b2. Missing Ghidra
function/xref analysis is not treated as proof of absent callers.

The native parser's 84-byte local frame, seven arguments and all embedded
state/character switch tables are retained. Its whitespace set, signed-byte
classification, 25-digit buffer, exponent rollback, signed zero, overflow and
underflow flags, guard/scaling options and historical rounding behavior remain
those of the complete original instructions. The wrapper keeps the 12-byte
intermediate, four arguments, actual converter call and status bit propagation.
No replacement arithmetic, bounds checks or behavioral cleanup is introduced.

LIBC.LIB SHA-256 is
`2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370`.
The unique complete strgtold.c member at archive offset 803756 is 3,691 bytes,
SHA-256 `309562586a47b92737a8d60e154b730dfc9a457042197d7424a8757b40376755`.
It contains two isolated public code COMDATs and their two 16-byte FPO rows,
with no runtime data contribution. All 1,940 code bytes compare, including the
parser's embedded pointer/index tables. No target instructions enter the build.

## Independent binding and layout evidence

Callee bindings require the existing unique CRT inventory row, exact source
ownership/ABI/range, original body hash and evidence document:

- ___multtenpow12: Crt_ScaleExtendedPowerOfTen at 0x764f0/123, crt_extended_scale.
- ___mtold12: Crt_DecimalDigitsToExtended at 0x73f40/232, crt_extended_arithmetic.
- __isctype: _isctype at 0x6f950/145, crt_locale.
- __ld12told: Crt_ConvertExtendedLongDouble at 0x71ae0/129, crt_long_double_input.

The three data names use existing authored correspondences: _pctype at
VA 0x4bc378, __mb_cur_max at 0x4bc584 and __decimal_point at 0x4bc588.
Both links validate the whole initialized 529-byte character/locale span and its
internal pointers, relative field positions and writable storage. No external
address is inferred from an instruction operand. Callee correspondence is
reported separately from transitive callee code equality.

Only checkpoint metadata changes: six undefined names bind to existing semantic
helper/data names, and two public code labels retain the old Crt_* API spellings
at the existing section-zero entry offsets. Every original symbol index, value,
section, type/storage and reference addend remains intact except those six
undefined names. Section flags, code/data payloads, relocation records and FPO
rows remain unchanged. Both native COMDAT keys retain their original names.
Raw and derived object hashes are recorded independently. The default vendor
image continues to use the raw member.

Two explicit object_regions entries map the original, unchanged inventory ranges
to ___strgtold12 and ___STRINGTOLD. They cover complete COMDATs rather than slices;
no range, alias instruction stub or comparison rule is invented. The usual reader
and relocation-aware comparator stay unchanged. Legacy label symbols are not
counted as additional reconstructed functions.

The code-free pinned compiler ABI unit also compiles the retained extended-scale
and packed80 headers. Their 12-byte payload/field/rounding assertions and 10-byte
packed80 offsets remain enforced, with no new runtime code or storage.
Both links require all 1,940 code bytes, the full 1,945-byte group including five
alignment bytes, both original FPO rows, both API entries where provided, exact
raw HIGHLOW sites/kinds with duplicates rejected, and the complete locale state.
Absolute original placement, whole executable equality and native certification
remain unfinished.
