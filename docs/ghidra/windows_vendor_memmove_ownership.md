# Whole locked memory move ownership

RVA71DF0 remains owned by crt_memory_move. The user authorized pinned default
libraries and removal of redundant implementations. This batch replaces the
handwritten memmove and its separate pointer-table producer with the whole
locked LIBC member. Original behavior and every existing match remain required.
No instructions are read from IGN_WIN.EXE to construct an object or patch an EXE.

The target is the authenticated915968-byte IGN_WIN.EXE, SHA-256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
LIBC.LIB remains hash-locked at
2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370.
The complete963-byte member at archive offsetAE776 (714614) has FILE scope
intel\memmove.asm and SHA-256
465bdbae9c7f23bd880801bc981e27e04475d1b9953757e351cbcff7c9c787d0.
It contains exactly one334-byte .text section, an empty .data section, one public
_memmove at offset0, ten local definitions and twelve local DIR32 references.
It has no callee, external data or FPO contribution.

## Fresh authenticated evidence

The read-only Ghidra session called get_program_info first and required the
exact target hash. It read all334 bytes, queried the complete two-reference
caller set and read both call windows. All462 returned bytes were independently
checked against the PE. The five responses are retained at
/tmp/ignition-vendor-memmove-evidence.json, SHA-256
5b2273c97d6161828ae159aafb4bc4c79fef457710422832befb2e3bb29c632b.
The session discarded unsaved analysis changes. Independent PE disassembly also
inspected the complete43-byte _shift and436-byte __crtGetStringTypeW callers.

At46C190, _shift passes the measured byte count, original source and shifted
destination; at472834 the wide string wrapper passes its doubled UTF-16 length
and existing buffers. Both callers clean12 stack bytes and use the ordinary
cdecl three-argument ABI. Forward REP preserves incoming DF. Backward copying
sets DF and clears it on return; its unaligned prefix still NEGates incoming
EDX without first loading destination. This register-dependent bug and the
fault-visible REP state remain intact. No corrected replacement algorithm is used.

The full native region is285 reachable instruction bytes, two16-byte inline
destination tables and17 internal alignment bytes. Its complete original hash is
ac63fa3741c352ad4fa87af178a275da5b1ef89496e2e066c8616b87ba211afe.
The ordinary relocation-aware comparator covers all334 bytes. The existing path
check still follows125 instructions, both sides of every conditional branch,
four indirect transfers, all eight pointer destinations and eight returns.
No original table, alignment or instruction byte is trimmed from the extent.

## Whole-member metadata conversion

Schema3 is restricted to this complete memmove region. The archive section is
not an isolated COMDAT. The derived checkpoint object sets the section's COMDAT
bit and NODUPLICATES selection, then moves its public record immediately after
the .text section/auxiliary pair for LINK4.2 /ORDER. Whole record order changes
from indexes0..16 to [0,1,2,3,8,4,5,6,7,9,10,11,12,13,14,15,16].
Four relocation records consequently change target indexes6->7 or7->8. All
twelve relocation sites, types, target names and target definitions remain the
same. All section payloads, extents, original16-byte alignment, symbol values,
FILE bytes, and empty data contribution remain unchanged. There is no bytecode
producer, target-byte patch, new runtime table, prefix match or generic
non-COMDAT comparison exception. The normal comparator is unchanged.

Local references derive from _memmove's complete section anchor plus the actual
COFF definitions. The two tables are TrailingVecs at+56 and
TrailingVecs_copydown at+208. Their destinations are +112/+108/+92/+72 and
+270/+264/+248/+224. All definitions and twelve internal references are checked.
These addresses are owner-scoped; no global aliases or guesses from original
instruction operands enter the correspondence map. The derived object SHA-256 is
38d926c89f9cdc5e3f33391da95f1fe85f3a36dcf36ce74b521eb899081756c5.

The pinned compiler still checks the retained byte1/half2/word4/address4/count4
assertions through crt_memory_move.h in the complete code-free runtime ABI unit.
Its command, source, compiler lock, object and log hashes remain bound to every
assembly recipe item. It contributes no linked runtime code or storage.

## Cleanup and linking requirements

Delete decomp/src/crt_memory_move.c (141 lines) and
 decomp/metadata/crt_move_tails.c (13 lines), the two obsolete public table
correspondences and the old table compilation/link path. The behavior and layout
checks remain active. Old source and trial evidence remain available in Git and
windows_crt_memmove_matching.md; those old different/source-only receipts do not
establish current matches. Other code, original assets and unrelated work stay
intact.

The checkpoint owns one entire archive object and no separate move table object.
The original tables now reside inside the actual linked334-byte .text body.
Both links require the whole region after checked HIGHLOW relocation, all twelve
exact relocation sites and internal targets, both inline tables and all17
alignment bytes. The eight path/return and DF checks remain required. The vendor
check explicitly requires LIBC:memmove.obj; the checkpoint requires
crt_memory_move.obj. The linked-code audit independently proves every actual
object reference from public section anchors.

This replaces one differing function with one archive-backed relocation-aware
match: the queue should have1033 matches,119 differences and zero blockers among
1152 reviewed candidates. Eight matching functions come from seven locked
archive objects;1025 remain compiled-source matches. The checkpoint's1155 full
regions comprise1147 compiled-source bodies and eight archive-backed bodies.
There are58 manual CRT implementation owners left. These expected counts require
fresh focused/full comparisons, tests, audits, exports and the actual staged gate.
A linked image or one function match does not certify original absolute layout,
whole-executable equality, clean-build reproducibility or native game acceptance.
