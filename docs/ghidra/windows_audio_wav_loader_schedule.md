# Complete WAV sample-loader schedule

Owner: `audio`, complete production translation unit `decomp/src/audio.c`.
Authenticated Windows `IGN_WIN.EXE` SHA256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Complete loader: RVA587D0, VA4587D0,1236 bytes, SHA256
`1ca4881c231457b8c317fbd4724987e8cb6cbd9320598dc86443e57a0c4e2b87`.
The complete832-byte group loader at458E00 calls it at45902A. Identity-first,
discard-only Ghidra reads and independent PE/Capstone checks authenticate the
complete parent, caller and CALL operand. See `build/audio-wav-loader-ghidra.log`
and `build/audio-wav-loader-authentication.json`. Complete dependency/context
ranges and callers are authenticated separately in `build/audio-wav-loader-context*`.
The earlier supplemental callee-memory read includes padding and a partial sign
helper read; it establishes no function boundary. The context pass uses exact
inventory ranges, including the entire74-byte sign helper.

The original validates12 RIFF/WAVE bytes, then dispatches signed chunk IDs through
a balanced four-case tree. EBX counts declared bytes; EDI retains the last data
size; ESI owns the latest sample; EBP retains the FILE pointer. Counter increments
include the next eight-byte header before fread. Format/fact/sampler records copy
both header words into their own caller-frame records. Only the first byte of the
format ID is initially zero; the sampler ID is fully zero. Other uninitialized
record fields remain uninitialized. No format/header capacity policy is added.

Format and fact always read16 and4 bytes even when declared smaller. Positive
excess is skipped; those comparisons are signed. Sampler reads the signed minimum
of declared size and84, then skips positive excess. Unknown chunks use the real
relative seek. Declared byte counters wrap as32-bit machine arithmetic. Padding
is skipped only when signed remainder equals1; a negative odd counter has
remainder-1 and does not receive padding. Repeated data chunks replace the local
sample pointer without freeing the earlier allocation. Most later parser/close
failures also leak an allocated unpublished sample. These original bugs remain.

After close, only PCM/mono is accepted. Rate is copied without validation. The
sample width is `(sign_extended_word + 7) & 0xF8`, not a full-width multiple-of-eight
mask. The wrapped32-bit data byte count times8 divides with signed IDIV. Width
and length are published after that division, in that order. A present nonzero
sampler loop count copies start and end-minus-start without an inclusive+1 or
bounds checks. Otherwise start0/length are used. Only eight-bit PCM is XOR-converted;
real envelope generation precedes zero loop-length fallback and real publication.
No normalization of malformed lengths, flags or unsupported widths is introduced.

The checked184-byte caller view names four saved registers0/4/8/12, chunk16,
RIFF24, format36/body44, fact60/body68, sampler72/body80, return164, filename168,
bank172, group176 and sample180. Local allocation is148 bytes. Checked ordinary
record types retain their8/16/24/12/92-byte shapes and every observed format field.
Existing SoundSample fields name sample accesses. No header/profile/address/range
or comparison changes are needed.

Twelve complete-owner C forms test meaningful record copies, partial/full tag
initialization, declaration order, data-size initialization and publication order.
They retain1214/1220/1222 bytes and differ in registers, scheduling and exit layout.
All59 prior audio matches survive each trial. The documented complete symbolic
exception uses actual mnemonics, named records/frame offsets and existing callees.
It contains no byte emission, instruction arrays, dummy locals or original fallback.
An initial assembly form exposed an inferred byte store; explicitly naming the
observed dword store fixes its width. Both actual complete owners and reports are
retained. Accepted code hash:
`24c846d6a12c22a44cea08d5b2c52478397eb20bab088dca2fb9bde159a36143`.
All1236 bytes and verified references agree under the unchanged full comparator.

Two unchanged C bodies change pinned-compiler context: scratch conversion66150
remains619 versus4036 original bytes; DirectSound initialization67920 remains964
versus1531. Both remain different and unfinished. Other source functions and all
non-code contributions retain their previous contents. Original layout assertions
remain required; the new relative prefix covers1236 code bytes and12 natural CC
bytes before the real Audio_FreeSampleBank entry.

Native qualification uses fresh complete pinned production objects and real CRT
file/heap, sign conversion, envelope, reciprocal, storage and cleanup callees.
Independent metadata, PCM and envelope oracles cover24 fixtures,12 masked x87
controls, empty/seeded x87 and two loads:1152 successes and1136 replacements across
16 real sample slots. Another384 cases reject missing/short/bad RIFF/format/chunk/
payload files, missing data/format, non-PCM, stereo and failed backwards seek,
without changing a live sample. Accepted fixtures cover24 raw signed widths
rounding to8/16, ignored rate/byte-rate/block-align values, order changes, duplicate
format overwrite, odd padding/tails, short-declared format/fact records, full and
52-byte sampler records, excess skips, negative loop counts and wrapped loop fields.

Four terminal cases retain original faults. Decoded length0/64 faults at the first
reciprocal DIV; zero rounded width faults at the loader's IDIV; wave sizeFFFFFF90
requestsFFFFFFF0 bytes, exceeding the real CRT's FFFFFFE0 maximum. The allocator
returns NULL and the existing unchecked Audio_AllocSample store faults at address0
before the loader can reach its own NULL return branch, which contains no close.
The native check proves that stream is still open, then closes it only in the
terminal observer for cleanup. Other fault files are already closed. Independent
complete original decoding binds exact PCs/return chains, the164-byte caller frame,
452-byte envelope-fault stack and172-byte allocation-fault stack. Known registers,
defined division flags, initialized fields, bank publication and seeded x87 state
are checked without resuming a fault or patching any production instruction.

No arbitrary malformed-file safety, successful DF1 file path, all I/O/storage
failure injection, negative-counter runtime path, parent/device/full-game execution
or complete leak census is claimed. Other differing functions, original absolute
placement, complete metadata, two clean identical executables and native game
acceptance remain unfinished. Relocation-aware function agreement and relative
linked padding do not establish exact executable equality.
