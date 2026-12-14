# Windows audio fixed-point cursor primitive

The [reviewed C cursor and virtual scheduler](../ports/audio-voice-cursor.md)
are the current source and behavioral evidence. The original instruction
analysis and scheduling controls below describe the historical matching workflow.

Owner: audio, complete production decomp/src/audio.c. Edited RVA65D90 owns
Audio_AdvanceVoiceCursor,43 original bytes. Declared compiler-affected RVAs:
LoadXiSample584D0, LoadWavSample587D0, InitVoicePool65FD0,
BuildMixerVolumeTable66030, ClearMixerScratchBuffers660A0,
SortVoicesByPriority67240, InitDirectSound67920 and MixVoiceKernel68EE8.
Their source bodies are unchanged and all eight remain different.

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Fresh read-only program identity, metadata, complete disassembly, decompilation
and xrefs are in build/audio-cursor-next-ghidra.json. The single reported caller
is separately inspected in build/audio-cursor-caller-next-ghidra.json. Independent
PE decoding of complete original regions and inventoried callers is retained in
build/audio-cursor-affected-original-next.json, including all declared functions.
No project mutation, new state, callee correspondence or address guess.

## Original arithmetic, calling convention and faults

At4671F4, Audio_ProcessVoiceList pushes the global step divisor from5203E8,
voice+8 fractional pointer, voice+4 integer pointer, and frequency from voice+10.
The caller removes16 bytes and ignores the returned register. The function saves
EBX/ESI/EDI; all four arguments are cdecl DWORDs. The native EAX value is retained
in the existing uint32 source interface; historical source return type is unknown.

First, the frequency is shifted8 with DWORD wrapping. Zero-extended division by
the unsigned divisor yields an integer increment and remainder. Dividing that
remainder shifted32 yields the fractional increment, rounded down by clearing
its low4 bits. ADD writes the fractional word; ADC then reads and updates the
integer word using that exact carry. Aliasing and unaligned overlapping words
therefore observe the fractional write before the integer read. Both additions
wrap without saturation. EAX keeps the masked fractional increment.

A zero divisor faults at the first DIV before either cursor access. The second
quotient always fits a DWORD for a nonzero divisor because the first remainder
is smaller than it. Unreadable fractional storage faults before the integer
access; an unreadable integer word faults after the fractional write. No pointer
validation, fallback divisor or rollback is introduced.

## Documented assembly exception and strict comparison

The prior C restoring-division loop emits96 bytes. An unsigned __int64 C division
experiment emits87 bytes with calls to the real __allshl and __aulldiv helpers;
it remains different and is discarded. The pinned compiler's complete-unit
experiments are build/audio-cursor-trials-next.json. The retained inline assembly
expresses the two hardware DIV operations and the carry-coupled ADD/ADC directly.
The compiler supplies argument addressing, saved-register prologue/epilogue and
return, with unchanged matching flags. No naked byte blob, emitted opcode array,
new compiler profile, comparison weakening or layout-assertion removal.

The entire isolated43-byte COMDAT has no relocations and matches original hash:
148777878078db119c8471eb17f57a3abf2b5b41550bb82934d9bdd7267caa5a.
Focused build/matching/8845a8dd69b84d1bbc4b5ca80f12239b preserves all40 established
audio matches and adds this one. Other62 audio definitions and all runtime data,
relocations and COMMON extents are unchanged, except the eight declared compiler
allocation/scheduling changes. InitDirectSound returns971 to964 bytes; the other
seven retain their prior lengths. Reviewed before/after instructions are retained
as audio-cursor-code-diff.txt in audited build directories. None of these eight
is claimed matched or newly validated in native integration.

## Component checks and remaining work

The audit executes the complete original and complete compiled primitive in
separate emulators for10,200 successful operand/pointer pairs. It compares against
an independent arbitrary-width division model, applying modulo-DWORD writes in
native order. Boundary and seeded random operands cover wrapping frequency,
integer/fraction overflow and nine pointer offsets from minus4 to plus4, including
identical and partially overlapping words. Every case checks EAX, complete fixture
memory, callee-saved registers, cdecl stack cleanup and fractional-read/write then
integer-read/write access order.

Six paired fault probes cover zero divisors, inaccessible words and accesses
crossing a mapped-page boundary. Both executions agree on fault instruction,
state and prior writes. These are component emulation checks, not native audio
or complete-game execution. Original bytes are solely inspection/comparison and
test inputs; candidate code is always built from the complete production source.

Full workflow completion and the actual-index hook must freshly rebuild all
production units and preserve every established match. A function match does
not establish original data placement, a complete production link, reproducible
whole-file equality or native whole-game acceptance. Those remain unfinished.
