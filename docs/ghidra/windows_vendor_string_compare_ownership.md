# Whole pinned stricmp assembly ownership

Authenticated IGN_WIN.EXE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
RVA 0x78b00 is one complete 140-byte CRT case-insensitive comparison. The
previous handwritten body has eight encoding differences. The user's explicit
compiler-library authorization replaces that implementation with its whole
locked member, without changing the strict function reader or comparator.

The dedicated crt_string_compare module owns this member. The existing
crt_case_conversion unit retains _tolower at 0x71540/8, tolower at 0x71550/229
and _strupr at 0x78a40/187. Its game-facing header remains used, including the
_strcmpi prototype consumed by the graphics mesh loader. Only the redundant
naked comparison body and its now-unused locale extern declaration are removed.
All source/layout assertions and unrelated code remain.

## Instructions, aliases and callers

Fresh identity-first Ghidra inspection read all four case-function bodies,
the 28-byte locale state and four 64-byte caller windows. The 11 responses
contained 848 authenticated bytes and agreed with the target PE. The local
receipt SHA-256 is
`29d37a0e6d240a63117b4159f3d1e14b15e2d3870797d0358236ba2cb4bb2a7c`.
No analysis was saved. Full 140-byte instruction decoding confirms the
right-before-left byte loads, default ASCII folding, alternate tolower order,
partial AL/BL updates, signed result, preserved return flags, MOV EAX,EAX loop
alignment instructions at offsets 26 and 90, and terminal LEAVE/RET.

The observed mesh calls are VA 0x461ad3, 0x461aea, 0x461b01 and 0x461b18 in
the function at 0x461a90. They compare geo/tmp/3ds/l3d extensions in that order.
The original routine has no FPO record. These observations do not exclude
indirect callers or certify native gameplay.

LIBC.LIB SHA-256:
`2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370`.
The complete 487-byte member at archive offset 718696 identifies its FILE scope
as intel/stricmp.asm and has SHA-256
`25b2c42a5f7479302197d91c4a9ee0808a1c7f7f97790ab02146c74490a2c8e2`.
It contains one whole 140-byte code section, one empty data section and no FPO.
Both public code names __strcmpi and __stricmp have section 1, value zero.
They denote the same body, rather than two independently reconstructed functions.

The DIR32 operand at offset 14 addresses the existing locale-handle array at
VA 0x4bc6d0, then tests its CTYPE word at +8. Existing global correspondence
and windows_crt_mesh_extension_comparison.md authenticate the complete seven
zero DWORDs in writable .data with no relocations. The REL32 operands at 109
and 119 both call the independently inventoried tolower at 0x471550/229. Its
unique CRT classification, source owner, cdecl ABI, original extent/hash and
case-mapping evidence are checked. No address is inferred from linked operands.

## Metadata conversion and preservation

Schema 7 permits only this fixed member, range, primary name and explicit alias.
On the checkpoint copy, the entire code section becomes a NODUPLICATES COMDAT
with __strcmpi as its order key. Whole symbol records move so the key follows
its section record; all relocation symbol indexes are updated correspondingly.
The alternate public __stricmp symbol retains its name, section, value and
storage, represented as a code label (type 0) instead of a second type-32
function definition. Thus the unchanged isolated-function reader sees one
complete body. It still rejects the raw nonisolated dual-function member.

The undefined ___lc_handle name binds to the already-owned
_g_crtLocaleAllHandle variable in the checkpoint. This changes only its name;
value, type, storage, actual target and addend remain unchanged. Every code/data
payload, instruction, relocation site/type/addend and public entry value is
preserved. Raw/derived object hashes and metadata/index changes are reported
separately. No target instruction bytes enter the build. The default production
link continues to use the original raw library member with both public names.

The pinned code-free ABI unit still verifies integer and pointer widths; it adds
no storage or code. Both links check the complete 140 bytes, both colocated
public names, all three operands, the sole HIGHLOW site, both alignment
instructions, absence of a nonexistent FPO row and the complete locale initializer.
Raw relocation-directory records are checked through the existing strict
complete-program reader, including block bounds, kinds and duplicates; PE
parser normalization cannot hide a duplicate. The checkpoint's existing
28-reference/14-consumer locale check stays unchanged.
Callee correspondence remains separate from transitive callee code equality.
Absolute original placement, complete executable equality and native release
certification remain unfinished.
