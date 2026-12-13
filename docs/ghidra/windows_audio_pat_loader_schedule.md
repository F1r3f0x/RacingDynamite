# Windows PAT loader schedule

Owner audio;complete original RVA582B0/535 at VA4582B0.
Original hash ec8a4fe87b3ce89b8165826ba3a3a2067f083bc74d7e803f1f2f30a2164c0720.
Baseline f3d32256 has864 relocation-aware matches,246 differences,no blockers and
32 unreviewed entries. Original instructions and complete callers are read through
an identity-first discard-only Ghidra session and authenticated independently in
build/audio-pat-loader-authentication.json.

The first original MOV at4582B0 reads4BA9B4;MOV ECX at4582BB references the same
12-byte initialized signature. Its complete text is `GF1PATCH110` including its
zero terminator. The existing source array g_soundExtensionGusPat owns those
same12 bytes;the new correspondence binds the actual original operands and source
initializer. It does not establish final absolute source-link placement.

Original header I/O passes one item of335 bytes to fread and accepts only a full
item. The previous C reverses size/count and accepts any positive byte count.
For16-bit samples,the signed32-bit length/loop fields use signed division by2,
including truncation toward zero for negative odd32-bit values. Arithmetic right
shift in the previous C rounds those values downward and is incorrect. No bounds
clamp,allocation guard or other correction to original behavior is introduced.

## Complete-unit qualification

Forty-one complete-owner C trials cover the corrected header item count,signed
division,signature argument order,live mode reload,signed/unsigned byte/int views,
read-result comparisons,local declaration orders and direct/volatile field views.
The closest535-byte forms retain ten different instruction bytes:read-count CMP
direction and loop-field register/publication scheduling. Other forms remain
533/536/540/548/552 bytes. Every trial compiles all67 functions of audio.c and
checks all previously matching audio routines. These are retained diagnostics,
not accepted matches or per-function compilation fragments.

The documented symbolic exception preserves the complete original535-byte body.
The named380-byte caller-frame type checks its three saves,12-byte signature,
335-byte header,one alignment byte,return and four arguments. Header operands
use those checked offsets;sample operations use existing SoundSample fields.
The three signed divisions and every original error exit remain explicit. All
relocations and bytes pass the unchanged comparator. No code blob,opcode emission,
range trimming,compiler fallback,new runtime helper or policy relaxation is used.

The original/raw-COFF context diffs are retained. Unedited XI584D0 stays437 versus
461 original bytes with different16-bit decode registers;WAV587D0 stays1115 versus
1236 with exchanged file/chunk registers;DirectSound67920 stays964 versus1531 with
changed format-arithmetic scheduling. Their complete originals and callers were
freshly inspected. These functions remain different and receive no new native
acceptance claim. All other1109 physical code/reference tuples and457 non-code
contributions remain identical. Every other C function body is unchanged.

## Current validation scope

Full completion records865 relocation-aware matches,245 differences,no blockers
and32 unreviewed entries,with205392 unique matched code bytes. All864 old matches
remain. Fresh actual-index compilation,required349 tests,imports/storage/code-order
audits and production linking retain1113 complete bodies,122 code owners,126
translation units,four numeric producers,five metadata objects,736 zero labels
and114 imports. Every prior layout assertion remains;the PAT prefix adds535 code
bytes and nine natural CC alignment bytes before the real XI entry,544 total.

The source-only native observer checks720 complete direct loader calls through
the real CRT file/heap and matching allocation,sign conversion,envelope,storage
and cleanup graph.432 successes cover nine fixtures,twelve masked x87 controls,
empty/seeded stacks and two loads per fixture. Independent integer oracles check
all PCM bytes,all96 sample-record bytes with pointer-aware fields,64 envelope
bins,reciprocal and shift. Fixtures include8/16-bit signed/unsigned PCM,odd byte
tails,negative odd loop fields,wrapped differences,truncated division causing the
original loop fallback,and a changed writable signature.423 real replacement
paths retain the original free/store order.288 rejections cover missing/empty/
short headers,bad signatures and short payloads;the old live sample remains intact.
Successful/rejected file calls useDF0 and check saved registers,caller frame and
live x87 state. Generated files are confined to a new private fixture directory.

Two isolated native faults retain the original zero-chunk envelope bug for zero
and64-byte wave data. They check the actual reciprocal DIV PC,complete stack and
both real call-return addresses,unpublished initialized sample state,defined flags
and seeded x87 state. An exclusive native file open verifies fclose already ran.
The real routine is never repaired or resumed after its fault. No allocation/
fclose/storage-failure injection,successful DF1 file path,arbitrary malformed-file
safety,bank/group loader,DirectSound/device or full-game acceptance is claimed.

Historical modern-compiler/emulator receipts are not used to establish current
instruction or native identity. Relocation-aware matches and relative prefixes
do not establish original absolute placement,complete metadata,two identical
clean executable builds or exact executable equality.
