> Current port: the complete game function is C and qualifies by [behavior and native caller evidence](../ports/audio-high-product.md). The assembly exception and byte comparisons below describe the archived workflow.

# Windows audio unsigned high product

Owner: audio, complete production decomp/src/audio.c. The edited function is
Audio_MulHighU32, RVA65DC0, original15 bytes. Preflight also declares six later
functions whose register allocation changes when this complete TU is compiled:
LoadPatSample582B0, ClearMixerScratchBuffers660A0, SortVoicesByPriority67240,
SilenceDirectSoundBuffer673D0, InitDirectSound67920 and MixVoiceKernel68EE8.
All six remain different; no instruction-equality claim is made for them.

Authenticated target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Fresh read-only Ghidra get_program_info, complete15-byte disassembly,
decompilation and callers are in build/audio-high-product-next-ghidra.json.
The extra query at468A80 describes another containing function and is not used
as a caller claim. The actual caller has separately authenticated instructions
in build/audio-high-product-caller-next-ghidra.json. Independent complete-range
PE decoding in build/audio-high-product-callers-next.json finds the same single
inventoried call at46727B in Audio_SortVoicesByPriority. It pushes sample
chunk_reciprocal then current position, removes8 argument bytes after the call,
and indexes the sample envelope with returned EAX. No new callee/data mapping.

## Documented assembly exception

The native primitive saves EBX, loads the two unsigned DWORD arguments into EAX
and EBX, performs unsigned MUL, moves the high DWORD from EDX to EAX, restores
EBX and returns. The previous sixteen-bit partial-product C implementation emits
78 bytes. An unsigned __int64 C product shifted32 emits17 bytes with the pinned
compiler and unchanged flags, still different. These complete-unit experiments
are retained in build/audio-high-product-trials-next.json.

The retained four-instruction inline assembly expresses the processor's native
unsigned wide multiply and its high result. The compiler supplies argument
addressing, EBX preservation and return. This uses VC4.2's inline-assembly EAX
return convention; it is not an opaque code array, naked copied byte stream,
manual instruction patch, compiler-profile override or removed comparison.
Explicit C output-variable and argument-writeback experiments emit27 and21 bytes
and were discarded. An initial output name `high` is an assembler operator and
failed compilation; it is not retained. The exception is specific to this native
primitive; it does not claim the historical source language or filename is known.

The complete isolated15-byte COMDAT has no relocations and agrees with the
original SHA256:
685e30da5d42aca759c963b9d861b896819d5a1b2ecae2913a3b3946cd6c5555.
The focused complete audio TU retains all39 previous matches and adds this one.
All runtime data, COMMON extents and other64 code definitions are unchanged,
except the six explicitly declared compiler-affected functions. Their source
bodies are unchanged; reviewed differences concern register allocation, equivalent
compare/branch directions and scheduling. SortVoicesByPriority changes366 to371
bytes and InitDirectSound964 to971; the other four lengths are unchanged. The
before/after instruction diff is build/audio-high-product-code-diff-next.txt.
These functions remain unfinished, without a new native integration claim.

## Component evidence and limits

The audit executes independently extracted complete original and source-compiled
primitives for10,100 operand pairs:100 boundary combinations and10,000 seeded
random pairs. Both agree with an independent arbitrary-width unsigned product's
high DWORD. Callee-saved EBX/ESI/EDI/EBP and cdecl stack cleanup are checked for
every execution. This is20,200 emulated executions, not native game execution.
The audit also checks the complete production runtime sections and COMMON sizes;
full completion and the actual-index gate must preserve every established match.
No original instructions are used to generate source or candidate object bytes.

A relocation-aware function match is not final executable equality. Missing
production definitions, original linked layout, complete metadata recipes, two
clean reproducible builds and native whole-game checks remain unfinished.
