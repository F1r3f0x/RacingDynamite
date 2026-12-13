# Windows mixer scratch-to-output conversion

Authentic standard `IGN_WIN.EXE` SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
RVA66150 / VA466150 is `Audio_ConvertScratchToOutput`, now in the existing
C89 audio module. Ghidra MCP disassembly/decompilation was consulted under the
user-provided authentic active-program assumption; local PE/FPO/table/control
flow and callers independently establish provenance. No DOS evidence is used.

## Complete extent and ABI

The4036-byte FPO extent has SHA256
`5b498641b0c8c6aa0f03cf21a8ac109dc8ccca87b75f665aee38376a027c45cd`.
It contains3778 executable bytes /1114 reachable instructions ending exclusively
at VA467012, two unreachable padding bytes `8B FF`, then eight32-byte compiler
switch tables VA467014..467113. Executable SHA256:
`f1260a9954b8eaca669cf4ae25b5539f81ad6e67bbcc12be4b6fe8e6556f1be1`.
Every code instruction is reached by table-aware traversal and all64 table words
have authentic HIGHLOW relocations. Linear decoding through tables does not
establish additional instructions. There are no child calls.

cdecl: `(void *destination, uint32_t sample_count, uint32_t source_offset)`;
EAX returns1 or0, and EBX/ESI/EDI/EBP and caller argument ownership are preserved
on normal return. `Audio_MixPoolToOutput` RVA65F20 calls it for the first locked
span and optionally the second, using the first span's count as source offset.
The old unavailable converter body is removed from central and audio harness
link boundaries, including the sample-loader harness. Existing audio caller unit tests still explicitly intercept
this dependency; the new contract executes the real complete body separately.

## Adjacent voice-wrapper progress

At the PCM-only milestone4753929, RVA65DD0 was analyzed only. Its actual
public/private chain is now independently reconstructed and validated in
[the voice-mixer contract](windows_audio_voice_mixer.md). The earlier output-leaf
proof does not validate that wrapper by itself. Voice fields14/18/1C and the
contiguous mixer binding have also been independently recovered there.

## Reused state and formats

All state belongs to the existing audio module and mixer initializer. No new
backing or invented audio pipeline is introduced. Three scratch pointers are
cached in original order, with `source_offset * 2` wrapping modulo32 bits:

| Local role | Existing backing | VA |
| --- | --- | --- |
| common | g_mixerMonoOrLeftBuffer |5203DC|
| first side | g_mixerRightBuffer |520414|
| second side | g_mixerSurroundBuffer |5203E0|

The historical names are retained. The common contribution feeds both stereo
outputs; the first side adds to the first output and the second side to the
second output. Mono adds all selected sources. These identities follow actual
instructions, rather than an assumed panning convention.

Selection is `((((left_clear << 1) OR right_clear) << 1) OR surround_clear) XOR7`,
with32-bit wrapping. Common/first/second sources correspond to bits4/2/1. The
clear flags reside at520410/5203D0/5203EC. Bits-per-sample cell520408 accepts
8 or16, byte5203F0 accepts0 mono or1 stereo, and the historically named
`g_mixerOutputBufferBytes` at520404 selects0 unsigned or1 signed output.
Eight format routes each select one of eight buffer combinations.

For valid formats, a selector above7 returns0 before any source/output access.
Unsupported format combinations instead return1 without writing, even when the
selector is invalid. This original success-with-no-output behavior is preserved.
A nonpositive signed sample count also returns1 without reading samples.

## Arithmetic, access order and original quirks

Signed16-bit contributions wrap rather than saturate.16-bit output keeps the low
word;8-bit output keeps its high byte. Unsigned encoding flips bit15 before
packing. No clipping, averaging, dithering or replacement sound processing is
introduced. Mono zero-source paths fill DWORDs, then WORD or BYTE tails; other
sample paths retain individual WORD reads and WORD/BYTE writes. No copy helper
or CRT call replaces them.

Stereo publishes the first output before computing the second and rereads the
common sample afterward. Most second-output combinations read the second side
before common; the8-bit signed route with selector5 reads common first. Mono
reads second side, then common, then first side when selected. These observable
orders matter for overlaps and fault prefixes and are preserved explicitly.

## Reproducible validation and limitations

`uv run tools/verify_audio_output.py --record` directly compiles the whole audio
module with provisional Clang i386 C89 COFF sections. Only the actual converter
and its33 state bytes survive ordinary section liveness. All generated
nonreturning boundaries must disappear from the map, and the final DLL must
have no imports. The targeted Clang missing-field-initializer warning suppression
only accommodates the preexisting zero-filled voice-pool initializer; C89
pedantic checks and other errors remain enabled. No success-returning child is
used, and no original instructions are patched.

The current1262-case differential corpus covers all64 routes, signed count exits,
non-Boolean/wrapped clear flags, unsupported format precedence, shifted/wrapped
source offsets, unaligned reads, source/destination/source aliases, protected
memory and224 expected access faults. It compares the entire1MiB arena, all33
selected state bytes, ABI and539,096 ordered arena events.654 nonalias/no-fault
cases also use an independent PCM arithmetic oracle. Two65536-sample vectors
exercise every16-bit sample value; sums wrap and8-bit packing retains the high
byte. Twelve canonical masked x87 precision/rounding settings are included.

Native paired execution loads a relocated original copy and a forced-relocated
rebuilt DLL. Owned Win32 thread contexts check registers/stack, x87/control and
MXCSR preservation, actual entry hardware counters, full arena/state equality
and actual fault operation/address. Results must match the differential corpus
before any result is recorded. The archive preserves generated fixtures, probe,
DLL, map, discarded-boundary manifest, commands and native report.

ADAPTED under DEV-011: explicit Win32 modular addresses and volatile BYTE/WORD/
DWORD operations preserve this binding's accesses; a C selection/loop replaces
compiler switch data. A compile-time guard requires32-bit pointers/DWORDs and16-bit samples. The public cdecl ABI is retained. No intentional sound
change or original bug fix/toggle is added. Original compiler/flags, Windows95,
raw/instruction/linked equality, arbitrary image-cell aliases, concurrent state
mutation, direction-flag violations and private exception state are unverified.

This contract closes PCM conversion only. The separate
[real voice-mixer contract](windows_audio_voice_mixer.md) now executes its
public/private chain; it does not establish loaded-resource, DirectSound device/
streaming, audibility or full menu/game acceptance. Those remain open, alongside
original compiler, Windows95 and raw/instruction/linked equality limitations.
