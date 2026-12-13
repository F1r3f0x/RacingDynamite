# Windows volume-table producer: unresolved stack encoding

Owner `audio`, RVA66030+106, target SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The complete production C translation unit compiles, but this routine remains
**different**, currently102 versus106 original bytes. Its production C, compiled
function/reference tuple, types, storage, addresses and existing assertions are
unchanged by this investigation. No new function match or comparison blocker is
claimed for it. See windows_audio_integer_loops_matching.md for earlier C trials.

Fresh identity-first read-only Ghidra records the entire original and its incoming
reference in `build/audio-volume-table-ghidra.json`; the decoded body/caller are
in `build/audio-volume-table-disassembly.txt`. Initializer465DF0 validates its
voice-count configuration, allocates/aligned-publishes the real table backing,
computes131072/voice_count, pushes the quotient and calls465EA4. The original
captures the table pointer once, performs128 rows with two128-word halves, uses
32-bit wrapping accumulation and signed high-word stores, and rereads its live
stack argument once per row. The existing mixer binding correspondence remains
canonical; no address is inferred from a trial operand.

Earlier complete-unit C trials produce102 or128 bytes. A symbolic assembly
candidate recovers the loop schedule but emits105 bytes. The original initializes
its four-byte row counter using MOV [ESP+disp8(0)],128, an eight-byte instruction.
Pinned CL's inline assembler canonicalizes [esp], [esp+0], [esp+00000000h] and
[esp][0] to the seven-byte form without a displacement. Every full trial source,
object, compiler command/hash and log is retained in
`build/audio-volume-table-trials/`; comparisons remain strict whole extents.

`build/audio-volume-stack-trials/` records follow-up spelling experiments:
byte/short displacement qualifiers are rejected; attempted structure-field
operand syntax is rejected or misparsed as an absolute self-reference, not a
valid frame view. A volatile C local emits an EBP-relative store and is not the
original borrowed ESP slot. Those semantically invalid experiments are retained
only as rejected diagnostics and establish no matching or behavioral claim.
No candidate is installed. No byte directive, raw opcode, padding, guessed
binding, fake frame, trimmed range or weaker comparison is used to hide the gap.

The concrete unresolved producer issue is how to emit the authentic zero-disp8
stack store with supported pinned C/assembler constructs while preserving the
complete loop/frame and all established matches. Recovery remains unfinished;
work continues independently with the authentic85-byte reclamation consumer at
67120. This diagnostic evidence is not source-to-original executable equality.
