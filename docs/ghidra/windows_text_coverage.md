# Windows text coverage and CRT handler marker

This document retains the initial audit, including historical manual-CRT paths
and initial unproduced counts. Current runtime provenance uses the pinned default
libraries. Current renderer production is described in
[the semantic fragment producer](windows_renderer_fragment_assembly.md); fresh
workflow coverage binds its compiled bundle separately from original-only evidence.

Authenticated original IGN_WIN.EXE SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Original source filenames remain unknown. The complete renderer and CRT SEH/stdio
owners were declared before reconstruction. RVA plus0x400000 is the original VA.

The inventory of reconstructed functions is not a complete section-layout claim.
A complement of the authenticated code-order ranges and SDK thunks exposed two
renderer instruction fragments, the already reconstructed keyboard format,
a CRT marker, and two assembler alignment sequences among INT3 gaps.
`tools/code_coverage.py` checks every byte in the complement rather than inferring
that a short gap is padding. Its classified spans are not function matches.

## Renderer fragments and the original assembler limitation

The returning leaves at67F97/53 and680C6/92 end before97 and78 bytes of straight-line
instructions at67FCC and68122. The latter is exactly the former's suffix starting
19 bytes in. Three INT3 bytes follow the first fragment before68030. Neither
fragment contains RET or a branch. Ghidra reports no direct references to either
start. That observation does not prove the absence of computed entry paths.
Their instructions are kept outside the existing complete function extents.

Both finish with a16-bit address-size `MOV AL,[BX]` and `ADD DI,80`. A complete
symbolic inline-assembly producer was tried with the pinned compiler; it fails
with C2432, illegal reference to16-bit data, on `[bx]` in both fragments.
The trial and compiler manifest/log remain in ignored `build/text-coverage/`
and `build/matching/0d4dbb16b121403b99f03f4a9a6c2b61/`. No failed producer is
adopted and no original instruction bytes are copied into the link. The later
semantic GNU assembler exception is documented in
[the renderer fragment producer](windows_renderer_fragment_assembly.md).
It reproduces both complete spans with hash-locked tools and no instruction
payloads or output instruction edits. Original-only classification still calls
them unproduced; fresh source-bundle coverage records175 source-produced bytes.

## Eight-byte text marker

RVA6F114 contains the eight characters `VC20XC00` without a terminating NUL.
It follows two INT3 bytes after the complete34-byte `_ioterm` at6F0F0 and directly
precedes the189-byte `_except_handler3` at6F11C. It is in RX `.text`, has no HIGHLOW
relocations, and is text metadata rather than an executable routine. No meaning
beyond this observed identifier is inferred. The separate source declaration in
`decomp/src/crt_seh.c` gives an exact eight-character array extent.

The pinned compiler places this isolated `.sehmark` contribution in initialized
data. On a link-only copy of the complete object the recipe changes its section
name, alignment, flags and COMDAT selection metadata to an orderable RX `.text`
contribution aligned to four bytes. The source-built payload, relocations and all
complete function bodies remain intact. Its order key is the only public symbol
following the section definition. The actual linked map, payload, section flags,
absence of relocations and immediate adjacency to handler3 are required.
The historical mechanism and absolute placement remain unestablished.

Read-only project-local Ghidra inspections start with get_program_info and verify
the original hash. Retained evidence: `/tmp/ignition-text-coverage-evidence.json`
and `/tmp/ignition-crt-marker-evidence.json`; bounded local PE decoding independently
checks their read bytes. Function-manager gaps are recorded explicitly rather than
accepted as proof of absent code. Complete original extents and callers are read;
no original assets, binaries or Ghidra analysis changes are saved.

## Remaining limits

The20 bytes of assembler alignment at6F6A5/11 and77487/9 include CS-prefixed
`MOV EAX,EAX` encodings that the pinned inline assembler does not produce; existing
CRT notes describe that limitation. The keyboard object/format block at77760/4120
already has its own semantic producer and checked linked placement. INT3 gaps are
classified by their actual bytes; this audit supplies no new padding producer.
Unproduced instruction spans remain explicit unfinished layout work. The marker
adds no function match and does not establish exact executable equality, complete
section placement or native game acceptance.

The completed audit partitions490,380 virtual `.text` bytes:477,516 mapped code,
684 SDK thunks,4,120 keyboard data,8 source marker,7,857 INT3 gaps,175 unproduced
renderer-fragment bytes and20 unproduced assembler-alignment bytes. The116-byte
raw alignment tail is zero. There are1,244 mapped contributions and992 residual
gap intervals; the marker divides its former10-byte gap into2 INT3 bytes and8
source-owned text bytes. This is coverage evidence, not1,244 function matches.
The original handler's DWORD-aligned entry requires a link-only COMDAT alignment
change from16 to4; its complete189-byte body and relocation records stay intact.

The compiler also emits two non-runtime references for the marker's CodeView
public-data definition: SECREL then SECTION, four bytes apart, in the removable
`.debug$S` section with flags0x42100048. The audit accepts only that owning-unit
definition pair; runtime references, other relocation kinds/spacing, foreign-unit
references and different debug-section flags fail closed. These are debug-symbol
records, not original absolute runtime pointer correspondences.
