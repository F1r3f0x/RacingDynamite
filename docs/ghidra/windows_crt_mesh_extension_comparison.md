# CRT case-insensitive mesh extension comparison

RVA `0x78b00` covers the last 140 instruction bytes of the original text
section, through RET at VA `0x478b8b`. Ghidra identifies four call sites,
all in the mesh filename dispatcher. They compare the selected extension
with geo, tmp, 3ds and l3d, in that order.

The locked LIBC archive member `build/intel/st_obj/stricmp.obj` identifies
its source as `intel/stricmp.asm`. It has one 140-byte text section.
The two public names `__strcmpi` and `__stricmp` share offset zero. Resolving
its three relocations gives equality across the complete original extent.
The DIR32 operand at byte 14 takes the address of the locale-handle array
at VA `0x4bc6d0`, then tests its ctype DWORD at offset 8. The REL32 operands
at offsets 109 and 119 both call the existing tolower at VA `0x471550`.
The reference library member is used only for identification and boundaries.

The right-hand byte is fetched before the left-hand byte. Equal bytes bypass
case conversion. The default locale folds only ASCII A through Z and returns
a signed three-way result. The alternate loop lowercases the left input, then
the right input. Its next byte loads replace BL and AL while preserving the
upper bits of the preceding conversions. The zero-byte exit returns the
whole right-hand register. Both paths use the original byte-access width.

The complete-unit ordinary C trial emitted 196 bytes. A register-based
trial with numeric EBP offsets dropped LEAVE. Disabling optimization kept
LEAVE but widened branches and emitted 168 bytes. Referring to the named
cdecl arguments retained LEAVE and the short branches together. The source
uses inline assembly to preserve the original partial-register operations,
both possible locale paths, unsigned branch conditions and return flags.
Its two alignment directives place loop heads at offsets 28 and 92.

The original executes MOV EAX,EAX at offsets 26 and 90. The pinned inline
assembler fills those two-byte alignment gaps with MOV EDI,EDI when given
ALIGN alone. Naming the original register explicitly retains both loop
addresses and the four-byte alignment directives. Eight bytes still differ
in the 140-byte contribution. Four register-register CMP instructions use
the other encoding direction. All three operand correspondences resolve.

## Shared CRT locale storage

The pinned LIBC member defining `___lc_handle` places it at offset zero
in a 28-byte section and defines `___lc_codepage` at offset 24. The six
DWORDs are indexed by the pinned locale header's LC_ALL, LC_COLLATE,
LC_CTYPE, LC_MONETARY, LC_NUMERIC and LC_TIME values (0 through 5).
The original image contains seven zero DWORDs at VA 0x4BC6D0 in file-backed
writable data. They contain no base relocations.

The absolute operand at RVA 0x78B0E addresses the first handle. The CTYPE
reads address VA 0x4BC6D8 and code-page loads address VA 0x4BC6E8.
The authenticated image has 28 relocated operands across 14 functions
pointing into this span. The production link checks each operand at its
own function-relative offset, including the base used by the LEA in
`_strcmpi`, and checks all seven linked field addresses and initializers.
Scalar C definitions keep the existing addressable CTYPE and code-page
symbols used by the conversion routines. The four CMP encoding differences
in `_strcmpi` remain.
