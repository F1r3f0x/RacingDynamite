# Complete XI sample-loader schedule

Owner: `audio`, complete production translation unit `decomp/src/audio.c`.
Target: authenticated Windows `IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Complete original `Audio_LoadXiSample`: RVA `584D0`, VA `4584D0`, 461 bytes,
SHA256 `b828bf8bb7a1b318670fbb1d7e3bd1e98945f24f235a3ebe0f17ec898f7a38d7`.
The original group loader calls it at `4590DF`; its complete 832-byte caller
begins at `458E00`. Identity-first discard-only Ghidra reads and an independent
PE/Capstone comparison authenticate both complete regions and the CALL operand.
Evidence: `build/audio-xi-loader-ghidra.log` and
`build/audio-xi-loader-authentication.json`.

The original opens the canonical writable read mode, seeks to file offset `12A`,
and reads one 40-byte header item. It allocates the unsigned header byte length,
reads exactly that many individual bytes, and closes before decoding. Failed
seek/header/allocation/payload/close operations retain their original cleanup
order and zero return. The payload comparison is `CMP EBX,EAX`. The original
publishes length, loop start, then loop length directly from header offsets0/4/8.
The format uses only bit4 of header byte14; other type/loop flags are ignored.
The sample rate is always22050.

For 16-bit samples all three signed32-bit length/loop fields divide by two using
CDQ/SUB/SAR, truncating negative odd values toward zero. The old C arithmetic
shifts rounded those values downward. Length is not validated and no loop bounds
are added. The eight-bit decoder accumulates modulo256 in DL; the16-bit decoder
accumulates modulo65536 in DX, advances its data pointer by two and leaves any
odd trailing byte untouched. Both loops compare the live signed sample count.
The real envelope builder executes before zero loop length is replaced with
length minus start. Real sample storage handles publication/replacement; failed
storage frees the new sample and returns zero. No extra safety policy is added.

The checked72-byte symbolic caller view names saved EDI/ESI/EBX at0/4/8, the
40-byte header at12, return52, filename56, bank60, group64 and sample68. Local
allocation is40 bytes. Existing checked `SoundSample` fields name all metadata
accesses; the ABI and existing function/global correspondences are unchanged.

Seven complete-owner C forms tested signed division, payload comparison order,
field publication/live reads, cached byte pointers and narrow/wide/signed/unsigned
accumulators. The first has the full461-byte extent but differs in CMP direction,
field publication and accumulator/index registers. The six cached-pointer forms
have462 or472 bytes. All existing audio matches survive these trials. The adopted
complete symbolic exception reproduces the observed schedule with ordinary
assembler mnemonics, symbolic callees and named frame/type offsets. It contains
no copied instruction array, byte emission, original fallback or dummy locals.
Trial manifests, complete source owners, compiler logs, COFF objects and strict
comparison reports remain under `build/audio-xi-loader*` and `build/matching/`.
The symbolic complete object has code hash
`4e60313320342bdcdae6b139da622b23fc5c1815ee9c39cbec26ac32c34d8281`.
All461 bytes and verified relocation operands agree with the original.

Changing the XI producer also changes pinned-compiler context in unchanged C
bodies: WAV at587D0 (1115 versus1236 original bytes), scratch conversion at66150
(619 versus4036), and DirectSound initialization at67920 (964 versus1531).
These three remain different and unfinished. Their complete original regions,
callers and changed full-object tuples are retained as separate evidence. No
source function other than XI changes. Header/profile/address/range/comparator
and original layout assertions are retained.

Native qualification uses full pinned production objects, real reconstructed
CRT fopen/fseek/fread/fclose and heap, and the matching allocation, envelope,
reciprocal, storage and cleanup dependencies. Independent modular-delta, signed
half, metadata and envelope oracles cover nine fixtures,12 masked x87 controls,
empty/seeded x87 stacks and two loads:432 successes,423 replacements. Another288
cases reject missing/empty/short headers and payloads without changing the live
sample. File paths execute with DF0. Nine type values cover ignored flags and
both widths, signed/wrapped loop fields, accumulator wraps and odd byte tails.

Two terminal cases preserve original zero-chunk division faults for decoded
length0 and64. Independently decoded original helper bodies establish reciprocal
DIV offset11, envelope return35, XI envelope return181 and entry-to-fault stack
340 bytes. Native checks cover exact PC, stack/return chain, defined flags,
registers, initialized unpublished sample fields, real closed file and seeded x87
state. No fault is resumed or production instruction patched.

No allocation/seek/close/store failure injection, successful DF1 file path,
arbitrary malformed-file safety, parent loader/device execution or full game
acceptance is claimed. Relocation-aware complete-function agreement and relative
linked padding are distinct from original absolute layout and exact executable
equality. Different functions, complete metadata, two identical clean source
builds and native game acceptance remain unfinished.
